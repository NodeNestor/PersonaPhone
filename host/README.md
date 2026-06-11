# host/

The base layer — custom AOSP that boots the Pixel and hosts pVM personas. The user never directly uses this Android; it exists to spawn personas and arbitrate peripherals.

## Layout

- `device/personaphone/` — AOSP device config (`personaphone.mk`, `BoardConfig.mk`, `device.mk`)
- `packages/PersonaLauncher/` — system-signed launcher app (persona picker, switch gestures, settings)
- `packages/personad/` — central orchestrator service (`IPersonaService` AIDL)
- `overlays/` — AOSP framework overlays (permissions, defaults, resource strings)
- `arbiters/`:
  - `nfc/` — `personaphone-nfcd` (owns PN553/PN557, vsock port 5001)
  - `ril/` — `personaphone-rild` (owns Shannon modem, vsock port 5002)
  - `biometric/` — `personaphone-biometricd` (owns FP sensor + Trusty session, vsock port 5003)
  - `tee-broker/` — `personaphone-teebroker` (per-persona Keymint namespacing, vsock port 5004)

## Key contracts

`IPersonaService` is the orchestration API everything else hangs off:

```aidl
interface IPersonaService {
    int createPersona(in PersonaConfig config);
    void startPersona(int personaId);
    void suspendPersona(int personaId);
    void resumePersona(int personaId);
    void destroyPersona(int personaId);
    PersonaStatus getStatus(int personaId);
    void switchToPersona(int personaId);
    int registerObserver(IPersonaObserver observer);
}
```

Implemented in `packages/personad/src/PersonaService.cpp`. Drives the FSM in `docs/architecture.md` § "Persona lifecycle FSM."

## Arbitrator pattern

Every arbitrator follows the same shape (see `docs/architecture.md` § "Boundary crossings" and `docs/protocols/`):
- Owns the real device on the host
- Listens on a known vsock port
- Authenticates each guest connection via persona DICE hash
- Routes RPCs from foreground persona's virt HAL to real device
- Denies RPCs from background personas
- Crash-only design: no state across persona switches

## Build

`host/` is built as part of `./tools/build/build-all.sh`. To build only host:

```bash
./tools/build/build-all.sh --target host
```

Output lands in `out/target/product/personaphone/`.
