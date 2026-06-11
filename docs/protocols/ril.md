# Arbiter wire protocol — RIL (cellular)

Vsock port **5002**. Line-delimited JSON.

## Handshake

Identical to NFC. After hello:

## RPCs

### Voice
```json
{"op":"dial","serial":<n>,"number":"+18005551212"}      // FG only
{"op":"answer_call","serial":<n>}                       // FG only
{"op":"hangup","serial":<n>,"call_id":<n>}              // FG only
```

### SMS
```json
{"op":"send_sms","serial":<n>,"to":"+1...","body":"..."}    // FG only
```

### Data PDP (multiplexable per persona)
```json
{"op":"data_setup","serial":<n>,"apn":"internet"}
// response:
{"status":"OK","cid":<n>,"ipv4":"10.<persona>.0.2","apn":"internet"}

{"op":"data_teardown","serial":<n>,"cid":<n>}
```

### Misc
```json
{"op":"signal_strength"}
// → {"status":"OK","rssi":-72,"rsrp":-95,"rsrq":-9}
{"op":"ims_register"}                                // FG only
```

## Notes

- Voice/SMS/IMS calls **only** the foreground persona's HAL. Background
  receives `NOT_FOREGROUND`. This is the carrier-imposed limit: one VoLTE
  registration per SIM.
- Data PDPs can be multiplexed if the carrier permits >1 PDP per IMSI; the
  arbitrator transparently maps each persona to its own PDP. When not
  permitted, only the foreground gets data.
- SMS routing is "deliver to foreground at arrival" with an optional replay
  policy for the receiving persona if not foreground at delivery time.
