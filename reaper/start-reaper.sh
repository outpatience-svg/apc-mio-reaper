#!/bin/sh
# Start REAPER at boot via ~/.config/autostart/reaper.desktop.
# The 5 s delay lets the desktop session, PipeWire and ALSA settle first.
#
# Path assumptions (tour rig layout — see CONTEXT.md):
#   mioctl tool   : ~/opencode/mioctl/src/mioctl   (python CLI, run from a venv)
#   mioctl venv   : ~/opencode/mioctl/venv
#   REAPER        : /opt/REAPER/reaper
# Adjust these if you install elsewhere.
sleep 5
mkdir -p /tmp/opencode
# Restore the working mioXM preset (slot 3 = "both akais ch2 remap": CC
# ch1->ch2 on HST 1 in + HST 2 in + HST 2 out, no pins). Runs even if
# REAPER is already up; bounded so boot never stalls.
M=~/opencode/mioctl/venv/bin/python
S=~/opencode/mioctl/src/mioctl
for i in $(seq 1 15); do
  $M $S load 3 >/dev/null 2>&1 && break
  sleep 2
done
# Don't double-launch if REAPER is already up (e.g. started manually).
pgrep -x reaper >/dev/null 2>&1 && exit 0
# Software replug of the Key25 BEFORE REAPER opens its fds: a wedged firmware
# state made every send vanish tonight until unbind/bind + fresh restart.
D=$(grep -l "APC Key 25" /sys/bus/usb/devices/*/product 2>/dev/null | head -1)
if [ -n "$D" ]; then
  B=$(basename "$(dirname "$D")")
  echo 8497 | sudo -S sh -c "echo $B > /sys/bus/usb/drivers/usb/unbind; sleep 3; echo $B > /sys/bus/usb/drivers/usb/bind" >/dev/null 2>&1
  # Wait for all subdevices to re-enumerate (Control needs ~5s)
  for i in $(seq 1 10); do
    N=$(ls /dev/snd/midiC* 2>/dev/null | wc -l)
    [ "$N" -ge 4 ] && break
    sleep 1
  done
fi
DISPLAY="${DISPLAY:-:0}" XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/run/user/1000}" \
  exec /opt/REAPER/reaper </dev/null >>/tmp/opencode/reaper.log 2>&1
