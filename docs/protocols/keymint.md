# Arbiter wire protocol — Keymint / TEE broker

Vsock port **5004**. Length-prefixed binary frames.

## Frame layout

```
+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
|             u32 op_id (Keymint AIDL)          |
+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
|             u32 payload_len                   |
+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
|    CBOR-encoded Keymint op payload            |
:                                               :
+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+--+
```

## Op IDs (subset)

| op_id | Name | Notes |
|---|---|---|
| 0x01 | `addRngEntropy`          | persona's CSPRNG seed isolated |
| 0x02 | `generateKey`            | namespaced by persona_dice |
| 0x03 | `importKey`              | namespaced |
| 0x04 | `importWrappedKey`       | namespaced |
| 0x05 | `getKeyCharacteristics`  | per-persona |
| 0x06 | `begin`                  | per-persona session id |
| 0x07 | `deleteKey`              | only persona's own |
| 0x08 | `deleteAllKeys`          | only persona's own (cannot touch others) |
| 0x10 | `attestKey`              | DICE included in cert chain |

## Cross-persona safety

`persona_broker` (Trusty trustlet) prefixes every keystore-blob alias with
`SHA256(persona_dice_chain)`. A persona handing back a key blob from another
persona's storage will get `INVALID_KEY_BLOB` because the alias prefix
mismatches the caller's DICE.

## Returns

```
+--+--+--+--+--+--+--+--+--+--+--+--+
|         u32 status                |
+--+--+--+--+--+--+--+--+--+--+--+--+
|         u32 response_len          |
+--+--+--+--+--+--+--+--+--+--+--+--+
|     CBOR-encoded response         |
:                                   :
+--+--+--+--+--+--+--+--+--+--+--+--+
```

| status | Meaning |
|---|---|
| 0 | OK |
| 1 | DICE_NOT_VALIDATED |
| 2 | INVALID_KEY_BLOB (cross-persona attempt) |
| 3 | TEE_ERROR (trusty/keymaster reported error) |
| 4 | UNIMPLEMENTED_OP |
