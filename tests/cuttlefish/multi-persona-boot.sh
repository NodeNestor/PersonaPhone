#!/usr/bin/env bash
# Three personas booted concurrently, each reachable via its own ADB endpoint.
set -euo pipefail
. "$(dirname "$0")/_lib.sh"
require_personas 3
for slot in 0 1 2; do
  port=$((6521 + slot))
  adb -s 0.0.0.0:$port wait-for-device
  adb -s 0.0.0.0:$port shell getprop sys.boot_completed | grep -q 1
done
echo "multi-persona OK"
