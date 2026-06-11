"""Arbiter simulator. Models foreground tracking + per-persona routing
identical to host/arbiters/common/ArbiterCore.cpp.

Each arbiter listens on a TCP port (vsock isn't available on Windows; the
production code uses vsock, this sim uses 127.0.0.1 with the same
line-delimited JSON protocol).
"""
from __future__ import annotations
import json
import socket
import threading
import time
from dataclasses import dataclass, field
from typing import Callable, Optional


@dataclass
class ArbiterPolicy:
    foreground_only: bool = True
    send_grace_period: bool = True
    grace_period_ms: int = 200


class ArbiterCore:
    def __init__(self, name: str, port: int, policy: ArbiterPolicy,
                 handler: Callable[[int, dict], dict]):
        self.name = name
        self.port = port
        self.policy = policy
        self.handler = handler
        self._foreground: Optional[int] = None
        self._registered: set[int] = set()
        self._lock = threading.RLock()
        self._sock: Optional[socket.socket] = None
        self._thread: Optional[threading.Thread] = None
        self._stop = threading.Event()

    @property
    def foreground(self) -> Optional[int]:
        return self._foreground

    def set_foreground(self, persona: Optional[int]) -> None:
        with self._lock:
            self._foreground = persona

    def is_foreground(self, persona: int) -> bool:
        with self._lock:
            return persona == self._foreground

    def register_persona(self, persona: int) -> None:
        with self._lock: self._registered.add(persona)
    def unregister_persona(self, persona: int) -> None:
        with self._lock: self._registered.discard(persona)
    def is_registered(self, persona: int) -> bool:
        with self._lock: return persona in self._registered

    def start(self) -> None:
        self._sock = socket.socket()
        self._sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self._sock.bind(("127.0.0.1", self.port))
        self._sock.listen(8)
        self._sock.settimeout(0.2)
        self._stop.clear()
        self._thread = threading.Thread(target=self._serve, daemon=True)
        self._thread.start()

    def stop(self) -> None:
        self._stop.set()
        if self._sock: self._sock.close()
        if self._thread: self._thread.join(timeout=2.0)

    def _serve(self) -> None:
        while not self._stop.is_set():
            try:
                c, _ = self._sock.accept()
            except (socket.timeout, OSError):
                continue
            threading.Thread(target=self._handle, args=(c,), daemon=True).start()

    def _handle(self, c: socket.socket) -> None:
        f = c.makefile("rwb", buffering=0)
        caller_persona: Optional[int] = None
        try:
            while not self._stop.is_set():
                line = f.readline()
                if not line: return
                try:
                    msg = json.loads(line)
                except Exception:
                    f.write(b'{"error":"BAD_JSON"}\n'); continue

                # First frame must be hello.
                if caller_persona is None:
                    if msg.get("op") != "hello":
                        f.write(b'{"error":"EXPECTED_HELLO"}\n'); return
                    caller_persona = int(msg.get("persona_id", -1))
                    self.register_persona(caller_persona)
                    f.write(b'{"status":"OK"}\n')
                    continue

                # Control plane: switch_starting / attach / detach
                op = msg.get("op")
                if op == "attach":
                    self.set_foreground(int(msg.get("persona", -1)))
                    f.write(b'{"status":"OK"}\n'); continue
                if op == "detach":
                    if self.foreground == int(msg.get("persona", -1)):
                        self.set_foreground(None)
                    f.write(b'{"status":"OK"}\n'); continue
                if op == "switch_starting":
                    f.write(b'{"status":"OK"}\n'); continue

                # Data plane RPC: gated by foreground if policy says so.
                if self.policy.foreground_only and not self.is_foreground(caller_persona):
                    f.write(json.dumps({"error": "NOT_FOREGROUND"}).encode() + b"\n")
                    continue

                resp = self.handler(caller_persona, msg)
                f.write((json.dumps(resp) + "\n").encode())
        finally:
            if caller_persona is not None:
                self.unregister_persona(caller_persona)
            try: c.close()
            except OSError: pass


class ArbiterClient:
    """Counterpart on the guest side: connects + sends hello + RPCs."""
    def __init__(self, port: int, persona_id: int, dice: str = "stub-dice"):
        self.port = port
        self.persona_id = persona_id
        self.dice = dice
        self._s: Optional[socket.socket] = None
        self._f = None
        self._lock = threading.Lock()

    def connect(self) -> None:
        self._s = socket.socket()
        self._s.settimeout(2.0)
        self._s.connect(("127.0.0.1", self.port))
        self._f = self._s.makefile("rwb", buffering=0)
        hello = {"op": "hello", "persona_id": self.persona_id, "dice": self.dice}
        self._f.write((json.dumps(hello) + "\n").encode())
        ack = self._f.readline()
        if not ack:
            raise IOError("no hello-ack")

    def call(self, op_dict: dict) -> dict:
        with self._lock:
            self._f.write((json.dumps(op_dict) + "\n").encode())
            line = self._f.readline()
            return json.loads(line.decode())

    def close(self) -> None:
        try:
            if self._s: self._s.close()
        except OSError: pass
