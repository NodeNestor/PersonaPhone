"""Validate snapshot file format: header roundtrip, AEAD seal/unseal, DICE
binding, version magic, tag verification."""
import io
import secrets
import pytest
from personaphone.snapshot import (
    SnapshotHeader, MAGIC, NONCE_LEN, DICE_LEN, TAG_LEN, HEADER_LEN,
    write_snapshot, read_snapshot, derive_persona_seal_key,
)


def test_magic_constant():
    assert MAGIC == b"PRSNAPv1"
    assert len(MAGIC) == 8


def test_header_roundtrip():
    h = SnapshotHeader(
        dice_sha256=bytes(DICE_LEN),
        timestamp_ns=1_700_000_000_000_000_000,
        crosvm_version=b"crosvm-1.0",
        nonce=secrets.token_bytes(NONCE_LEN),
        ciphertext_len=4096,
    )
    enc = h.encode()
    assert len(enc) == HEADER_LEN
    h2 = SnapshotHeader.decode(enc)
    assert h2.dice_sha256 == h.dice_sha256
    assert h2.timestamp_ns == h.timestamp_ns
    assert h2.nonce == h.nonce
    assert h2.ciphertext_len == h.ciphertext_len


def test_header_rejects_bad_magic():
    bad = b"BADMAGIC" + bytes(HEADER_LEN - 8)
    with pytest.raises(ValueError):
        SnapshotHeader.decode(bad)


def test_roundtrip_seal_unseal_succeeds():
    cdi = secrets.token_bytes(32)
    dice = secrets.token_bytes(DICE_LEN)
    key = derive_persona_seal_key(cdi, dice)
    body = b"the device state and ram dump go here" * 1000

    buf = io.BytesIO()
    write_snapshot(buf, body, dice, key, secrets.token_bytes(NONCE_LEN), compress=False)
    buf.seek(0)
    restored = read_snapshot(buf, key)
    assert restored == body


def test_seal_under_persona_a_fails_to_open_as_persona_b():
    cdi = secrets.token_bytes(32)
    dice_a = secrets.token_bytes(DICE_LEN)
    dice_b = secrets.token_bytes(DICE_LEN)
    key_a = derive_persona_seal_key(cdi, dice_a)
    key_b = derive_persona_seal_key(cdi, dice_b)
    body = b"persona-a secrets"

    buf = io.BytesIO()
    write_snapshot(buf, body, dice_a, key_a, secrets.token_bytes(NONCE_LEN), compress=False)

    # Decrypting with persona B's key should fail (HKDF inputs differ).
    buf.seek(0)
    with pytest.raises(Exception):
        read_snapshot(buf, key_b)


def test_tampered_ciphertext_fails():
    cdi = secrets.token_bytes(32)
    dice = secrets.token_bytes(DICE_LEN)
    key = derive_persona_seal_key(cdi, dice)
    body = b"persona snapshot body"

    buf = io.BytesIO()
    write_snapshot(buf, body, dice, key, secrets.token_bytes(NONCE_LEN), compress=False)
    raw = bytearray(buf.getvalue())
    # Flip a byte in the ciphertext (somewhere past header).
    raw[HEADER_LEN + 5] ^= 0xFF
    with pytest.raises(Exception):
        read_snapshot(io.BytesIO(bytes(raw)), key)


def test_dice_used_as_aad_so_swapping_dice_in_header_breaks_open():
    """The DICE field is in the header AND used as AAD. Tampering with it
    must invalidate the tag."""
    cdi = secrets.token_bytes(32)
    dice = secrets.token_bytes(DICE_LEN)
    key = derive_persona_seal_key(cdi, dice)
    body = b"hello"

    buf = io.BytesIO()
    write_snapshot(buf, body, dice, key, secrets.token_bytes(NONCE_LEN), compress=False)
    raw = bytearray(buf.getvalue())
    # Flip a byte in the DICE region of the header.
    raw[8 + 0] ^= 0x01
    with pytest.raises(Exception):
        read_snapshot(io.BytesIO(bytes(raw)), key)


def test_zstd_compression_roundtrip():
    pytest.importorskip("zstandard")
    cdi = secrets.token_bytes(32)
    dice = secrets.token_bytes(DICE_LEN)
    key = derive_persona_seal_key(cdi, dice)
    # Highly compressible body.
    body = b"\x00" * (256 * 1024)

    buf = io.BytesIO()
    write_snapshot(buf, body, dice, key, secrets.token_bytes(NONCE_LEN), compress=True)
    # Compressed snapshot should be much smaller than uncompressed.
    assert len(buf.getvalue()) < len(body) // 10
    buf.seek(0)
    restored = read_snapshot(buf, key)
    assert restored == body
