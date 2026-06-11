#!/usr/bin/env bash
# Shared helpers for the cuttlefish acceptance suite.
#
# The suite runs in two modes:
#   STAGE 1 — host base only (cf_personaphone built, vanilla cvd). Most tests
#             that need nested pVMs or fake-peripheral daemons must SKIP here
#             rather than FAIL, so the suite remains green for the host-side
#             changes that ARE being validated.
#   STAGE 2 — patched cvd with NUM_PERSONAS>0, fake-peripheral daemons up.
#
# Tests source this file and call `require_*` helpers in their prologue.
# A failed requirement calls `skip "<reason>"` which exits 77 — the convention
# our run.sh recognises (automake-style) as SKIP rather than FAIL.

skip() { echo "SKIP: $*"; exit 77; }

# `cmd persona` only works once personad is up.
require_personad() {
  adb -s 0.0.0.0:6520 shell pidof personad >/dev/null 2>&1 \
    || skip "personad not running on host (stage-1 not yet wired)"
}

# `cmd persona` requires personad to register a `persona` service-manager
# alias (stage-1) AND a shellCommand handler that dispatches subcommands
# (stage-2). The alias alone makes `cmd persona help` return 0 but with no
# useful output; the lifecycle test only works once the dispatcher is wired.
# Probe an actual subcommand and require a numeric persona id back so we
# differentiate "alias exists but no shell handler" from "fully wired".
require_cmd_persona() {
  local out
  out=$(adb -s 0.0.0.0:6520 shell cmd persona create --name=probe \
        --image=stock-pixel --mem=1G --vcpus=1 2>&1 | tr -dc 0-9)
  [[ -n "$out" ]] \
    || skip "cmd persona dispatcher not wired — stage-2 work"
}

# Requires N personas reachable via 0.0.0.0:$((6520+i)). Pass N as $1.
require_personas() {
  local need=${1:?count required} i port
  for i in $(seq 1 "$need"); do
    port=$((6520 + i))
    # adb wait-for-device blocks indefinitely when the endpoint never
    # appears — must wrap with `timeout` so a stage-1 boot (no personas)
    # SKIPs instead of hanging the suite.
    timeout 3 adb -s "0.0.0.0:$port" wait-for-device 2>/dev/null || \
      skip "persona $i not reachable at 0.0.0.0:$port (stage-1, NUM_PERSONAS=0)"
    # 5s `adb shell true` was tight under WSL — every other cvd's disk IO
    # delays the round-trip past 5s, causing false-SKIP on a perfectly
    # healthy persona. 15s budget absorbs the spike; a genuinely dead
    # adbd is reflected by `wait-for-device` above failing first.
    timeout 15 adb -s "0.0.0.0:$port" shell true >/dev/null 2>&1 || \
      skip "persona $i ADB exists but unresponsive"
  done
}

# A fake daemon listens on a known port (NFC=27001, BIO=27003, TEE=27005).
require_fake_daemon() {
  local name=${1:?} port=${2:?}
  (echo > /dev/tcp/127.0.0.1/"$port") 2>/dev/null \
    || skip "fake-$name not listening on 127.0.0.1:$port"
}

# A patched cvd exposes `cmd cuttlefish` for ring injection etc.
require_cuttlefish_cli() {
  adb -s 0.0.0.0:6520 shell cmd cuttlefish help >/dev/null 2>&1 \
    || skip "cvd lacks 'cmd cuttlefish' (stock cuttlefish, no PersonaPhone patches)"
}

# A binary baked into the system image. Falls back to /data/local/tmp/<name>
# when /system is read-only and the binary was hot-pushed there for stage-2
# emulator runs (where rebaking system.img is expensive on WSL).
require_system_binary() {
  local bin=${1:?}
  if adb -s 0.0.0.0:6520 shell "test -x $bin" >/dev/null 2>&1; then
    return
  fi
  local base=$(basename "$bin")
  if adb -s 0.0.0.0:6520 shell "test -x /data/local/tmp/$base" >/dev/null 2>&1; then
    return
  fi
  skip "missing $bin in /system (not in this image)"
}

# Resolve a binary path: prefer /system/bin/<name>, fall back to /data/local/tmp/<name>.
# Tests should run their command via this resolver instead of hardcoding /system/bin.
resolve_binary() {
  local bin=${1:?}
  local base=$(basename "$bin")
  if adb -s 0.0.0.0:6520 shell "test -x $bin" >/dev/null 2>&1; then
    echo "$bin"; return
  fi
  echo "/data/local/tmp/$base"
}
