#!/usr/bin/env python3
"""Fake fingerprint sensor for Cuttlefish-mode testing.

Exposes a TCP socket pretending to be a per-persona Trusty-backed fingerprint
sensor. Supports: enroll, auth, error injection. Persists per-persona templates
to a JSON file so we can verify isolation across reboots.
"""
import argparse, hmac, json, os, secrets, socket, threading, time, hashlib

TEMPLATES = {}  # persona_id -> {finger_id -> template_hash}

def load(p):
    if os.path.exists(p):
        TEMPLATES.update({int(k): v for k, v in json.load(open(p)).items()})

def save(p):
    json.dump({str(k): v for k, v in TEMPLATES.items()}, open(p, "w"))

def hash_template(secret, persona, finger):
    """Stable derivation of a 'biometric template' for testing."""
    return hashlib.sha256(f"{secret}:{persona}:{finger}".encode()).hexdigest()

def handle(c, args):
    # Read ONE request, reply, close. Acceptance tests use `nc -q1` which
    # leaves the connection half-open after stdin EOF; if we keep looping
    # the client's `r=$(... | nc ...)` hangs waiting for server EOF that
    # never arrives. One-shot handling matches what the on-device proxy
    # would do over vsock anyway.
    f = c.makefile("rwb", buffering=0)
    secret = "device-unique-secret-for-tests"
    try:
        line = f.readline()
        if not line: return
        try:
            req = json.loads(line)
        except Exception:
            f.write(b'{"error":"bad json"}\n'); return

        op = req.get("op")
        persona = req.get("persona_id")
        finger  = req.get("finger_id", 0)

        if op == "enroll":
            t = hash_template(secret, persona, finger)
            TEMPLATES.setdefault(persona, {})[str(finger)] = t
            save(args.state)
            f.write(json.dumps({"status":"OK","template":t}).encode()+b"\n")

        elif op == "auth":
            if not args.foreground or args.foreground != persona:
                f.write(b'{"status":"HW_UNAVAILABLE"}\n'); return
            expected = TEMPLATES.get(persona, {}).get(str(finger))
            if not expected:
                f.write(b'{"status":"NOT_ENROLLED"}\n'); return
            challenge = req.get("challenge", "")
            sig = hmac.new(secret.encode(), f"{persona}:{challenge}".encode(),
                           hashlib.sha256).hexdigest()
            f.write(json.dumps({"status":"OK","signed_attestation":sig}).encode()+b"\n")

        elif op == "set_foreground":
            args.foreground = persona
            f.write(b'{"status":"OK"}\n')

        elif op == "attach":
            # Compat: ArbiterClient (personad on-device) sends "attach" with
            # field "persona" when a persona switch lands. Treat it as the
            # equivalent of set_foreground so the bridge path mirrors what
            # the test runner does explicitly. detach is a no-op here.
            args.foreground = req.get("persona", persona)
            f.write(b'{"status":"OK"}\n')

        elif op == "detach":
            f.write(b'{"status":"OK"}\n')

        elif op == "switch_starting":
            # personad sends this just before performing the actual switch.
            # We don't need to act on it; ack so the client moves on.
            f.write(b'{"status":"OK"}\n')

        elif op == "list":
            f.write(json.dumps({"templates":TEMPLATES}).encode()+b"\n")

        else:
            f.write(b'{"error":"unknown op"}\n')
    finally:
        try: c.shutdown(socket.SHUT_RDWR)
        except OSError: pass
        c.close()

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=27003)
    ap.add_argument("--state", default="/tmp/personaphone-fake-biometric.json")
    args = ap.parse_args()
    args.foreground = None
    load(args.state)
    s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("127.0.0.1", args.port)); s.listen(8)
    print(f"[fake-biometric] tcp/127.0.0.1:{args.port}")
    while True:
        c, _ = s.accept()
        threading.Thread(target=handle, args=(c, args), daemon=True).start()

if __name__ == "__main__": main()
