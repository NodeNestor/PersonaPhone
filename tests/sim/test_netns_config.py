"""Per-persona netns + nftables config generation tests.

These exercise the simulator's pure-data generator
(personaphone.netns.PersonaNetns) — same logic that drives the netnsd helper
on real hardware."""
import pytest
from personaphone.netns import (
    PersonaNetns, render_nft_for, validate_egress
)


def test_setup_commands_have_expected_shape():
    pn = PersonaNetns(persona_id=2, egress={"type": "raw"})
    cmds = pn.setup_commands()
    assert "ip netns add persona_2"          in cmds
    assert "ip tuntap add tap_persona_2 mode tap" in cmds
    assert "ip link set tap_persona_2 netns persona_2" in cmds
    assert any("10.2.0.2/24" in c for c in cmds)
    assert any("default via 10.2.0.1" in c for c in cmds)


def test_wireguard_setup_includes_wg_quick():
    pn = PersonaNetns(persona_id=0, egress={"type":"wireguard","config_path":"/data/wg/mullvad.conf"})
    cmds = pn.setup_commands()
    assert any("wg-quick up /data/wg/mullvad.conf" in c for c in cmds)


def test_tor_setup_starts_tor_with_per_persona_rc():
    pn = PersonaNetns(persona_id=3, egress={"type":"tor"})
    cmds = pn.setup_commands()
    assert any("tor -f /run/personaphone/tor-persona_3.rc" in c for c in cmds)


def test_teardown_reverses_setup():
    pn = PersonaNetns(persona_id=5, egress={"type":"raw"})
    td = pn.teardown_commands()
    assert "ip netns delete persona_5" in td
    assert "ip link delete tap_persona_5" in td


def test_validate_egress_schema():
    # Valid examples.
    validate_egress({"type":"raw"})
    validate_egress({"type":"wireguard","config_path":"/x.conf"})
    validate_egress({"type":"tor"})
    validate_egress({"type":"chain","chain":[{"type":"wireguard","config_path":"/x.conf"},{"type":"tor"}]})

    # Invalid.
    with pytest.raises(Exception):
        validate_egress({"type":"raw","extra":"junk"})  # additionalProperties=false
    with pytest.raises(Exception):
        validate_egress({"type":"wireguard"})  # missing config_path
    with pytest.raises(Exception):
        validate_egress({"type":"snakeoil"})


def test_nftables_renders_per_persona_id():
    rendered = render_nft_for(7, {"type":"raw"})
    assert "10.7.0.1" in rendered, "DNS allow rule must include persona's local subnet"
    assert "10.7.0.0/24" in rendered, "anti-cross-persona rule must reference own subnet"
    # No template placeholders left over.
    assert "{{" not in rendered, f"unrendered placeholder: {[w for w in rendered.split() if '{{' in w]}"
    assert "}}" not in rendered


def test_nftables_tor_adds_redirect_rule():
    rendered = render_nft_for(2, {"type":"tor"})
    assert "redirect to :19002" in rendered


def test_nftables_drops_cross_persona_traffic():
    rendered = render_nft_for(0, {"type":"raw"})
    # Must drop other persona subnets.
    assert "@persona_subnets" in rendered
    # IPv6 disabled by default.
    assert "meta nfproto ipv6 drop" in rendered


def test_chain_egress_setup_is_marked():
    pn = PersonaNetns(persona_id=1, egress={
        "type":"chain","chain":[{"type":"wireguard","config_path":"/x.conf"},{"type":"tor"}]
    })
    cmds = pn.setup_commands()
    assert any("chain egress" in c for c in cmds)
