//! Standalone Rust crate that includes the personaphone snapshot modules
//! so they can be built+tested without the full crosvm tree.

#[derive(Clone, Debug)]
pub enum SnapshotKey {
    TrustyHandle(u32),
    DevKey([u8; 32]),
}

pub mod snapshot;
pub mod sealed;
pub mod reflink;
