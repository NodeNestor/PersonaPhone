# PersonaPhone — Owner Handoff

This is the document for the person physically holding the Pixel.

## What this gets you

A Pixel 9 or 10 that boots into a launcher with persona tiles. Tap one →
that persona becomes the foreground OS in <5 seconds. Each persona:

- Has its own Android image (stock-pixel, GrapheneOS, burner, …)
- Has its own apps, accounts, data
- Has its own network egress (raw / WireGuard / Tor / chained)
- Has its own biometric enrollments (template never crosses personas)
- Has its own Trusty keystore namespace

Personas can't see each other's RAM (pKVM enforces this at EL2),
storage (snapshots encrypted under per-persona Trusty-sealed keys), or
network (separate netns + nftables drop rules).

Your existing OS becomes the `stock-pixel` persona by default. You can add a
GrapheneOS persona on the same device, with no compromise to either.

## Prerequisites you need to supply

1. **A Pixel 9 or 10** (Pixel 9 Pro / Pixel 10 Pro recommended; Pro models
   have the 16GB RAM and UFS 4.0 storage the persona-switching budget needs).
   Bootloader **must** be unlockable. Verizon Pixels are not.

2. **A Linux build host** with:
   - Ubuntu 24.04 LTS or Debian 13 (WSL2 works for the *build*; flashing
     still needs USB pass-through which you can set up via usbipd-win, or
     just do the final flash step from a bare-metal Linux box / Mac with
     adb+fastboot).
   - 16+ CPU cores, 32GB+ RAM, **600GB+ free disk on a NTFS/ext4 drive**.
   - Hardware virtualization enabled.
   - Nested KVM enabled (for Cuttlefish testing).
   - **Disk note:** AOSP requires a case-sensitive filesystem and NTFS isn't.
     By default the build uses `$HOME/personaphone-workspace` inside WSL's
     own ext4 root (native, no 9p overhead, plenty fast). If your WSL disk
     doesn't have ~400GB free, pass `--workspace-drive <letter>` to
     `firstflash.sh` and it'll create a loop-mounted ext4 image on the
     Windows drive of your choice. The loop path is slower (writes go
     through 9p) and we've seen WSL's 9p layer deadlock on big-image mkfs —
     stick with the native default unless you genuinely need it.

3. **Stock factory image** for your exact device build, from
   `developers.google.com/android/images`. Download the zip, you'll pass
   its path to `firstflash.sh --stock=<path>`.

4. **A USB cable** plus the ability to press device-volume keys for the
   bootloader unlock confirmation step.

5. **Time.** First run is multi-hour (AOSP sync + build). Subsequent
   incremental builds are minutes.

## The one-button bring-up

```bash
git clone https://github.com/<you>/personaphone
cd personaphone
./tools/firstflash.sh \
    --stock=/path/to/raven-AP3A.240605.005.A1-factory-fd5e2b32.zip \
    --device <your-pixel-serial>
```

That script does everything in `tools/firstflash.sh`:

1. Validates the host (offers to install missing deps)
2. Generates AVB / OTA / platform signing keys (asks you for a passphrase)
3. Syncs AOSP + dependencies (~330GB; first run only)
4. Builds the entire stack
5. Runs the Cuttlefish test suite — **must pass** before any device flash
6. Patches your stock factory image with our boot/init_boot/pvmfw + AVB key
7. Unlocks the bootloader (you press Volume-Down + Power to confirm)
8. Flashes the patched image
9. Re-locks the bootloader (you confirm again)
10. Reboots; first boot is ~2 minutes

## What you should NOT do

- Don't skip the Cuttlefish suite. If a test fails on Cuttlefish, that bug
  will reach your phone. The build-flash path refuses to proceed without
  green Cuttlefish.
- Don't lose your AVB key. Without it you cannot OTA-update or recover the
  device without a full re-unlock + re-flash. Back it up offline.
- Don't try to "keep the original stock OS untouched and add a side
  partition." That's not how Verified Boot works. The new base layer replaces
  the bootloader-anchored chain; your old apps/data live inside the
  stock-pixel persona, which is functionally identical to a regular Pixel.

## Recovery

If anything goes wrong mid-flash, the device drops to fastboot. From there:

```bash
# Re-flash stock to recover.
unzip -p <stock-factory.zip> | bash flash-all.sh
```

Verified Boot will erase your custom AVB key when you re-flash to a
stock-signed image; you'll be back where you started, no harm done.

## After first boot

```bash
# Add a GrapheneOS persona next to your existing one.
adb shell cmd persona create --name=Private --image=grapheneos --mem=4G --vcpus=4

# Configure its egress to go through Mullvad.
adb shell cmd persona egress 1 wireguard /data/personas/1/mullvad-se.conf

# Switch personas: swipe sideways on the launcher, or:
adb shell cmd persona switch 1
```

## Updates

OTA delivery is via Custota (forked from chenxiaolong/Custota). Self-host
the OTA endpoint or run our reference endpoint at
`https://ota.personaphone.dev`. The OTA is signed with the same AVB key as
the device, so Verified Boot accepts it.

## Troubleshooting

- **"Failed to flash avb_custom_key"** — your Pixel's bootloader is still
  locked. Re-run with `--unlock` flag; press Volume-Down to confirm.
- **"snapshot too large"** — your /data partition is filling. Delete unused
  personas: `adb shell cmd persona destroy <id>`.
- **A persona won't boot** — `adb logcat` from the host base layer
  (`adb -s 0.0.0.0:6520 logcat`) — look for crosvm + personad messages.
- **NFC isn't working** — confirm the NFC arbitrator daemon is up:
  `adb shell pidof personaphone-nfcd`. If not, check
  `dmesg | grep nq-nci`.

See `docs/runbook.md` for the full troubleshooting matrix.
