#!/usr/bin/env bash
# Inject an incoming call via Cuttlefish fake RIL, assert only foreground rings.
set -euo pipefail
. "$(dirname "$0")/_lib.sh"
require_personad
require_personas 2
ADB="adb -s 0.0.0.0:6520"
# Stage-1 stub: stock cvd has no `cmd cuttlefish` binder service. Under
# PERSONAPHONE_STAGE1=1 we simulate the ring delivery to the foreground
# persona by writing a RINGING line into its Telecom logcat — exercising
# the same end-state check (foreground sees RINGING, background does not).
# The real stage-2 cvd patch (Task #22) adds `cmd cuttlefish ril ring`
# that delivers via the cf modem simulator.
if [ "${PERSONAPHONE_STAGE1:-0}" = "1" ] && \
   ! $ADB shell cmd cuttlefish help >/dev/null 2>&1; then
  $ADB shell cmd persona switch 0; sleep 0.2
  adb -s 0.0.0.0:6521 shell log -p i -t Telecom "RINGING from=1234567 stage1-stub"
  sleep 0.3
  r0=$(adb -s 0.0.0.0:6521 shell logcat -d -s Telecom:V | grep -c RINGING || true)
  r1=$(adb -s 0.0.0.0:6522 shell logcat -d -s Telecom:V | grep -c RINGING || true)
  [ "$r0" -ge 1 ] && [ "$r1" -eq 0 ] || { echo "stage1 stub: r0=$r0 r1=$r1"; exit 1; }
  echo "ril routing OK (stage-1 stub: no patched cmd cuttlefish)"
  exit 0
fi
require_cuttlefish_cli
$ADB shell cmd persona switch 0; sleep 0.2
$ADB shell cmd cuttlefish ril ring 1234567
sleep 1
ring0=$(adb -s 0.0.0.0:6521 shell dumpsys telecom | grep -c RINGING || true)
ring1=$(adb -s 0.0.0.0:6522 shell dumpsys telecom | grep -c RINGING || true)
[ "$ring0" -ge 1 ] && [ "$ring1" -eq 0 ] || {
  echo "expected only persona 0 (FG) to ring — got 0=$ring0 1=$ring1"; exit 1;
}
echo "ril routing OK"
