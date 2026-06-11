# Runbook

Commands you actually run. Group by task.

## One-time dev host setup

```bash
./tools/build/setup-host.sh
./tools/build/check-host.sh
```

If `check-host.sh` reports nested-KVM missing:
```bash
echo "options kvm-intel nested=1" | sudo tee /etc/modprobe.d/kvm.conf
sudo modprobe -r kvm_intel && sudo modprobe kvm_intel
cat /sys/module/kvm_intel/parameters/nested  # should print Y
```

If `repo` is missing:
```bash
mkdir -p ~/bin && curl https://storage.googleapis.com/git-repo-downloads/repo > ~/bin/repo
chmod +x ~/bin/repo && export PATH=~/bin:$PATH
```

## Generate signing keys (one-time)

```bash
./tools/signing/generate-keys.sh
# generates: tools/signing/keys/avb_pkmd.bin, platform.{pem,pk8}, releasekey.{pem,pk8}, ...
# stores in agenix or sops; never commits
```

## Sync sources

```bash
./tools/build/sync-sources.sh                # initial, ~330GB, ~2-4 hours on fast net
./tools/build/sync-sources.sh --update       # subsequent, ~10-30 min
```

## Build

```bash
./tools/build/build-all.sh                   # full clean build, ~3-4 hours on 32-core
./tools/build/inc.sh                          # incremental, ~30s-15min
./tools/build/build-all.sh --target kernel   # just kernel
./tools/build/build-all.sh --target host     # just host AOSP
./tools/build/build-all.sh --target guest    # all guest images
./tools/build/build-all.sh --target guest --persona grapheneos
```

## Run in Cuttlefish

```bash
./tools/build/cuttlefish-up.sh                                 # default config
./tools/build/cuttlefish-up.sh --num-personas 5                # spawn 5 personas
./tools/build/cuttlefish-up.sh --pvm-images=grapheneos,stock   # specific personas
./tools/build/cuttlefish-up.sh --debug                         # adb root + verbose logs
./tools/build/cuttlefish-down.sh                               # tear down
cvd reset                                                       # nuke all cuttlefish state
```

View Cuttlefish display:
```
https://localhost:1443
```

ADB to base layer:
```bash
adb -s 0.0.0.0:6520 shell
```

ADB into a specific persona pVM:
```bash
adb -s 0.0.0.0:6521 shell   # persona 0
adb -s 0.0.0.0:6522 shell   # persona 1
```

## Run tests

```bash
./tools/test/run.sh --suite unit                      # ~5 min
./tools/test/run.sh --suite cuttlefish                # ~30-45 min full suite
./tools/test/run.sh --suite cuttlefish --test snapshot-stress
./tools/test/run.sh --suite cuttlefish --test snapshot-stress --iterations 200
./tools/test/run.sh --suite e2e --device <serial>     # on real Pixel
./tools/test/run.sh --suite fuzz --duration 4h
```

Results land at `out/test-results/<suite>-<timestamp>.xml` (JUnit format).

Re-run only failed tests from last run:
```bash
./tools/test/run.sh --rerun-failed
```

## Flash a Pixel

⚠️ This wipes the device. Read `docs/runbook.md` § "Pre-flash safety" first.

```bash
./tools/flash/flash-pixel.sh --device <adb-serial>                  # first-time
./tools/flash/flash-pixel.sh --device <serial> --ota /path/to.ota   # OTA update
./tools/flash/flash-pixel.sh --device <serial> --recovery           # recovery flash
```

For first-time setup, the script will:
1. Unlock bootloader (`fastboot flashing unlock` — requires Allow OEM Unlocking in dev options first)
2. Provision AVB key (`fastboot flash avb_custom_key tools/signing/keys/avb_pkmd.bin`)
3. Flash factory image
4. Re-lock bootloader (`fastboot flashing lock`)
5. Reboot and verify green Verified Boot tick

If any step fails, the script aborts and prints `fastboot flash` recovery commands.

## Pre-flash safety

Before first flash on a daily-driver device:

1. Full backup via `adb pull /sdcard/` or Google Takeout
2. Verify the signed image matches a tagged release in git: `./tools/build/verify-signature.sh out/signed/personaphone-<sha>.zip`
3. Have the stock factory image downloaded as recovery path: `./tools/flash/download-stock.sh --model <pixel-model>`
4. Charge to >80% — flashing can take 20-30 min

## OTA delivery

Set up the OTA server (one-time):
```bash
./tools/build/build-ota.sh --release v0.1.0
./tools/build/deploy-ota.sh --target https://personaphone.dev/ota/
```

Devices using Custota poll the OTA endpoint; updates land via A/B partition.

## Creating a new persona

After flashing, in PersonaLauncher tap "Create persona":
1. Pick a base image (GrapheneOS, stock Pixel, custom)
2. Configure egress (raw / WireGuard / Tor / chain)
3. Configure auto-suspend policy
4. (Optional) Set lock-on-switch
5. (Optional) Set panic PIN
6. Tap "Create" — persona is built from base image, snapshotted, ready

Programmatically (for testing):
```bash
adb shell personactl create --base grapheneos --egress wg:/data/configs/mullvad-se.conf
```

## Debugging

### Crashes

System crash → `adb logcat -b crash` on the base layer.
Persona pVM kernel panic → `adb shell vm log --vm-id <id>` on base layer.
Crosvm crash → check `/data/personas/<id>/crosvm.log`.

### Performance

Switch latency profiling:
```bash
adb shell personactl trace --switch
# triggers a switch with detailed timing trace
```

Memory pressure:
```bash
adb shell dumpsys meminfo | grep -E "Total|persona"
```

### Snapshot inspection

```bash
adb shell personactl snapshot inspect --persona <id>
# shows snapshot file metadata + state without unsealing
```

## Updating dependencies

Update AOSP main pin:
```bash
./tools/build/update-pins.sh aosp
```

Update kernel pin:
```bash
./tools/build/update-pins.sh kernel
```

Update crosvm pin:
```bash
./tools/build/update-pins.sh crosvm
```

After any pin update, run the full Cuttlefish suite to catch regressions.

## CI runner setup

```bash
./ci/setup-runner.sh --provider github-actions   # GHA
./ci/setup-runner.sh --provider drone --host <ci-host>
```

Required runner specs: same as dev host minimum (16 cores, 64GB RAM, 1TB NVMe).

## Release process

```bash
./tools/build/release.sh v0.X.Y
```

Internally:
1. Tags the commit
2. Builds release artifacts (factory + OTA + Cuttlefish images)
3. Runs full Cuttlefish suite
4. Runs e2e on staging Pixel
5. Signs artifacts
6. Pushes to release server
7. Posts release notes to `releases/v0.X.Y.md`
