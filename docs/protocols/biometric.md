# Arbiter wire protocol — Biometric

Vsock port **5003**. Line-delimited JSON.

## RPCs

```json
{"op":"enroll","persona_id":<n>,"finger_id":<n>}                // FG only
// → {"status":"OK","template":"<hex 16>"}

{"op":"auth","persona_id":<n>,"finger_id":<n>,"challenge":<u64>}  // FG only
// → {"status":"OK","signed_attestation":"<hex>"}
// → {"status":"HW_UNAVAILABLE"}   if background
// → {"status":"NOT_ENROLLED"}     if persona has no template for finger_id

{"op":"cancel"}
{"op":"list"}                                                    // debug only
```

## Per-persona templates

Templates are stored in Trusty namespaced by SHA256(persona_dice_chain). The
host arbiter never sees the raw biometric template — only the Trusty session
ID. This is enforced by:

1. `personad` validates the DICE chain at vsock hello.
2. `personaphone-teebrokerd` invokes the `persona_broker` trustlet on every
   Keymint op, which prefixes the keyspace with the persona DICE hash.

Persona A's enrollment can never produce a match against persona B's auth
because the Trusty trustlet's compare-template op is scoped to the DICE-hash
namespace.
