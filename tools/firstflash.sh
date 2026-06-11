#!/usr/bin/env bash
# PersonaPhone one-button bring-up.
#
# Run this on a Linux box (WSL2 / Ubuntu / Debian) with at least 400GB free
# disk, 32GB+ RAM, and a Pixel 9 or 10 connected over USB. The script:
#
#   1. Validates the host (calls check-host.sh; offers to setup-host.sh).
#   2. Generates AVB / OTA / platform keys if missing (one-time).
#   3. Syncs AOSP + kernel + crosvm + reference repos (~330GB, one-time).
#   4. Builds: kernel, crosvm, AVF, host AOSP, guest images (per persona),
#      Cuttlefish images.
#   5. Runs the Cuttlefish test suite. If green:
#   6. Patches a stock Pixel factory image with our boot/init_boot/vendor_boot
#      + pvmfw + AVB key.
#   7. Provisions the AVB key on the device (requires you to hold the
#      Volume keys to confirm bootloader unlock — Verified Boot enforces this).
#   8. Flashes the patched factory image.
#   9. Re-locks the bootloader. Reboots. PersonaPhone is up.
#
# Each step is idempotent. If you re-run after step 3 finishes, sync is skipped.
# If you re-run after step 5 fails, the script resumes at 5.
#
# Hardware *required*:
#   - Pixel 9 or Pixel 10 (Tensor G4/G5). Pixel 8 partially supported.
#   - Bootloader unlockable (any non-Verizon Pixel).
#   - USB-A or USB-C cable.
#   - The factory image for your exact device build, downloaded from
#     developers.google.com/android/images. Place at: --stock=<zip>.
#
# We never bypass Verified Boot. We never skip your manual confirmation at
# the device for unlock/lock — those are signed-boot's hardware-rooted
# safety property and we don't have an override.

set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
LOG=$REPO_ROOT/out/firstflash.log
mkdir -p "$REPO_ROOT/out"
exec > >(tee -a "$LOG") 2>&1

STOCK=""; DEVICE=""; SKIP_TESTS=0; WORKSPACE_DRIVE=""; WORKSPACE_SIZE="600G"
while [[ $# -gt 0 ]]; do
  case "$1" in
    --stock)            STOCK="$2"; shift 2;;
    --device)           DEVICE="$2"; shift 2;;
    --skip-tests)       SKIP_TESTS=1; shift;;
    --workspace-drive)  WORKSPACE_DRIVE="$2"; shift 2;;
    --workspace-size)   WORKSPACE_SIZE="$2"; shift 2;;
    -h|--help)
      sed -n '1,/^set -euo/p' "$0" | sed -n '2,/^# *$/p' | sed 's/^# \{0,1\}//'
      exit 0;;
    *) echo "unknown: $1"; exit 2;;
  esac
done

banner() { printf '\n\e[1;36m== %s ==\e[0m\n' "$*"; }
fatal()  { printf '\n\e[1;31mFATAL: %s\e[0m\n' "$*" >&2; exit 1; }

# 0. Platform sanity.
banner "0. Platform check"
"$REPO_ROOT/tools/build/check-host.sh" || {
  echo
  read -p "Host is not fully provisioned. Run setup-host.sh now? [y/N] " yn
  [[ "$yn" =~ ^[Yy]$ ]] && "$REPO_ROOT/tools/build/setup-host.sh" || fatal "Aborted."
}

# 1. Keys.
banner "1. Signing keys"
if [[ ! -f "$REPO_ROOT/tools/signing/keys/avb.pem" ]]; then
  read -sp "Choose a strong passphrase for your new AVB keys: " KEY_PASSPHRASE; echo
  read -sp "Confirm passphrase: " KEY_PASSPHRASE2; echo
  [[ "$KEY_PASSPHRASE" == "$KEY_PASSPHRASE2" ]] || fatal "passphrase mismatch"
  export KEY_PASSPHRASE
  "$REPO_ROOT/tools/signing/generate-keys.sh"
  echo
  echo "Your keys are at: $REPO_ROOT/tools/signing/keys/"
  echo "BACK THEM UP NOW to encrypted offline media. Lose them and you cannot OTA-update your phone."
  read -p "Press enter once you've backed up the keys... "
else
  read -sp "Enter your existing AVB key passphrase: " KEY_PASSPHRASE; echo
  export KEY_PASSPHRASE
fi

# 1b. Workspace.
# Default: $HOME/personaphone-workspace inside WSL's native ext4 (fast, no
# 9p overhead). If WSL's own disk is too small, pass --workspace-drive X
# to use a loop-mounted ext4 image on Windows drive X: instead.
if [[ -n "$WORKSPACE_DRIVE" ]]; then
  banner "1b. Workspace on drive ${WORKSPACE_DRIVE}: (${WORKSPACE_SIZE} loop-image)"
  "$REPO_ROOT/tools/build/setup-workspace.sh" \
    --drive "$WORKSPACE_DRIVE" --size "$WORKSPACE_SIZE"
  export PERSONAPHONE_WORKSPACE=/srv/personaphone-workspace
else
  banner "1b. Workspace (native ext4, ~$HOME/personaphone-workspace)"
  "$REPO_ROOT/tools/build/setup-workspace.sh"
  export PERSONAPHONE_WORKSPACE="$HOME/personaphone-workspace"
fi

# 2. Sync.
banner "2. Source sync (~150GB AOSP, ~30 min at 1Gbps)"
FULL_AOSP=1 FULL_KERNEL=1 "$REPO_ROOT/tools/build/sync-sources.sh"

# 2b. Integrate PersonaPhone tree into AOSP.
banner "2b. Wiring PersonaPhone into AOSP tree"
"$REPO_ROOT/tools/build/integrate-aosp.sh"

# 3. Build.
banner "3. Full build (3-4 hours on 16-core, longer on smaller boxes)"
"$REPO_ROOT/tools/build/build-all.sh"

# 4. Test gates.
if [[ $SKIP_TESTS -eq 0 ]]; then
  banner "4a. Pre-flash gate (sim + unit + lint, no AOSP needed)"
  "$REPO_ROOT/tools/test/gate.sh"
  banner "4b. Cuttlefish test suite (full integration)"
  "$REPO_ROOT/tools/test/run.sh" --suite cuttlefish
fi

# 5. Sign factory.
[[ -n "$STOCK" ]] || fatal "Need --stock=<pixel factory zip path>. Get from developers.google.com/android/images."
[[ -f "$STOCK" ]] || fatal "Stock factory zip not found at: $STOCK"
banner "5. Sign factory image"
STOCK_FACTORY="$STOCK" "$REPO_ROOT/tools/signing/sign-all.sh"

# 6. Pre-flight on device.
[[ -n "$DEVICE" ]] || {
  echo
  echo "Detected devices:"
  fastboot devices -l || adb devices -l
  read -p "Enter the device serial to flash: " DEVICE
}
banner "6. Pre-flight on device $DEVICE"
echo "About to: unlock bootloader → flash AVB key → flash patched factory → re-lock."
echo "This WIPES /data. Confirm you have backups."
read -p "Type 'I understand' to proceed: " confirm
[[ "$confirm" == "I understand" ]] || fatal "Aborted."

# 7. Flash.
banner "7. Flash"
"$REPO_ROOT/tools/flash/flash-pixel.sh" --device "$DEVICE" --unlock

banner "DONE"
echo "Your Pixel is booting PersonaPhone."
echo "First boot performs first-time setup (~3 minutes). Then create personas:"
echo
echo "   adb shell cmd persona create --name=Daily --image=stock-pixel"
echo "   adb shell cmd persona create --name=Private --image=grapheneos"
echo
echo "Or just open PersonaLauncher on the phone and tap '+ Create persona'."
