#!/usr/bin/env bash
# Flash a real Pixel device with our signed factory image.
# DESTRUCTIVE: wipes the device. Caller must back up first.
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

DEVICE=""
FACTORY="$REPO_ROOT/out/signed"
WIPE=1
UNLOCK=0
LOCK_AT_END=1

usage() {
  cat <<USAGE
Usage: $0 --device <serial> [options]
  --device <serial>       fastboot device serial
  --factory <zip>         path to factory zip (default: latest in out/signed/)
  --no-wipe               keep userdata (default: wipe)
  --unlock                run 'fastboot flashing unlock' first
  --no-lock               do NOT 'fastboot flashing lock' at end (testing only!)
USAGE
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --device)   DEVICE="$2"; shift 2;;
    --factory)  FACTORY="$2"; shift 2;;
    --no-wipe)  WIPE=0; shift;;
    --unlock)   UNLOCK=1; shift;;
    --no-lock)  LOCK_AT_END=0; shift;;
    -h|--help)  usage; exit 0;;
    *)          echo "unknown: $1"; usage; exit 2;;
  esac
done
[[ -z "$DEVICE" ]] && { usage; exit 2; }

ZIP=$(ls -t "$FACTORY"/personaphone-*-factory.zip 2>/dev/null | head -1)
[[ -z "$ZIP" ]] && { echo "No factory zip found in $FACTORY"; exit 2; }

echo "[flash] device=$DEVICE  zip=$ZIP"
echo "[flash] Confirm: this WILL wipe device $DEVICE. Type 'yes' to proceed."
read -r CONFIRM
[[ "$CONFIRM" == "yes" ]] || { echo "Aborted."; exit 1; }

# Get into bootloader.
fastboot devices -l | grep -q "$DEVICE" || adb -s "$DEVICE" reboot bootloader
sleep 5

if [[ $UNLOCK -eq 1 ]]; then
  echo "[flash] Unlocking bootloader (manual confirm on device required)..."
  fastboot -s "$DEVICE" flashing unlock
fi

echo "[flash] Provisioning our AVB key..."
fastboot -s "$DEVICE" erase avb_custom_key
fastboot -s "$DEVICE" flash avb_custom_key "$REPO_ROOT/tools/signing/keys/avb_pkmd.bin"

echo "[flash] Flashing factory image..."
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
unzip -q "$ZIP" -d "$TMP"
( cd "$TMP"/*/
  if [[ $WIPE -eq 1 ]]; then
    bash flash-all.sh -w -s "$DEVICE"
  else
    bash flash-all.sh -s "$DEVICE"
  fi
)

if [[ $LOCK_AT_END -eq 1 ]]; then
  fastboot -s "$DEVICE" reboot bootloader
  sleep 5
  echo "[flash] Locking bootloader (manual confirm on device required)..."
  fastboot -s "$DEVICE" flashing lock
fi

fastboot -s "$DEVICE" reboot
echo "[flash] Done. Device booting into PersonaPhone."
