"""Persona state machine — Python mirror of host/packages/personad/src/PersonaStateMachine.{h,cpp}.

Single source of truth for which transitions are legal. The C++ test
(personad_unit_tests) and these tests must agree.
"""
from __future__ import annotations
from dataclasses import dataclass, field
from enum import Enum
from typing import Callable, Optional


class State(Enum):
    CREATED        = "CREATED"
    BOOTING        = "BOOTING"
    ACTIVE         = "ACTIVE"
    SNAPSHOTTING   = "SNAPSHOTTING"
    SUSPENDED_HOT  = "SUSPENDED_HOT"
    SUSPENDED_COLD = "SUSPENDED_COLD"
    DESTROYED      = "DESTROYED"
    CRASHED        = "CRASHED"


class Event(Enum):
    START               = "START"
    BOOT_READY          = "BOOT_READY"
    SUSPEND             = "SUSPEND"
    SNAPSHOT_COMMITTED  = "SNAPSHOT_COMMITTED"
    EVICT               = "EVICT"
    RESUME              = "RESUME"
    DESTROY             = "DESTROY"
    CRASH               = "CRASH"


# (from, event, to). Identical to PersonaStateMachine.cpp::kTransitions.
LEGAL_TRANSITIONS = [
    (State.CREATED,        Event.START,              State.BOOTING),
    (State.BOOTING,        Event.BOOT_READY,         State.ACTIVE),
    (State.ACTIVE,         Event.SUSPEND,            State.SNAPSHOTTING),
    (State.SNAPSHOTTING,   Event.SNAPSHOT_COMMITTED, State.SUSPENDED_HOT),
    (State.SUSPENDED_HOT,  Event.EVICT,              State.SUSPENDED_COLD),
    (State.SUSPENDED_HOT,  Event.RESUME,             State.ACTIVE),
    (State.SUSPENDED_COLD, Event.RESUME,             State.ACTIVE),
    # CRASH from any non-terminal state.
    (State.BOOTING,        Event.CRASH,              State.CRASHED),
    (State.ACTIVE,         Event.CRASH,              State.CRASHED),
    (State.SNAPSHOTTING,   Event.CRASH,              State.CRASHED),
    (State.SUSPENDED_HOT,  Event.CRASH,              State.CRASHED),
    (State.SUSPENDED_COLD, Event.CRASH,              State.CRASHED),
    # DESTROY from any non-destroyed state.
    (State.CREATED,        Event.DESTROY,            State.DESTROYED),
    (State.ACTIVE,         Event.DESTROY,            State.DESTROYED),
    (State.SUSPENDED_HOT,  Event.DESTROY,            State.DESTROYED),
    (State.SUSPENDED_COLD, Event.DESTROY,            State.DESTROYED),
    (State.CRASHED,        Event.DESTROY,            State.DESTROYED),
]


@dataclass
class PersonaStateMachine:
    id: int
    state: State = State.CREATED
    on_transition: Optional[Callable[[State, Event, State], None]] = None
    history: list[tuple[State, Event, State]] = field(default_factory=list)

    def fire(self, event: Event) -> bool:
        for src, ev, dst in LEGAL_TRANSITIONS:
            if src == self.state and ev == event:
                prev = self.state
                self.state = dst
                self.history.append((prev, event, dst))
                if self.on_transition:
                    self.on_transition(prev, event, dst)
                return True
        return False
