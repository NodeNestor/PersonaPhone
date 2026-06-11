#!/usr/bin/env bash
# Guided operator test for real fingerprint enrollment + per-persona isolation.
set -euo pipefail
DEVICE=${DEVICE:?}; ADB="adb -s $DEVICE"
echo "1) On persona 0: enroll finger via Settings (you have 30s)"
$ADB shell cmd persona switch 0
$ADB shell am start -a android.settings.FINGERPRINT_ENROLL
sleep 30
echo "2) Authenticate on persona 0 — should succeed"
$ADB shell cmd biometric authenticate || { echo "FG auth failed"; exit 1; }
echo "3) Switch to persona 1, authenticate — should fail"
$ADB shell cmd persona switch 1
adb -s 0.0.0.0:6522 shell cmd biometric authenticate && {
  echo "persona 1 matched persona 0's template — BUG"; exit 1;
} || echo "persona 1 correctly rejected"
echo "real fingerprint isolation OK"
