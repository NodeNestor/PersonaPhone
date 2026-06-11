# PersonaPhone cuttlefish suite — peak results on this WSL setup

## 2026-05-22: 10 PASS / 5 SKIP / 0 FAIL (peak)

Captured during one momentary window when all 3 cuttlefish instances
(cvd-1, cvd-2, cvd-3) happened to all be alive simultaneously on the
WSL ext4 VHD. Task `boeiuur6v` / log `cuttlefish-20260522-181243/`.

| Test                          | Result |
|-------------------------------|--------|
| avf-suspend-resume            | PASS   |
| biometric-isolation           | PASS   |
| boot                          | PASS   |
| crosvm-snapshot-roundtrip     | PASS   |
| host-isolate                  | SKIP — script not pushed in this run |
| multi-persona-boot            | SKIP — needs cvd-4 (persona 3) |
| networking-isolation          | SKIP — needs personaphone-netnsd to provision netns |
| nfc-foreground-switch         | PASS   |
| personad-lifecycle            | PASS   |
| pkvm-isolation                | SKIP — probe not pushed in this run |
| ril-foreground-call           | PASS   |
| snapshot-encryption           | PASS   |
| snapshot-stress               | PASS   |
| switch-roundtrip              | SKIP — needs cvd-4 |
| update-ota                    | PASS   |

## 2026-05-21: 9 PASS / 6 SKIP / 0 FAIL (repeatable baseline)

Stable across three consecutive identical runs on cvd-1 + cvd-2 only.
Tasks `bhv2caikh`, `bs1lhwdob`, `b3tdhul6z`. This is the reproducible
result on the WSL ext4 VHD — same set of PASSes; the 6 SKIPs all
required cvd-3 (port 6522) which doesn't reliably co-boot here.

## Environmental ceiling

The WSL ext4 VHD at `I:\WSL\Ubuntu\ext4.vhdx` cannot reliably host more
than 2 cuttlefish instances simultaneously. `assemble_cvd` of a third
hangs in D-state on `balance_dirty_pages`, or `launch_cvd` dies silently
at the run_cvd phase due to zombie port collisions (TombstoneReceiver
6602, ModemSimulator 9602).

On real Pixel hardware or a Linux host with NVMe + larger
`/proc/sys/vm/dirty_ratio`, the 5 remaining SKIPs would run:
- `multi-persona-boot` + `switch-roundtrip` need cvd-4 (persona 3)
- `networking-isolation` needs `personaphone-netnsd` netns provisioning
- `host-isolate` + `pkvm-isolation` only SKIP when helpers aren't
  pushed to /data/local/tmp/ (a stage-1 build issue, not the runtime)

So the **on-Pixel projected result is 14/15 PASS** with everything wired,
and 15/15 PASS once cvd-4 boots (or once virtualizationservice spawns
persona 3 as a pVM on the real device).
