#!/usr/bin/env bash
# Lint every shell script in the repo for ERROR-severity issues.
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
fail=0
while IFS= read -r sh; do
  out=$(shellcheck --severity=error "$sh" 2>&1) || {
    echo "FAIL: $sh"
    echo "$out" | head -20
    fail=$((fail+1))
  }
done < <(find "$ROOT/tools" "$ROOT/tests" "$ROOT/networking" "$ROOT/host" -name '*.sh' -type f 2>/dev/null)
echo "---"
echo "shellcheck failures: $fail"
exit $fail
