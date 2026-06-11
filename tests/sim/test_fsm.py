"""Validate persona state machine — must mirror PersonaStateMachine.cpp."""
import pytest
from personaphone.fsm import PersonaStateMachine, State, Event, LEGAL_TRANSITIONS


def test_initial_state_is_created():
    m = PersonaStateMachine(0)
    assert m.state == State.CREATED


def test_normal_lifecycle():
    m = PersonaStateMachine(0)
    assert m.fire(Event.START)
    assert m.state == State.BOOTING
    assert m.fire(Event.BOOT_READY)
    assert m.state == State.ACTIVE
    assert m.fire(Event.SUSPEND)
    assert m.state == State.SNAPSHOTTING
    assert m.fire(Event.SNAPSHOT_COMMITTED)
    assert m.state == State.SUSPENDED_HOT
    assert m.fire(Event.EVICT)
    assert m.state == State.SUSPENDED_COLD
    assert m.fire(Event.RESUME)
    assert m.state == State.ACTIVE
    assert m.fire(Event.DESTROY)
    assert m.state == State.DESTROYED


def test_invalid_transitions_rejected():
    m = PersonaStateMachine(0)
    assert not m.fire(Event.BOOT_READY)
    assert not m.fire(Event.SNAPSHOT_COMMITTED)
    assert not m.fire(Event.RESUME)
    assert m.state == State.CREATED


def test_crash_from_any_non_terminal_state():
    for s in (State.BOOTING, State.ACTIVE, State.SNAPSHOTTING,
              State.SUSPENDED_HOT, State.SUSPENDED_COLD):
        m = PersonaStateMachine(0, state=s)
        assert m.fire(Event.CRASH), f"crash from {s} should be legal"
        assert m.state == State.CRASHED


def test_destroyed_is_terminal():
    m = PersonaStateMachine(0, state=State.DESTROYED)
    for e in Event:
        assert not m.fire(e), f"event {e} should be illegal from DESTROYED"


def test_observer_called_per_transition():
    calls = []
    m = PersonaStateMachine(0)
    m.on_transition = lambda src, ev, dst: calls.append((src, ev, dst))
    m.fire(Event.START)
    m.fire(Event.BOOT_READY)
    assert calls == [
        (State.CREATED, Event.START,      State.BOOTING),
        (State.BOOTING, Event.BOOT_READY, State.ACTIVE),
    ]


def test_no_duplicate_transitions_in_table():
    seen = set()
    for src, ev, _dst in LEGAL_TRANSITIONS:
        assert (src, ev) not in seen, f"duplicate ({src},{ev}) in transition table"
        seen.add((src, ev))


def test_only_destroyed_and_crashed_are_terminal():
    """Every non-terminal state has at least one outgoing edge."""
    has_out = {src for src, _, _ in LEGAL_TRANSITIONS}
    for s in State:
        if s in (State.DESTROYED,):
            assert s not in has_out
        else:
            assert s in has_out, f"{s} has no outgoing edges"
