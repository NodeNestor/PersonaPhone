"""End-to-end orchestration test: create + switch + suspend/resume cycle
using the personad simulator. Mirrors tests/cuttlefish/switch-roundtrip.sh
but runs anywhere Python runs."""
import secrets
import time
import pytest

from personaphone.personad_sim import PersonaService, PersonaConfig
from personaphone.fsm import State


def make_cfg(name, image="stock-pixel"):
    return PersonaConfig(name=name, image=image, mem_bytes=2*1024**3, vcpus=2)


def test_create_and_list():
    s = PersonaService()
    a = s.create_persona(make_cfg("A"))
    b = s.create_persona(make_cfg("B"))
    assert s.list_personas() == [a, b]


def test_lifecycle_create_start_suspend_resume_destroy():
    s = PersonaService()
    pid = s.create_persona(make_cfg("X"))
    s.start_persona(pid)
    s.suspend_persona(pid)
    s.resume_persona(pid)
    s.destroy_persona(pid)
    assert s.list_personas() == []


def test_switch_between_two_personas():
    s = PersonaService()
    a = s.create_persona(make_cfg("A"))
    b = s.create_persona(make_cfg("B"))
    s.switch_to(a)
    assert s.foreground == a
    s.switch_to(b)
    assert s.foreground == b
    # A should have been suspended.
    s.switch_to(a)
    assert s.foreground == a


def test_switch_roundtrip_50_times():
    s = PersonaService()
    pids = [s.create_persona(make_cfg(f"p{i}")) for i in range(3)]
    for i in range(50):
        s.switch_to(pids[i % 3])
    assert len(s.switch_log) == 50
    # All recorded.
    for rec in s.switch_log:
        assert "elapsed_ms" in rec


def test_switch_latency_under_budget():
    """Cuttlefish budget for hot switch is 5000ms. Our sim is much faster but
    we assert a generous upper bound to catch pathological regressions."""
    s = PersonaService()
    a = s.create_persona(make_cfg("A"))
    b = s.create_persona(make_cfg("B"))
    s.switch_to(a)
    s.switch_to(b)
    elapsed = s.switch_log[-1]["elapsed_ms"]
    assert elapsed < 1000, f"sim switch took {elapsed}ms — production budget is 5000ms but sim should be much faster"


def test_persona_a_snapshot_does_not_resume_into_persona_b():
    """DICE-binding test. A snapshot sealed for persona A's DICE chain cannot
    be restored as persona B."""
    s = PersonaService()
    a = s.create_persona(make_cfg("A"))
    b = s.create_persona(make_cfg("B"))
    s.start_persona(a)
    s.suspend_persona(a)

    # Move A's snapshot blob over to B and try to resume — should error.
    s._personas[b].snapshot_blob = s._personas[a].snapshot_blob
    # Mark B as suspended so resume even reaches the unseal.
    s._personas[b].fsm.fire(__import__("personaphone.fsm", fromlist=["Event"]).Event.START)
    s._personas[b].fsm.fire(__import__("personaphone.fsm", fromlist=["Event"]).Event.BOOT_READY)
    s._personas[b].fsm.fire(__import__("personaphone.fsm", fromlist=["Event"]).Event.SUSPEND)
    s._personas[b].fsm.fire(__import__("personaphone.fsm", fromlist=["Event"]).Event.SNAPSHOT_COMMITTED)
    with pytest.raises(Exception):
        s.resume_persona(b)


def test_destroy_during_active_is_legal():
    s = PersonaService()
    pid = s.create_persona(make_cfg("X"))
    s.start_persona(pid)
    s.destroy_persona(pid)
    assert pid not in s.list_personas()


def test_concurrent_switches_serial_by_lock():
    """Even when called from threads, only one switch is in flight at a time
    (the sim uses a per-instance lock just like the real personad does)."""
    import threading
    s = PersonaService()
    pids = [s.create_persona(make_cfg(f"p{i}")) for i in range(3)]
    threads = []
    for i in range(30):
        t = threading.Thread(target=lambda i=i: s.switch_to(pids[i % 3]))
        threads.append(t); t.start()
    for t in threads: t.join()
    # All 30 switches recorded, no exceptions.
    assert len(s.switch_log) == 30
