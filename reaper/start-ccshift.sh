#!/bin/sh
# ccshift proxy launcher: keep it running; log to /tmp/opencode/ccshift.log
mkdir -p /tmp/opencode
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}"
while :; do
    ~/opencode/ccshift/ccshift >>/tmp/opencode/ccshift.log 2>&1
    echo "$(date '+%F %T') ccshift exited rc=$? - restarting in 3s" >>/tmp/opencode/ccshift.log
    sleep 3
done
