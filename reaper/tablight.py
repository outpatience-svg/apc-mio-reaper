#!/usr/bin/env python3
"""APC tab-light daemon — light track/scene buttons to show the focused REAPER project tab.

Live rig, 2026-12-17. Both APCs sit behind the iConnectivity mioXM; REAPER sees
"Midi-Bridge:mioXM HST N" ports. Verified facts that shape this design:

  * REAPER's SendMIDIMessageToHardware does NOT reach the mio (no data light).
    => LEDs are sent with DIRECT rtmidi writes to the mio HST output ports.
  * Direct rtmidi works for both devices and all button types (Tests A/B/C):
        Key25 -> "mioXM HST 3"   mini -> "mioXM HST 2"
  * Single-LED button bytes (always MIDI ch0):  90 <note> <vel>
        vel 0 = off, 1 = solid on, 2 = blink
        Key25 track 1-8 = 0x40-0x47 (RED)     scene 1-5 = 0x52-0x56 (GREEN)
        mini  track 1-8 = 0x64-0x6B (RED)     scene 1-8 = 0x70-0x77 (GREEN)
  * Tab state is read via reapy RPC (read-only, one well-behaved persistent
    client). Continuous ad-hoc reapy connect/disconnect + sends were observed to
    wedge REAPER's MIDI ("reapy wedge factory"), so this daemon keeps ONE clean
    connection and only reads.

Mapping (sequential by tab order, both APCs, lights-only):
  tab 1-8  -> track buttons (red)      tab 9+   -> scene buttons (green)
  Key25 tops out at 13 tabs (8+5); mini at 16 (8+8).

Run:  python3 tablight.py        (waits for REAPER, then follows the focused tab)
Log:  /tmp/opencode/tablight.log
"""
import os
import signal
import sys
import time

# reapy lives in the reap venv; rtmidi is on system python3. Combine both.
# Override with REAPY_SITE if your venv/site-packages lives elsewhere.
sys.path.insert(0, os.environ.get(
    "REAPY_SITE",
    os.path.expanduser("~/opencode/reap/venv/lib/python3.13/site-packages"),
))
import reapy  # noqa: E402
import rtmidi  # noqa: E402

RPR = reapy.RPR
LOG = "/tmp/opencode/tablight.log"
os.makedirs(os.path.dirname(LOG), exist_ok=True)

POLL_S = 0.5          # focused-tab check interval (1 cheap RPC call each)
REENUM_EVERY_S = 15.0 # full tab re-enumeration cadence (catches tab set changes)
SEND_GAP_S = 0.02     # space individual LED sends a little
AT_START_EPS_S = 0.01 # "at start" = play/edit position within this many seconds of 0 (== 1.1.00)


def log(msg):
    # stdout only — start-tablight.sh redirects it to LOG (avoids double-writes).
    print("%s %s" % (time.strftime("%F %T"), msg), flush=True)


# ---- button note maps (single-LED, ch0) ----
K25_TRACK_BASE, K25_SCENE_BASE, K25_MAX = 0x40, 0x52, 13   # 8 red + 5 green
MINI_TRACK_BASE, MINI_SCENE_BASE, MINI_MAX = 0x64, 0x70, 16  # 8 red + 8 green

# ---- RGB pad note ranges (for "clear all pads on transport stop") ----
# Vel-0 note-on = black = off, independent of channel, so one encoding clears
# pads however they were lit. These ranges don't overlap the button notes above.
K25_PAD_MIN, K25_PAD_MAX = 0x00, 0x27    # 40 RGB pads (8x5)
MINI_PAD_MIN, MINI_PAD_MAX = 0x00, 0x3F  # 64 RGB pads (8x8)


def button_notes(tab_idx):
    """(key25_note, mini_note) for a 0-based tab index; None where a device can't show it."""
    def dev(track_base, scene_base, max_tabs):
        if tab_idx < 0 or tab_idx >= max_tabs:
            return None
        if tab_idx < 8:
            return track_base + tab_idx
        return scene_base + (tab_idx - 8)
    return (dev(K25_TRACK_BASE, K25_SCENE_BASE, K25_MAX),
            dev(MINI_TRACK_BASE, MINI_SCENE_BASE, MINI_MAX))


# ---- direct rtmidi LED output (kept open; re-open on failure) ----
class LedOut:
    def __init__(self, name_want):
        self.want = name_want
        self.out = None

    def ensure(self):
        if self.out is not None:
            return True
        try:
            o = rtmidi.MidiOut()
            for i in range(o.get_port_count()):
                if self.want in o.get_port_name(i):
                    o.open_port(i)
                    self.out = o
                    return True
        except Exception as e:
            log("LedOut(%s) open failed: %s" % (self.want, e))
        return False

    def send(self, note, vel, gap=None):
        if note is None:
            return True
        if not self.ensure():
            return False
        try:
            self.out.send_message([0x90, note, vel])
            time.sleep(SEND_GAP_S if gap is None else gap)
            return True
        except Exception as e:
            log("LedOut(%s) send failed: %s — reopening" % (self.want, e))
            self.reset()
            return False

    def reset(self):
        try:
            if self.out:
                self.out.close_port()
        except Exception:
            pass
        self.out = None


k25_led = LedOut("HST 3")   # Key25 Control interface (button + pad LEDs)
mini_led = LedOut("HST 2")  # mini if1 (faders/pads/button LEDs)


def set_btn(dev, note, on):
    dev.send(note, 1 if on else 0)


def send_at_start(on):
    """Set the at-start indicator (Scene 1 green) on both devices.

    Scene 1 = *_SCENE_BASE + 0: Key25 0x52, mini 0x70. Permanently free because
    tabs only ever occupy red track buttons (show runs <=8 songs)."""
    set_btn(k25_led, K25_SCENE_BASE, on)
    set_btn(mini_led, MINI_SCENE_BASE, on)


def clear_all_pads(gap=0.002):
    """Blast vel-0 to every RGB pad on both devices = clean slate.

    Used on transport stop (and at resync). Vel 0 is black regardless of the
    channel a pad was lit on, so `90 nn 00` clears pads however REAPER lit them."""
    for note in range(K25_PAD_MIN, K25_PAD_MAX + 1):
        k25_led.send(note, 0, gap=gap)
    for note in range(MINI_PAD_MIN, MINI_PAD_MAX + 1):
        mini_led.send(note, 0, gap=gap)


def resync(idx):
    """Clear every button on both devices, then light `idx`'s button."""
    # turn off all track + scene notes we might have lit
    for dev, tbase, sbase, tmax, smax in (
            (k25_led, K25_TRACK_BASE, K25_SCENE_BASE, 8, 5),
            (mini_led, MINI_TRACK_BASE, MINI_SCENE_BASE, 8, 8)):
        for i in range(tmax):
            dev.send(tbase + i, 0)
        for i in range(smax):
            dev.send(sbase + i, 0)
    nk25, nmini = button_notes(idx) if idx >= 0 else (None, None)
    set_btn(k25_led, nk25, True)
    set_btn(mini_led, nmini, True)
    clear_all_pads()   # clean pad slate too (nothing should be playing at resync)


# ---- reapy tab state (read-only) ----
def connect_or_wait():
    while True:
        try:
            reapy.connect()
            return
        except Exception as e:
            log("waiting for REAPER (%s)..." % e.__class__.__name__)
            time.sleep(2)


def active_name():
    """Name of the focused (current) project, or None if REAPER unreachable."""
    try:
        return RPR.GetProjectName(0, "", 2048)[1]
    except Exception as e:
        log("active-name query failed (%s) — reconnecting" % e.__class__.__name__)
        try:
            reapy.reconnect()
        except Exception:
            pass
        return None


def tab_names():
    """Full ordered list of open project names, or None if REAPER unreachable."""
    try:
        names = []
        i = 0
        while i < 512:
            p = reapy.Project(index=i)
            if not p._is_defined:
                break
            names.append(RPR.GetProjectName(p.id, "", 2048)[1])
            i += 1
        return names
    except Exception as e:
        log("tab enumerate failed (%s) — reconnecting" % e.__class__.__name__)
        try:
            reapy.reconnect()
        except Exception:
            pass
        return None


def main():
    connect_or_wait()
    log("starting; Key25 port=%s mini port=%s"
        % (k25_led.ensure(), mini_led.ensure()))

    last_idx = -1
    last_names = None
    next_reeum = 0.0
    last_at_start = None   # tracks the Scene-1 (at-start) light we last sent
    last_play_state = None # transport state last seen (0=stopped,1=playing,2=recording)
    stopped = [False]

    def stop(signum, frame):
        log("stopping — clearing all buttons")
        stopped[0] = True
        try:
            resync(-1)   # idx<0 -> clears everything
        except Exception:
            pass
        sys.exit(0)

    signal.signal(signal.SIGINT, stop)
    signal.signal(signal.SIGTERM, stop)

    while not stopped[0]:
        active = active_name()          # cheap: 1 RPC call per poll
        if active is None:
            time.sleep(POLL_S)
            continue
        now = time.time()
        # Full re-enumeration only when: first sight, the focused project is no
        # longer in our cached list (tab set changed), or on a slow cadence to
        # keep indices fresh. Otherwise we just diff the focused-tab change.
        need_reeum = (last_names is None or active not in last_names
                      or now >= next_reeum)
        if need_reeum:
            names = tab_names()
            if names is None:
                time.sleep(POLL_S)
                continue
            next_reeum = now + REENUM_EVERY_S
            idx = names.index(active) if active in names else -1
            set_changed = (last_names is None or names != last_names)
            last_names = names
            if set_changed:
                resync(idx)             # full clear + relight (no stale latches)
                last_at_start = False   # resync cleared Scene 1; the diff below re-asserts it
                if idx >= 0:
                    log("resync -> %d tabs, active tab %d %r" % (len(names), idx + 1, active))
                else:
                    log("resync -> %d tabs, none active — all dark" % len(names))
            last_idx = idx
        else:
            # Same tab set: just handle a focused-tab change (diff).
            idx = last_names.index(active)
            if idx != last_idx:
                ok25, omini = button_notes(last_idx)
                set_btn(k25_led, ok25, False)
                set_btn(mini_led, omini, False)
                time.sleep(SEND_GAP_S)
                nk25, nmini = button_notes(idx) if idx >= 0 else (None, None)
                set_btn(k25_led, nk25, True)
                set_btn(mini_led, nmini, True)
                if idx >= 0:
                    log("tab %d -> %r  (k25=%s mini=%s)"
                        % (idx + 1, active,
                           hex(nk25) if nk25 is not None else "-",
                           hex(nmini) if nmini is not None else "-"))
                last_idx = idx
        # At-start indicator (Scene 1 green): ON only while the focused song's edit
        # cursor sits at 1.1.00 (~0 s) — i.e. playback would launch from the top.
        # Off whenever the cursor is anywhere else. NOTE: GetCursorPosition() (edit
        # cursor), NOT GetPlayPosition() (transport playhead, which ignores a manual
        # cursor move while stopped).
        try:
            pos = RPR.GetCursorPosition()
            at_start = (pos < AT_START_EPS_S)
            if at_start != last_at_start:
                send_at_start(at_start)
                log("at-start %s  (pos=%.3fs)" % ("ON" if at_start else "OFF", pos))
                last_at_start = at_start
        except Exception as e:
            log("play-position query failed (%s) — reconnecting" % e.__class__.__name__)
            try:
                reapy.reconnect()
            except Exception:
                pass
        # Transport stop -> clear all pads (clean slate on any playing->stopped).
        try:
            state = RPR.GetPlayState()
        except Exception as e:
            log("play-state query failed (%s) — reconnecting" % e.__class__.__name__)
            try:
                reapy.reconnect()
            except Exception:
                pass
            state = None
        if state is not None:
            if last_play_state in (1, 2) and state == 0:
                clear_all_pads()
                log("transport stop -> cleared all pads")
            last_play_state = state
        time.sleep(POLL_S)


if __name__ == "__main__":
    main()
