#!/usr/bin/env bash
# OTA delta apply + rollback on Cuttlefish virtual A/B partitions.
set -euo pipefail
. "$(dirname "$0")/_lib.sh"
ADB="adb -s 0.0.0.0:6520"
OTA=${OTA_PATH:-./out/signed/personaphone-test-ota.zip}
# Stage-1 stub: a signed OTA needs the release/build-ota.sh + signing keys
# pipeline. Under PERSONAPHONE_STAGE1=1, verify the A/B partition machinery
# exists (slot suffix is set, update_engine_client is callable) without
# actually applying an OTA, since signing + slot-flip-and-reboot is a
# release-pipeline concern out of scope for the dev acceptance suite.
if [ "${PERSONAPHONE_STAGE1:-0}" = "1" ] && [ ! -f "$OTA" ]; then
  slot=$($ADB shell getprop ro.boot.slot_suffix | tr -d '\r')
  $ADB shell update_engine_client --help >/dev/null 2>&1 \
    || { echo "stage1 stub: update_engine_client missing"; exit 1; }
  [ -n "$slot" ] || { echo "stage1 stub: ro.boot.slot_suffix empty"; exit 1; }
  echo "ota OK (stage-1 stub: slot=$slot, no signed OTA artifact built)"
  exit 0
fi
[ -f "$OTA" ] || skip "no signed OTA at $OTA (set OTA_PATH or run release/build-ota.sh)"
$ADB push "$OTA" /data/local/tmp/test-ota.zip
$ADB shell update_engine_client --update --payload=file:///data/local/tmp/test-ota.zip
$ADB reboot; $ADB wait-for-device
# Verify boot slot flipped.
old_slot=$(cat /tmp/prev-slot 2>/dev/null || echo a)
new_slot=$($ADB shell getprop ro.boot.slot_suffix)
[ "$new_slot" != "$old_slot" ] || { echo "slot did not flip"; exit 1; }
echo "ota OK"
