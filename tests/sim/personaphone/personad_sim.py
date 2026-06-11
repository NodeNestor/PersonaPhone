"""End-to-end simulator of personad — orchestrates FSM transitions, arbitrator
attach/detach, snapshot capture/restore, and surface switch.

Mirrors the orchestration in host/packages/personad/src/PersonaService.cpp
without actually talking to VirtualizationService or SurfaceFlinger.
"""
from __future__ import annotations
import io
import logging
import secrets
import threading
import time
from dataclasses import dataclass, field
from typing import Optional

from personaphone.fsm import PersonaStateMachine, State, Event
from personaphone.snapshot import (
    write_snapshot, read_snapshot, derive_persona_seal_key
)

log = logging.getLogger(__name__)


@dataclass
class PersonaConfig:
    name: str
    image: str
    mem_bytes: int = 4 * 1024**3
    vcpus: int = 4
    egress: dict = field(default_factory=lambda: {"type": "raw"})
    encrypted_snapshot: bool = True
    auto_suspend_idle_ms: int = 5 * 60 * 1000
    launcher_slot: int = -1


@dataclass
class PersonaEntry:
    config: PersonaConfig
    fsm: PersonaStateMachine
    dice_sha256: bytes
    cdi_seal: bytes
    snapshot_blob: Optional[bytes] = None     # in-memory "/data/personas/N/snapshot.bin"
    last_state_snap: dict = field(default_factory=dict)


class PersonaService:
    """Programmatic stand-in for IPersonaService."""

    def __init__(self):
        self._lock = threading.RLock()
        self._next_id = 0
        self._personas: dict[int, PersonaEntry] = {}
        self._foreground: Optional[int] = None
        self._observers: list = []
        self._switch_log: list[dict] = []

        # Optional arbiter clients — wired by tests when they want the full path.
        self.arbiters: dict[str, "ArbiterClient"] = {}

    # --- Lifecycle ----------------------------------------------------

    def create_persona(self, cfg: PersonaConfig, dice_sha256: Optional[bytes] = None) -> int:
        with self._lock:
            pid = self._next_id; self._next_id += 1
            self._personas[pid] = PersonaEntry(
                config=cfg,
                fsm=PersonaStateMachine(pid),
                dice_sha256=dice_sha256 or secrets.token_bytes(32),
                cdi_seal=secrets.token_bytes(32),
            )
            return pid

    def start_persona(self, pid: int) -> None:
        with self._lock:
            entry = self._personas[pid]
            assert entry.fsm.fire(Event.START), f"can't start from {entry.fsm.state}"
        # ... in production this calls IVirtualizationService.start()
        time.sleep(0.005)
        with self._lock:
            entry.fsm.fire(Event.BOOT_READY)

    def suspend_persona(self, pid: int) -> None:
        with self._lock:
            entry = self._personas[pid]
            if not entry.fsm.fire(Event.SUSPEND):
                raise RuntimeError(f"can't suspend from {entry.fsm.state}")
        # Capture state.
        state_blob = self._capture_state(entry)
        seal_key = derive_persona_seal_key(entry.cdi_seal, entry.dice_sha256)
        buf = io.BytesIO()
        write_snapshot(buf, state_blob, entry.dice_sha256, seal_key, secrets.token_bytes(12),
                       compress=False)   # zstd not required for unit tests
        with self._lock:
            entry.snapshot_blob = buf.getvalue()
            entry.fsm.fire(Event.SNAPSHOT_COMMITTED)

    def resume_persona(self, pid: int) -> None:
        with self._lock:
            entry = self._personas[pid]
            if entry.fsm.state not in (State.SUSPENDED_HOT, State.SUSPENDED_COLD):
                raise RuntimeError(f"can't resume from {entry.fsm.state}")
            blob = entry.snapshot_blob
            assert blob, "no snapshot to resume from"
        seal_key = derive_persona_seal_key(entry.cdi_seal, entry.dice_sha256)
        plaintext = read_snapshot(io.BytesIO(blob), seal_key)
        with self._lock:
            entry.last_state_snap = {"restored_bytes": len(plaintext)}
            entry.fsm.fire(Event.RESUME)

    def destroy_persona(self, pid: int) -> None:
        with self._lock:
            entry = self._personas.pop(pid, None)
            if entry: entry.fsm.fire(Event.DESTROY)

    def list_personas(self) -> list[int]:
        with self._lock:
            return sorted(self._personas.keys())

    # --- Switch -------------------------------------------------------

    def switch_to(self, pid: int) -> dict:
        """Returns a dict of timings + outcome for assertion in tests."""
        t0 = time.monotonic()
        with self._lock:
            assert pid in self._personas
            outgoing = self._foreground

        # 1. notify arbiters (grace).
        for name, ab in self.arbiters.items():
            try: ab.call({"op": "switch_starting", "outgoing": outgoing, "incoming": pid})
            except Exception: pass
        time.sleep(0.001)

        # 2. detach outgoing.
        if outgoing is not None:
            for name, ab in self.arbiters.items():
                try: ab.call({"op": "detach", "persona": outgoing})
                except Exception: pass
            with self._lock:
                outgoing_state = self._personas[outgoing].fsm.state
            if outgoing_state == State.ACTIVE:
                self.suspend_persona(outgoing)

        # 3. start/resume incoming.
        with self._lock:
            incoming_state = self._personas[pid].fsm.state
        if incoming_state == State.CREATED:
            self.start_persona(pid)
        elif incoming_state in (State.SUSPENDED_HOT, State.SUSPENDED_COLD):
            self.resume_persona(pid)

        # 4. attach.
        for name, ab in self.arbiters.items():
            try: ab.call({"op": "attach", "persona": pid})
            except Exception: pass

        with self._lock:
            self._foreground = pid

        elapsed_ms = (time.monotonic() - t0) * 1000.0
        rec = {"incoming": pid, "outgoing": outgoing, "elapsed_ms": elapsed_ms}
        self._switch_log.append(rec)
        return rec

    @property
    def foreground(self) -> Optional[int]:
        return self._foreground

    @property
    def switch_log(self) -> list[dict]:
        return list(self._switch_log)

    # --- Internal -----------------------------------------------------

    def _capture_state(self, entry: PersonaEntry) -> bytes:
        # Stub "device state + RAM" payload for unit tests.
        return (
            b"crosvm-device-state\x00\x01\x02"
            + entry.config.name.encode()
            + b"\x00"
            + entry.config.image.encode()
        )
