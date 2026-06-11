#!/usr/bin/env bash
# Mali GPU benchmark inside a pVM. Pass if ≥60% native perf.
set -euo pipefail
DEVICE=${DEVICE:?}; ADB="adb -s $DEVICE"
NATIVE=${NATIVE_BASELINE:-3500}
# Run gfxbench inside persona 0.
adb -s 0.0.0.0:6521 shell am start -W -a com.glbenchmark.glbenchmark27.android.action.START
sleep 60
score=$(adb -s 0.0.0.0:6521 shell cat /sdcard/glb_result.txt | grep score | awk '{print $2}')
ratio=$(python3 -c "print($score/$NATIVE)")
echo "guest=$score native=$NATIVE ratio=$ratio"
python3 -c "import sys; sys.exit(0 if $ratio >= 0.60 else 1)"
echo "GPU perf OK"
