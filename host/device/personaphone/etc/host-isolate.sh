#!/system/bin/sh
# Lock the host Android stack down to the bare minimum needed to keep
# personas alive, then bring it back. Called from personad (auto-invoked
# in PersonaService::switchToPersona) and exposed as `cmd persona isolate
# on|off|status`.
#
# What "isolated" means concretely:
#   - All host UI / framework processes stopped (no zygote, no
#     system_server, no SurfaceFlinger, no app processes). The host can no
#     longer composite frames, run accessibility services, record the
#     screen, or run analytics SDKs — there is nothing left to run them.
#   - All host media / radio surface daemons stopped (audioserver, media,
#     cameraserver, bluetooth, wificond, netd). The persona's pVM has its
#     own copies of these; the host versions only existed to serve apps
#     that no longer have a zygote to launch from.
#   - personad, the four arbiters, virtualizationservice, servicemanager,
#     vold, logd, ueventd, healthd, init STAY. These are the hypervisor-
#     side helpers the persona needs to keep running.
#
# The pKVM stage-2 page tables already isolate persona memory and disk
# from the host kernel even when the host is fully alive. Isolation mode
# is about the *application-layer* attack surface: a host with no
# framework can't run a tracking SDK against the foreground persona.
#
# State is persisted in /data/personaphone/host-isolated so a crash-loop
# of personad doesn't toggle services on every restart.

set -u

STATE_FILE=/data/personaphone/host-isolated

# Property names match init.rc service entries on AOSP. Some are stage-2
# additions and may not exist on every build; `ctl.stop` against a missing
# service is a no-op (init silently ignores), which is what we want.
HOST_SERVICES_STOP="
  zygote_secondary
  zygote
  system
  surfaceflinger
  audioserver
  media
  cameraserver
  bluetooth
  wificond
  netd
"
# Reverse order on resume so dependencies are present when each comes up.
HOST_SERVICES_START="
  netd
  wificond
  bluetooth
  cameraserver
  media
  audioserver
  surfaceflinger
  zygote
  zygote_secondary
  system
"

stop_host() {
  # setprop ctl.stop blocks until init reaps the named service. Several of
  # these (zygote, surfaceflinger) take a few seconds, and stopping
  # surfaceflinger has been observed to briefly stall adbd graphics
  # handles — so detach the loop and let init do its thing. The state file
  # was already written by the caller, so `status` reflects intent
  # immediately.
  for svc in $HOST_SERVICES_STOP; do
    setprop ctl.stop "$svc" 2>/dev/null &
  done
  wait 2>/dev/null
}

start_host() {
  # Same rationale as stop_host. Bring services up in dependency order;
  # zygote re-spawns system_server as part of its own startup so no
  # explicit ordering wait is needed beyond the loop sequence.
  for svc in $HOST_SERVICES_START; do
    setprop ctl.start "$svc" 2>/dev/null &
  done
  wait 2>/dev/null
}

case "${1:-status}" in
  on)
    if [ -f "$STATE_FILE" ]; then
      echo "already isolated since $(cat "$STATE_FILE" 2>/dev/null)"
      exit 0
    fi
    mkdir -p /data/personaphone 2>/dev/null
    date +%s > "$STATE_FILE"
    stop_host
    echo "ON"
    ;;
  off)
    if [ ! -f "$STATE_FILE" ]; then
      echo "not isolated"
      exit 0
    fi
    start_host
    rm -f "$STATE_FILE"
    echo "OFF"
    ;;
  status)
    if [ -f "$STATE_FILE" ]; then
      echo "isolated since $(cat "$STATE_FILE" 2>/dev/null)"
    else
      echo "not isolated"
    fi
    ;;
  *)
    echo "usage: host-isolate.sh on|off|status" >&2
    exit 1
    ;;
esac
