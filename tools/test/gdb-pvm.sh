#!/usr/bin/env bash
# Attach gdb to a guest pVM via vsock-bridged gdbserver.
# Usage: gdb-pvm.sh <persona-id>
set -euo pipefail
PERSONA=${1:?"persona id"}
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

CID=$((100 + PERSONA))
echo "[gdb-pvm] Bridging vsock CID=$CID to local tcp/1234"
socat TCP-LISTEN:1234,reuseaddr,fork VSOCK-CONNECT:$CID:1234 &
SOCAT=$!
trap 'kill $SOCAT' EXIT

exec gdb-multiarch \
  -ex "target remote :1234" \
  -ex "set sysroot $REPO_ROOT/.workspace/kernel-android-kvm" \
  "$REPO_ROOT/.workspace/kernel-android-kvm/vmlinux"
