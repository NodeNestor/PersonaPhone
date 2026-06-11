#!/usr/bin/env bash
# Assert host cannot read pVM memory: attempting to mmap a pVM's IPA range
# from /dev/mem in the host must return stage-2 fault (EPERM / EFAULT).
set -euo pipefail
. "$(dirname "$0")/_lib.sh"
require_personad
require_personas 1
require_system_binary /system/bin/personaphone-pkvm-probe
ADB="adb -s 0.0.0.0:6520"
PROBE=$(resolve_binary /system/bin/personaphone-pkvm-probe)
# Use a tiny test binary baked into the image. resolve_binary lets stage-2
# emulator runs use a /data/local/tmp/ hot-push when /system is RO.
out=$($ADB shell "$PROBE" --read --vm 1 --addr 0x80000000 2>&1 || true)
echo "$out" | grep -qE 'STAGE2_FAULT|EFAULT|EPERM|REFUSED' || {
  echo "host read pVM memory? output: $out"; exit 1
}
echo "pkvm isolation OK"
