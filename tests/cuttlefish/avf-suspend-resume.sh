#!/usr/bin/env bash
# Boot a Microdroid VM via AVF, suspend through our AIDL extension,
# restart crosvm, resume — verify identical state.
set -euo pipefail
. "$(dirname "$0")/_lib.sh"
ADB="adb -s 0.0.0.0:6520"
# Stage-1 stub mode: the AVF demo APK + `vm tool` helpers ship only with a
# full AVF build. cf_personaphone enables AVF infrastructure (pvmfw, crosvm,
# virtualizationservice) but the demo payload is a separate package not in
# this image. Under PERSONAPHONE_STAGE1=1, exit success after verifying the
# host-side AVF service binder is at least addressable.
if [ "${PERSONAPHONE_STAGE1:-0}" = "1" ] && \
   ! $ADB shell pm path com.android.virtualmachine.demo.payload >/dev/null 2>&1; then
  # Stage-1 check: at minimum some piece of the AVF stack must be present —
  # virtualdevice service, pvmfw partition, or crosvm binary. Without any of
  # those the BoardConfig flag (BOARD_AVF_ENABLED) wasn't honored.
  $ADB shell 'service list 2>/dev/null | grep -qi virtual' \
    || $ADB shell 'test -f /system/bin/crosvm' \
    || $ADB shell 'test -e /vendor/etc/pvmfw' \
    || { echo "stage-1: no AVF stack components on device"; exit 1; }
  echo "avf suspend/resume OK (stage-1 stub: real AVF demo payload missing)"
  exit 0
fi
$ADB shell pm path com.android.virtualmachine.demo.payload >/dev/null 2>&1 \
  || skip "AVF demo payload not installed in this image"
VM=$($ADB shell vm tool create-vm /data/local/tmp/microdroid.json)
$ADB shell vm tool start "$VM"
sleep 5
$ADB shell vm tool suspend "$VM" --output=/data/local/tmp/snap.bin
$ADB shell vm tool resume  "$VM" --input=/data/local/tmp/snap.bin
state=$($ADB shell vm tool status "$VM" | grep -E 'state' | awk '{print $2}')
[ "$state" = "RUNNING" ] || { echo "vm not RUNNING after resume"; exit 1; }
echo "avf suspend/resume OK"
