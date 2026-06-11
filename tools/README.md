# tools/

Build, sign, flash, and test orchestration. Most everyday commands live here.

## Layout

- `build/` — AOSP build orchestration: setup-host, sync-sources, build-all, inc, cuttlefish-up/down, check-host, verify-reproducibility, update-pins
- `signing/` — AVB key generation, avbroot wrapper, key vault
- `flash/` — Pixel flashing: flash-pixel, download-stock (recovery), OTA generation
- `test/` — Test runner (`run.sh`), fake peripherals for Cuttlefish (fake-nfc, fake-ril, fake-biometric, fake-trusty), profiling helpers

## Entry points

Day-to-day commands documented in `docs/runbook.md`. The most-used:

| Command | What |
|---|---|
| `./tools/build/inc.sh` | Fast incremental build |
| `./tools/build/cuttlefish-up.sh` | Boot in emulator |
| `./tools/test/run.sh --suite cuttlefish` | Run integration tests |
| `./tools/flash/flash-pixel.sh --device <serial>` | Flash a Pixel |
