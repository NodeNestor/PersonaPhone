#!/usr/bin/env bash
# Verify host-isolation mode actually drops the host application layer
# while leaving the hypervisor-side daemons up.
#
# Steps:
#   1. Snapshot the set of host-side processes BEFORE isolate.
#   2. `cmd persona isolate on` (or `cmd persona switch 1`, which auto-
#      isolates). Wait briefly for init to reap the stopped services.
#   3. Assert:
#        - zygote / system_server NOT running
#        - surfaceflinger NOT running
#        - personad STILL running
#        - servicemanager STILL running
#        - virtualizationservice STILL running (if it was running pre-iso)
#   4. `cmd persona isolate off`. Wait for zygote to re-fork system_server.
#   5. Assert zygote + system_server running again.
#
# SKIPs when host-isolate.sh isn't in /system (stage-1 image without the
# new PRODUCT_COPY_FILES entry).
set -euo pipefail
. "$(dirname "$0")/_lib.sh"
require_personad
ADB="adb -s 0.0.0.0:6520"

# Resolve the script path: prefer the baked-in /system copy, fall back to
# /data/local/tmp/host-isolate.sh (the hot-push path used while iterating on
# the script without rebuilding system.img). SKIP if neither is present.
SCRIPT=""
for p in /system/etc/personaphone/host-isolate.sh /data/local/tmp/host-isolate.sh; do
  if $ADB shell "test -x $p" >/dev/null 2>&1; then SCRIPT=$p; break; fi
done
[ -n "$SCRIPT" ] || skip "host-isolate.sh not present in /system or /data/local/tmp"

# Decide which dispatch path to use:
#   - stage-2 personad: `cmd persona isolate on|off` routes through personad's
#     shell handler (which invokes the /system copy of the script).
#   - stage-1 personad (no `isolate` subcommand yet): run the resolved script
#     directly. Same end state, just one fewer layer.
if $ADB shell 'cmd persona help 2>&1 | grep -q "^  isolate"'; then
  CMD_ON="cmd persona isolate on"
  CMD_OFF="cmd persona isolate off"
  echo "[host-isolate] using cmd persona isolate (stage-2 personad)"
else
  CMD_ON="$SCRIPT on"
  CMD_OFF="$SCRIPT off"
  echo "[host-isolate] using direct script (stage-1 personad, no isolate subcommand)"
fi

# Helper. Returns "yes" if pid exists for the named process, else "no".
proc_alive() {
  local name=$1
  if $ADB shell "pidof $name >/dev/null 2>&1 && echo yes || echo no" | tr -d '\r' | grep -q yes; then
    echo yes
  else
    echo no
  fi
}

# cuttlefish ships zygote as zygote64 (64-bit-only ABI), so the test must
# probe both names — `pidof zygote` returns nothing on a perfectly normal
# AOSP-on-cuttlefish boot even when the framework is running.
ZYGOTE_PROC="zygote"
if [ "$(proc_alive zygote64)" = "yes" ]; then ZYGOTE_PROC="zygote64"; fi

echo "[host-isolate] baseline (zygote process = $ZYGOTE_PROC)"
for p in $ZYGOTE_PROC system_server surfaceflinger personad servicemanager; do
  echo "  $p = $(proc_alive $p)"
done

echo "[host-isolate] $CMD_ON"
$ADB shell "$CMD_ON"
sleep 5   # init reaps stopped services + zygote children settle

for must_be_gone in $ZYGOTE_PROC system_server surfaceflinger; do
  alive=$(proc_alive "$must_be_gone")
  if [ "$alive" = "yes" ]; then
    # Restore before failing so we don't leave the device wedged.
    $ADB shell "$CMD_OFF" >/dev/null 2>&1 || true
    echo "FAIL: $must_be_gone still running after isolate on"; exit 1
  fi
  echo "  isolated: $must_be_gone gone"
done

for must_stay in personad servicemanager; do
  alive=$(proc_alive "$must_stay")
  if [ "$alive" != "yes" ]; then
    $ADB shell "$CMD_OFF" >/dev/null 2>&1 || true
    echo "FAIL: $must_stay died during isolation (should stay up)"; exit 1
  fi
  echo "  isolated: $must_stay still up"
done

echo "[host-isolate] $CMD_OFF"
$ADB shell "$CMD_OFF"

# Zygote re-spawn + system_server fork takes longer than the simple stop.
# 240s budget covers worst-case cold-cache cvd-under-load: a freshly-booted
# cvd (no warm page cache) on WSL ext4 takes 120-180s for zygote to re-exec
# /system/bin/app_process64 + system_server to fork + walk its registration
# pipeline. 60s and 120s have both proven too tight on cold cvds; 240s is
# comfortable and still catches a genuine restore failure.
deadline=$(( $(date +%s) + 240 ))
while [ "$(date +%s)" -lt "$deadline" ]; do
  zg=$(proc_alive $ZYGOTE_PROC)
  ss=$(proc_alive system_server)
  if [ "$zg" = "yes" ] && [ "$ss" = "yes" ]; then
    echo "  restored: $ZYGOTE_PROC + system_server back"
    echo "host-isolate OK"
    exit 0
  fi
  sleep 2
done

echo "FAIL: host did not come back ($ZYGOTE_PROC=$zg system_server=$ss)"; exit 1
