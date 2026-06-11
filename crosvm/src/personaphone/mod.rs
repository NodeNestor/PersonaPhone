//! PersonaPhone-specific extensions to crosvm.
//!
//! Three components:
//!   * `snapshot` — the file format encode/decode used by VirtualizationService.
//!   * `sealed`   — KeystoreSealedFile, an `AsyncWrite` wrapper that performs
//!                  Trusty-sealed AEAD on the fly.
//!   * `reflink`  — FICLONE / copy_file_range helpers for f2fs/btrfs to make
//!                  snapshot writes O(1) when the underlying FS supports them.

pub mod snapshot;
pub mod sealed;
pub mod reflink;

pub use snapshot::{SnapshotHeader, SnapshotWriter, SnapshotReader, MAGIC, SNAPSHOT_VERSION};
pub use sealed::KeystoreSealedFile;
pub use reflink::try_reflink;

/// CDI-derived persona seal key. In production this is opaque to crosvm; we
/// pass an opaque key handle, and the Trusty seal trustlet performs the
/// AEAD on our behalf. For dev/Cuttlefish builds, the fake-trusty service
/// returns a derived 256-bit key here that crosvm uses directly with
/// chacha20poly1305 (insecure, dev-only).
#[derive(Clone, Debug)]
pub enum SnapshotKey {
    /// Real-hardware path: opaque handle that means "ask Trusty to seal/unseal."
    TrustyHandle(u32),
    /// Cuttlefish-mode dev key. NEVER deploy this to production builds.
    DevKey([u8; 32]),
}
