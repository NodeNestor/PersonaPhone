# Architecture

Deep-dive on the PersonaPhone system architecture. Read `PLAN.md` first for the build spec; this doc explains the *why* and the *boundaries* between layers.

## Stack overview

```
┌──────────────────────────────────────────────────────────────────────────┐
│                                                                          │
│  USER                                                                    │
│   │                                                                      │
│   │ touches the screen, taps an NFC reader, presses fingerprint sensor   │
│   ▼                                                                      │
│  ┌────────────────────────────────────────────────────────────────────┐  │
│  │  Foreground persona (one of N) — full Android running as a pVM     │  │
│  │  - SystemUI + apps + framework                                     │  │
│  │  - Virt HALs: display, audio, input, camera, sensors, gnss,        │  │
│  │    nfc, ril, biometric, keymint                                    │  │
│  │  - Standard Android kernel, CONFIG_KVM=n                           │  │
│  │  - Sees a clean virtual phone — does NOT know other personas exist │  │
│  └─────────────────┬──────────────────────────────────────────────────┘  │
│                    │ virtio (gpu, snd, input, blk, net, console) +       │
│                    │ vsock (NCI, RIL, biometric, keymint, GNSS, camera)  │
│                    │                                                     │
│  ┌─────────────────▼──────────────────────────────────────────────────┐  │
│  │  pKVM @ EL2 (hardware-isolated boundary)                           │  │
│  │  - Stage-2 page tables per pVM (memory isolation)                  │  │
│  │  - PSCI relay, IRQ routing                                         │  │
│  │  - Memory donation/share/unshare HVCs                              │  │
│  │  - Host kernel at EL1 cannot read pVM RAM                          │  │
│  └─────────────────┬──────────────────────────────────────────────────┘  │
│                    │                                                     │
│  ┌─────────────────▼──────────────────────────────────────────────────┐  │
│  │  Base layer (custom AOSP at EL1)                                   │  │
│  │  ┌──────────────────────────────────────────────────────────────┐  │  │
│  │  │ personad (system service)                                    │  │  │
│  │  │ - IPersonaService AIDL: persona lifecycle + switch           │  │  │
│  │  │ - Orchestrates arbitrators, surface, network                 │  │  │
│  │  └──────────────────────────────────────────────────────────────┘  │  │
│  │  ┌──────────────────────────────────────────────────────────────┐  │  │
│  │  │ Arbitrator daemons (vsock servers)                           │  │  │
│  │  │ - personaphone-nfcd      (owns PN553)                        │  │  │
│  │  │ - personaphone-rild      (owns Shannon modem)                │  │  │
│  │  │ - personaphone-biometricd (owns FP sensor + Trusty session)  │  │  │
│  │  │ - personaphone-teebroker (Trusty multi-tenant)               │  │  │
│  │  │ Each: tracks foreground, routes/denies, crash-only           │  │  │
│  │  └──────────────────────────────────────────────────────────────┘  │  │
│  │  ┌──────────────────────────────────────────────────────────────┐  │  │
│  │  │ Networking (per-persona)                                     │  │  │
│  │  │ - 1 host tap device per persona                              │  │  │
│  │  │ - 1 network namespace per persona                            │  │  │
│  │  │ - WireGuard / Tor / raw / chain — independently configurable │  │  │
│  │  │ - nftables drops cross-persona traffic                       │  │  │
│  │  │ - per-persona dnsmasq                                        │  │  │
│  │  └──────────────────────────────────────────────────────────────┘  │  │
│  │  ┌──────────────────────────────────────────────────────────────┐  │  │
│  │  │ VirtualizationService + crosvm                               │  │  │
│  │  │ - IVirtualMachine + suspend()/resume() AIDL                  │  │  │
│  │  │ - crosvm: per-pVM process, virtio backends                   │  │  │
│  │  │ - Snapshot files → encrypted with Trusty-sealed AEAD         │  │  │
│  │  └──────────────────────────────────────────────────────────────┘  │  │
│  │  ┌──────────────────────────────────────────────────────────────┐  │  │
│  │  │ SurfaceFlinger / InputDispatcher / AudioFlinger              │  │  │
│  │  │ - Host owns the physical display, touch, audio sinks         │  │  │
│  │  │ - Each pVM's virtio-gpu output is a SurfaceControl           │  │  │
│  │  │ - Switch = z-order swap + input routing change               │  │  │
│  │  └──────────────────────────────────────────────────────────────┘  │  │
│  │  ┌──────────────────────────────────────────────────────────────┐  │  │
│  │  │ PersonaLauncher (system app, platform-signed)                │  │  │
│  │  │ - Persona picker UI                                          │  │  │
│  │  │ - Switch gesture handler                                     │  │  │
│  │  │ - Settings + onboarding                                      │  │  │
│  │  └──────────────────────────────────────────────────────────────┘  │  │
│  └────────────────────────────────────────────────────────────────────┘  │
│                                                                          │
│  HARDWARE: Tensor G4/G5, PN553 NFC, Shannon modem, Titan M2,             │
│  Mali GPU, UFS 4.0 storage                                               │
└──────────────────────────────────────────────────────────────────────────┘
```

## Boundary crossings

The boundaries (and who crosses them how):

### 1. Guest persona ↔ pKVM
- **What crosses:** HVCs (hypercalls) for memory donation, MMIO traps, vCPU yield
- **Direction:** Guest → pKVM is a privileged trap; pKVM → Guest is a `eret` back to EL1
- **Security boundary:** Hardware (stage-2 page tables, ARM virtualization extensions)
- **Surface:** Tiny — pKVM exposes very little to guests; mostly MMIO emulation handled in crosvm

### 2. pKVM ↔ Base layer (host kernel)
- **What crosses:** MMIO exits forwarded to crosvm in userspace, IRQ injection, PSCI relays
- **Direction:** pKVM ↔ host kernel
- **Security boundary:** Hardware (host kernel is at EL1 with less privilege than pKVM at EL2)
- **Note:** Host kernel CANNOT read pVM RAM. This is enforced at EL2.

### 3. Crosvm ↔ Guest (virtio + vsock)
- **What crosses:** Virtio rings (memory shared between guest and crosvm via pKVM-mediated grants), vsock streams
- **Direction:** Bidirectional
- **Security boundary:** Software (crosvm sandbox)
- **Surface:** Wide — every virtio device is attack surface from a compromised guest

### 4. Crosvm ↔ Base layer services
- **What crosses:** Binder IPC (`IVirtualizationService`), filesystem (snapshot files)
- **Direction:** Bidirectional
- **Security boundary:** Binder permissions, SELinux

### 5. Base layer arbitrator ↔ Guest virt HAL (vsock)
- **What crosses:** Per-arbitrator AIDL-over-vsock RPCs (NCI commands, RIL requests, etc.)
- **Direction:** Bidirectional, but with foreground-only routing
- **Security boundary:** Vsock CID validation + persona DICE check in arbitrator
- **Surface:** Per-arbitrator protocol surface — defined in `docs/protocols/`

### 6. Base layer ↔ Hardware (kernel driver)
- **What crosses:** Standard Linux driver interfaces (`/dev/nq-nci`, `cpif`, etc.)
- **Direction:** Bidirectional
- **Security boundary:** Standard kernel-userspace boundary

## The fundamental design choice: VM-per-persona, not container-per-persona

Why pVMs and not Linux namespaces (the Cells approach):

| Aspect | Linux namespaces (Cells/Cellrox) | pVMs (PersonaPhone) |
|---|---|---|
| Memory isolation | Software, can be bypassed via kernel CVEs | Hardware (stage-2 page tables) |
| Kernel isolation | Shared kernel — kernel exploit = all personas | Per-VM kernel — exploit confined |
| TCB size | Whole host kernel | Just pKVM (~10K LoC at EL2) |
| Performance | Near-native | ~85-95% of native |
| Memory cost | Tiny — shared kernel pages | Each persona has its own kernel (~50MB) |
| Driver sharing | Trivial — same kernel | Requires virt HALs + arbitrators |
| Boot time per persona | Fast — process spawn | Slower — VM cold boot |

For a privacy/security-focused phone, hardware isolation is non-negotiable. The cost (more memory, more boot time) is acceptable for ≤5 personas. The arbitrator/virt-HAL work is the architectural cost of doing this right.

## Persona lifecycle FSM

```
                    ┌─────────────┐
                    │  CREATED    │ (persona config exists, image built)
                    └──────┬──────┘
                           │ start
                    ┌──────▼──────┐
                    │  BOOTING    │ (pVM cold-booting)
                    └──────┬──────┘
                           │ ready
                    ┌──────▼──────┐         switch out
                    │  ACTIVE     ◄──────────────────────┐
                    │ (foreground)│                      │
                    └──────┬──────┘                      │
                           │ suspend                     │
                    ┌──────▼──────┐                      │
                    │  SNAPSHOTTING│                     │
                    └──────┬──────┘                      │
                           │ done                        │
                    ┌──────▼──────┐  switch in           │
                    │ SUSPENDED   │──────────────────────┘
                    │   (hot)     │ (resume from RAM snapshot)
                    └──────┬──────┘
                           │ evict (memory pressure)
                    ┌──────▼──────┐  switch in
                    │ SUSPENDED   │──────────────────────┐
                    │   (cold)    │ (resume from disk)   │
                    └──────┬──────┘                      │
                           │ destroy                     │
                    ┌──────▼──────┐                      │
                    │  DESTROYED  │                      │
                    │ (snapshot   │                      │
                    │  files      │                      │
                    │  wiped)     │                      │
                    └─────────────┘                      │
                                                         │
                    (transitions back to ACTIVE on resume)
```

Implemented in `host/packages/personad/src/persona_state_machine.cpp`. Each transition emits an event to all `IPersonaObserver` clients (for UI update + arbiter notification).

## Arbitrator vsock protocols

Each arbitrator exposes a vsock service on a fixed port. The guest virt HAL connects on boot, identifies itself with its persona ID (validated against pVM's DICE hash by the arbitrator), then issues protocol-specific RPCs.

Full protocol definitions in `docs/protocols/`. Highlights:

### NFC (port 5001)

```protobuf
message NciHello {
  uint32 persona_id = 1;
  bytes dice_attestation = 2;   // pVM DICE chain
}

message NciCommand {
  bytes nci_packet = 1;
}

message NciResponse {
  bytes nci_packet = 1;
  optional Error error = 2;
}

message ForegroundChanged {
  bool is_foreground = 1;
}
```

The arbitrator returns `Error.NOT_FOREGROUND` on commands from non-foreground personas, or routes to the real PN553 if foreground.

### RIL (port 5002)

Modeled on `android.hardware.radio` AIDL. The arbitrator translates AIDL calls to/from the real modem's `cpif` protocol. Calls/SMS are foreground-only; data PDPs can be multiplexed (configurable per persona).

### Biometric (port 5003)

```protobuf
message EnrollRequest {
  uint32 persona_id = 1;
  bytes dice_attestation = 2;
}

message AuthRequest {
  uint32 persona_id = 1;
  bytes dice_attestation = 2;
  uint64 challenge = 3;
}

message AuthResponse {
  Status status = 1;
  optional bytes signed_attestation = 2;   // signed by Trusty with persona-namespaced key
}
```

Enrollment is per-persona (templates stored in per-persona Trusty namespace). Auth is foreground-only — background returns `HW_UNAVAILABLE`.

### TEE broker (port 5004)

Wraps Keymint AIDL. Each persona has its own keyspace inside Trusty, namespaced by the SHA256 of the persona's DICE chain. The broker validates each request against the calling persona's DICE before passing through.

## Snapshot file structure

```
+-----------------------------------+ offset 0
| Magic "PRSNAPv1\0"                | 8 bytes
+-----------------------------------+
| Persona DICE hash (SHA256)        | 32 bytes
+-----------------------------------+
| Snapshot timestamp (UNIX ns)      | 8 bytes
+-----------------------------------+
| crosvm version string             | 32 bytes
+-----------------------------------+
| AEAD nonce                        | 16 bytes
+-----------------------------------+
| Ciphertext length (uint64 LE)     | 8 bytes
+-----------------------------------+
| AEAD-sealed body:                 | variable
|   - crosvm device states          |
|     (Suspendable trait outputs)   |
|   - vCPU register state           |
|   - guest RAM (zstd L1)           |
+-----------------------------------+
| AEAD tag (Poly1305)               | 16 bytes
+-----------------------------------+
```

Encryption: ChaCha20-Poly1305 with a 256-bit key derived as:

```
persona_seal_key = HKDF(
  ikm = CDI_Seal_for_persona,    // derived from DICE chain at pVM boot
  salt = device_unique_secret,    // sealed in Titan M2
  info = "PersonaPhone snapshot v1",
  length = 32
)
```

The CDI_Seal value never leaves Trusty. Snapshot encryption/decryption happens via a Trusty trustlet (`pkvm/trusty/persona_seal/`) that exposes only `seal(plaintext) → ciphertext` and `unseal(ciphertext, persona_dice) → plaintext`.

If `persona_dice` at unseal doesn't match the DICE used at seal, unseal fails. Therefore a snapshot from persona A cannot be loaded as persona B.

## Switching mechanics — detailed sequence

```
T+0ms       User taps "switch to B" in PersonaLauncher
T+5ms       PersonaLauncher.onSwitchGesture()
            → IPersonaService.switchToPersona(B)
T+10ms      personad.handleSwitchRequest(B)
            → emits SWITCH_STARTING event to all IPersonaObservers
T+15ms      Arbitrators receive SWITCH_STARTING:
            - nfcd: send GRACE_PERIOD notification to current FG persona's
              NFC HAL (200ms to complete in-flight ops)
            - rild: same
            - biometricd: revoke any pending auth challenges
T+215ms     Grace period over. Arbitrators detach from old FG:
            - nfcd: DEINIT NCI session, save eSE state
            - rild: signal "no radio" to old persona's virt RIL
            - biometricd: revoke session
T+250ms     personad → IVirtualMachine[A].suspend()
            crosvm[A] freezes vCPUs, runs Suspendable trait save on all virtio
            devices, snapshots RAM
T+1200ms    A's snapshot written (encrypted) to /data/personas/A/snapshot.bin
T+1250ms    personad → IVirtualMachine[B].resume() (if cold)
            or              IVirtualMachine[B].thaw() (if hot)
            crosvm[B] restores from snapshot
T+2700ms    B's pVM running again, vCPUs resumed
T+2750ms    Arbitrators attach to B:
            - nfcd: INIT NCI session for B's HAL
            - rild: route real radio to B's virt RIL
            - biometricd: grant session for B
T+2900ms    SurfaceFlinger swap:
            - B's pVM SurfaceControl raised to foreground
            - A's pVM SurfaceControl lowered to background (frozen frame)
T+2950ms    InputDispatcher rerouted to B's virtio-input
T+3000ms    personad emits SWITCH_COMPLETE
            PersonaLauncher animates the visual transition (slide-in)
T+3300ms    User sees B's UI fully responsive
```

Cold-restore from disk adds ~5s for snapshot decompression + AEAD unseal. Hot (in-RAM snapshot) skips T+1200ms→T+2700ms.

## Failure modes & recovery

| Failure | Detection | Recovery |
|---|---|---|
| pVM kernel panic | pKVM detects via vCPU exit reason | personad marks persona DESTROYED, prompts user to restart |
| Snapshot decryption fails | AEAD tag mismatch in Trusty | personad reports CORRUPTED, prompts user to restart persona cold |
| Arbitrator daemon crashes | systemd restart-on-failure | Daemon restarts, arbiters re-init for current FG persona, brief blip in peripheral availability |
| crosvm hang | personad watchdog (heartbeat every 5s) | personad kills crosvm, force-restores persona from last snapshot |
| pKVM detects host integrity violation | EL2 detects via stage-2 fault | System reboots — host kernel cannot be trusted |
| Disk full during snapshot | crosvm reports write error | personad evicts LRU snapshot, retries |
| Trusty seal key unavailable (TEE error) | AEAD seal call fails | personad falls back to non-encrypted snapshot but raises a system alert; persona usable but snapshot is unprotected. (This is the only "fallback" in the system and exists only to prevent total user lock-out from a TEE service hang.) |

## Why no Type-1 hypervisor in v1

The v1 architecture uses pKVM (Type-1.5: hypervisor at EL2 but bootstrapped by a host kernel). True Type-1 (Genode/seL4/realm-world-based) is the v2 architecture (see PLAN.md § 17). The reasons for staying with pKVM in v1:

1. **It's already in mainline Android.** Pixel 6+ ship with it. Zero porting work.
2. **It's actively maintained by Google.** Security patches arrive continuously.
3. **The development tooling exists.** Cuttlefish, debugger integration, etc.
4. **The "host" in this design is minimal.** It's not a "phone" — it's a launcher. The asymmetry between host and personas is small enough to not matter for the privacy story.

The migration to Type-1 in v2 (when ARM CCA realm world is broadly accessible) is upstream of personad — the application layer of this spec is unchanged. Personas become realms instead of pVMs; arbitrators move to dedicated realms instead of host processes. Everything above the personad AIDL is identical.

## What this architecture buys you (and what it doesn't)

**Buys:**
- Hardware memory isolation between personas
- Per-kernel-instance isolation (one kernel exploit ≠ all personas compromised)
- Independent boot identity per persona (each persona has its own DICE chain)
- Per-persona encrypted storage
- Per-persona network egress
- Fast switching that feels like a single device

**Does NOT buy:**
- Symmetric peer containers (one persona is privileged: the one currently foreground)
- Concurrent active personas (only foreground is active; others suspended)
- Protection against a compromised host base layer (host can deny service even if it can't read pVM RAM)
- Side-channel resistance (cache timing, EM analysis, etc.) — v2 with realm world addresses this

These limits are documented in `docs/threat-model.md`.
