#!/usr/bin/env bash
# Exercise the personad lifecycle: create / start / suspend / resume / destroy.
set -euo pipefail
. "$(dirname "$0")/_lib.sh"
require_personad
require_cmd_persona
ADB="adb -s 0.0.0.0:6520"

call() { $ADB shell cmd persona "$@"; }

ID=$(call create --name=lifetest --image=stock-pixel --mem=2G --vcpus=2 | tr -dc 0-9)
echo "created persona $ID"
call start "$ID"
sleep 8
call status "$ID" | grep -q ACTIVE
call suspend "$ID"
call status "$ID" | grep -qE 'SUSPENDED_HOT|SUSPENDED_COLD'
call resume  "$ID"
call status "$ID" | grep -q ACTIVE
call destroy "$ID"
call status "$ID" 2>&1 | grep -qiE 'no such|destroyed'
echo "lifecycle OK"
