# References — Forkable Repos

Every external repo PersonaPhone draws from, organized by the component(s) it helps build. License + active-status noted so you know what you can pull.

## Boot foundation (Pixel signing + AVB + OTA)

- [chenxiaolong/avbroot](https://github.com/chenxiaolong/avbroot) — re-sign A/B OTAs with your own AVB key. GPL-3. Active. **Used directly in `tools/signing/`.**
- [chenxiaolong/my-avbroot-setup](https://github.com/chenxiaolong/my-avbroot-setup) — reference automation pipeline. GPL-3. Active.
- [chenxiaolong/Custota](https://github.com/chenxiaolong/Custota) — self-hosted A/B OTA app. GPL-3. Active. **Used in production for OTA delivery.**
- [chenxiaolong/OEMUnlockOnBoot](https://github.com/chenxiaolong/OEMUnlockOnBoot) — keep OEM unlock on. GPL-3. Active.
- [schnatterer/rooted-graphene](https://github.com/schnatterer/rooted-graphene) — end-to-end CI gluing avbroot+Custota+GrapheneOS. Apache-2.0. Active. **Reference for our CI pipeline.**

## Custom AOSP / ROM forks

- [GrapheneOS](https://github.com/GrapheneOS) (full org) — Pixel hardening + user-profile UX + Vanadium browser. Apache-2.0/MIT. Very active.
- [GrapheneOS/device_google_gs101](https://github.com/GrapheneOS/device_google_gs101) — PR #25 "GEN6PKVM" landed pKVM enable on 6th-gen Pixels. **Direct reference for our pKVM-enable changes.**
- [GrapheneOS/platform_packages_modules_Virtualization](https://github.com/GrapheneOS/platform_packages_modules_Virtualization) — GrapheneOS's AVF fork with device_trees notes.
- [GrapheneOS/platform_frameworks_base](https://github.com/GrapheneOS/platform_frameworks_base) — Apache-2.0. **Reference for per-persona UX patterns (user-profile UI bits we generalize).**
- [CalyxOS](https://gitlab.com/CalyxOS) — alternative privacy ROM, Apache-2.0.
- [LineageOS](https://github.com/LineageOS) — for Pixel device trees and breakfasting tools.
- [LineageOS/android_packages_modules_Virtualization](https://github.com/LineageOS/android_packages_modules_Virtualization) — clean GitHub mirror of the AVF tree.
- [iodeOS](https://github.com/iodeOS) — Lineage-derived privacy ROM, Pixel 9 supported. Apache-2.0.

## AVF / VirtualizationService / pKVM

- [AOSP packages/modules/Virtualization](https://android.googlesource.com/platform/packages/modules/Virtualization/) — primary upstream. Apache-2.0. **We fork into `avf/`.**
- [AOSP external/crosvm](https://android.googlesource.com/platform/external/crosvm/) — Android-pinned crosvm fork. Apache-2.0.
- [Android KVM kernel tree](https://android-kvm.googlesource.com/linux/+/refs/heads/pkvm/) — pKVM-bearing kernel. GPL-2. **Source for `pkvm/`.**
- [rems-project/pkvm-tester](https://github.com/rems-project/pkvm-tester) — bare-metal initramfs harness for pKVM. Permissive. **Used in `tests/unit/pkvm/`.**

## crosvm + snapshot/restore (the chewy work)

- [google/crosvm](https://github.com/google/crosvm) — upstream. Apache-2.0. Active. **We fork into `crosvm/`.**
- [cloud-hypervisor/cloud-hypervisor](https://github.com/cloud-hypervisor/cloud-hypervisor) — sibling VMM with working snapshot/restore + live migration. Apache-2.0. Active. **Best reference for crosvm snapshot path design.**
- [firecracker-microvm/firecracker](https://github.com/firecracker-microvm/firecracker) — micro-VM snapshot impl + design docs. Apache-2.0.
- [cocoonstack/cocoon](https://github.com/cocoonstack/cocoon) — instant snapshot/clone via reflink atop cloud-hypervisor. Apache-2.0. **Pattern for fast-switch.**
- [checkpoint-restore/criu](https://github.com/checkpoint-restore/criu) — userspace freeze/restore patterns. GPL-2.

## Guest Android image (virt HALs)

- [AOSP device/google/cuttlefish](https://android.googlesource.com/device/google/cuttlefish/) — **the canonical template for every virt HAL we write.** All of `guest/hals/` follows the patterns in `guest/hals/` within this tree (display, audio, camera, sensors, gnss, light, vibrator).
- [google/android-cuttlefish](https://github.com/google/android-cuttlefish) — host-side Cuttlefish packaging. Apache-2.0. **Our `tools/test/` integrates with this.**

## NFC arbitrator

- [nfcgate/nfcgate](https://github.com/nfcgate/nfcgate) — Android NFC MITM toolkit. GPL-3. Active. **Direct pattern reference for arbitrator routing.**
- [nfcgate/libnfc-nci](https://github.com/nfcgate/libnfc-nci) — nfcgate's NCI fork. GPL-3.
- [AOSP external/libnfc-nci](https://android.googlesource.com/platform/external/libnfc-nci/) — Apache-2.0. Primary NCI stack we hook.
- [NXPNFCLinux/linux_libnfc-nci](https://github.com/NXPNFCLinux/linux_libnfc-nci) — NXP Linux NCI. Apache-2.0. **Reference for guest-side virt NFC HAL.**

## RIL / modem arbitrator

- AOSP `device/google/cuttlefish/vendor/google/services/ril` — working RIL proxy over vsock. **The reference impl for our RIL arbitrator.** Apache-2.0.
- [rilmodem/ofono](https://github.com/rilmodem/ofono) — oFono fork talking to Android RILD. GPL-2.
- [openshine/ModemManager](https://github.com/openshine/ModemManager) — Linux ModemManager. LGPL-2.
- [aosp-mirror/platform_hardware_ril](https://github.com/aosp-mirror/platform_hardware_ril) — AOSP RIL header. Apache-2.0.

## Biometric / TEE multi-tenant

- [AOSP Trusty](https://android.googlesource.com/trusty/) — Apache-2.0. Active. **Base for our per-persona Keymint broker trustlet.**
- [OP-TEE/optee_os](https://github.com/OP-TEE/optee_os) — multi-CA model reference. BSD-2.
- [OP-TEE/optee_client](https://github.com/OP-TEE/optee_client) — userspace client. BSD-2.
- [Open-TEE/opentee-android](https://github.com/Open-TEE/opentee-android) — older multi-client TEE for Android, useful for patterns.

## Per-persona networking

- [dadevel/wg-netns](https://github.com/dadevel/wg-netns) — Python WireGuard-in-netns. MIT. **Direct template for `networking/wg-netns/`.**
- [mullvad/mullvadvpn-app](https://github.com/mullvad/mullvadvpn-app) — talpid crates are reusable VPN engine. GPL-3. Active.
- [lschomaker1/mullvad-netns](https://github.com/lschomaker1/mullvad-netns) — CLI+GTK netns wrapper.
- [DanielG/dxld-mullvad](https://github.com/DanielG/dxld-mullvad) — libpam-net + wg-quick-netns. MIT.
- [WireGuard netns docs](https://www.wireguard.com/netns/) — canonical pattern for wg-in-netns.

## GPU / display virtualization

- [Mesa](https://gitlab.freedesktop.org/mesa/mesa) — Venus (Vulkan virtio-gpu) + gfxstream. MIT. Very active. **Used in guest virt display HAL.**
- [virglrenderer](https://gitlab.freedesktop.org/virgl/virglrenderer) — host-side renderer. MIT.
- [magma-gpu/rutabaga_gfx](https://github.com/magma-gpu/rutabaga_gfx) — Rust GPU paravirt crate used by crosvm. BSD-3. **Critical for per-persona GPU.**
- [AOSP external/gfxstream](https://android.googlesource.com/platform/external/gfxstream/) — Apache-2.0. Vulkan/GLES marshalling.
- [ChromiumOS Sommelier](https://chromium.googlesource.com/chromiumos/platform2/+/HEAD/vm_tools/sommelier/) — Wayland-in-VM forwarder. BSD-3. **Pattern reference.**

## Persona launcher UX

- [PeterCxy/Shelter](https://github.com/PeterCxy/Shelter) — work-profile manager. WTFPL. Active. **Direct UX template.**
- [proletarius101/Insular](https://github.com/proletarius101/Insular) — FOSS Island fork. Apache-2.0.
- [f-droid/privileged-extension](https://github.com/f-droid/privileged-extension) — system-installed app-install authority. GPL-3.

## Mobile multi-persona prior art (read-only references)

- [Cellrox/devns-patches](https://github.com/Cellrox/devns-patches) — original Cells/Cellrox device-namespace patches (2011-era). Old but canonical reference for device-multiplexing design.
- [Cells SOSP 2011 paper](https://www.sigops.org/s/conferences/sosp/2011/current/2011-Cascais/13-andrus-online.pdf) — read for the design patterns.
- [Aster paper (MobiSys 2026)](https://arxiv.org/abs/2407.16694) — ETH Zurich. CCA-based isolation. **Roadmap for v2.**
- [TF-RMM/tf-rmm](https://github.com/TF-RMM/tf-rmm) — Arm CCA Realm Management Monitor. BSD-3. **For v2 realm-world variant.**
- [ARM-software/arm-trusted-firmware](https://github.com/ARM-software/arm-trusted-firmware) — TF-A with FEAT_RME. BSD-3.

## Microkernel / Type-1 hypervisor (read-only inspiration)

- [genodelabs/genode](https://github.com/genodelabs/genode) — microkernel hypervisor framework. AGPL/GPL. Active.
- [genodelabs/genode-world](https://github.com/genodelabs/genode-world) — Genode application world.
- [seL4/seL4](https://github.com/seL4/seL4) — formally verified microkernel. BSD-2/GPL.
- [seL4/microkit](https://github.com/seL4/microkit) — minimal seL4 user framework. BSD-2.

## Android-in-container (peripheral virtualization patterns)

- [waydroid/waydroid](https://github.com/waydroid/waydroid) — container Android on Linux, full HAL stubs. GPL-3. Active. **Pattern reference for HAL stubs.**
- [remote-android/redroid-doc](https://github.com/remote-android/redroid-doc) — Docker Android. Apache-2.0. **Reference for per-instance fake peripherals.**

## Indie / hobby precedent (the closest existing work)

- [wasdwasd0105/limbo_tensor](https://github.com/wasdwasd0105/limbo_tensor) — QEMU on Tensor (Pixel 6/7/8), hypervisor experiments incl. `unlock-pkvm.md`. **The only public indie work in our exact zone. Follow, study commits.**
- [outlawsanzhang/koiTerminal](https://github.com/outlawsanzhang/koiTerminal) — GrapheneOS Terminal fork accepting custom VM images. **Direct precedent for loading custom guests.**
- [Smacksmack206/P9Debian](https://github.com/Smacksmack206/P9Debian) — Pixel 9 + Debian via AVF. **Confirms guest path on our target hardware.**
- [nix-community/nixos-avf](https://github.com/nix-community/nixos-avf) — NixOS image for AVF Terminal. MIT. **Proves arbitrary-OS-in-AVF.**
- [lfdevs/run-linux-on-android-guide](https://github.com/lfdevs/run-linux-on-android-guide) — practical AVF-Linux recipes.

## Test infrastructure

- [google/syzkaller](https://github.com/google/syzkaller) — coverage-guided kernel fuzzer. Apache-2.0. **Used in `tests/fuzz/`.**
- [AOSP CTS](https://source.android.com/docs/compatibility/cts) — Compatibility Test Suite. Apache-2.0. Used inside guest pVMs.
- [AOSP VTS](https://source.android.com/docs/core/tests/vts) — Vendor Test Suite. **Used for HAL conformance.**
- [linux-test-project/ltp](https://github.com/linux-test-project/ltp) — Linux Test Project. GPL-2.

## Adjacent tools

- [F-Droid server tooling](https://gitlab.com/fdroid/fdroidserver) — repo signing/build. AGPL-3.
- [Aurora Store](https://gitlab.com/AuroraOSS) — for clean guest provisioning. GPL-3.

## What we are NOT using (and why)

- **Anbox** — dead since ~2021. Replaced by Waydroid.
- **DivestOS** — discontinued 2024. Successor AXP.OS doesn't support Pixel 9/10.
- **Bromium for mobile** — no public code.
- **Cog Systems D4** — closed source, govt/military only. Public white paper used for architecture reference only.
- **Knox Multivisor (Green Hills INTEGRITY)** — closed source.
- **JCop / OpenEMV** — only toy SDA applets, no path to network certification. Not useful for our use case.
