# AKAI APC Key 25 mk2 / mini mk2 — Communication Protocols (readable)

Consolidated from the official Akai documentation, all read page-by-page visually and
cross-checked against the text extracts in `pfs_wg/pdf_text/`:

- `APC Key 25 mk2 - Communication Protocol - v1.1.pdf` (15 pp) → `pdf_text/key25_proto_v1.1.txt`
- `APC mini mk2 - Communication Protocol - v1.0.pdf` (16 pp) → `pdf_text/mini_proto_v1.0.txt`
- Key25 User Guide v1.2 (English pp 3–9 + appendix) → `pdf_text/key25_guide_v1.2_english.txt`
- mini User Guide v1.7 (English pp 3–16 + appendix) → `pdf_text/mini_guide_v1.7_english.txt`

Both devices are **dumb LED controllers**: the protocol contains *no* onboard beat-scene /
metronome playback at all. Any pad animation you see is driven by whatever host software
is sending note messages to them.

---

## 1. Brief glossary (identical in both PDFs)

- **Outbound** = PC Host → device.
- **Inbound** = device → PC Host.
- All byte values are HEX unless stated otherwise.

---

## 2. LED control via MIDI messages (both devices)

Pad and button LEDs are controlled by **3-byte Note On/Off messages**. The three bytes
determine three factors:

```
96 00 05   →  solidly light pad 1 red
│  │  └── byte 3: RGB color, encoded as velocity (pads) / on-off (buttons)
│  └───── byte 2: which pad/button to light
└───────── byte 1: note-on status = 0x90 + channel → LED *behavior* (brightness/pulse/blink)
```

- **Key 25 mk2**: LED messages go on **Port 1** ("Control").
- **mini mk2**: LED messages go on **Port 0**.
- You may control individual LEDs one at a time, or send **bulk** commands (see §6).

### 2.1 RGB LED behavior — the channel table (identical in both PDFs)

The MIDI channel of the note-on message selects the LED behavior:

| MIDI CH | Byte 1 | Function            |
|---------|--------|---------------------|
| 0       | `90`   | On, **10%** brightness  |
| 1       | `91`   | On, 25% brightness      |
| 2       | `92`   | On, 50% brightness      |
| 3       | `93`   | On, 65% brightness      |
| 4       | `94`   | On, 75% brightness      |
| 5       | `95`   | On, 90% brightness      |
| 6       | `96`   | On, **100%** brightness |
| 7       | `97`   | Pulsing 1/16 (clock-synced) |
| 8       | `98`   | Pulsing 1/8             |
| 9       | `99`   | Pulsing 1/4             |
| 10      | `9A`   | Pulsing 1/2             |
| 11      | `9B`   | Blinking 1/24           |
| 12      | `9C`   | Blinking 1/16           |
| 13      | `9D`   | Blinking 1/8            |
| 14      | `9E`   | Blinking 1/4            |
| 15      | `9F`   | Blinking 1/2            |

**Gotcha:** channel 0 is *not* "off" — it is **on at 10% brightness** (a dim version of
the color). A velocity of 0 picks the black palette entry, which is what actually turns a
pad off.

### 2.2 RGB LED color — the 128-entry velocity→color palette (both devices, identical)

Byte 3 selects from a fixed 128-color palette ("predetermined and cannot be changed").

| vel | color    | vel | color    | vel | color    | vel | color    |
|-----|----------|-----|----------|-----|----------|-----|----------|
| 0   | #000000  | 32  | #4CFFB7  | 64  | #033900  | 96  | #FF7F00  |
| 1   | #1E1E1E  | 33  | #00FF99  | 65  | #005735  | 97  | #B9B000  |
| 2   | #7F7F7F  | 34  | #005935  | 66  | #00547F  | 98  | #90FF00  |
| 3   | #FFFFFF  | 35  | #001912  | 67  | #0000FF  | 99  | #835D07  |
| 4   | #FF4C4C  | 36  | #4CC3FF  | 68  | #00454F  | 100 | #392b00  |
| 5   | #FF0000  | 37  | #00A9FF  | 69  | #2500CC  | 101 | #144C10  |
| 6   | #590000  | 38  | #004152  | 70  | #7F7F7F  | 102 | #0D5038  |
| 7   | #190000  | 39  | #001019  | 71  | #202020  | 103 | #15152A  |
| 8   | #FFBD6C  | 40  | #4C88FF  | 72  | #FF0000  | 104 | #16205A  |
| 9   | #FF5400  | 41  | #0055FF  | 73  | #BDFF2D  | 105 | #693C1C  |
| 10  | #591D00  | 42  | #001D59  | 74  | #AFED06  | 106 | #A8000A  |
| 11  | #271B00  | 43  | #000819  | 75  | #64FF09  | 107 | #DE513D  |
| 12  | #FFFF4C  | 44  | #4C4CFF  | 76  | #108B00  | 108 | #D86A1C  |
| 13  | #FFFF00  | 45  | #0000FF  | 77  | #00FF87  | 109 | #FFE126  |
| 14  | #595900  | 46  | #000059  | 78  | #00A9FF  | 110 | #9EE12F  |
| 15  | #191900  | 47  | #000019  | 79  | #002AFF  | 111 | #67B50F  |
| 16  | #88FF4C  | 48  | #874CFF  | 80  | #3F00FF  | 112 | #1E1E30  |
| 17  | #54FF00  | 49  | #5400FF  | 81  | #7A00FF  | 113 | #DCFF6B  |
| 18  | #1D5900  | 50  | #190064  | 82  | #B21A7D  | 114 | #80FFBD  |
| 19  | #142B00  | 51  | #0F0030  | 83  | #402100  | 115 | #9A99FF  |
| 20  | #4CFF4C  | 52  | #FF4CFF  | 84  | #FF4A00  | 116 | #8E66FF  |
| 21  | #00FF00  | 53  | #FF00FF  | 85  | #88E106  | 117 | #404040  |
| 22  | #005900  | 54  | #590059  | 86  | #72FF15  | 118 | #757575  |
| 23  | #001900  | 55  | #190019  | 87  | #00FF00  | 119 | #E0FFFF  |
| 24  | #4CFF5E  | 56  | #FF4C87  | 88  | #3BFF26  | 120 | #A00000  |
| 25  | #00FF19  | 57  | #FF0054  | 89  | #59FF71  | 121 | #350000  |
| 26  | #00590D  | 58  | #59001D  | 90  | #38FFCC  | 122 | #1AD000  |
| 27  | #001902  | 59  | #220013  | 91  | #5B8AFF  | 123 | #074200  |
| 28  | #4CFF88  | 60  | #FF1500  | 92  | #3151C6  | 124 | #B9B000  |
| 29  | #00FF55  | 61  | #993500  | 93  | #877FE9  | 125 | #3F3100  |
| 30  | #00591D  | 62  | #795100  | 94  | #D31DFF  | 126 | #B35F00  |
| 31  | #001F12  | 63  | #436400  | 95  | #FF005D  | 127 | #4B1502  |

Handy anchors: `0` = black (off), `1` = dim grey #1E1E1E, `3` = white, `5` = red,
`9` = orange, `13` = yellow, `21` = green, `45` = blue.

---

## 3. Pad / button note maps

Byte 2 of the LED message selects the target. Pads use the **RGB** message format above;
the small square buttons use the **single-LED** format (§4).

### 3.1 Key 25 mk2 (8 columns × 5 rows = 40 RGB pads)

Pads: notes **0x00–0x27**, RGB, Port 1. Per the PDF's pad-matrix diagram: the bottom
row is `0x00 0x01 … 0x07` and the top row is `0x20 … 0x27` — **8 pads across, 5 deep**.
Note 0 is the **bottom-left** pad; each row holds 8 pads, so
`note = row*8 + col` with row 0 = bottom row.

| Button | Note # | CH | LED color | Port |
|---|---|---|---|---|
| Track Button 1–8 | 0x40–0x47 | 0 | Red | 1 |
| Scene Launch 1–5 | 0x52–0x56 | 0 | Green | 1 |
| Stop All Clips | 0x51 | 0 | none | 1 |
| Play | 0x5B | 0 | (green in one table, "none" in the other) | 1 |
| Record | 0x5D | 0 | (red in one table, "none" in the other) | 1 |
| Shift | 0x62 | 0 | none | 1 |

### 3.2 mini mk2 (8×8 = 64 RGB pads)

Pads: notes **0x00–0x3F**, RGB, Port 0. `note = row*8 + col`.

| Button | Note # | CH | LED color | Port |
|---|---|---|---|---|
| Track Button 1–8 | 0x64–0x6B | 0 | Red | 0 |
| Scene Launch 1–8 | 0x70–0x77 | 0 | Green | 0 |
| Shift | 0x7A | 0 | none | 0 |

---

## 4. Single-LED buttons (both devices)

The small square buttons are single-color LEDs with their own message form:

```
90 <button> <vel>
│    │        └── 0x00 = off, 0x01 or 0x03–0x7F = on, 0x02 = blink
│    └─────────── button value (Key25: 0x40–0x5B range; mini: 0x64–0x77)
└──────────────── always 0x90 (MIDI ch 0 note-on). RGB blink/pulse channels do NOT apply.
```

Example (Key25, solid Track-1 red LED): `90 40 01`. Example (mini): `90 64 01`.

**Per the protocol table, off = velocity 0x00 on a note-on (`90 nn 00`).** (In practice
the pads also answer this — see Appendix B.)

---

## 5. SysEx: framing + messages

### 5.1 Generic frame (both devices)

```
F0 47 7F <model> <msgID> <lenMSB> <lenLSB> [data…] F7
         │ model ID: Key25 = 0x4E, mini = 0x4F
```

### 5.2 RGB Color Lighting (custom per-pad colors) — msg type `0x24`

Sets one or more pads to arbitrary RGB values (bypasses the fixed palette):

```
F0 47 7F <4E|4F> 24 <totalMSB> <totalLSB>
   <startPad 0x00–0x3F> <endPad 0x00–0x3F>
   <R MSB><R LSB> <G MSB><G LSB> <B MSB><B LSB>    ← 8 bytes per pad
   … repeat the 8-byte block for each additional pad color …
F7
```

### 5.3 MMC Device Enquiry (both devices)

Request: `F0 7E 00 06 01 F7`

Response (35 bytes):
`F0 7E <MIDI CH> 06 02 47 <4E|4F> 00 19 <Ver1..4> <DevID> <Serial1..4> <Mfg1..16> F7`

- bytes 10–13 = firmware version (major hi/lo, minor hi/lo)
- byte 15 = device ID; 16–19 = serial digits; 20–35 = manufacturing data

**This is how you compare the firmware versions of two units.**

### 5.4 Introduction message — msg type `0x60`

Sent by host software *before any other device-specific message* (except Device Enquiry):

```
F0 47 7F <4E|4F> 60 00 04 00 <appVerHi> <appVerLo> <bugfixLevel> F7
```

Device response — msg type `0x61` (17 bytes): echoes back the **current values of faders
#1–9**:

```
F0 47 7F <4E|4F> 61 00 04 <fader1> … <fader9> F7
```

---

## 6. LED bulk message formats

### 6.1 RGB matrix (Key25: 40 pads, mini: 64 pads)

Pad values are constant; channel and color vary per pad:

- **Key25**: `9X 00 XX` … `9X 27 XX` (40 messages, notes 0x00–0x27 in the order
  00,01,…,0E / 0F…1A / 1B…26 / 27)
- **mini**: `9X 00 XX` … `9X 3F XX` (64 messages, notes 0x00–0x3F)

### 6.2 Single-LED buttons

Button value and channel constant (`90 nn XX`):

- Key25: `90 40 XX` … `90 47 XX`, plus `90 51/52/53/54/55/56/5B XX`
- mini: `90 64 XX` … `90 6B XX`, plus `90 70…77 XX`

---

## 7. Inbound (device → host) control mapping

### 7.1 Key 25 mk2

| Control | MIDI value | CH | Port | Notes |
|---|---|---|---|---|
| Clip Launch pads 0–39 | notes 0x00–0x27 | varies (sets LED state) | 1 | numbered bottom-left → upper-right |
| Track Buttons 1–8 | notes 0x40–0x47 | 0 | 1 | |
| Scene Launch 1–5 | notes 0x52–0x56 | 0 | 1 | |
| Stop All Clips | note 0x51 | 0 | 1 | |
| Play / Record / Shift | 0x5B / 0x5D / 0x62 | 0 | 1 | shift = plain momentary note, no firmware remap |
| Keybed | notes 0x00–0x7F | 0 | 0 | full range via Oct Down/Up (buttons send **no** MIDI) |
| Sustain pedal | CC 0x40 (64) | 0 | 0 | ⚠️ clashes with ccshift-rewritten Knob 1 (see below) |
| Knob 1–8 | CC 0x30–0x37 (48–55) | 0 | 1 | **relative** values; ccshift rewrites to CC64–71 |

> **Known clash (ccshift):** the tour proxy shifts knobs CC48–55 → CC64–71.
> The sustain pedal natively sends CC64 (0x40) on ch0, and both arrive on the
> same REAPER input (Appendix A: all Key25 input merges into one subdevice).
> If a sustain pedal is used simultaneously with Knob 1, REAPER cannot
> distinguish them. Accepted: tour PC not used for sustain-pedal work.

### 7.2 mini mk2

| Control | MIDI value | CH | Port | Notes |
|---|---|---|---|---|
| Clip Launch pads 0–63 | notes 0x00–0x3F | mode-dependent | mode-dependent | **Session View**: Port 0, CH 00–0F; **Drum Mode**: Port 0, CH 9; **Note Mode**: Port 1, CH 0 |
| Track Buttons 1–8 | notes 0x64–0x6B | 0 | 0 | |
| Scene Launch 1–8 | notes 0x70–0x77 | 0 | 0 | |
| Shift | note 0x7A | 0 | 0 | |
| Fader 1–9 (ch + master) | CC 0x30–0x38 | 0 | 0 | **absolute** position of the fader |

### 7.3 mini mk2 pad modes (from the user guide v1.7)

- **Drum Mode** — enter: Shift + Scene Launch 6. The 8×8 matrix splits into 4×4
  quadrants aligned to a 16-slot Drum Rack, starting lower-left. Pads route Port 0 CH 9.
- **Note Mode** — enter: Shift + Scene Launch 7. Chromatic keyboard layout; scale root
  notes lit red, other scale notes amber; pressed pad's note/octave bright green, same
  note in other octaves light green. Pads route Port 1 CH 0.
- **Note Mode editor** — hold Shift + Scene Launch 7: rows 1–2 = root note
  (C…B / C♭…B♭); rows 4–5 cols 1–4 = row separation by 3rd/4th/5th/6th (+ Show/Hide
  non-scale notes); rows 6–7 = scale type (Chromatic, Major/Minor Melodic/Harmonic,
  Major/Minor Pentatonic, Lydian, Mixolydian, Aeolian, Locrian, Blues, Flamenco,
  Hungarian, Whole Tone — 16 types); row 8 = base octave OCT −2 … +5.
- Clip Stop buttons (Track Buttons) under Shift: Solo/Mute/Rec Arm/Select modes via
  Scene Launch 2–5; matrix scrolling via the right four Track Buttons.
- Faders under Shift: Volume/Pan/Send/Device modes via the left four Track Buttons.

(The Key25 guide has the same soft-key scheme: Shift + Scene Launch 2–5 = track
Solo/Mute/Rec Arm/Select; Shift + Track Buttons 5–8 = Knob CTRL Volume/Pan/Send/Device;
Shift + Track Buttons 1–4 = matrix scroll. Ableton-facing, but it confirms the physical
button roles.)

---

## 8. Key25 vs mini — differences at a glance

| | Key 25 mk2 | mini mk2 |
|---|---|---|
| Pads | 40 (8 across × 5 deep), notes 0x00–0x27 | 64 (8×8), notes 0x00–0x3F |
| LED message port | **Port 1** | **Port 0** |
| Track button notes | 0x40–0x47 | 0x64–0x6B |
| Scene buttons | 5 × 0x52–0x56 | 8 × 0x70–0x77 |
| Stop/Play/Rec | 0x51 / 0x5B / 0x5D | (not in LED table) |
| Shift note | 0x62 | 0x7A |
| Faders/knobs | 8 knobs, CC 0x30–0x37, **relative**, Port 1 | 9 faders, CC 0x30–0x38, **absolute**, Port 0 |
| Keybed/sustain | notes on Port 0 / sustain CC 0x40 Port 0 | — (no keybed) |
| SysEx model ID | 0x4E | 0x4F |
| Pad routing modes | fixed | Session/Drum/Note modes change port+channel |
| Behavior table + 128-color palette | **identical** | **identical** |

---

## Appendix A — USB/ALSA port correspondence (Key25 mk2, verified on this rig)

"Port 0 / Port 1" in the PDF map to these ALSA rawmidi subdevices (card 3 = Key25):

| PDF function | ALSA subdevice | REAPER Midi-Bridge name |
|---|---|---|
| ALL input (pads, buttons, knobs, arrows) + Port 1 output (button LEDs, pad LEDs) | `hw:3,0,1` "Control" | `Midi-Bridge:APC Key 25 mk2 Control (capture/playback)` |
| Port 0 / pads RGB (also works for all LED traffic) | `hw:3,0,2` "MIDI 3" | `Midi-Bridge:APC Key 25 mk2 MIDI 3` |

Rawmidi subdevices are **exclusive** — only one process can hold each at a time.
REAPER reaches the device through the ALSA *sequencer* (shared), which is why REAPER
works alongside other seq clients but not rawmidi holders.

## Appendix B — field observations (not in the PDFs)

- **Device echo:** the firmware mirrors output back onto its input endpoint, so sent
  messages (and playback traffic) reappear on the capture port. Hardware presses arrive
  at velocity 127; use that to filter echoes.
- **Pad off-encoding:** vel-0 note-on `96 nn 00` reliably darkens RGB pads. A plain
  `80 nn 00` note-off does *not* clear them (they latch until replaced). Button LEDs go
  dark on note-off; `90 nn 00` also works per the protocol table.
- **Color velocity gotcha:** vel 1 = #1E1E1E at 10% (via ch0) — a "dim residue", not off.
- **Introduction sysex** (`F0 47 7F 4E 60 00 04 …`) should be sent on open before any
  other device-specific message; the `0x61` response reports current fader values.
- **Device Enquiry** response carries firmware version + serial — use it to compare the
  two Key25 units (tour vs mx) if pad mapping ever disagrees between them.
- **Tour send path (behind the mioXM, verified 2026-12-17):** LED messages must go out as a DIRECT rawmidi/rtmidi write to the mio HST *output* port — Key25 → `mioXM HST 3`, mini → `mioXM HST 2`. REAPER's `SendMIDIMessageToHardware` (and reapy's `apc_send`) do NOT reach the mio from this rig (no data light, no LEDs — tried with both hex-string and raw-byte encodings). Both pad-RGB (`9X nn vel`) and single-LED-button (`90 note vel`) messages work via direct rtmidi; a vel-0 note-on clears a pad/button. The `tablight.py` daemon (see CONTEXT.md) uses exactly this path and reads the focused tab from REAPER via reapy (read-only).

## Appendix C — document quirks (verified page-by-page, 2026-12-13)

Traps for anyone parsing the PDFs or cross-checking this file:

- **Pad-matrix hex labels are rasterized.** In both protocols, p2's "Pad Matrix" is a
  photo of the device with note numbers overlaid — zero of them survive `pdftotext`
  (blank space under "Pad Matrix:"). Layout must be read visually: bottom-left = 0x00,
  row-major left→right then up. (Key25 rows of 8, mini rows of 8.)
- **Duplicate palette rows.** The 128-entry table spans two pages in 3 columns; Key25 p5
  repeats velocities 117–127 after listing them, and mini p5 restarts at 42 (duplicating
  the tail of p4's third column). A parser must dedupe by velocity. After dedup the two
  devices' palettes are identical.
- **Typos to normalize:** `00x4E` / `00x7F` (missing leading `0x`) appear in the Key25
  Generic SysEx, Device Enquiry response, and Introduction tables — real bytes 0x4E / 0x7F.
- **Internal contradiction (Key25):** p2's UI-buttons table gives Play a Green LED and
  Record a Red one; p15's Control Mapping says both are "None". The RGB-behavior table's
  "Port" column reads 0 in both docs even where p1 says Port 1 (Key25) — treat p1 as
  authoritative for the port.
- **Intro response has 9 fader values on both devices** — the Key25 has no faders at all
  (8 knobs only). Parse 9 bytes regardless.
- **Naming quirk:** the protocol calls the Key25 grid "5x8", the user guide calls it
  "8x5" — same thing: 8 columns × 5 rows ("The eight columns represent eight tracks while
  the five rows represent five scenes").
- **Non-text illustrations lost to extraction:** guides' circled callout numbers, the
  control-mapping photo arrows, and the mini Note-Mode pad-grid examples (pp14–16).
