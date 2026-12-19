# APC Key 25 mk2 + mini mk2 — RGB pad-light editor & display (no Ableton Live)

Use the RGB pads on the AKAI **APC Key 25 mk2** and **APC mini mk2** for
metronomes, step / backing-track animations, and cues — **without Ableton Live**.

The centerpiece is a native **editor app** that lets you author MIDI animations
directly on the pads (beat scenes, metronome patterns, per-pad colours). A
matching **display app** (standalone + VST3) plays those animations back as a
monitor, so you can preview them with the device unplugged.

The intended use case: a **headless Linux PC on old hardware** running as a
**plug-and-play metronome / multi-backing-track player** — power it up and your
APC just works.

> Optional extras (further down): routing both APCs through one iConnectivity
> mio over a single USB cable, and a REAPER red/green light controller for live
> shows. Neither is required to use the editor/display app.

## In action

Both devices, lighting up:

| APC Key 25 mk2 | APC mini mk2 |
|:--------------:|:------------:|
| ![](images/key25.jpg) | ![](images/mini.jpg) |

## The main pieces

### Editor app — make MIDI animations on the pads
`editor/` is a JUCE C++ app for authoring **animations that drive the pad LEDs**
— beat scenes and metronome patterns with per-pad colours — and playing them out
over MIDI to whichever APC you point it at. It covers both the Key 25 and the
mini through its auto-selecting **MIDI output ("Target Device")** dropdown, so
one app handles either (or both) hardware models.

- Beat-scene / metronome editor: grid selection, copy/paste, drag-move
- Per-pad LED colour control (the 128-step velocity→colour palette)
- Patterns serialize to a file and export as a MIDI file
- Builds as a standalone app — see [`editor/README.md`](./editor/README.md) and
  [`editor/AGENTS.md`](./editor/AGENTS.md)

### Display app — standalone + VST3 monitor
The same source also builds as a **display** variant (standalone and VST3) that
plays your animations back as a visual/audio monitor. Because it doesn't need the
physical device, you can preview an animation on any machine — or drop it in as a
VST3 inside a DAW. Built from the extra makefiles in
`editor/Builds/LinuxMakefile/` (`Makefile.display`, `Makefile.vst3`, …).

## Optional extras

### mio routing — both APCs on one USB cable
If you want to hang **both** APCs off a single iConnectivity **mio‑XM/XL** (one
USB cable to the PC), `mio/` provides:

- `setup.sh` — reproducibly configures the mio (USB-host pins + CC channel remaps
  + MultiMax) so there are no clashes and the layout is stable across reboots.
- `mioctl/` — the vendored CLI tool used to talk to the mio from Linux.

See [`mio/README.md`](./mio/README.md). Not needed if you plug the APC(s)
straight into the PC.

### REAPER red/green light controller
For live shows, `reaper/tablight.py` is a small read-only REAPER daemon (via
`reapy`) that lights both APCs' single-colour buttons from REAPER's state:

1. **Tab indicator** — track buttons **red** (tabs 1–8), scene buttons **green**
   (9+), following the focused tab on both APCs at once.
2. **At-start light** — Scene 1 (green) is ON only while the edit cursor sits at
   the top of the song, so you can confirm a track is ready to launch.
3. **Pad-clear-on-stop** — any transport stop wipes every RGB pad dark on both
   APCs: a clean slate after your "stop all clips" buttons or any other stop.

LEDs are sent with direct rtmidi to the mio output ports (REAPER's own send path
doesn't reach the mio from this kind of rig). See `reaper/` + [`CONTEXT.md`](./CONTEXT.md).

## Repo map
| Path | What it is |
|------|-----------|
| [`editor/`](./editor/) | **The editor & display app** (JUCE C++): pad MIDI-animation authoring, beat-scene/metronome editing, per-pad LED colour; builds standalone + VST3. Works for both APCs. |
| [`reaper/`](./reaper/) | *Optional* — REAPER red/green light-controller daemon (`tablight.py`) + boot scripts; `ccshift` knob proxy kept as a fallback. |
| [`mio/`](./mio/) | *Optional* — mio routing for both APCs on one cable: `setup.sh` + vendored `mioctl`. |
| [`CONTEXT.md`](./CONTEXT.md) | Detailed field runbook: how the rig was solved, failure patterns, load-bearing assumptions, REAPER MIDI map. |
| [`PROTOCOL.md`](./PROTOCOL.md) | Consolidated APC Key25 + mini wire protocol (LEDs, pad/button note maps, SysEx) with field observations. |
| [`pdfs/`](./pdfs/) | Reference docs: APC protocol + user guides, iConnectivity Common Sysex (the mio protocol). |

## Using an AI agent?
Much of this was built iteratively with a coding agent (OpenCode / Claude). The
agent does the work **on a machine you already have** — an old PC that *already
runs Linux* and has the APC connected over USB (directly, or through the mio).
You give it access to that box (e.g. SSH) plus the goal; it does **not** need to
find hardware or install an OS. Each prompt below is self‑contained: what's
already true → the task → how to confirm it worked. Fill in `<host>` and any
`<…>` placeholders before pasting.

- **Build the editor on my box** — "You have SSH access to my machine `<host>` (a
  Linux PC; an APC is already connected). Clone `outpatience-svg/apc-mio-reaper`
  there, install the JUCE build deps listed in `editor/AGENTS.md`, and build the
  editor app: `make -C editor/Builds/LinuxMakefile CONFIG=Release`. Stop and report
  any missing packages or compile errors instead of guessing."
- **Turn my box into a headless metronome player** — "On my Linux machine `<host>`
  (an old PC; the APC is connected and the display app is already built at
  `<path-to-binary>`), make it play my saved pattern `<pattern-file>` automatically
  at login with no GUI interaction. Keep CPU usage low for old hardware, make it
  survive reboots, and show me the autostart unit/file you created plus how to stop
  it."
- **Route both APCs through my mio** — "On my Linux machine `<host>` (Key 25 mk2 +
  mini mk2 are plugged into a mioXM's sockets 1 & 2), run `mio/setup.sh`, then prove
  it worked: paste the output of `mioctl usbhost --list` (expect pins on ports
  21/22/23) and confirm CC ch1→ch2 remaps are active on HST 1/2/5‑in + mini out."
- **Add a new pad animation** — "In `editor/`, add a new pattern to the beat-scene
  editor: [describe it, e.g. 'a 4/4 metronome with accented downbeats']. Model it on
  the existing editors in `editor/Source/`, save it as a pattern file and export it
  as a MIDI file. Show me the new files and exactly how to load the pattern."

## Requirements
- **Main app:** Linux (developed on MX / Debian 13), JUCE + the build deps listed
  in `editor/AGENTS.md`, and an APC Key 25 mk2 and/or mini mk2.
- *Optional mio extras:* an iConnectivity mio‑XM/XL, `python3` + `mido` (for `mioctl`).
- *Optional REAPER extra:* REAPER v7+, `python3` with `rtmidi` + `reapy`.
