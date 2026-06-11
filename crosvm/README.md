# crosvm/

Patches against `google/crosvm` and `external/crosvm` to make snapshot/restore work end-to-end on AVF/ARM.

## Layout

- `patches/` — patch series against the pinned crosvm commit:
  - `0001-suspendable-virtio-gpu-arm64.patch` — adds Suspendable trait impl for virtio-gpu w/ gfxstream backend
  - `0002-suspendable-virtio-input.patch`
  - `0003-suspendable-vhost-vsock.patch`
  - `0004-snapshot-encrypted-flag.patch` — adds `--snapshot-encrypt` CLI + Trusty-sealed AEAD wrapper
  - `0005-restore-on-start-flag.patch` — `--restore-on-start` for resume-mode launch
  - `0006-reflink-aware-snapshot-writer.patch` — uses FICLONE on f2fs for O(1) snapshot creation
  - ... (continued)
- `pinned-commit` — the upstream commit hash we patch against
- `target/` — Cargo build output (gitignored)

## The chewy work

Snapshot/restore is already in crosvm but is:
- Marked "highly experimental" upstream
- Not wired through `VirtualizationService` in AVF
- Missing Suspendable impls for several ARM-specific device backends

We finish those. Then we add encryption + reflink optimizations + plumbing to `IVirtualMachine.suspend()/resume()` in `avf/`.

## Building

```bash
./tools/build/build-crosvm.sh
```

Internally: `cd crosvm/upstream && cargo build --release --target aarch64-linux-android` with our patches applied.

## Tests

`tests/unit/crosvm/` runs `cargo test` on each Suspendable impl.
`tests/cuttlefish/crosvm-snapshot-roundtrip.sh` does 50 cycles of suspend/resume against a Cuttlefish-spawned pVM.

## References

- crosvm book: https://crosvm.dev/book/
- crosvm snapshotting docs (experimental): https://crosvm.dev/book/architecture/snapshotting.html
- crosvm-dev thread on Android snapshot status: https://groups.google.com/a/chromium.org/g/crosvm-dev/c/AZSHSHL8i5s
- cloud-hypervisor snapshot design (sibling VMM, working reference): https://github.com/cloud-hypervisor/cloud-hypervisor
- cocoonstack/cocoon (reflink fast-switch pattern): https://github.com/cocoonstack/cocoon
