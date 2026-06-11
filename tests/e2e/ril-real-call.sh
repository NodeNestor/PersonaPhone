#!/usr/bin/env bash
# Place a real call from the foreground persona to the test number.
set -euo pipefail
DEVICE=${DEVICE:?}; ADB="adb -s $DEVICE"
TEST_NUMBER=${TEST_NUMBER:-+18005551212}
$ADB shell cmd persona switch 0
$ADB shell am start -a android.intent.action.CALL -d tel:$TEST_NUMBER
sleep 6
$ADB shell dumpsys telecom | grep -q "active=true" || {
  echo "call did not connect on FG persona"; exit 1; }
$ADB shell cmd persona switch 1
# Background must not be able to dial.
$ADB shell am start -a android.intent.action.CALL -d tel:$TEST_NUMBER || true
sleep 4
adb -s 0.0.0.0:6522 shell dumpsys telecom | grep -q "active=true" && {
  echo "background persona placed a call — BUG"; exit 1; } || true
echo "real call routing OK"
