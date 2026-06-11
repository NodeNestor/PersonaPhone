#!/system/bin/sh
# Burner persona: zero /data and re-init the userdata partition on each boot.
log -t personaphone "burner reset: wiping /data"
mkdir -p /data/app /data/system /data/data /data/user/0
busybox find /data -mindepth 1 -delete 2>/dev/null || true
