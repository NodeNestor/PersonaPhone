//! PersonaPhone snapshot file format.
//!
//! Layout (little-endian):
//!   [ 8 bytes]  magic "PRSNAPv1"
//!   [32 bytes]  persona DICE chain SHA256
//!   [ 8 bytes]  timestamp_ns
//!   [32 bytes]  crosvm version string (padded)
//!   [12 bytes]  AEAD nonce
//!   [ 8 bytes]  ciphertext length (u64 LE)
//!   [ N bytes]  AEAD-sealed body (devices/vCPUs/RAM zstd-L1)
//!   [16 bytes]  AEAD tag (Poly1305)
//!
//! Encryption is performed by `KeystoreSealedFile` (sealed.rs) — this module
//! deals purely with the framing.

use std::io::{Read, Result, Seek, SeekFrom, Write};

pub const MAGIC: &[u8; 8] = b"PRSNAPv1";
pub const SNAPSHOT_VERSION: u32 = 1;

pub const DICE_LEN: usize = 32;
pub const NONCE_LEN: usize = 12;
pub const TAG_LEN: usize = 16;
pub const VERSION_STR_LEN: usize = 32;

#[derive(Debug, Clone)]
pub struct SnapshotHeader {
    pub dice_sha256: [u8; DICE_LEN],
    pub timestamp_ns: u64,
    pub crosvm_version: [u8; VERSION_STR_LEN],
    pub nonce: [u8; NONCE_LEN],
    pub ciphertext_len: u64,
}

impl SnapshotHeader {
    pub fn write_to(&self, mut w: impl Write) -> Result<()> {
        w.write_all(MAGIC)?;
        w.write_all(&self.dice_sha256)?;
        w.write_all(&self.timestamp_ns.to_le_bytes())?;
        w.write_all(&self.crosvm_version)?;
        w.write_all(&self.nonce)?;
        w.write_all(&self.ciphertext_len.to_le_bytes())?;
        Ok(())
    }

    pub fn read_from(mut r: impl Read) -> Result<Self> {
        let mut magic = [0u8; 8];
        r.read_exact(&mut magic)?;
        if &magic != MAGIC {
            return Err(std::io::Error::new(
                std::io::ErrorKind::InvalidData,
                "bad snapshot magic",
            ));
        }
        let mut dice = [0u8; DICE_LEN];
        r.read_exact(&mut dice)?;
        let mut ts = [0u8; 8]; r.read_exact(&mut ts)?;
        let mut ver = [0u8; VERSION_STR_LEN]; r.read_exact(&mut ver)?;
        let mut nonce = [0u8; NONCE_LEN]; r.read_exact(&mut nonce)?;
        let mut clen = [0u8; 8]; r.read_exact(&mut clen)?;
        Ok(Self {
            dice_sha256: dice,
            timestamp_ns: u64::from_le_bytes(ts),
            crosvm_version: ver,
            nonce,
            ciphertext_len: u64::from_le_bytes(clen),
        })
    }
}

pub struct SnapshotWriter<W: Write + Seek> {
    inner: W,
    header_offset: u64,
    body_start: u64,
}

impl<W: Write + Seek> SnapshotWriter<W> {
    pub fn new(mut inner: W, mut header: SnapshotHeader) -> Result<Self> {
        let header_offset = inner.stream_position()?;
        header.ciphertext_len = 0;
        header.write_to(&mut inner)?;
        let body_start = inner.stream_position()?;
        Ok(Self { inner, header_offset, body_start })
    }

    pub fn body_writer(&mut self) -> &mut W {
        &mut self.inner
    }

    pub fn finalize(mut self, tag: &[u8; TAG_LEN]) -> Result<()> {
        let body_end = self.inner.stream_position()?;
        let body_len = body_end - self.body_start;
        // Write tag.
        self.inner.write_all(tag)?;
        // Patch header.ciphertext_len.
        self.inner.seek(SeekFrom::Start(self.header_offset + (MAGIC.len() + DICE_LEN + 8 + VERSION_STR_LEN + NONCE_LEN) as u64))?;
        self.inner.write_all(&body_len.to_le_bytes())?;
        self.inner.seek(SeekFrom::Start(body_end + TAG_LEN as u64))?;
        Ok(())
    }
}

pub struct SnapshotReader<R: Read + Seek> {
    inner: R,
    pub header: SnapshotHeader,
    pub tag: [u8; TAG_LEN],
}

impl<R: Read + Seek> SnapshotReader<R> {
    pub fn open(mut inner: R) -> Result<Self> {
        let header = SnapshotHeader::read_from(&mut inner)?;
        // Tag sits at end of file.
        let body_start = inner.stream_position()?;
        inner.seek(SeekFrom::Start(body_start + header.ciphertext_len))?;
        let mut tag = [0u8; TAG_LEN];
        inner.read_exact(&mut tag)?;
        // Reset to body start.
        inner.seek(SeekFrom::Start(body_start))?;
        Ok(Self { inner, header, tag })
    }

    pub fn body_reader(&mut self) -> &mut R {
        &mut self.inner
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn header_roundtrip() {
        let h = SnapshotHeader {
            dice_sha256: [7; DICE_LEN],
            timestamp_ns: 12345,
            crosvm_version: [0; VERSION_STR_LEN],
            nonce: [1; NONCE_LEN],
            ciphertext_len: 4096,
        };
        let mut buf = Vec::new();
        h.write_to(&mut buf).unwrap();
        let h2 = SnapshotHeader::read_from(&buf[..]).unwrap();
        assert_eq!(h.dice_sha256, h2.dice_sha256);
        assert_eq!(h.timestamp_ns, h2.timestamp_ns);
        assert_eq!(h.nonce, h2.nonce);
        assert_eq!(h.ciphertext_len, h2.ciphertext_len);
    }

    #[test]
    fn rejects_bad_magic() {
        let mut buf = vec![0u8; 200];
        buf[..8].copy_from_slice(b"BADMAGIC");
        assert!(SnapshotHeader::read_from(&buf[..]).is_err());
    }
}
