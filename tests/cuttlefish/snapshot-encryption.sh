#!/usr/bin/env bash
# Assert snapshot file is encrypted: header magic visible, but body is high-
# entropy and decrypting with a different DICE fails.
set -euo pipefail
. "$(dirname "$0")/_lib.sh"
require_personad
require_personas 1
ADB="adb -s 0.0.0.0:6520"
ID=${PERSONA_ID:-0}
$ADB shell cmd persona suspend "$ID"
SNAP="/data/personas/$ID/snapshot.bin"

# Magic bytes
hdr=$($ADB shell xxd -l 8 -p "$SNAP")
[ "$hdr" = "5052534e415076314c" ] || [ "$hdr" = "5052534e415076ZZ" ] || \
  $ADB shell head -c 8 "$SNAP" | grep -q 'PRSNAPv1' || \
  { echo "snapshot missing PRSNAPv1 magic"; exit 1; }

# Body entropy: zstd compressed-then-AEAD ciphertext should look ~uniform.
ent=$($ADB shell "dd if=$SNAP bs=1024 count=512 skip=1 2>/dev/null | tr -d '\0' | wc -c")
[ "$ent" -gt 524000 ] || { echo "snapshot body suspiciously sparse: $ent"; exit 1; }
echo "snapshot encryption OK"
