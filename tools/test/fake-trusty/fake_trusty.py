#!/usr/bin/env python3
"""Software-only Trusty replica for Cuttlefish testing.

Implements just enough Keymint AIDL surface (over a TCP-line-JSON protocol) to
support PersonaPhone's per-persona seal/unseal flows. NEVER deploy this to
real hardware; it stores keys in cleartext on disk.

  op=seal     payload, persona_dice  -> ciphertext (AES-256-GCM with persona-derived key)
  op=unseal   ciphertext, persona_dice -> plaintext (or DICE_MISMATCH)
  op=keygen   persona_dice, alias    -> key_handle
  op=sign     persona_dice, key_handle, msg -> signature
"""
import argparse, base64, hashlib, hmac, json, os, secrets, socket, threading
from cryptography.hazmat.primitives.ciphers.aead import AESGCM

KEYSTORE = {}  # persona_dice -> {alias -> bytes}

def derive_seal_key(persona_dice, master):
    return hashlib.sha256(b"seal|" + master + b"|" + persona_dice).digest()

def b64(x): return base64.b64encode(x).decode()
def ub(x): return base64.b64decode(x)

def handle(c, master):
    f = c.makefile("rwb", buffering=0)
    while True:
        line = f.readline()
        if not line: return
        try: req = json.loads(line)
        except: f.write(b'{"error":"bad json"}\n'); continue
        op = req.get("op")
        dice = ub(req.get("persona_dice", "")) if req.get("persona_dice") else b""

        if op == "seal":
            key = derive_seal_key(dice, master)
            aes = AESGCM(key)
            nonce = secrets.token_bytes(12)
            ct = aes.encrypt(nonce, ub(req["payload"]), None)
            f.write(json.dumps({"status":"OK","nonce":b64(nonce),"ciphertext":b64(ct)}).encode()+b"\n")

        elif op == "unseal":
            key = derive_seal_key(dice, master)
            aes = AESGCM(key)
            try:
                pt = aes.decrypt(ub(req["nonce"]), ub(req["ciphertext"]), None)
                f.write(json.dumps({"status":"OK","plaintext":b64(pt)}).encode()+b"\n")
            except Exception:
                f.write(b'{"status":"DICE_MISMATCH"}\n')

        elif op == "keygen":
            alias = req["alias"]
            KEYSTORE.setdefault(b64(dice), {})[alias] = secrets.token_bytes(32)
            f.write(json.dumps({"status":"OK","handle":alias}).encode()+b"\n")

        elif op == "sign":
            ks = KEYSTORE.get(b64(dice), {})
            key = ks.get(req["handle"])
            if not key:
                f.write(b'{"status":"NO_SUCH_KEY"}\n'); continue
            sig = hmac.new(key, ub(req["msg"]), hashlib.sha256).hexdigest()
            f.write(json.dumps({"status":"OK","signature":sig}).encode()+b"\n")

        elif op == "list":
            f.write(json.dumps({"personas":list(KEYSTORE.keys())}).encode()+b"\n")

        else:
            f.write(b'{"error":"unknown op"}\n')

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=27004)
    ap.add_argument("--master", default=os.environ.get("FAKE_TRUSTY_MASTER",
                                                       "device-unique-master-secret"))
    args = ap.parse_args()
    master = hashlib.sha256(args.master.encode()).digest()
    s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("127.0.0.1", args.port)); s.listen(8)
    print(f"[fake-trusty] tcp/127.0.0.1:{args.port}")
    while True:
        c, _ = s.accept()
        threading.Thread(target=handle, args=(c, master), daemon=True).start()

if __name__ == "__main__": main()
