#!/usr/bin/env bash
# Sign all build artifacts with our AVB and AOSP keys.
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
KEYS=$REPO_ROOT/tools/signing/keys
OUT=$REPO_ROOT/out
SIGNED=$OUT/signed
mkdir -p "$SIGNED"

PASS=${KEY_PASSPHRASE:?"set KEY_PASSPHRASE"}

echo "[sign] Patching + signing factory image with avbroot..."
STOCK=${STOCK_FACTORY:?"set STOCK_FACTORY to the pixel factory zip"}
COMMIT=$(git -C "$REPO_ROOT" rev-parse --short HEAD)

avbroot ofs patch \
  --input  "$STOCK" \
  --output "$SIGNED/personaphone-$COMMIT-factory.zip" \
  --key-avb "$KEYS/avb.pem" \
  --key-ota "$KEYS/ota.pem" \
  --pass-avb-env-var KEY_PASSPHRASE \
  --pass-ota-env-var KEY_PASSPHRASE \
  --replace boot     "$OUT/kernel/boot.img" \
  --replace init_boot "$OUT/kernel/init_boot.img" \
  --replace vendor_boot "$OUT/kernel/vendor_boot.img" \
  --replace pvmfw   "$OUT/pvmfw.img"

echo "[sign] Producing OTA package..."
avbroot ota patch \
  --input  "$SIGNED/personaphone-$COMMIT-factory.zip" \
  --output "$SIGNED/personaphone-$COMMIT-ota.zip" \
  --key-avb "$KEYS/avb.pem" \
  --key-ota "$KEYS/ota.pem" \
  --pass-avb-env-var KEY_PASSPHRASE \
  --pass-ota-env-var KEY_PASSPHRASE

echo "[sign] Producing SBOM..."
"$REPO_ROOT/tools/signing/sbom.sh" > "$SIGNED/sbom.json"

echo "[sign] Done. Artifacts:"
ls -la "$SIGNED"
