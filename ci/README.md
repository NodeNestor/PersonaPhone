# ci/

CI configurations for GitHub Actions + self-hosted Drone CI.

## Layout

- `github-actions/` — GHA workflows for lint, unit tests, public artifact builds
- `drone/` — Drone CI configs for the heavy Cuttlefish + e2e jobs (runs on self-hosted runner because AOSP builds are too big for GHA's free tier)
- `runners/` — runner provisioning scripts (`setup-runner.sh`)
- `secrets/` — encrypted (sops/agenix) secrets templates

## Pipelines

| Workflow file | Trigger | Runtime | What |
|---|---|---|---|
| `github-actions/lint.yml` | every push | ~3 min on GHA | shellcheck, rustfmt, ktlint, AIDL syntax |
| `github-actions/unit.yml` | every push | ~5 min on GHA | `./tools/test/run.sh --suite unit` |
| `drone/cuttlefish.yml` | push to main + PRs | ~45 min on self-hosted | full Cuttlefish suite |
| `drone/nightly.yml` | cron 02:00 UTC | ~6 hours | full Cuttlefish + 4h fuzz + e2e on staging Pixel |
| `drone/release.yml` | tag `v*` | ~5 hours | full pipeline + sign artifacts + publish |

## Self-hosted runner specs

Minimum (~$80/mo cloud or owned hardware):
- 16-core CPU with nested virtualization
- 64GB RAM
- 1TB NVMe
- Ubuntu 24.04 LTS
- Docker installed
- Persistent state (mounted SSD for AOSP source cache)

Recommended (~$200/mo cloud):
- 32-core, 128GB RAM, 2TB NVMe
- Cuts Cuttlefish runtime in ~half

## Staging Pixel pool

For nightly e2e + release validation:
- 2+ Pixel 9/10 devices wired to the runner via USB
- Devices in headless rig (no daily-driver dependency)
- ADB over USB; flash via fastboot from CI

## Setting up a runner

```bash
./ci/runners/setup-runner.sh --provider drone --host <ci-host>
```

Internally:
1. Installs Docker, Cuttlefish, AOSP build deps, avbroot, repo
2. Mounts cache volume at `/var/cache/personaphone/`
3. Registers as Drone agent
4. Optionally pairs with USB-attached Pixels for e2e

## Reproducibility verification

Each release builds twice and diffs:
```yaml
# drone/release.yml excerpt
- name: build-1
  command: ./tools/build/build-all.sh --output /tmp/build-1
- name: build-2
  command: ./tools/build/build-all.sh --output /tmp/build-2
- name: verify
  command: diff -r /tmp/build-1 /tmp/build-2 || (echo "REPRODUCIBILITY FAILED" && exit 1)
```

## Secrets

Never committed in cleartext. Stored encrypted with sops:
- AVB signing key (master key in offline vault, CI gets a signing-only key)
- OTA upload credentials
- GitHub release token

`ci/secrets/template.yaml.sample` shows the structure; the encrypted version lives at `ci/secrets/secrets.yaml` and decrypts via the project's age key.
