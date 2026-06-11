# Arbiter wire protocol — NFC

Vsock port **5001**. Line-delimited JSON, UTF-8.

## Handshake

The guest virt HAL connects, sends:

```json
{"op":"hello","persona_id":<int>,"dice":"<hex-encoded dice chain>"}
```

The arbiter validates the DICE chain against pvmfw's measurement (see
`host/arbiters/tee-broker/src/DiceValidator.h`) and replies:

```json
{"status":"OK"}     // OK or {"error":"DICE_INVALID"}
```

All subsequent frames are RPCs.

## RPCs

### NCI passthrough

```json
{"op":"nci","packet":"<hex>"}                 // request
{"status":"OK","packet":"<hex>"}              // response: PN553 reply
{"error":"NOT_FOREGROUND"}                    // background persona
```

### Control plane (called by `personad` on the host side, not by guests)

```json
{"op":"switch_starting","outgoing":<int>,"incoming":<int>}
{"op":"attach","persona":<int>}
{"op":"detach","persona":<int>}
```

## Notifications (server → client)

The arbitrator may push NCI NTFs to the foreground persona's HAL as plain
NCI-bytes lines (no envelope). The HAL forwards them up the libnfc-nci stack
as if from the real controller.

## Errors

| Error | Meaning |
|---|---|
| `EXPECTED_HELLO` | RPC received before handshake |
| `DICE_INVALID`   | DICE chain didn't validate |
| `NOT_FOREGROUND` | Caller persona is not the foreground |
| `BAD_REQUEST`    | Malformed NCI packet |
| `IO`             | Real-controller IO failure |
