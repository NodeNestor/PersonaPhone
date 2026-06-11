# PersonaPhone arbitrator wire protocols

| Port | Arbitrator | Encoding | Doc |
|---|---|---|---|
| 5001 | NFC                | line-JSON   | [nfc.md](nfc.md) |
| 5002 | RIL (cellular)     | line-JSON   | [ril.md](ril.md) |
| 5003 | Biometric          | line-JSON   | [biometric.md](biometric.md) |
| 5004 | TEE broker         | length-prefixed CBOR | [keymint.md](keymint.md) |
| 5005 | Sensors            | line-JSON   | (see source) |
| 5006 | GNSS               | line-JSON   | (see source) |
| 5007 | Light              | line-JSON   | (see source) |
| 5008 | Vibrator           | line-JSON   | (see source) |
| 5009 | Camera             | length-prefixed binary | (see source) |

## Common framing rules

Every protocol begins with a `hello` frame from the guest containing:

- `persona_id` (int): the persona's slot in the launcher
- `dice` (hex string): the guest pVM's DICE chain (as produced by pvmfw)

The arbiter MUST validate the DICE chain before answering any RPC. The
validation step is centralized in `host/arbiters/tee-broker/DiceValidator`
and consulted by every other arbiter via `personad`.

Foreground-gated arbiters (NFC, biometric, GNSS, light, vibrator, camera)
return `NOT_FOREGROUND` for any data-plane RPC from a non-foreground
persona. RIL is partially gated: voice/SMS/IMS foreground-only, data PDPs
multiplexed. TEE broker is fully per-persona — every persona can use its
own keys.
