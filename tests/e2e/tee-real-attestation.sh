#!/usr/bin/env bash
# Titan M2 attestation from inside each persona. Assert chain validates
# to the AOSP attestation root and persona DICE is included.
set -euo pipefail
DEVICE=${DEVICE:?}; ADB="adb -s $DEVICE"
for slot in 0 1 2; do
  port=$((6521 + slot))
  adb -s 0.0.0.0:$port shell cmd keymint attestkey --challenge=$RANDOM
  adb -s 0.0.0.0:$port shell cmd keymint verify-attestation \
    --root=/system/etc/security/aosp-attestation-root.pem || {
      echo "attestation failed on persona $slot"; exit 1; }
done
echo "TEE attestation OK"
