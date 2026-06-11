#!/usr/bin/env bash
# Unified test runner. Same entry point for unit / cuttlefish / e2e / fuzz / sim.
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

SUITE=""
TEST=""
DEVICE=""
DURATION="10m"
PROFILE=0

usage() {
  cat <<USAGE
Usage: $0 --suite <unit|sim|cuttlefish|e2e|fuzz> [options]
  --suite          which suite to run (required)
  --test <name>    run a single test (otherwise: all)
  --device <ser>   ADB serial for e2e suite
  --duration <d>   fuzz duration (default 10m)
  --profile        flame graph
USAGE
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --suite)    SUITE="$2"; shift 2;;
    --test)     TEST="$2"; shift 2;;
    --device)   DEVICE="$2"; shift 2;;
    --duration) DURATION="$2"; shift 2;;
    --profile)  PROFILE=1; shift;;
    -h|--help)  usage; exit 0;;
    *)          echo "unknown: $1"; usage; exit 2;;
  esac
done
[[ -z "$SUITE" ]] && { usage; exit 2; }

STAMP=$(date +%Y%m%d-%H%M%S)
OUTDIR="$REPO_ROOT/out/test-logs/$SUITE-$STAMP"
mkdir -p "$OUTDIR"

run_dir() {
  local dir=$1
  local count=0 pass=0 fail=0 skip=0 rc
  for t in "$dir"/*; do
    [[ -x "$t" ]] || continue
    name=$(basename "$t")
    # `_*.sh` are sourced helpers, not tests.
    [[ "$name" == _* ]] && continue
    [[ -n "$TEST" && "$name" != "$TEST"* ]] && continue
    name=$(basename "$t")
    log="$OUTDIR/${name}.log"
    count=$((count+1))
    printf '  %-50s ' "$name"
    set +e; "$t" >"$log" 2>&1; rc=$?; set -e
    case "$rc" in
      0)  printf 'PASS\n'; pass=$((pass+1));;
      77) printf 'SKIP (%s)\n' "$(tail -1 "$log")"; skip=$((skip+1));;
      *)  printf 'FAIL (log: %s)\n' "$log"; fail=$((fail+1));;
    esac
  done
  echo
  echo "Suite: $count tests, $pass pass, $skip skip, $fail fail."
  mkdir -p "$REPO_ROOT/out/test-results"
  python3 "$REPO_ROOT/tools/test/junit-emit.py" \
    --suite "$SUITE" --logdir "$OUTDIR" \
    > "$REPO_ROOT/out/test-results/$SUITE-$STAMP.xml"
  return $fail
}

case "$SUITE" in
  unit)
    run_dir "$REPO_ROOT/tests/unit"
    ;;
  sim)
    # Cross-platform simulator suite (runs on Windows too).
    python3 -m pytest "$REPO_ROOT/tests/sim" -v --junitxml="$REPO_ROOT/out/test-results/sim-$STAMP.xml"
    ;;
  cuttlefish)
    # Each test in tests/cuttlefish/ assumes a running cf. The orchestrator
    # binary `cvd` is in the (optional) cvd-host_package tarball; we boot
    # via launch_cvd directly. So detect "is cf up" by checking the host
    # ADB endpoint instead.
    if ! adb -s 0.0.0.0:6520 shell true >/dev/null 2>&1; then
      echo "[run] starting cuttlefish..."
      "$REPO_ROOT/tools/build/cuttlefish-up.sh"
      WORK="${PERSONAPHONE_WORKSPACE:-$HOME/personaphone-workspace}"
      STOP="$WORK/aosp/out/host/linux-x86/bin/stop_cvd"
      trap '[[ -x "$STOP" ]] && "$STOP" 2>/dev/null || true' EXIT
    fi
    run_dir "$REPO_ROOT/tests/cuttlefish"
    ;;
  e2e)
    [[ -z "$DEVICE" ]] && { echo "--device required for e2e"; exit 2; }
    export DEVICE
    run_dir "$REPO_ROOT/tests/e2e"
    ;;
  fuzz)
    exec "$REPO_ROOT/tests/fuzz/run-fuzz.sh" --duration "$DURATION"
    ;;
  *)
    echo "unknown suite: $SUITE"; exit 2;;
esac
