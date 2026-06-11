#!/usr/bin/env bash
# Standalone cargo test of crosvm/src/personaphone/* (snapshot, sealed, reflink).
# Doesn't require crosvm checkout — wraps our modules into a mini crate.
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
CRATE="$REPO_ROOT/out/rust-unit"
mkdir -p "$CRATE/src"

cat > "$CRATE/Cargo.toml" <<'TOML'
[package]
name = "personaphone-unit"
version = "0.1.0"
edition = "2021"
[dependencies]
libc = "0.2"
[profile.dev]
opt-level = 0
TOML

cp "$REPO_ROOT/crosvm/src/personaphone/mod.rs"       "$CRATE/src/lib.rs"
sed -i 's/pub mod snapshot;/include!("snapshot.rs");/' "$CRATE/src/lib.rs" || true
cp -r "$REPO_ROOT/crosvm/src/personaphone/"*.rs       "$CRATE/src/"
# Use module-style lib.rs:
cat > "$CRATE/src/lib.rs" <<'RS'
pub mod snapshot;
pub mod sealed;
pub mod reflink;
#[derive(Clone, Debug)]
pub enum SnapshotKey {
    TrustyHandle(u32),
    DevKey([u8; 32]),
}
RS
( cd "$CRATE" && cargo test --lib --offline 2>/dev/null || cargo test --lib )
