# networking/

Per-persona network namespace + WireGuard + Tor + nftables.

## Layout

- `netns-helper/` — `personaphone-netns` binary that `personad` calls to create/destroy per-persona namespaces and tap devices
- `wg-netns/` — WireGuard-in-netns scripts (pattern from `dadevel/wg-netns` and `WireGuard netns docs`)
- `tor-netns/` — Tor-in-netns: per-namespace Tor daemon + redsocks + nftables redirect
- `nftables/` — nftables rule templates:
  - `persona.template.nft` — per-persona ruleset (drop cross-persona, allow only egress path, force DNS)
  - `host.nft` — host-level ruleset
- `dnsmasq/` — per-persona dnsmasq configs

## Egress types

| Type | Description |
|---|---|
| `raw` | Direct egress through host's default route |
| `wireguard` | WireGuard tunnel to peer (Mullvad / self-hosted / any wg peer) |
| `tor` | Transparent Tor via redsocks + nftables NAT |
| `chain` | Multi-hop, e.g. `wireguard → tor`, `wireguard → wireguard` |

Configured per-persona in `host/etc/personas/<id>.json`:
```json
{
  "egress": {
    "type": "wireguard",
    "config_path": "/data/personas/<id>/mullvad-se-mma-001.conf"
  }
}
```

Multi-hop:
```json
{
  "egress": {
    "type": "chain",
    "hops": [
      {"type": "wireguard", "config_path": "/data/personas/<id>/wg-1.conf"},
      {"type": "tor"}
    ]
  }
}
```

## How `personad` brings up a persona's network

On `startPersona(id)`:
1. Create netns: `ip netns add persona_${id}`
2. Create tap: `ip tuntap add dev tap_persona_${id} mode tap`
3. Move tap into netns: `ip link set tap_persona_${id} netns persona_${id}`
4. Configure addressing inside netns (10.${id}.0.2/24)
5. Bring up egress (wg, tor, raw) inside netns
6. Apply nftables rules from `nftables/persona.template.nft` with id substituted
7. Launch dnsmasq inside netns
8. crosvm spawned with `--net tap-name=tap_persona_${id}` so the pVM sees the tap as its NIC

On `destroyPersona(id)`:
- Reverse the above: tear down dnsmasq, tor, wg, nftables, netns

## Tests

`tests/cuttlefish/networking-isolation.sh`:
- Boots 3 personas with different egress configs (raw, wg, tor)
- Verifies via tcpdump on host taps:
  - Persona A (raw) traffic exits via default route
  - Persona B (wg) traffic exits encrypted on wg interface
  - Persona C (tor) traffic exits via Tor circuit
- Verifies no cross-persona traffic via nftables counters

## References

- `dadevel/wg-netns`: https://github.com/dadevel/wg-netns
- WireGuard netns: https://www.wireguard.com/netns/
- nftables in network namespaces: https://oneuptime.com/blog/post/2026-03-20-nftables-network-namespace/view
- `mullvad/mullvadvpn-app` talpid crates: https://github.com/mullvad/mullvadvpn-app
