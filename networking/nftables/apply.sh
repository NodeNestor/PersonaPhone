#!/usr/bin/env bash
# Render persona.template.nft for the given persona and apply it in the netns.
# Usage: apply.sh <ns> <persona_id> <egress_type> [tor_trans_port]
set -euo pipefail

NS=$1; PID=$2; ETYPE=$3; TOR_PORT=${4:-0}
DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RULESET=$(mktemp)

case "$ETYPE" in
  tor)
    EGRESS_RULES="        ip protocol tcp redirect to :$TOR_PORT"
    ;;
  wireguard|raw|chain)
    EGRESS_RULES=""
    ;;
  *) echo "unknown egress: $ETYPE"; exit 2;;
esac

sed -e "s/{{NS}}/$NS/g" \
    -e "s/{{PERSONA_ID}}/$PID/g" \
    -e "s/{{EGRESS_TYPE}}/$ETYPE/g" \
    -e "s/{{TOR_TRANS_PORT}}/$TOR_PORT/g" \
    -e "s|{{EGRESS_RULES}}|$EGRESS_RULES|g" \
    "$DIR/persona.template.nft" > "$RULESET"

ip netns exec "$NS" nft -f "$RULESET"
rm -f "$RULESET"
echo "[nft] applied to $NS"
