"""Pure-data generator for per-persona network namespace configuration.

Doesn't actually execute `ip netns`; emits the list of commands the netnsd
helper would run, plus the rendered nftables ruleset. The simulator tests
verify the emitted commands match the expected per-persona shape.
"""
from __future__ import annotations
import json
import pathlib
import re
from dataclasses import dataclass, field
from typing import Optional

ROOT = pathlib.Path(__file__).resolve().parents[3]
TEMPLATE = (ROOT / "networking" / "nftables" / "persona.template.nft").read_text()
SCHEMA   = json.loads((ROOT / "networking" / "schema" / "persona-egress.schema.json").read_text())


@dataclass
class PersonaNetns:
    persona_id: int
    egress: dict
    enabled_ipv6: bool = False

    @property
    def name(self) -> str:
        return f"persona_{self.persona_id}"

    def setup_commands(self) -> list[str]:
        ns, pid = self.name, self.persona_id
        cmds = [
            f"ip netns add {ns}",
            f"ip tuntap add tap_{ns} mode tap",
            f"ip link set tap_{ns} netns {ns}",
            f"ip netns exec {ns} ip link set lo up",
            f"ip netns exec {ns} ip addr add 10.{pid}.0.2/24 dev tap_{ns}",
            f"ip netns exec {ns} ip link set tap_{ns} up",
        ]
        t = self.egress["type"]
        if t == "wireguard":
            cmds.append(f"ip netns exec {ns} wg-quick up {self.egress['config_path']}")
        elif t == "tor":
            cmds.append(f"ip netns exec {ns} tor -f /run/personaphone/tor-{ns}.rc")
        elif t == "chain":
            cmds.append(f"# chain egress with {len(self.egress['chain'])} steps")
        elif t == "raw":
            cmds.append(f"ip netns exec {ns} ip route add default via 10.{pid}.0.1")
        return cmds

    def teardown_commands(self) -> list[str]:
        ns = self.name
        return [
            f"ip netns delete {ns}",
            f"ip link delete tap_{ns}",
        ]

    def render_nftables(self) -> str:
        t = self.egress["type"]
        rules = ""
        if t == "tor":
            rules = f"        ip protocol tcp redirect to :{19000 + self.persona_id}"
        out = TEMPLATE
        out = out.replace("{{NS}}",             self.name)
        out = out.replace("{{PERSONA_ID}}",     str(self.persona_id))
        out = out.replace("{{EGRESS_TYPE}}",    t)
        out = out.replace("{{TOR_TRANS_PORT}}", str(19000 + self.persona_id))
        out = out.replace("{{EGRESS_RULES}}",   rules)
        return out


def validate_egress(egress: dict) -> None:
    """Validate against networking/schema/persona-egress.schema.json."""
    try:
        from jsonschema import validate
        validate(egress, SCHEMA)
    except ImportError:
        # Minimal fallback validation: known type + plausible shape.
        if "type" not in egress: raise ValueError("missing type")
        if egress["type"] not in {"raw", "wireguard", "tor", "chain"}:
            raise ValueError("unknown egress type")
        if egress["type"] == "wireguard" and "config_path" not in egress:
            raise ValueError("wireguard egress missing config_path")
        if egress["type"] == "chain":
            if "chain" not in egress: raise ValueError("chain missing chain[]")
            for step in egress["chain"]: validate_egress(step)


def render_nft_for(persona_id: int, egress: dict) -> str:
    validate_egress(egress)
    return PersonaNetns(persona_id=persona_id, egress=egress).render_nftables()
