#!/usr/bin/env bash
# Chain-of-egress configurator. Given a list like "wireguard tor", set up
# nested netns: outer runs wg-quick, inner runs tor pointing at outer's wg
# endpoint.
set -euo pipefail

PERSONA=${PERSONA_ID:?}
NS=persona_${PERSONA}
CFG=${EGRESS_JSON:?}

steps=$(printf '%s' "$CFG" | python3 -c "import sys,json; print('\n'.join(c['type'] for c in json.load(sys.stdin)['chain']))")

i=0
prev_ns="$NS"
for step in $steps; do
  inner="${NS}_chain_${i}"
  ip netns add "$inner"
  # Wire prev_ns → inner with a veth pair.
  ip link add "v${prev_ns:0:8}_${i}a" type veth peer name "v${prev_ns:0:8}_${i}b"
  ip link set "v${prev_ns:0:8}_${i}a" netns "$prev_ns"
  ip link set "v${prev_ns:0:8}_${i}b" netns "$inner"
  # Bring up in both ends; configure addresses 192.168.${i}.0/24.
  ip -n "$prev_ns" addr add "192.168.${i}.1/24" dev "v${prev_ns:0:8}_${i}a"
  ip -n "$inner"   addr add "192.168.${i}.2/24" dev "v${prev_ns:0:8}_${i}b"
  ip -n "$prev_ns" link set "v${prev_ns:0:8}_${i}a" up
  ip -n "$inner"   link set "v${prev_ns:0:8}_${i}b" up
  ip -n "$inner"   route add default via "192.168.${i}.1"

  # Run this step's egress inside $inner.
  EGRESS_JSON="{\"type\":\"$step\"}" PERSONA_ID="$PERSONA" \
    ip netns exec "$inner" "$(dirname "$0")/apply-egress.sh"

  prev_ns="$inner"
  i=$((i + 1))
done
