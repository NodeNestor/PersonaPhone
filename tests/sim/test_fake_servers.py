"""Smoke-test the fake-* peripheral backends used in Cuttlefish mode."""
import json
import os
import socket
import subprocess
import sys
import time
import pathlib
import pytest

ROOT = pathlib.Path(__file__).resolve().parents[2]


def _free_port() -> int:
    s = socket.socket(); s.bind(("127.0.0.1", 0))
    p = s.getsockname()[1]; s.close()
    return p


def _wait_for_port(port: int, timeout: float = 5.0) -> bool:
    end = time.time() + timeout
    while time.time() < end:
        try:
            s = socket.socket(); s.settimeout(0.2)
            s.connect(("127.0.0.1", port)); s.close()
            return True
        except OSError:
            time.sleep(0.05)
    return False


@pytest.fixture
def fake_biometric():
    port = _free_port()
    state = pathlib.Path("./.tmp_fake_bio.json")
    if state.exists(): state.unlink()
    proc = subprocess.Popen(
        [sys.executable, str(ROOT/"tools/test/fake-biometric/fake_biometric.py"),
         "--port", str(port), "--state", str(state)],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE,
    )
    assert _wait_for_port(port), proc.stderr.read().decode(errors="replace")
    yield port
    proc.terminate(); proc.wait()
    if state.exists(): state.unlink()


def _send(port, obj):
    s = socket.socket(); s.connect(("127.0.0.1", port))
    f = s.makefile("rwb", buffering=0)
    f.write((json.dumps(obj) + "\n").encode())
    line = f.readline()
    s.close()
    return json.loads(line.decode())


def test_fake_biometric_enroll_and_auth(fake_biometric):
    port = fake_biometric
    # Enroll persona 1.
    r = _send(port, {"op": "enroll", "persona_id": 1, "finger_id": 0})
    assert r["status"] == "OK"
    # Without setting foreground, auth should fail.
    r = _send(port, {"op": "auth", "persona_id": 1, "finger_id": 0, "challenge": "abc"})
    assert r["status"] == "HW_UNAVAILABLE"
    # Set foreground.
    _send(port, {"op": "set_foreground", "persona_id": 1})
    r = _send(port, {"op": "auth", "persona_id": 1, "finger_id": 0, "challenge": "abc"})
    assert r["status"] == "OK"
    assert "signed_attestation" in r


def test_fake_biometric_persona_a_cant_match_persona_b(fake_biometric):
    port = fake_biometric
    _send(port, {"op": "enroll", "persona_id": 1, "finger_id": 0})
    _send(port, {"op": "set_foreground", "persona_id": 2})
    # Persona 2 hasn't enrolled.
    r = _send(port, {"op": "auth", "persona_id": 2, "finger_id": 0, "challenge": "abc"})
    assert r["status"] == "NOT_ENROLLED"


@pytest.fixture
def fake_trusty():
    port = _free_port()
    proc = subprocess.Popen(
        [sys.executable, str(ROOT/"tools/test/fake-trusty/fake_trusty.py"),
         "--port", str(port)],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE,
    )
    assert _wait_for_port(port), proc.stderr.read().decode(errors="replace")
    yield port
    proc.terminate(); proc.wait()


def test_fake_trusty_seal_unseal_roundtrip(fake_trusty):
    import base64
    port = fake_trusty
    dice = base64.b64encode(b"persona-A-dice-chain"*2).decode()
    payload = base64.b64encode(b"the secret payload").decode()
    r = _send(port, {"op": "seal", "persona_dice": dice, "payload": payload})
    assert r["status"] == "OK"
    nonce, ct = r["nonce"], r["ciphertext"]
    r2 = _send(port, {"op": "unseal", "persona_dice": dice, "nonce": nonce, "ciphertext": ct})
    assert r2["status"] == "OK"
    assert r2["plaintext"] == payload


def test_fake_trusty_unseal_with_wrong_dice_fails(fake_trusty):
    import base64
    port = fake_trusty
    dice_a = base64.b64encode(b"persona-A-dice"*3).decode()
    dice_b = base64.b64encode(b"persona-B-dice"*3).decode()
    payload = base64.b64encode(b"secret").decode()
    r = _send(port, {"op": "seal", "persona_dice": dice_a, "payload": payload})
    nonce, ct = r["nonce"], r["ciphertext"]
    r2 = _send(port, {"op": "unseal", "persona_dice": dice_b, "nonce": nonce, "ciphertext": ct})
    assert r2["status"] == "DICE_MISMATCH"
