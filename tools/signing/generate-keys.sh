#!/usr/bin/env bash
# Generate all PersonaPhone signing keys. Run ONCE per dev environment.
# Keys go to tools/signing/keys/ — gitignored, must be backed up out-of-band.
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
KEYS=$REPO_ROOT/tools/signing/keys
mkdir -p "$KEYS"

if [[ -f "$KEYS/avb.pem" ]]; then
  echo "Keys already exist at $KEYS. Refusing to overwrite."
  echo "Remove them yourself if you really want to regenerate (you will brick existing devices)."
  exit 2
fi

PASS=${KEY_PASSPHRASE:?"set KEY_PASSPHRASE to a strong passphrase"}

echo "[keys] AVB key (4096-bit RSA)..."
openssl genrsa -aes256 -passout "pass:$PASS" -out "$KEYS/avb.pem" 4096

echo "[keys] AVB pkmd.bin (public-key descriptor)..."
avbroot key extract-public --key "$KEYS/avb.pem" --passphrase "$PASS" --output "$KEYS/avb_pkmd.bin"

echo "[keys] OTA signing key..."
openssl genrsa -aes256 -passout "pass:$PASS" -out "$KEYS/ota.pem" 4096

echo "[keys] AOSP platform / releasekey / media / shared..."
for name in platform releasekey media shared; do
  openssl genrsa -aes256 -passout "pass:$PASS" -out "$KEYS/$name.pk8" 4096
  openssl req -new -x509 -days 9125 \
    -subj "/CN=PersonaPhone $name/" \
    -key "$KEYS/$name.pk8" -passin "pass:$PASS" \
    -out "$KEYS/$name.x509.pem"
done

chmod 600 "$KEYS"/*.pem "$KEYS"/*.pk8
echo "[keys] Done. Back these up to a HSM or offline media; they are the root of trust."
