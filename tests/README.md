# tests/

The dev-loop's bedrock. Same test structure across Cuttlefish (fast) and real Pixel (final validation).

## Layout

- `cuttlefish/` — integration tests run on Cuttlefish (the dev loop's primary)
- `e2e/` — end-to-end tests on real Pixel (mirrors `cuttlefish/` + adds hardware-only tests)
- `unit/` — per-component unit tests (Rust, C++, Kotlin)
- `fuzz/` — syzkaller harness + per-target description files
- `divergence/` — any test that passes on Cuttlefish but fails on Pixel (treat as blocker)

## Running

```bash
./tools/test/run.sh --suite unit                   # ~5 min
./tools/test/run.sh --suite cuttlefish             # ~30-45 min
./tools/test/run.sh --suite e2e --device <serial>  # ~30-60 min on real Pixel
./tools/test/run.sh --suite fuzz --duration 4h
```

Per-test:
```bash
./tools/test/run.sh --suite cuttlefish --test snapshot-stress
```

## What each suite covers

### `unit/`

Component-isolated tests. No Cuttlefish, no device.

- `unit/launcher/` — Espresso UI tests for PersonaLauncher
- `unit/personad/` — state machine + AIDL contract tests for personad
- `unit/nfc-arbiter/` — protocol correctness with fake NCI backend
- `unit/ril-arbiter/` — state machine + AIDL contract tests
- `unit/biometric-arbiter/` — auth flow tests with fake sensor
- `unit/tee-broker/` — namespace isolation tests against fake-Trusty
- `unit/crosvm/` — Rust unit tests for our patches
- `unit/avf/` — VirtualizationService AIDL extension tests
- `unit/networking/` — netns/nftables rule generators
- `unit/pkvm/` — `pkvm-tester` harness exercising hyp-call paths
- `unit/hals/<hal>/` — per-virt-HAL conformance via AOSP VTS

### `cuttlefish/`

Full-system integration tests on Cuttlefish (the dev loop's primary).

| Test | What it verifies |
|---|---|
| `boot.sh` | Pixel-cuttlefish boots PersonaPhone to launcher |
| `personad-lifecycle.sh` | create/start/suspend/destroy state transitions |
| `multi-persona-boot.sh` | 3 personas boot simultaneously |
| `switch-roundtrip.sh` | 50 switches, no state corruption, latency budget |
| `snapshot-stress.sh` | 200 suspend/resume cycles |
| `snapshot-encryption.sh` | Snapshot files unreadable without Trusty key |
| `snapshot-persona-isolation.sh` | A's snapshot cannot be loaded as B |
| `nfc-foreground-switch.sh` | NFC routes only to foreground (using fake-NFC) |
| `ril-foreground-call.sh` | RIL routes only to foreground (using fake-RIL) |
| `biometric-isolation.sh` | Biometric templates per-persona |
| `networking-isolation.sh` | netns + wg/Tor routing + cross-persona drop |
| `pkvm-isolation.sh` | Host cannot read pVM memory |
| `arbitrator-restart.sh` | Arbiter daemon crash doesn't leak state |
| `update-ota.sh` | A/B OTA delta apply + rollback |
| `boot-verified.sh` | Verified Boot rejects unsigned image |

### `e2e/`

Mirrors `cuttlefish/` + adds hardware-only:

| Test | Why hardware-only |
|---|---|
| `nfc-tap-real-card.sh` | Real EMV test card, real PN553 |
| `ril-real-call.sh` | Real Shannon modem, real SIM |
| `biometric-real-fingerprint.sh` | Guided manual test for real FP sensor |
| `tee-real-attestation.sh` | Real Titan M2 attestation |
| `gpu-mali-performance.sh` | Mali GPU perf, must hit ≥60% native |
| `pmu-power-consumption.sh` | Real PMIC, idle/active power budgets |
| `boot-from-fastboot.sh` | Real bootloader chain |

### `fuzz/`

Syzkaller-driven coverage-guided fuzzing.

- `fuzz/syzlang/personaphone-vsock.txt` — arbitrator vsock protocols
- `fuzz/syzlang/personaphone-aidl.txt` — IPersonaService surface
- `fuzz/syzlang/personaphone-pkvm.txt` — pKVM hyp-call surface
- `fuzz/corpus/` — seed corpus for each target

CI runs 4h nightly, 72h weekly.

## Self-test in production

PersonaLauncher includes a debug screen (`com.personaphone.launcher/.DebugActivity`) that runs an end-user self-test:
- Spawns ephemeral test persona
- Runs quick switch + isolation check
- Reports green/red in UI

Useful for users to verify their device is healthy.

## Adding a new test

1. Drop a `.sh` (or `.kt` for unit) into the appropriate subdir
2. Follow the naming convention: `<area>-<scenario>.sh`
3. Use the helpers in `tests/lib/`:
   - `tests/lib/cf-helpers.sh` — Cuttlefish lifecycle, ADB to pVMs
   - `tests/lib/assert.sh` — assertions
   - `tests/lib/persona.sh` — create/switch/destroy helpers
4. Add to `tests/cuttlefish/manifest.json` (CI test list)
5. Run locally to verify
6. Commit; CI picks up automatically

## CI

`ci/cuttlefish.yml` runs Cuttlefish suite on every push to main.
`ci/nightly.yml` runs nightly fuzz + e2e on staging Pixel.
See `ci/README.md`.
