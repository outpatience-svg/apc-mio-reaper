#!/bin/sh
# setup.sh — configure an iConnectivity mioXM to route the two AKAI APCs
# (Key 25 mk2 + mini mk2) exactly as on the tour rig. Reproducible from a
# clean/fresh mio, and verified against the live working state.
#
#   Key25 mk2 ─USB─> mio physical socket 1 ─┐
#   mini  mk2 ─USB─> mio physical socket 2 ─┴─USB─> PC (ALSA card "mioXM")
#
# What this sets up (all verified live, see CONTEXT.md + mio/README.md):
#   * MultiMax (0x23, GLOBAL) = 8          — at 1 the Key25 loses its Control iface
#   * USB-host PINS (GLOBAL, deterministic across reboots):
#       internal out 21 (HST 1) <- Key25 port 1 (keybed)
#       internal out 22 (HST 2) <- mini  port 1 (faders/pads)
#       internal out 23 (HST 3) <- Key25 port 2 (Control knobs/pads/LEDs)
#   * CC ch1 -> ch2 remaps on: HST 1 in (9), HST 2 in (10),
#                              HST 5 in (13, drift-fallback), mini out (22)
#   * saved as preset slot 3 "both akais ch2 remap" (auto-loaded at boot by
#     reaper/start-reaper.sh)
#
# Prereqs: both APCs plugged into the mio (sockets 1 & 2); python3 + mido
# available. Override the tool/interpreter locations if you installed them
# elsewhere:
#   MIOCTL_PY=/path/to/python MIOCTL=/path/to/mioctl ./setup.sh
set -u

MIOCTL_PY="${MIOCTL_PY:-python3}"
MIOCTL="${MIOCTL:-$(cd "$(dirname "$0")" && pwd)/mioctl/mioctl}"

# Run a mioctl CLI command.
mio() { "$MIOCTL_PY" "$MIOCTL" "$@"; }

echo ">> using interpreter: $MIOCTL_PY"
echo ">> using mioctl      : $MIOCTL"
[ -f "$MIOCTL" ] || { echo "ERROR: mioctl not found at $MIOCTL" >&2; exit 1; }

# --- 1. MultiMax (0x23, GLOBAL) = 8 -----------------------------------------
# No CLI for this param — use the mioctl library directly (see CONTEXT.md).
echo ">> setting MultiMax (0x23) = 8"
"$MIOCTL_PY" - "$MIOCTL" <<'PY'
import importlib.util, importlib.machinery, sys
path = sys.argv[1]
loader = importlib.machinery.SourceFileLoader("mioctl", path)   # no .py ext
spec = importlib.util.spec_from_loader("mioctl", loader)
m = importlib.util.module_from_spec(spec); loader.exec_module(m)
mio = m.mioX(); mio.connect("mioX")
print("    current MultiMax:", mio.getUsbInfo(1, 0x23, fmt="o"))
n, infoid, val = 1, 0x23, 8
arg1 = m.makearg((0x4, 0x03, 0x03, 0x04, 0x04, 0x01, 0x08, n))
iarg = m.makearg(bytes([infoid, val]))
arg2 = m.makearg(bytes([0x3, 0x1]) + iarg)
mio.call(m.cmdFl.SET, m.cmdId.PHYSPORT, [arg1, arg2])
print("    set MultiMax =", mio.getUsbInfo(1, 0x23, fmt="o"))
PY

# --- 2. USB-host PINS (reservations) ----------------------------------------
# Release anything currently on the three output ports, then pin each key
# interface to a fixed virtual port. One device:portnum per --reserve call.
echo ">> releasing + pinning USB-host reservations"
mio usbhost --release 21 22 23 2>/dev/null || true
mio usbhost --reserve 1:21 --portnum 1   # Key25 port 1 (keybed)      -> HST 1
mio usbhost --reserve 2:22 --portnum 1   # mini  port 1 (faders/pads) -> HST 2
mio usbhost --reserve 1:23 --portnum 2   # Key25 port 2 (Control)     -> HST 3

# --- 3. CC ch1 -> ch2 remaps -------------------------------------------------
# Keeps the mini's absolute faders (ch0/CC48-56) off the Key25's relative knobs
# (ch0/CC48-55). Applied on the input ports + the mini's output port. Channels
# are 1-based. One port per invocation.
echo ">> setting CC ch1 -> ch2 remaps"
mio remap --set CONTROL_CHANGE --channel 1:2 9    # HST 1 in
mio remap --set CONTROL_CHANGE --channel 1:2 10   # HST 2 in
mio remap --set CONTROL_CHANGE --channel 1:2 13   # HST 5 in (auto-alloc drift fallback)
mio remap --set CONTROL_CHANGE --channel 1:2 22   # mini out port (HST 2 out)

# --- 4. Save as the working preset ------------------------------------------
echo ">> saving preset slot 3 'both akais ch2 remap'"
mio save 3 --name "both akais ch2 remap"

# --- 5. Verify ---------------------------------------------------------------
echo
echo ">> verify: active pins (expect exactly ports 21/22/23)"
mio usbhost --list
echo
echo ">> verify: active remaps (expect CC 1->2 on HST 1, HST 2, HST 5 + mini out)"
mio remap --all 2>/dev/null | grep -A1 -E "HST [125]:|mini mk2 port 1" || mio remap --all

echo
cat <<'NOTE'
DONE. Next steps:
  * Channel remaps LATCH AT DEVICE ENUMERATION — to make live traffic take
    effect, power-cycle the mio + reboot the PC (a plain PC reboot also
    power-cycles a bus-powered mio).
  * reaper/start-reaper.sh auto-loads preset slot 3 at boot, so after this
    one-time setup the routing is restored on every boot automatically.
NOTE
