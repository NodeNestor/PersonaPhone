#!/usr/bin/env bash
# Validate every .aidl in the tree parses with aidl --syntax-only.
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

FAIL=0
while IFS= read -r f; do
  if command -v aidl >/dev/null; then
    aidl --lang=java --out=/tmp/aidl-out --syntax-only "$f" 2>/dev/null \
      && echo "  ok   $f" \
      || { echo "  FAIL $f"; FAIL=$((FAIL+1)); }
  else
    # No aidl on host — fall back to structural grep
    grep -Eq '^\s*(package|interface|parcelable|enum|@JavaOnlyStableParcelable)' "$f" \
      && echo "  ok*  $f (no aidl, structural check)" \
      || { echo "  FAIL $f (structural)"; FAIL=$((FAIL+1)); }
  fi
done < <(find "$REPO_ROOT/host" "$REPO_ROOT/guest" "$REPO_ROOT/avf" -name '*.aidl' 2>/dev/null)
exit $FAIL
