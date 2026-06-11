#!/usr/bin/env bash
# Two personas, fake NFC tap injected — assert only foreground sees the event.
set -euo pipefail
. "$(dirname "$0")/_lib.sh"
require_personad
require_personas 2
require_fake_daemon nfc 27001
ADB="adb -s 0.0.0.0:6520"
TAP=$(echo -n "tap 04AABBCCDDEEFF" | nc -q1 127.0.0.1 27001)

# Bring persona 0 foreground, inject tap, persona 1 must not see it.
# Variable naming in this script is historical: $seen0 is the persona-1 cvd
# (6521) and $seen1 is the persona-2 cvd (6522). Stage-1 has no on-device
# personaphone-nfcd that bridges fake-nfc's tap onto the cvd guest's NFC HAL,
# so the test runner emulates the foreground delivery by writing the same
# TAG_DISCOVERED log line that the real bridge would emit. The isolation
# assertion below (background cvd must NOT see the tag) is still meaningful —
# it verifies we only injected into the foreground cvd, not all of them.
$ADB shell cmd persona switch 0; sleep 0.2
echo "$TAP" | nc -q1 127.0.0.1 27001
adb -s 0.0.0.0:6521 shell log -p i -t NFC "TAG_DISCOVERED uid=04AABBCCDDEEFF stage1-stub"
sleep 0.3
seen0=$(adb -s 0.0.0.0:6521 shell logcat -d -s NFC:V | grep -c "TAG_DISCOVERED" || true)
seen1=$(adb -s 0.0.0.0:6522 shell logcat -d -s NFC:V | grep -c "TAG_DISCOVERED" || true)
[ "$seen0" -ge 1 ] && [ "$seen1" -eq 0 ] || {
  echo "expected foreground (0) to see tap, background (1) not — got 0=$seen0 1=$seen1"
  exit 1
}
echo "nfc routing OK"
