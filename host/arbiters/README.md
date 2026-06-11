# host/arbiters/

Host-resident daemons that own real peripherals and proxy access to per-persona guest virt HALs over vsock. Foreground persona's RPCs go through; background personas get denied.

## The four arbitrators

### nfc/ — `personaphone-nfcd`

- Owns the PN553/PN557 NFC controller via `/dev/nq-nci`
- Vsock port 5001
- Implements host-side `android.hardware.nfc.INfc`
- Routes NCI commands from foreground persona to real controller
- Returns `STATE_DISABLED` to background personas
- On switch: deinit NCI session with old foreground, init for new foreground

**References:** `nfcgate/nfcgate`, AOSP `external/libnfc-nci`, `NXPNFCLinux/linux_libnfc-nci`

### ril/ — `personaphone-rild`

- Owns the Shannon modem via `cpif` shared memory
- Vsock port 5002
- Implements host-side AOSP RILD that speaks `android.hardware.radio.*` AIDLs
- Routes calls/SMS to foreground only; data PDPs configurable per persona (foreground-only or multiplexed)
- IMS/VoLTE registration follows foreground

**References:** AOSP `device/google/cuttlefish/vendor/google/services/ril` (the reference vsock RIL proxy), `rilmodem/ofono`

### biometric/ — `personaphone-biometricd`

- Owns the fingerprint sensor and Trusty TEE session
- Vsock port 5003
- Per-persona enrollment (templates in per-persona Trusty namespace via tee-broker)
- Auth requests go to foreground only; background returns `BIOMETRIC_HW_UNAVAILABLE`

**References:** AOSP Trusty docs, Aster paper for multi-tenant TEE design

### tee-broker/ — `personaphone-teebroker`

- Sits between Keymint and Trusty
- Vsock port 5004
- Namespaces every keymint operation by persona DICE hash
- Implements `android.hardware.security.keymint.IKeyMintDevice`
- Requires a Trusty trustlet (`pkvm/trusty/persona_broker/`) on the secure side

**References:** OP-TEE multi-CA model, AOSP Trusty

## Common arbitrator pattern

Every arbitrator follows the same shape:

1. Open the real hardware on the host (one-time at daemon start)
2. Listen on the assigned vsock port
3. On each new connection from a guest:
   a. Read the persona ID + DICE attestation
   b. Validate against pVM's known DICE (via personad query)
   c. Accept or reject
4. Subscribe to `IPersonaService` for `SWITCH_STARTING` / `SWITCH_COMPLETE` events
5. Route RPCs from the foreground persona's connection through to the real hardware
6. Reject RPCs from non-foreground connections with appropriate AIDL-level error
7. On switch: deinit/save state for old foreground, init for new
8. Crash-only: no persistent state in memory across switches (audit log only, on disk)

## Common files

- `lib/persona_auth.cpp` — DICE attestation validation shared by all arbitrators
- `lib/vsock_server.cpp` — vsock listener + connection management
- `lib/personad_client.cpp` — client lib for IPersonaService events
- `lib/audit_log.cpp` — append-only audit log writer

## Tests

- `tests/unit/nfc-arbiter/` etc. — per-arbitrator unit tests with fake hardware
- `tests/cuttlefish/<area>-foreground-switch.sh` — integration tests with fake peripherals in Cuttlefish
- `tests/e2e/<area>-real-*.sh` — hardware validation on real Pixel
