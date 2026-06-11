"""Validate arbitrator foreground routing + persona isolation.

Spins up a real Python ArbiterCore on a loopback port, connects two
'guest virt HALs' (one foreground, one background), asserts:
  - foreground gets through
  - background gets NOT_FOREGROUND
  - switching attaches incoming, detaches outgoing
  - hello-handshake is required before any RPC"""
import socket
import time
import pytest
from personaphone.arbiter import ArbiterCore, ArbiterClient, ArbiterPolicy


@pytest.fixture
def nfc_arbiter():
    port = _free_port()
    a = ArbiterCore(
        name="nfc", port=port,
        policy=ArbiterPolicy(foreground_only=True),
        handler=lambda persona, msg: {"status": "OK", "echo": msg},
    )
    a.start()
    yield a, port
    a.stop()


def _free_port() -> int:
    s = socket.socket(); s.bind(("127.0.0.1", 0))
    p = s.getsockname()[1]; s.close()
    return p


def test_foreground_gets_through(nfc_arbiter):
    a, port = nfc_arbiter
    c0 = ArbiterClient(port, persona_id=0); c0.connect()
    a.set_foreground(0)
    r = c0.call({"op": "nci", "packet": "20000100"})
    assert r["status"] == "OK"
    c0.close()


def test_background_rejected(nfc_arbiter):
    a, port = nfc_arbiter
    c0 = ArbiterClient(port, persona_id=0); c0.connect()
    c1 = ArbiterClient(port, persona_id=1); c1.connect()
    a.set_foreground(0)
    r0 = c0.call({"op": "nci", "packet": "20000100"})
    r1 = c1.call({"op": "nci", "packet": "20000100"})
    assert r0["status"] == "OK"
    assert r1.get("error") == "NOT_FOREGROUND"
    c0.close(); c1.close()


def test_switch_via_attach_detach(nfc_arbiter):
    a, port = nfc_arbiter
    c0 = ArbiterClient(port, persona_id=0); c0.connect()
    c1 = ArbiterClient(port, persona_id=1); c1.connect()

    # Initially foreground = 0
    a.set_foreground(0)
    assert c0.call({"op":"nci","packet":"aabb"})["status"] == "OK"
    assert c1.call({"op":"nci","packet":"aabb"}).get("error") == "NOT_FOREGROUND"

    # Switch: detach 0, attach 1 (via the control plane).
    a.set_foreground(1)
    assert c1.call({"op":"nci","packet":"aabb"})["status"] == "OK"
    assert c0.call({"op":"nci","packet":"aabb"}).get("error") == "NOT_FOREGROUND"
    c0.close(); c1.close()


def test_rpc_before_hello_is_rejected():
    port = _free_port()
    a = ArbiterCore("x", port, ArbiterPolicy(foreground_only=False),
                    handler=lambda p,m: {"status":"OK"})
    a.start()
    try:
        s = socket.socket(); s.connect(("127.0.0.1", port))
        f = s.makefile("rwb", buffering=0)
        # Send an RPC without hello.
        f.write(b'{"op":"nci","packet":"00"}\n')
        line = f.readline()
        s.close()
        assert b'"EXPECTED_HELLO"' in line
    finally:
        a.stop()


def test_attach_via_protocol_changes_foreground():
    port = _free_port()
    a = ArbiterCore("x", port, ArbiterPolicy(foreground_only=True),
                    handler=lambda p,m: {"status":"OK"})
    a.start()
    try:
        ctl = ArbiterClient(port, persona_id=999); ctl.connect()  # control caller
        r = ctl.call({"op":"attach","persona":42})
        assert r["status"] == "OK"
        assert a.foreground == 42
        r = ctl.call({"op":"detach","persona":42})
        assert r["status"] == "OK"
        assert a.foreground is None
        ctl.close()
    finally:
        a.stop()
