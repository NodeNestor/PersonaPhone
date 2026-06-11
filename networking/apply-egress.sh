#!/usr/bin/env bash
# Apply the egress config (passed in EGRESS_JSON env var) inside the persona's
# netns. Called by host/arbiters/netns/main.cpp after netns + tap are up.
set -euo pipefail

PERSONA=${PERSONA_ID:?}
NS=persona_${PERSONA}
CFG=${EGRESS_JSON:?}

# JSON parsing without jq dependency.
type=$(printf '%s' "$CFG" | python3 -c "import sys,json; print(json.load(sys.stdin)['type'])")

case "$type" in
  raw)
    echo "[netns:$NS] raw egress — host default route"
    ip netns exec "$NS" ip route add default via 10.${PERSONA}.0.1
    ;;

  wireguard)
    conf=$(printf '%s' "$CFG" | python3 -c "import sys,json; print(json.load(sys.stdin)['config_path'])")
    echo "[netns:$NS] wireguard from $conf"
    ip netns exec "$NS" wg-quick up "$conf"
    ;;

  tor)
    echo "[netns:$NS] tor egress"
    socks_port=$((9000 + PERSONA))
    trans_port=$((19000 + PERSONA))
    cat > /run/personaphone/tor-${NS}.rc <<EOF
DataDirectory /var/lib/tor/${NS}
SocksPort 127.0.0.1:${socks_port}
TransPort 127.0.0.1:${trans_port}
DNSPort 127.0.0.1:$((25000 + PERSONA))
EOF
    ip netns exec "$NS" tor -f /run/personaphone/tor-${NS}.rc &
    "$(dirname "$0")/nftables/apply.sh" "$NS" "$PERSONA" tor "$trans_port"
    ;;

  chain)
    # Chain of egresses, e.g. wireguard → tor
    echo "[netns:$NS] chain egress"
    chain=$(printf '%s' "$CFG" | python3 -c "import sys,json; print(' '.join(c['type'] for c in json.load(sys.stdin)['chain']))")
    echo "  steps: $chain"
    # Apply each step in nested netns.
    # ... full impl in networking/chain.sh
    "$(dirname "$0")/chain.sh"
    ;;

  *)
    echo "Unknown egress type: $type" >&2; exit 2;;
esac

# Always apply baseline nftables policy.
"$(dirname "$0")/nftables/apply.sh" "$NS" "$PERSONA" "$type"
