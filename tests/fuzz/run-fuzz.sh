#!/usr/bin/env bash
# Drive syzkaller against the PersonaPhone vsock/arbiter surface.
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
DURATION=${1:-10m}
SYZ=${SYZ_DIR:-$REPO_ROOT/.workspace/syzkaller/bin}

cat > /tmp/personaphone-syz.cfg <<EOF
{
  "target": "linux/arm64",
  "http":   "127.0.0.1:56741",
  "workdir": "$REPO_ROOT/out/fuzz",
  "kernel_obj": "$REPO_ROOT/.workspace/kernel-android-kvm",
  "image":   "$REPO_ROOT/out/cf/system.img",
  "syzkaller": "$SYZ",
  "procs": 4,
  "type":  "qemu",
  "vm": { "count": 2, "cpu": 2, "mem": 4096, "kernel": "$REPO_ROOT/out/kernel/Image.lz4" },
  "syscall_descriptions": [
    "$REPO_ROOT/tests/fuzz/syzlang/personaphone-vsock.txt",
    "$REPO_ROOT/tests/fuzz/syzlang/personaphone-aidl.txt",
    "$REPO_ROOT/tests/fuzz/syzlang/personaphone-pkvm.txt"
  ]
}
EOF

mkdir -p "$REPO_ROOT/out/fuzz"
timeout "$DURATION" "$SYZ/syz-manager" -config=/tmp/personaphone-syz.cfg
