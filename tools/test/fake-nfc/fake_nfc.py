#!/usr/bin/env python3
"""Fake NFC PN553/NCI backend for Cuttlefish-mode testing.

Replaces /dev/nq-nci with a Unix socket that speaks the NCI protocol well
enough to satisfy AOSP libnfc-nci's init handshake and let us inject scripted
"card detected" events for arbitrator routing tests.

NCI spec: ETSI/NFC Forum NCI 2.2. We implement just what AOSP probes for plus
RF_INTF_ACTIVATED_NTF to simulate a tap.
"""
import argparse, socket, struct, threading, time, os, sys, queue

# NCI Message Types
MT_CMD, MT_RSP, MT_NTF = 0x20, 0x40, 0x60
# NCI Group IDs
GID_CORE, GID_RF, GID_NFCEE, GID_PROP = 0, 1, 2, 0xF
# NCI Status codes
NCI_STATUS_OK = 0x00

def pkt(mt, gid, oid, payload=b""):
    return bytes([mt | gid, oid, len(payload)]) + payload

def parse(buf):
    if len(buf) < 3:
        return None
    mt_gid, oid, plen = buf[0], buf[1], buf[2]
    mt, gid = mt_gid & 0xE0, mt_gid & 0x0F
    if len(buf) < 3 + plen:
        return None
    return mt, gid, oid, buf[3:3+plen], buf[3+plen:]

class FakeNFC:
    def __init__(self, sock_path, event_queue):
        self.sock_path = sock_path
        self.events = event_queue
        self.state = "uninitialized"

    def serve(self):
        try: os.unlink(self.sock_path)
        except FileNotFoundError: pass
        srv = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        srv.bind(self.sock_path)
        srv.listen(1)
        print(f"[fake-nfc] listening on {self.sock_path}")
        while True:
            client, _ = srv.accept()
            threading.Thread(target=self._handle, args=(client,), daemon=True).start()

    def _handle(self, c):
        buf = b""
        ntf_thread = threading.Thread(target=self._notify_loop, args=(c,), daemon=True)
        ntf_thread.start()
        try:
            while True:
                chunk = c.recv(4096)
                if not chunk: break
                buf += chunk
                while True:
                    p = parse(buf)
                    if p is None: break
                    mt, gid, oid, payload, buf = p
                    self._respond(c, mt, gid, oid, payload)
        finally:
            c.close()

    def _respond(self, c, mt, gid, oid, payload):
        if mt != MT_CMD: return
        # CORE_RESET (0,0)
        if gid == GID_CORE and oid == 0:
            self.state = "reset"
            c.sendall(pkt(MT_RSP, GID_CORE, 0, bytes([NCI_STATUS_OK, 0x20, 0x01])))
        # CORE_INIT (0,1)
        elif gid == GID_CORE and oid == 1:
            self.state = "initialized"
            c.sendall(pkt(MT_RSP, GID_CORE, 1, bytes([NCI_STATUS_OK]) + b"\x00"*16))
        # CORE_SET_CONFIG / GET_CONFIG / CONN_CREATE etc — always OK
        else:
            c.sendall(pkt(MT_RSP, gid, oid, bytes([NCI_STATUS_OK])))

    def _notify_loop(self, c):
        """Drain the injection event queue and send as NCI NTF packets."""
        while True:
            try: ev = self.events.get(timeout=0.5)
            except queue.Empty: continue
            kind, *rest = ev
            if kind == "tap":
                uid = rest[0]
                # RF_INTF_ACTIVATED_NTF (RF gid=1, oid=5)
                payload = bytes([0x01, 0x02, 0x04, 0x00, 0x00]) + bytes([len(uid)]) + uid
                try: c.sendall(pkt(MT_NTF, GID_RF, 5, payload))
                except OSError: return

def event_injection_server(events, port):
    s = socket.socket()
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("127.0.0.1", port))
    s.listen(5)
    print(f"[fake-nfc] event-injection on tcp/127.0.0.1:{port}")
    while True:
        c, _ = s.accept()
        line = c.recv(1024).decode().strip()
        c.close()
        if line.startswith("tap "):
            uid = bytes.fromhex(line.split()[1])
            events.put(("tap", uid))

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--socket", default="/tmp/personaphone-fake-nci.sock")
    ap.add_argument("--event-port", type=int, default=27001)
    args = ap.parse_args()
    events = queue.Queue()
    threading.Thread(target=event_injection_server, args=(events, args.event_port), daemon=True).start()
    FakeNFC(args.socket, events).serve()

if __name__ == "__main__":
    main()
