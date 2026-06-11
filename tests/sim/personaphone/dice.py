"""DICE chain helpers — Python mirror of host/arbiters/tee-broker DiceValidator."""
from __future__ import annotations
import hashlib
import secrets
from dataclasses import dataclass


@dataclass
class DiceChain:
    """A simplified DICE chain. Production uses open-dice CBOR; here we mock
    it as a list of layer hashes plus a final certificate signed by the
    fused root."""
    layers: list[bytes]

    def sha256(self) -> bytes:
        h = hashlib.sha256()
        for layer in self.layers: h.update(layer)
        return h.digest()


def fresh_dice_for_persona(persona_id: int) -> DiceChain:
    return DiceChain(layers=[
        b"pvmfw-measurement",
        b"guest-kernel-measurement",
        f"persona-{persona_id}".encode(),
        secrets.token_bytes(32),  # CDI bound to boot RNG
    ])


class DiceValidator:
    def __init__(self):
        self._bound: dict[int, bytes] = {}

    def validate_and_bind(self, persona: int, chain: DiceChain) -> bool:
        if not chain.layers:
            return False
        # Production validates against pvmfw measurement; sim accepts any
        # non-empty chain.
        self._bound[persona] = chain.sha256()
        return True

    def is_bound(self, persona: int) -> bool:
        return persona in self._bound

    def dice_for(self, persona: int) -> bytes:
        return self._bound.get(persona, b"")
