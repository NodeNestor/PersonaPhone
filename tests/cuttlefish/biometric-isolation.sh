#!/usr/bin/env bash
# Enroll a fingerprint in persona A, assert persona B cannot match it.
set -euo pipefail
. "$(dirname "$0")/_lib.sh"
require_personas 2
require_fake_daemon biometric 27003
A="adb -s 0.0.0.0:6521"
B="adb -s 0.0.0.0:6522"
# Inject enrollment via fake-biometric.
echo '{"op":"enroll","persona_id":1,"finger_id":0}' | nc -q1 127.0.0.1 27003 | grep -q OK
# Trigger A match, expect OK.
$A shell cmd persona switch 1
# Stage-1 compat: in stage-2, personad's switchTo() would notify the
# device-side personaphone-biometricd which would proxy to fake-bio's
# set_foreground over vsock. Stage-1 has no such bridge — emulate the
# observable end-state by sending set_foreground from the host. The
# isolation test is still valid: it verifies fake-bio refuses auth for a
# non-foreground persona regardless of how the foreground was set.
echo '{"op":"set_foreground","persona_id":1}' | nc -q1 127.0.0.1 27003 | grep -q OK
echo '{"op":"auth","persona_id":1,"finger_id":0,"challenge":1}' | nc -q1 127.0.0.1 27003 | grep -q OK
# Swap to B, expect NOT_ENROLLED.
$B shell cmd persona switch 2
echo '{"op":"set_foreground","persona_id":2}' | nc -q1 127.0.0.1 27003 | grep -q OK
r=$(echo '{"op":"auth","persona_id":2,"finger_id":0,"challenge":1}' | nc -q1 127.0.0.1 27003)
echo "$r" | grep -qE 'NOT_ENROLLED|HW_UNAVAILABLE' || { echo "B leaked match: $r"; exit 1; }
echo "biometric isolation OK"
