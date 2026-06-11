# Glossary

Terms used throughout the PersonaPhone docs and code.

## A

**AOSP** — Android Open Source Project. The upstream Android source we build from.

**AAOS** — Android Automotive OS. Not relevant here.

**AIDL** — Android Interface Definition Language. The IPC contract format used between system services.

**AVB** — Android Verified Boot. Cryptographic verification of boot artifacts.

**AVF** — Android Virtualization Framework. The Google-built layer over pKVM that lets Android host VMs.

**ABL** — Android Bootloader (Pixel). Verifies and chains to the kernel.

## B

**Base layer** — Our minimal custom AOSP build that hosts the pVMs. Doesn't expose a "phone" UX to the user.

**BIN** — Bank Identification Number. Not relevant here (was earlier topic about payment cards).

## C

**CDI** — Compound Device Identifier. Part of DICE attestation chain. `CDI_Seal` is used to derive per-persona snapshot keys.

**CCA** — Confidential Compute Architecture (ARMv9). Adds Realm world for stronger isolation. v2 target.

**Cuttlefish** — Google's reference virtual Android device. Our dev-loop platform.

**crosvm** — The Rust VMM used by AVF and Cuttlefish.

## D

**DICE** — Device Identifier Composition Engine. Attestation chain establishing boot identity from immutable hardware root.

**dtbo** — Device Tree Blob Overlay. Pixel-specific hardware description applied on top of GKI's device tree.

## E

**EL0/EL1/EL2/EL3** — ARM Exception Levels. EL0=userspace, EL1=kernel, EL2=hypervisor (where pKVM lives), EL3=secure monitor.

**eSE** — embedded Secure Element. Within the NFC controller, used for payment tokenization.

## F

**FAT** — Foreground Active Persona. Internal term for the persona currently shown to the user.

**FEAT_RME** — ARM Realm Management Extension. Hardware feature for the CCA realm world. Present on Tensor G5 (Pixel 10).

## G

**GKI** — Generic Kernel Image. AOSP's separation of generic + vendor kernel parts.

**gfxstream** — Vulkan/GLES marshalling library used by virtio-gpu.

## H

**HAL** — Hardware Abstraction Layer. Android's stable boundary between framework and drivers.

**HCE** — Host Card Emulation. Software NFC card emulation in Android.

**HVC** — Hyper Visor Call. ARM instruction for trapping from EL1 to EL2.

## M

**MDES** — Mastercard Digital Enablement Service. Tokenization for Mastercard. (Not relevant for PersonaPhone build, was earlier topic.)

**Microdroid** — Minimal Android image for AVF payloads.

## N

**NCI** — NFC Controller Interface. Protocol between Android NFC stack and the controller chip.

**netns** — Linux Network Namespace.

## O

**OTA** — Over-The-Air update.

## P

**PAN** — Primary Account Number. Card number. (Not relevant here.)

**Persona** — A full Android instance running as a pVM. The user-facing concept.

**personad** — The host-side system service that orchestrates personas.

**PersonaLauncher** — The host-side system app that provides the persona-picker UI.

**pKVM** — Protected KVM. ARM hypervisor at EL2 used by AVF.

**pvmfw** — Protected VM Firmware. First-stage bootloader for pVMs.

**PSCI** — Power State Coordination Interface. ARM standard for power management.

## R

**RIL** — Radio Interface Layer. Android's modem abstraction.

**RILD** — RIL Daemon. The host process speaking to the modem.

**Realm** — In ARM CCA, a hardware-isolated execution domain. v2 target.

**RME** — Realm Management Extension. See FEAT_RME.

## S

**SCP** — Stage 2 Page table. Per-VM page table managed by hypervisor.

**SE** — Secure Element. See eSE.

**Suspendable** — Rust trait in crosvm. Devices that implement it can be snapshotted.

**Shannon** — Samsung Exynos cellular modem in Pixel.

## T

**Tensor** — Google's SoC family (G4 in Pixel 9, G5 in Pixel 10).

**Trustlet** — A Trusty trusted application.

**Trusty** — Google's TEE OS used in Pixel.

## V

**VTS** — Vendor Test Suite. AOSP HAL conformance tests.

**virtio** — Standard paravirtualized device specification.

**vsock** — Virtual socket. Communication between host and guest VM.

**VTS (payment)** — Visa Token Service. Not relevant for PersonaPhone build.

## p

**pVM** — Protected Virtual Machine. A guest VM under pKVM.
