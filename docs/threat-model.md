# Threat Model

What PersonaPhone defends against, what it doesn't, and how the defenses are realized.

## Assets to protect

1. **Persona-A data confidentiality** from persona B (and vice versa)
2. **Persona-A data confidentiality** from a network adversary (passive + active)
3. **Persona authenticity** — persona A cannot impersonate persona B to a remote service that knows them by attestation
4. **System integrity** — boot chain cannot be downgraded, firmware cannot be replaced silently
5. **User control** — only the user can authorize peripheral access (NFC tap, biometric auth, network egress)

## Adversaries (and what they can do)

### Adversary 1: Malicious app inside a persona

**Capabilities:** Code execution as a normal Android app inside one persona's pVM. May exploit Android framework CVEs to escalate inside that pVM.

**Defended:** Cannot read another persona's RAM (pKVM stage-2 page tables, hardware-enforced). Cannot read another persona's `/data` (each pVM has its own encrypted /data; cross-pVM blocks not in stage-2 map). Cannot use NFC/RIL/biometric when not foreground (arbitrator denies). Cannot bypass per-persona netns (host nftables drops cross-persona traffic).

**Not defended:** Can fully compromise its own persona. Can spam the host arbitrators with malformed RPCs (mitigation: arbitrators are crash-only + rate-limited). Can attempt to drain battery via background work (mitigation: pVM-level cgroup limits).

### Adversary 2: Compromised guest kernel in one persona

**Capabilities:** Full kernel-level code execution inside one persona's pVM. May attempt to escape the pVM.

**Defended:** Stage-2 page tables prevent reading other pVMs' or host RAM. PSCI relays prevent CPU-power manipulation. Memory share/donate is mediated by pKVM with strict ownership tracking (cannot share memory you don't own).

**Not defended:** Compromised guest kernel can stage virtio attacks against crosvm. Crosvm's Rust safety + sandboxing is the second line. Found CVEs are fixed in upstream and pulled in.

### Adversary 3: Compromised host base layer

**Capabilities:** Root code execution in the base layer (e.g., via a system_server CVE).

**Defended:** Even with host root, pKVM enforces pVM memory isolation in hardware. The host genuinely cannot read guest RAM — the donated pages are stage-2-unmapped on the host. Snapshot files are encrypted with Trusty-sealed keys; host root cannot extract the unsealed key.

**Not defended:** Host root can deny service (refuse to start a persona, refuse to forward NFC). Host root can intercept I/O at virtio backends (virtio-blk sees the encrypted snapshot but for an active pVM the host sees device I/O in cleartext via virtio rings — this is fundamental to virtualization). Host root can affect persona switching policy. Treat host base layer integrity as critical; that's why it's tiny and audited.

### Adversary 4: Physical attacker with the phone

**Capabilities:** Phone in hand, may reboot, attempt fastboot, attempt JTAG-class attacks.

**Defended:**
- Bootloader is locked. Custom-AVB-signed images required; rollback counter prevents downgrade.
- Verified Boot enforces signed boot chain on every boot.
- `/data` is fscrypt-encrypted with Titan M2-derived keys.
- Snapshot files inside `/data` are themselves AEAD-encrypted with Trusty-sealed per-persona keys.
- Factory reset zeroizes `/data` and revokes Titan M2 hardware-bound keys.
- Forensic chip-off attacks against Tensor SoC are infeasible (NAND data is encrypted with hardware key).

**Not defended:**
- Sophisticated lab attacks against the SoC (electron microscopy of fuse states) — out of scope for v1.
- The user being coerced to unlock the device — see Adversary 5.

### Adversary 5: Coercion (the "$5 wrench" attack)

**Capabilities:** Physical access + ability to coerce user to unlock.

**Defended:**
- A persona can be configured "lock-on-switch" — switching away requires re-authentication to switch back. So a coerced user can unlock their "innocuous" persona without revealing the "sensitive" one.
- A persona can be configured "panic wipe" — entering a specific PIN triggers immediate destruction of that persona's snapshot.
- Duress fingerprint: a configured finger triggers panic-wipe instead of unlocking.

**Not defended:** A sophisticated coercer who knows the system can demand "show me all personas." User pattern-of-life considerations are out of scope.

### Adversary 6: Network adversary

**Capabilities:** Passive observation, active MITM, ISP-level surveillance.

**Defended:**
- Each persona's egress is routable through WireGuard, Tor, or a chain (e.g., WireGuard → Tor).
- DNS is per-persona, can be forced through DNS-over-HTTPS or DNS-over-Tor.
- nftables blocks all egress except the configured path; misconfiguration cannot leak.

**Not defended:** Endpoint app behavior. If persona A's apps phone home to Google, no amount of network plumbing changes that. Use a persona without those apps for sensitive flows.

### Adversary 7: Legal compulsion / supply chain

**Capabilities:** Court order against the user, against Anthropic (irrelevant — we're not in path), against Google Play, against an OS update server.

**Defended:**
- OTA updates are signed with the user's own AVB key — no upstream party can push code.
- Each release is reproducible (same SHA → same artifact); user can verify their build matches the public release.
- All code is open source.

**Not defended:** Compelled disclosure of persona contents by the user. The system protects against unauthorized access; it does not protect against authorized access by a compelled user.

## Trust assumptions (the TCB)

What we trust to be correct:

1. **Pixel SoC hardware** — Tensor G4/G5 implements ARMv8.2+ virtualization correctly, Titan M2 doesn't have backdoors.
2. **ARM CPU implementation** — virtualization extensions and stage-2 page tables function as specified.
3. **pKVM source code** — actively reviewed by Google + GrapheneOS, ~10K LoC at EL2.
4. **Trusty TEE** — Google's Trusty implementation in `external/trusty/` is correct.
5. **Linux kernel (host)** — large but mainline; CVEs patched promptly.
6. **crosvm** — Rust safety, ongoing fuzzing; ~150K LoC.

Outside the TCB:
- Guest persona code (can be anything — that's the point)
- Apps inside any persona
- Network endpoints

## Snapshot file confidentiality — deep dive

The snapshot file is one of the most security-sensitive artifacts. If unencrypted, it would contain the entire RAM state of a persona including secrets.

**Encryption scheme:**
- Algorithm: ChaCha20-Poly1305 (AEAD)
- Key: 256-bit, derived as `HKDF(CDI_Seal_persona, device_secret, "PersonaPhone snapshot v1", 32)`
- `CDI_Seal_persona` is derived inside pvmfw via the standard DICE chain at pVM boot. The host never sees it.
- `device_secret` is a 256-bit value provisioned at Trusty initialization, sealed to Titan M2.
- Sealing/unsealing happens via a Trusty trustlet (`pkvm/trusty/persona_seal/`); the unsealed key never leaves the TEE.

**Properties:**
- Tied to persona identity: A snapshot file from persona A cannot be unsealed as persona B (different DICE → different CDI_Seal → different key). Replay/swap attacks blocked.
- Tied to device: Snapshot files copied to another Pixel will not unseal (different `device_secret`).
- Tied to OS version: Major OS upgrade changes the DICE chain → old snapshots become invalid (and personas must be re-snapshotted on first boot post-upgrade).

## Persona-to-persona attack surface

Where one persona could attack another:

| Surface | Defense |
|---|---|
| pVM memory boundary | pKVM stage-2 page tables (hardware) |
| Shared `/data` | Each pVM has its own ext4-on-virtio-blk image, encrypted independently |
| Shared kernel | Each pVM has its OWN kernel — no shared kernel exploit |
| Shared host services (arbitrators) | Arbitrators are crash-only, no persistent state across persona switches except audit log; per-RPC persona authentication via DICE |
| Shared TEE | Each persona has its own Trusty keyspace (per-DICE-hash namespacing in `pkvm/trusty/persona_seal/`) |
| Shared crosvm process? | NO — each pVM has its OWN crosvm process instance |
| Shared GPU | virtio-gpu via gfxstream; gfxstream is the C++ piece with most CVE history. Mitigations: keep gfxstream patched, sandbox crosvm |

## Side-channels (out of scope for v1)

The following are *not* defended in v1:

- **Cache timing attacks** between pVMs sharing a CPU core (Spectre-class)
- **EM emanation** correlated with persona activity
- **Power analysis** of persona switches
- **TLB timing** revealing what a persona has accessed
- **Memory bus contention** revealing rough behavior

The v2 architecture (ARM CCA realm world) addresses several of these with stricter cache partitioning and realm-isolated execution. Documented in `PLAN.md` § 17.

For users who need side-channel resistance today: use separate physical devices, not separate personas on one device.

## Arbitrator daemon hardening

Arbitrators are the host-side proxy between guests and real hardware. They're a critical surface. Defenses:

1. **Crash-only design** — no persistent state across persona switches except an audit log. If a daemon crashes, systemd restarts it; the new instance has no in-memory secrets from the old.
2. **No setuid/capabilities beyond minimal** — each arbitrator has only the capabilities needed for its specific hardware (`/dev/nq-nci` for NFC, `cpif` for RIL, Trusty session for biometric/keymint).
3. **Per-arbitrator AppArmor profile** — restricts filesystem and network access.
4. **SELinux MAC** — per-daemon SELinux domain, fine-grained type enforcement against host services.
5. **Vsock-only RPC surface** — no other IPC accepted.
6. **Persona authentication per RPC** — every guest request includes the persona's DICE attestation; the arbitrator validates against the pVM's known DICE before honoring the request.
7. **Rate limits + circuit breakers** — malicious guest can't DoS the arbitrator via flood; rate-limited per-persona, with circuit-breaker that drops a misbehaving persona to background.
8. **Fuzz coverage in CI** — see `tests/fuzz/`.

## Cuttlefish vs Pixel — security parity

Most of the security boundaries are testable on Cuttlefish:
- ✅ pKVM stage-2 memory isolation (Cuttlefish exercises real pKVM via nested KVM)
- ✅ Snapshot encryption logic (with our fake-Trusty stub for the key)
- ✅ Arbitrator authentication
- ✅ Network namespace isolation
- ✅ AppArmor / SELinux policies

What ONLY real Pixel hardware validates:
- Titan M2 hardware-bound `device_secret` (Cuttlefish uses a software fake)
- Trusty TEE real-world key sealing semantics
- Bootloader rollback prevention (Cuttlefish has a different boot model)
- NFC eSE security (Cuttlefish has no real eSE)

These hardware-only checks are explicit tests in `tests/e2e/` and are required-pass before any release.

## Reporting security issues

`SECURITY.md` (to be added) — security contact, GPG key, disclosure policy. Coordinated disclosure preferred; project will credit reporters.

## What this threat model is honest about

This system gives meaningful hardware-isolation between personas on a single device, far stronger than what user-profiles or work-profiles provide. It does not make a Pixel into a high-assurance device suitable for nation-state-adversary use cases — for that, see Cog Systems' D4 Secure or wait for the v2 realm-world variant.

For the actual user base (privacy-conscious users wanting strong app/data compartmentalization on a daily-driver phone), this is overkill in the right direction — significantly stronger than any other open-source phone OS shipping in 2026.
