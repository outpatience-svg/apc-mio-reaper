#!/bin/sh
# Start REAPER at boot via ~/.config/autostart/reaper.desktop.
# The 5 s delay lets the desktop session, PipeWire and ALSA settle first.
#
# Paths (override via env if your layout differs):
#   MIOCTL     : path to the mioctl tool          (default: this repo's mio/mioctl/mioctl)
#   MIOCTL_PY  : a python with 'mido' installed    (default: system python3)
#   REAPER_BIN : REAPER executable                 (default: /opt/REAPER/reaper)
#   SUDO_PW    : password for the Key25 unbind/bind replug below
DIR="$(cd "$(dirname "$0")" && pwd)"
MIOCTL="${MIOCTL:-$DIR/../mio/mioctl/mioctl}"
MIOCTL_PY="${MIOCTL_PY:-python3}"
REAPER_BIN="${REAPER_BIN:-/opt/REAPER/reaper}"
SUDO_PW="${SUDO_PW:-8497}"

sleep 5
mkdir -p /tmp/opencode
# Restore the working mioXM preset (slot 3 = "both akais ch2 remap": CC
# ch1->ch2 on HST 1 in + HST 2 in + HST 2 out, no pins). Runs even if
# REAPER is already up; bounded so boot never stalls.
for i in $(seq 1 15); do
  "$MIOCTL_PY" "$MIOCTL" load 3 >/dev/null 2>&1 && break
  sleep 2
done
# Don't double-launch if REAPER is already up (e.g. started manually).
pgrep -x reaper >/dev/null 2>&1 && exit 0
# Software replug of the Key25 BEFORE REAPER opens its fds: a wedged firmware
# state made every send vanish until unbind/bind + fresh restart.
D=$(grep -l "APC Key 25" /sys/bus/usb/devices/*/product 2>/dev/null | head -1)
if [ -n "$D" ]; then
  B=$(basename "$(dirname "$D")")
  echo "$SUDO_PW" | sudo -S sh -c "echo $B > /sys/bus/usb/drivers/usb/unbind; sleep 3; echo $B > /sys/bus/usb/drivers/usb/bind" >/dev/null 2>&1
  # Wait for all subdevices to re-enumerate (Control needs ~5s)
  for i in $(seq 1 10); do
    N=$(ls /dev/snd/midiC* 2>/dev/null | wc -l)
    [ "$N" -ge 4 ] && break
    sleep 1
  done
fi
DISPLAY="${DISPLAY:-:0}" XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}" \
  exec "$REAPER_BIN" </dev/null >>/tmp/opencode/reaper.log 2>&1
