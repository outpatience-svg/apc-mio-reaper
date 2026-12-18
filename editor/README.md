# APCKey25Editor — editor & display project

A **JUCE C++17** app that drives an AKAI APC's RGB lights over MIDI (MIDI-out
only), built as two things from the same source:

- **Editor app** (standalone) — author MIDI animations: a metronome / beat-scene
  editor plus per-pad LED colour control. You build patterns/scenes here.
- **Display app** (standalone + VST3) — plays those animations back as a monitor,
  working *without* the device plugged in (preview on any machine).

The `.jucer` defines the standalone GUI target; the display / VST3 variants are
built from the extra makefiles in `Builds/LinuxMakefile/` (`Makefile.display`,
`Makefile.vst3`, …). See `AGENTS.md` for full build + architecture notes.

> Full source layout, build notes and architectural facts live in
> [`AGENTS.md`](./AGENTS.md). This file adds how to run it on the tour rig.

## Build (Linux)
```sh
# deps: pkg-config, alsa, freetype2, fontconfig, libcurl, gtk+-x11-3.0, webkit2gtk-4.1|4.0
make -C Builds/LinuxMakefile CONFIG=Debug     # or CONFIG=Release
# output: Builds/LinuxMakefile/build/APCKey25Editor   (verbose: V=1)
```
JUCE modules are expected at `~/JUCE/modules`. To add/remove source files or
modules, edit `APCKey25Editor.jucer` in Projucer and regenerate the makefiles —
the Makefiles + `JuceLibraryCode/` are auto-generated.

## Using it behind the mio (for these two APCs)
The app has a **MIDI output device selector** ("Target Device") at the top of
the window. It enumerates available MIDI outputs and **auto-selects** the one
that looks like the target APC, but you can override it manually. This is what
makes the same binary work for *both* devices through the mio:

- **Key 25 mk2** — select the output that carries the Key25 Control interface
  (on this rig: `mioXM HST 3`). Pads, buttons and LEDs all light from there.
- **mini mk2** — select the output carrying the mini (on this rig: `mioXM HST 2`).

Pick the port that matches whichever APC you're programming; the LED/pad note
maps in `Source/APCProtocol.h` are per-device, and the auto-select + manual
dropdown cover both. The deployed tour build lives at `~/Desktop/APCKey25Editor`
(see `../CONTEXT.md`).

## Source layout (summary)
| File | Role |
|------|------|
| `Source/Main.cpp` | App entry point |
| `Source/MainComponent.{cpp,h}` | Top-level UI: MIDI device selector, metronome controls, transport |
| `Source/APCProtocol.h` | MIDI note numbers, LED behavior codes, color velocities, pattern/scene structs |
| `Source/APCLEDController.{cpp,h}` | Sends MIDI Note On messages for pad LEDs |
| `Source/DynamicBeatSceneEditor.{cpp,h}` | Grid beat editor (primary): selection, copy/paste, drag-move |
| `Source/MetronomePlayer.{cpp,h}` | Timer-driven playback, sends a Note On per step |

`Source/*.py` are ad-hoc dev-time code-modification scripts — not part of the build.
