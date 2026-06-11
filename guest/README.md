# guest/

The Android image that runs as a pVM persona. One source tree, multiple persona builds (GrapheneOS, stock Pixel, burner, etc.) via different makefiles.

## Layout

- `kernel-config/personaphone-guest.config` — Android guest kernel config (CONFIG_KVM=n, virtio drivers on)
- `personas/` — per-persona product makefiles:
  - `base.mk` — shared base for all personas
  - `grapheneos.mk` — hardened, no Google
  - `stock-pixel.mk` — stock Pixel Android, GMS preloaded
  - `burner.mk` — minimal, ephemeral by default
  - (add more by following `base.mk` as template)
- `hals/` — virt HALs that route to host arbitrators (see § Virt HALs below)
- `system/` — guest system overlays (animations, doze tuning, persona-ID indicator)

## Virt HALs

Each peripheral HAL in `guest/hals/` is a thin AOSP HAL impl that forwards to the host arbitrator over vsock. The CANONICAL TEMPLATE for each is the equivalent in AOSP `device/google/cuttlefish/guest/hals/`. Copy that, swap the backend transport for vsock to our arbitrator's port.

| HAL | Path | Vsock port | Arbitrator |
|---|---|---|---|
| Display | `display/` | (virtio-gpu native) | (no arbiter, virtio-gpu direct) |
| Audio | `audio/` | (virtio-snd native) | (no arbiter) |
| Camera | `camera/` | 5010 | host camera arbiter |
| Sensors | `sensors/` | 5011 | host sensor arbiter |
| GNSS | `gnss/` | 5012 | host gnss arbiter |
| Light | `light/` | 5013 | host light arbiter |
| Vibrator | `vibrator/` | 5014 | host vibrator arbiter |
| **NFC** | `nfc/` | 5001 | `personaphone-nfcd` |
| **Radio (RIL)** | `ril/` | 5002 | `personaphone-rild` |
| **Biometric** | `biometric/` | 5003 | `personaphone-biometricd` |
| **Keymint/TEE** | `keymint/` | 5004 | `personaphone-teebroker` |

The four bold ones are the privacy-critical arbitrators (§ docs/architecture.md).

## Building a persona image

```bash
./tools/build/build-all.sh --target guest --persona grapheneos
```

Output: `out/guest/grapheneos.img` (a complete bootable Android image for pVM).

## Adding a new persona

1. Create `guest/personas/<name>.mk` inheriting `base.mk`
2. Override `PRODUCT_PACKAGES` to include the apps you want
3. Optionally add an overlay in `guest/system/overlay-<name>/`
4. Build: `./tools/build/build-all.sh --target guest --persona <name>`
5. Register in PersonaLauncher's persona-template list (`host/packages/PersonaLauncher/src/main/res/xml/persona_templates.xml`)
