#!/bin/sh
# Start the APC tab-light daemon at boot via ~/.config/autostart/tablight.desktop.
#
# Wait until REAPER's reapy server answers a FULL RPC round-trip before starting
# the daemon: a half-booted REAPER can hand back a partial API table and the
# first client dies with AttributeError (seen on fresh boots). The daemon keeps
# its own reconnect() for later REAPER restarts.
#
# The daemon runs under system python3 (it has rtmidi; reapy is picked up from
# the reap venv via sys.path inside the script). A restart loop keeps it alive
# across its own crashes, mirroring start-ccshift.sh.
mkdir -p /tmp/opencode
pgrep -f "python3 .*tablight" >/dev/null 2>&1 && exit 0

WAITPY=/home/tour/opencode/reap/venv/bin/python
i=0
while [ "$i" -lt 60 ]; do
    if timeout 5 "$WAITPY" -c "import reapy; reapy.connect(); reapy.RPR.GetProjectName(0, '', 2048)" >/dev/null 2>&1; then
        break
    fi
    i=$((i + 1))
    sleep 5
done

while :; do
    python3 /home/tour/opencode/reap/tablight.py >>/tmp/opencode/tablight.log 2>&1
    echo "$(date '+%F %T') tablight exited rc=$? - restarting in 3s" >>/tmp/opencode/tablight.log
    sleep 3
done
