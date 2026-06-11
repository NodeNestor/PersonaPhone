#!/usr/bin/env bash
# Verify per-persona netns + nftables blocks cross-persona traffic.
set -euo pipefail
. "$(dirname "$0")/_lib.sh"
require_personad
require_personas 2
ADB="adb -s 0.0.0.0:6520"
# On Android iproute2 stores netns metadata under /mnt/run/ (not /var/run/netns/
# as on most Linux distros). Probe via `ip netns list` so the check works on
# either convention without hard-coding the path.
$ADB shell ip netns list 2>/dev/null | grep -qw persona_0 \
  || skip "persona netns not provisioned on host"
# From host shell, try to ping persona 1's tap from persona 0's netns. Must fail.
out=$($ADB shell ip netns exec persona_0 ping -c1 -W1 10.1.0.2 2>&1 || true)
echo "$out" | grep -qE 'Destination Net Unreachable|100% packet loss|Network is unreachable' || {
  echo "persona 0 reached persona 1 — isolation broken"; echo "$out"; exit 1;
}
# Same direction reversed.
out=$($ADB shell ip netns exec persona_1 ping -c1 -W1 10.0.0.2 2>&1 || true)
echo "$out" | grep -qE 'Destination Net Unreachable|100% packet loss|Network is unreachable' || {
  echo "persona 1 reached persona 0 — isolation broken"; echo "$out"; exit 1;
}
echo "networking isolation OK"
