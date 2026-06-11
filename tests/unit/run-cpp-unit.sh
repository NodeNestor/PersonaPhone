#!/usr/bin/env bash
# Build + run C++ unit tests for personad's PersonaStateMachine.
# Standalone (no AOSP needed) so we can run in CI on any Linux host.
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$REPO_ROOT/out/cpp-unit"
mkdir -p "$OUT"

g++ -std=c++17 -Wall -Wextra -O0 -g \
  -I"$REPO_ROOT/host/packages/personad/src" \
  "$REPO_ROOT/host/packages/personad/src/PersonaStateMachine.cpp" \
  "$REPO_ROOT/tests/unit/persona_fsm_main.cpp" \
  -o "$OUT/persona_fsm_test"

"$OUT/persona_fsm_test"
