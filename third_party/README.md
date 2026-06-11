# third_party/

Vendored external dependencies — pinned versions of forkable code we either depend on or actively lift from. Read `docs/references.md` for the full inventory.

## Layout

Each subdirectory is a git subtree or submodule of an upstream project, pinned to a known-good commit.

- `avbroot/` — boot signing (subtree of `chenxiaolong/avbroot`)
- `wg-netns/` — per-persona WireGuard (subtree of `dadevel/wg-netns`)
- `pkvm-tester/` — pKVM test harness (subtree of `rems-project/pkvm-tester`)
- `nfcgate/` — NFC arbitrator pattern reference (subtree of `nfcgate/nfcgate`)
- `cocoon/` — reflink fast-switch reference (subtree of `cocoonstack/cocoon`)

## Update policy

Updates require:
1. Run `./tools/build/update-pins.sh <subtree-name>`
2. Run full Cuttlefish suite to catch regressions
3. Commit with message `third_party: bump <name> to <new-sha> (<why>)`

Do not edit vendored sources in place — fork upstream, send a PR, then update the pin once merged.

## Why subtree vs submodule

We use git subtree for projects where we may need local patches (avbroot is a likely candidate as we add Pixel 10-specific tooling). Git subtree keeps the code in our tree, which means:
- One git clone gets everything
- CI doesn't need extra submodule init steps
- Local patches are visible in our history

For pure-reference projects (nfcgate, cocoon — code we read but don't modify), git submodule is fine and saves space.

## License compliance

Each subdirectory retains its upstream LICENSE file. The root `LICENSE` lists all third-party licenses and credits.

For Apache 2.0 / MIT / BSD-3 vendored code: no special handling.
For GPL-3 vendored code (avbroot, wg-netns Python parts): we ensure our distribution respects copyleft (any modification we ship under the same license).
For LGPL: dynamic linking only.
