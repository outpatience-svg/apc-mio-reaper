# APCKey25Editor

JUCE GUI app (C++17) for controlling an AKAI APC Key 25 via MIDI.

## Build

```sh
# requires: pkg-config, alsa, freetype2, fontconfig, libcurl, gtk+-x11-3.0, webkit2gtk-4.1|4.0
make -C Builds/LinuxMakefile CONFIG=Debug   # or CONFIG=Release
# output: Builds/LinuxMakefile/build/APCKey25Editor
# verbose: V=1
```

JUCE modules expected at `~/JUCE/modules`. To add/remove source files or modules, edit `APCKey25Editor.jucer` via Projucer, then regenerate makefiles — the `Makefile` is auto-generated and must not be edited directly.

## Source layout

| File | Role |
|---|---|
| `Main.cpp` | App entry point (`START_JUCE_APPLICATION`) |
| `MainComponent.cpp/h` | Top-level UI: MIDI device selector, metronome controls, playback transport |
| `APCProtocol.h` | MIDI note numbers, LED behavior codes, color velocities, `MetronomePattern`/`BeatScene` structs |
| `APCLEDController.cpp/h` | Sends MIDI Note On messages for pad LEDs |
| `DynamicBeatSceneEditor.cpp/h` | Grid-based beat editor with selection, copy/paste, drag-move |
| `SimpleBeatSceneEditor.cpp/h` | Simpler 4x8 beat grid (superseded by DynamicBeatSceneEditor?) |
| `MetronomeEditor.cpp/h` | Simpler metronome editor (not actively used; DynamicBeatSceneEditor is primary) |
| `MetronomePlayer.cpp/h` | Timer-driven playback, sends MIDI Note On per step |

`Source/*.py` are ad-hoc code-modification scripts used during development — not part of the build.

## Key architectural facts

- **MIDI out only** — no MIDI input handling beyond device enumeration.
- LED behavior is encoded in the MIDI channel (see `APCProtocol::LEDBehavior`). Color is the velocity value (see `APCProtocol::ColorVelocity`).
- Play (0x5B) and Record (0x5D) buttons do **not** have controllable LEDs despite what the PDF suggests.
- `MetronomePattern` uses binary serialization with magic `"APCM"` (v1). Methods: `toBinaryData()` / `fromBinaryData()`, plus `toMidiFile()` for MIDI file export.
- The `padColors` array (`juce::Array<juce::Colour>`) has exactly `APCProtocol::TOTAL_PADS` (40) elements — one per pad in the 5×8 grid.
- Steps per beat options: 1 (quarter), 2 (eighth), 3 (triplet), 4 (sixteenth). Default is `Steps_1`.
