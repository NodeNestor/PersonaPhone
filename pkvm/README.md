# pkvm/

Kernel patches against `android-kvm/linux` (pKVM-bearing tree) plus our Trusty trustlets.

## Layout

- `kernel-patches/` — patch series applied to the Android KVM kernel:
  - `0001-pkvm-faster-stage2-invalidate.patch` — perf win during snapshot capture
  - `0002-pkvm-snapshot-helper-hvc.patch` — adds an HVC for "freeze for snapshot" semantics
  - `0003-...` etc.
- `trusty/persona_seal/` — Trusty trustlet for per-persona seal key derivation
- `trusty/persona_broker/` — Trusty trustlet for per-persona Keymint namespacing
- `gki-config/` — kernel config overlay (`personaphone.config`) added on top of `gki_defconfig`

## Why we patch pKVM (minimally)

We use mainline pKVM. The only changes are:
1. A faster stage-2 page invalidation path used during snapshot. Without it, snapshot capture stalls on TLB shootdowns.
2. A small HVC interface that lets crosvm signal "I'm about to snapshot, freeze the world cleanly" instead of relying on `KVM_SUSPEND` semantics alone.

That's it. No deep rewrite. The hypervisor security model is unchanged.

## Building

Kernel build invoked by `./tools/build/build-kernel.sh`. Applies the patches from `kernel-patches/` then builds with `gki_defconfig + personaphone.config`.

## Trusty trustlets

Trusty source is in the AOSP `external/trusty/` tree. Our trustlets live at:
- `external/trusty/trusty/user/app/persona_seal/`
- `external/trusty/trusty/user/app/persona_broker/`

Built as part of the host AOSP build.

## References

- `docs/references.md` § AVF / VirtualizationService / pKVM
- Mainline pKVM docs: https://www.kernel.org/doc/html/next/virt/kvm/arm/pkvm.html
- Will Deacon's pKVM base-support series: https://lwn.net/Articles/895790/
