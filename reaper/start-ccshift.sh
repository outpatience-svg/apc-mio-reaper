#!/bin/sh
# ccshift proxy launcher (fallback knob CC-shift): keep it running.
# Build the binary next to this script first:  ccshift.c -> ./ccshift
DIR="$(cd "$(dirname "$0")" && pwd)"
mkdir -p /tmp/opencode
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}"
while :; do
    "$DIR/ccshift" >>/tmp/opencode/ccshift.log 2>&1
    echo "$(date '+%F %T') ccshift exited rc=$? - restarting in 3s" >>/tmp/opencode/ccshift.log
    sleep 3
done
