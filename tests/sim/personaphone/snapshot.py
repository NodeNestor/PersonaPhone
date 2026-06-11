"""Snapshot file format — Python mirror of crosvm/src/personaphone/snapshot.rs.

We use this both to validate the format on the dev host and to simulate
production snapshot round-trip behaviour under encryption (using
cryptography's ChaCha20Poly1305 to match the Trusty trustlet).
"""
from __future__ import annotations
import io
import struct
import time
from dataclasses import dataclass
from typing import BinaryIO

try:
    import zstandard as zstd
    HAVE_ZSTD = True
except ImportError:
    HAVE_ZSTD = False

from cryptography.hazmat.primitives.ciphers.aead import ChaCha20Poly1305

MAGIC = b"PRSNAPv1"
VERSION = 1
DICE_LEN = 32
NONCE_LEN = 12
TAG_LEN = 16
VERSION_STR_LEN = 32


@dataclass
class SnapshotHeader:
    dice_sha256: bytes        # 32 bytes
    timestamp_ns: int         # u64 LE
    crosvm_version: bytes     # 32 bytes, padded with 0
    nonce: bytes              # 12 bytes
    ciphertext_len: int       # u64 LE

    def encode(self) -> bytes:
        assert len(self.dice_sha256) == DICE_LEN
        assert len(self.nonce) == NONCE_LEN
        ver = self.crosvm_version.ljust(VERSION_STR_LEN, b'\0')[:VERSION_STR_LEN]
        return (
            MAGIC
            + self.dice_sha256
            + struct.pack("<Q", self.timestamp_ns)
            + ver
            + self.nonce
            + struct.pack("<Q", self.ciphertext_len)
        )

    @classmethod
    def decode(cls, b: bytes) -> "SnapshotHeader":
        if b[:8] != MAGIC:
            raise ValueError("bad snapshot magic")
        off = 8
        dice = b[off:off+DICE_LEN];           off += DICE_LEN
        ts   = struct.unpack("<Q", b[off:off+8])[0]; off += 8
        ver  = b[off:off+VERSION_STR_LEN];    off += VERSION_STR_LEN
        non  = b[off:off+NONCE_LEN];          off += NONCE_LEN
        ctl  = struct.unpack("<Q", b[off:off+8])[0]; off += 8
        return cls(dice, ts, ver, non, ctl)

    @staticmethod
    def total_header_bytes() -> int:
        return 8 + DICE_LEN + 8 + VERSION_STR_LEN + NONCE_LEN + 8


HEADER_LEN = SnapshotHeader.total_header_bytes()


def write_snapshot(
    out: BinaryIO,
    body: bytes,
    dice_sha256: bytes,
    key: bytes,
    nonce: bytes,
    *,
    compress: bool = True,
    crosvm_version: bytes = b"crosvm-personaphone-1.0",
) -> SnapshotHeader:
    """Encode `body` as a PersonaPhone snapshot, sealed under `key`,`nonce`."""
    if compress and HAVE_ZSTD:
        cctx = zstd.ZstdCompressor(level=1)
        body = cctx.compress(body)

    aead = ChaCha20Poly1305(key)
    sealed = aead.encrypt(nonce, body, dice_sha256)   # dice as AAD
    # AESGCM/ChaCha20Poly1305 ciphertext-with-tag layout: ct||tag(16)
    ct_with_tag = sealed
    ct = ct_with_tag[:-TAG_LEN]
    tag = ct_with_tag[-TAG_LEN:]

    header = SnapshotHeader(
        dice_sha256=dice_sha256,
        timestamp_ns=time.time_ns(),
        crosvm_version=crosvm_version,
        nonce=nonce,
        ciphertext_len=len(ct),
    )
    out.write(header.encode())
    out.write(ct)
    out.write(tag)
    return header


def read_snapshot(inp: BinaryIO, key: bytes) -> bytes:
    raw_header = inp.read(HEADER_LEN)
    header = SnapshotHeader.decode(raw_header)
    ct = inp.read(header.ciphertext_len)
    tag = inp.read(TAG_LEN)
    aead = ChaCha20Poly1305(key)
    plaintext = aead.decrypt(header.nonce, ct + tag, header.dice_sha256)
    if HAVE_ZSTD:
        # zstd magic 0x28B52FFD
        if plaintext[:4] == b"\x28\xb5\x2f\xfd":
            dctx = zstd.ZstdDecompressor()
            plaintext = dctx.decompress(plaintext)
    return plaintext


def derive_persona_seal_key(cdi_seal: bytes, dice_sha256: bytes,
                             device_salt: bytes = b"\xa3\x1f\xee\x77\x55\x12\x09\x9b"
                                                  b"\x4f\xc8\x2d\xe0\xa5\x71\xb3\x44") -> bytes:
    """HKDF-SHA256 as in pkvm/trusty/persona_seal/seal.c."""
    from cryptography.hazmat.primitives.kdf.hkdf import HKDF
    from cryptography.hazmat.primitives import hashes
    return HKDF(
        algorithm=hashes.SHA256(),
        length=32,
        salt=device_salt,
        info=b"PersonaPhone snapshot seal v1",
    ).derive(cdi_seal + dice_sha256)
