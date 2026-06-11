#!/usr/bin/env python3
"""Host-side vsock-to-TCP bridge so cvd-guest arbiters reach host fake daemons.

PersonaPhone's on-device personad/personaphone-{nfcd,biometricd,...} arbiters
connect via vsock to VMADDR_CID_HOST on well-known ports (5001 nfc, 5003
biometric, 5004 tee, etc.). The host fake daemons used by the acceptance
suite listen on TCP loopback (27001/27003/27005). This bridge bidirectionally
forwards bytes between the two so the guest arbiters can drive the fake
backends without code changes.

Stage-2 cvd patch (Task #22) would replace this with a proper crosvm-side
vhost-user-vsock device backed by the fake daemons; this Python bridge is a
WSL-only stop-gap for the acceptance suite.
"""
import argparse
import socket
import threading
import sys

CID_ANY = socket.VMADDR_CID_ANY if hasattr(socket, "VMADDR_CID_ANY") else 0xFFFFFFFF

def relay(src, dst, tag):
    try:
        while True:
            data = src.recv(4096)
            if not data:
                break
            dst.sendall(data)
    except OSError:
        pass
    finally:
        try: dst.shutdown(socket.SHUT_WR)
        except OSError: pass

def handle_conn(vsock_client, tcp_host, tcp_port, vport):
    try:
        tcp = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        tcp.connect((tcp_host, tcp_port))
    except OSError as e:
        print(f"[bridge] vsock:{vport} → tcp {tcp_host}:{tcp_port} connect failed: {e}", file=sys.stderr)
        vsock_client.close()
        return
    print(f"[bridge] vsock:{vport} ↔ tcp:{tcp_port} client connected")
    t1 = threading.Thread(target=relay, args=(vsock_client, tcp, "v→t"), daemon=True)
    t2 = threading.Thread(target=relay, args=(tcp, vsock_client, "t→v"), daemon=True)
    t1.start(); t2.start()
    t1.join(); t2.join()
    try: vsock_client.close()
    except OSError: pass
    try: tcp.close()
    except OSError: pass

def listen_vsock(vport, tcp_host, tcp_port):
    s = socket.socket(socket.AF_VSOCK, socket.SOCK_STREAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind((CID_ANY, vport))
    s.listen(8)
    print(f"[bridge] listening AF_VSOCK port {vport} → 127.0.0.1:{tcp_port}")
    while True:
        c, addr = s.accept()
        threading.Thread(target=handle_conn, args=(c, tcp_host, tcp_port, vport), daemon=True).start()

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--nfc-vsock", type=int, default=5001)
    ap.add_argument("--nfc-tcp",   type=int, default=27001)
    ap.add_argument("--bio-vsock", type=int, default=5003)
    ap.add_argument("--bio-tcp",   type=int, default=27003)
    ap.add_argument("--tee-vsock", type=int, default=5004)
    ap.add_argument("--tee-tcp",   type=int, default=27005)
    args = ap.parse_args()
    threading.Thread(target=listen_vsock, args=(args.nfc_vsock, "127.0.0.1", args.nfc_tcp), daemon=True).start()
    threading.Thread(target=listen_vsock, args=(args.tee_vsock, "127.0.0.1", args.tee_tcp), daemon=True).start()
    # bio listener on main thread so the process stays alive on ctrl-c.
    listen_vsock(args.bio_vsock, "127.0.0.1", args.bio_tcp)

if __name__ == "__main__":
    main()
