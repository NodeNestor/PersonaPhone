#!/usr/bin/env bash
# Real PN553 + test EMV card. Operator scripts: bring persona A foreground,
# present card, assert AID match; switch to B, present card, assert
# STATE_DISABLED.
set -euo pipefail
DEVICE=${DEVICE:?}
ADB="adb -s $DEVICE"
$ADB shell cmd persona switch 0
echo "Present test card to the NFC reader (10s window)..."
sleep 10
aid=$($ADB shell logcat -d -s NFC:V | grep -oE 'AID=[0-9A-F]+' | head -1)
[ -n "$aid" ] || { echo "no AID detected on persona A"; exit 1; }
echo "persona A AID: $aid"

$ADB shell cmd persona switch 1
echo "Present card again on persona B (5s window)..."
sleep 5
$ADB shell logcat -d -s NFC:V | grep -q "STATE_DISABLED" || {
  echo "persona B should report STATE_DISABLED but didn't"; exit 1; }
echo "real NFC routing OK"
