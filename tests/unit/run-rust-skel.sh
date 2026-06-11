#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SKEL="$ROOT/tests/unit/rust-crate-skel"
SRC="$ROOT/crosvm/src/personaphone"

cp "$SRC/snapshot.rs" "$SKEL/src/snapshot.rs"
cp "$SRC/sealed.rs"   "$SKEL/src/sealed.rs"
cp "$SRC/reflink.rs"  "$SKEL/src/reflink.rs"

# sealed.rs references `crate::personaphone::SnapshotKey`, rewrite to crate root.
sed -i 's|crate::personaphone::SnapshotKey|crate::SnapshotKey|g' "$SKEL/src/sealed.rs"

cd "$SKEL"
CARGO_TARGET_DIR="${CARGO_TARGET_DIR:-$HOME/.personaphone-cargo}" cargo test 2>&1 | tail -30
