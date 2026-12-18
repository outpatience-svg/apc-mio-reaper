# AKAI APC Key 25 mk2 + mini mk2 → REAPER, one cable via mioXM

Uses the RGB lights on the AKAI **APC Key 25** and **APC mini** *outside of
Ableton Live*. It provides an **editor app** to author MIDI animations, a
**display app** (standalone + VST3) that works as a monitor without plugging in
the device, integration with **mio‑XM/XL** MIDI interfaces, and a simple REAPER
integration for the red/green lights.

Everything needed to run both APCs over a single USB cable through an
iConnectivity mio — the editor/display app, the REAPER light-controller daemon,
and the exact mio routing that makes it clash-free and reboot-stable.

## In action

Both devices, lighting up through the mio:

| APC Key 25 mk2 | APC mini mk2 |
|:--------------:|:------------:|
| ![](images/key25.jpg) | ![](images/mini.jpg) |

```
Key25 mk2 ─USB─> mioXM socket 1 ─┐
                                 ├─USB─> PC (ALSA "mioXM") ─> PipeWire/JACK ─> REAPER
mini  mk2 ─USB─> mioXM socket 2 ─┘                                   │
                                                                     v
                                              tablight.py daemon: reads focused tab via reapy,
                                              lights APC track/scene buttons + pads via direct rtmidi
```

## Repo map
| Path | What it is |
|------|-----------|
| [`editor/`](./editor/) | **APCKey25Editor** — the JUCE C++ editor & display app (metronome/beat-scene editor + per-pad LED colour). Works for both APCs via its MIDI-output "Target Device" selector. |
| [`reaper/`](./reaper/) | **REAPER integration** — `tablight.py` daemon (the light controller) + boot/autostart scripts, and the (retired) `ccshift` knob proxy kept as a fallback. |
| [`mio/`](./mio/) | **mio routing for these two APCs** — `setup.sh` (reproducible pins + remaps + MultiMax) and the vendored `mioctl` CLI tool. |
| [`CONTEXT.md`](./CONTEXT.md) | The full tour runbook: how it was solved, failure patterns, load-bearing assumptions, REAPER MIDI map. |
| [`PROTOCOL.md`](./PROTOCOL.md) | Consolidated APC Key25 + mini wire protocol (LEDs, pad/button note maps, SysEx) with field observations. |
| [`pdfs/`](./pdfs/) | Reference docs for these two devices: APC protocol + user guides, iConnectivity Common Sysex (the mio protocol). |

## The three indicators (`reaper/tablight.py`)
A small read-only REAPER daemon (via `reapy`) that lights both APCs. LEDs are
sent with **direct rtmidi** writes to the mio HST output ports (Key25 → `HST 3`,
mini → `HST 2`) — *not* through REAPER, whose hardware-send path doesn't reach
the mio from this rig.

1. **Tab indicator** — track buttons **red** for tabs 1–8, scene buttons
   **green** for tabs 9+, on *both* APCs at once, following the focused
   REAPER project tab (lights-only; no press-to-switch).
2. **At-start light** — Scene 1 (green) is ON only while the focused song's
   edit cursor sits at 1.1.00 (~0 s), so you can confirm a track is ready to
   launch. Stays on through play-from-start.
3. **Pad-clear-on-stop** — on *any* transport stop (playing → stopped) every
   RGB pad on both APCs is wiped dark: a clean slate after your "stop all
   clips" buttons or any other stop.

## Quick start (deploying to a rig like tour)
1. **Route the mio once** — plug both APCs into sockets 1 & 2, then
   `mio/setup.sh` and power-cycle the mio + reboot the PC. (Or load the saved
   preset slot 3.) See [`mio/README.md`](./mio/README.md).
2. **Build the editor** (optional) — see [`editor/README.md`](./editor/README.md).
3. **Install the REAPER integration** — put `reaper/tablight.py` +
   `reaper/start-tablight.sh` where `tablight.desktop` points, and the same for
   `start-reaper.sh` / `reaper.desktop`, then drop both `.desktop` files into
   `~/.config/autostart/`. Adjust the hardcoded paths (they assume the tour
   layout: `/home/tour/opencode/…`, REAPER at `/opt/REAPER/reaper`).
4. **Boot** — autostart runs `reaper.desktop` (mio preset + REAPER) then
   `tablight.desktop` (daemon). On a cold boot REAPER may pop a benign
   "broken pipe" MIDI dialog while the bus-powered mio re-enumerates; dismiss
   it and the daemon starts on its own.

See [`CONTEXT.md`](./CONTEXT.md) for the complete, hard-won details.

## Requirements
- Linux (developed/verified on MX / Debian 13), REAPER v7.86+, a mioXM running
  recent firmware, both APCs.
- `python3` with `rtmidi` + `reapy` (REAPER's Python plugin) for the daemon;
  `mido` for `mioctl`.
