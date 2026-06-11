#!/system/bin/sh
# Signal host arbitrators that this guest pVM is booted.
PID=$(getprop ro.boot.personaphone.persona_id)
DICE=$(cat /proc/device-tree/avf/dice-chain 2>/dev/null | xxd -p -c 100000)
for port in 5001 5002 5003 5004 5005 5006 5007 5008 5009; do
  echo "{\"op\":\"hello\",\"persona_id\":$PID,\"dice\":\"$DICE\"}" | nc -U /dev/vsock-host -p $port &
done
wait
