# Job: APC Key 25 mk2 + APC mini mk2 in REAPER on tour — one USB cable via mioXM, no CC clashes

Status snapshot: **2026-12-17 late** (mx, kapour). Tour reachable at `tour@192.168.205.205` (LAN) or `tour@10.1.1.8` (WireGuard), pw 8497, mx key installed (BatchMode OK).

## SOLVED — verified working end-to-end, now PINNED + persistence-tested
Both APCs hang off the **iConnectivity mioXM** USB-MIDI router; one USB cable from mio to PC. User (at the rig, REAPER as ground truth): **"the faders are on channel 2, everything is working currently"** — Key25 keys + Control (knobs/pads/LEDs) alive through the mio, mini faders arriving ch2, pads/buttons ch1, no CC clash. Auto-allocation proved unstable late Dec 17 (mini drifted HST 2→HST 5 across one full power cycle; Key25 once enumerated only 3 of 4 interfaces), so the design now uses **USB-host reservations to pin each key interface** — pins + full remap set verified working and surviving full cold boots.

```
Key25 mk2 ─USB─> mioXM physical socket 1 ─┐
                                          ├─USB─> PC (ALSA card "mioXM")
mini mk2  ─USB─> mioXM physical socket 2 ─┘        │
                                                   v
                      PipeWire Midi-Bridge (alsa seq) -> JACK links -> REAPER
```

### The working configuration (flash slot 3 = "both akais ch2 remap", auto-loaded at boot)
- **PINS (the stability fix): three USB-host reservations** pin each key interface to a fixed virtual port — this is what makes the layout deterministic across reboots:
  | internal out port | pinned device iface | lands on |
  |---|---|---|
  | 21 | Key25 `[09e8:004e]` port 1 (keybed) | HST 1 |
  | 22 | mini `[09e8:004f]` port 1 (faders/pads) | HST 2 |
  | 23 | Key25 `[09e8:004e]` port 2 (Control knobs/pads/LEDs) | HST 3 |
  Syntax: `mioctl usbhost --reserve <physSocket>:<internalOutPort> --portnum N` (e.g. `--reserve 1:21 --portnum 1`). Key25 is on **physical socket 1**, mini on **socket 2**. Verify with `usbhost --list`.
- **Remaps (the clash fix): `CONTROL_CHANGE ch1→ch2` on the set** — HST 1 in (9), HST 2 in (10), HST 5 in (13, drift-fallback), and mini port out (22). The remap that MATTERS for faders is the one on the mini's actual input port (HST 2 in now, thanks to the pin). A single in-port remap on the fader's port was NOT enough earlier (see below); keep the set.
- **MultiMax (0x23, GLOBAL) = 8.** Required — at 1 the Key25 loses its Control interface (keys-only). Confirmed working with BOTH devices behind the mio; verified =8 after every power event since.
- **Boot safety:** `start-reaper.sh` runs `mioctl load 3` (15×2 s retry loop) on every PC boot before REAPER starts, so the working preset is active even if the mio boots into another preset. Pins + MultiMax are GLOBAL and survive the load (and cold boots — verified).

### What finally made it work (the decisive diff)
- Last failed state: mini **PINNED** to HST 2, remap **only on HST 2 in**, Key25 on mio → faders ch0, through multiple mio+PC reboots.
- Fix = restore mem2's full remap set (HST 1 in + HST 2 in + port 22 out) + release the mini's pin + plain PC reboot (both APCs left on the mio). Faders → ch2 immediately.
- This **refutes** "Key25 behind the mio breaks the remap" — it works with both devices on the mio.
- **RESOLVED late Dec 17 — pins DO work with the full remap set.** After a full power cycle the mini auto-drifted HST 2→HST 5 (faders back to ch1) and the Key25 once enumerated only 3 of 4 interfaces (Control gone). Re-pinning all three key interfaces (table above) + keeping the full remap set → faders ch2, Control alive, layout deterministic. **Pin + full remap set = proven.** The Dec 16 failures were the *incomplete* single-port remap set, not the pins.

### History: when ch2 was first proven (recovered from OpenCode session DB, 2026-12-15)
- ~19:59–20:02: first mio remap attempts; saved as mem2 "Key25 CC ch1->ch2" (remap on HST 1 in).
- 21:50: remap added for the mini (HST 2 in); Key25 was **direct to PC** at this point.
- 22:16–22:17: output-side remap set on port 22; mini found on HST 1 (if1) + HST 2 (if2); after releasing the stale CASIO [07cf:6803] reservation from HST 1, **user confirmed faders arriving ch2**. Re-saved as mem2 "mini CC ch1->ch2".
- Dec 16: single-cable work with USB-host pins → remap stopped applying; ~6 mio+PC reboot cycles testing MultiMax / reservations / port placement all failed while the mini was pinned. (The Dec 16 "verified end-to-end" claim in an earlier doc revision was premature — captures showed ch0.)
- Dec 17: mem2 state restored (no pins) + plain PC reboot → working again, now with the Key25 behind the mio too.
- **Dec 17 late:** full power cycle → mini auto-drifted to HST 5 (faders ch1 again; added a remap on HST 5 in as fallback), and one boot the Key25 enumerated only 3 of 4 interfaces (Control vanished, keys + faders fine). Pinned all three key ifaces (K25 p1→HST1, mini p1→HST2, K25 p2→HST3); after reboot: Key25 back to 4/4, pins survived cold boot, remaps loaded from slot 3, MultiMax=8. User: "it's working currently" — persistence across reboots now expected.

### Verified virtual-port map (2026-12-17 late, both devices on mio, MultiMax=8, PINNED) — user's REAPER view + output-port device scan
| mio virtual port | Carries | Arrives at REAPER as |
|---|---|---|
| **HST 1** (pinned) | Key25 if1 — keybed (notes ch0, vel ~91) | notes ch1 |
| **HST 2** (pinned) | mini if1 — faders CC48–56 abs, pads, LEDs out | **faders CC ch2** (remap on HST 2 in), pads/buttons notes ch1 |
| **HST 3** (pinned) | Key25 if2 — Control (knobs CC48–55 rel, pads+buttons vel 127, LEDs out) | knobs/pads/notes ch1 (NO remap here — knobs stay free for filter sweeps) |
| HST 4–8 | Key25 if3/if4 + mini if2 aux auto-allocate (no traffic observed; one of the four was missing on one boot — see failure patterns) | — |

> Allocation ground truth: scan the **output** ports' device info — `getPortInfo(p, 0x27/0x2a/0x2b)` (uid=attached flag, vid/pid of device; input-side ports reject these IDs with PARAM_ID). With pins, port names also read "APC … port N". The REAPER input where a given control appears is still the ultimate ground truth.
> ⚠️ mido/rtmidi captures that open all 8 HST ports **churn the mio's USB device numbering** (user: "your captures keep breaking the usb device numbers") — prefer REAPER + user observation; if a capture is unavoidable, keep it short and single-port.

### mio flash state
- **slot 3 = "both akais ch2 remap" — THE working config.** Remaps CC ch1→ch2 on HST 1 in + HST 2 in + HST 5 in (drift fallback) + mini port out (22). Auto-loaded at boot by `start-reaper.sh`. Manual: `mioctl load 3`.
- slot 2 = "mini CC ch1->ch2" — the Dec 15 proven state (triple remap set; kept as backup).
- slot 4 = "k25pin minifree" — old test state, ignore.
- **Pins + MultiMax are GLOBAL** (persist across preset loads AND cold boots — verified Dec 17 late: all 3 pins intact after full power cycle). After any power event verify: `usbhost --list` (expect exactly 3: ports 21/22/23) + `mm.py` (MultiMax=8 expected) + `usbhost --connected` (Key25 must show **4** input ports). If clobbered: re-set pins (table above), set 0x23=8 (library call below), `load 3`.
- Stale CASIO [07cf:6803] reservation (used to sit on HST 1): released; keep it gone.

### mioctl gotchas (learned the hard way)
- `usbhost --reserve <physSocket>:<internalOutPort> --portnum N` — physical mio socket (1–8, from `usbhost --connected` numbering) + internal OUT port (21–28) + which device interface (1-based). `--release <internalOutPort>` (e.g. 22). Only **output-side** ports accept a reservation. `--portnum` is read as `[0]` so one device:portnum per invocation.
- **Reservations are GLOBAL, not per-preset** — loading a preset does not clear them; they also survive full cold boots (verified Dec 17 late). A pin is honored at the device's USB attach — other devices can still take unreserved ports in any order, so pin every interface you care about.
- **Channel remaps latch at device enumeration** — setting a port remap while the device is attached does NOT change live traffic (tested Dec 17 late: set HST 5 in remap, faders stayed ch1 until power cycle). Plan changes to land across a reboot.
- `remap --set NONE` still requires `--channel from:to`; one port per invocation. `--channel` is **1-based** (index 0 rejected ARG_VAL). REAPER's display is also 1-based: mio ch1 (MIDI ch0) = REAPER "Chan 1"; target mio ch2 = REAPER "Chan 2".
- Preset names ~24-char limit (longer → `PARAM_VAL`).
- **Internal port numbers:** DIN1–4 in = 1–4; **HST N in = 8+N** (HST1=9 … HST8=16); PresetSel=17, RSV1–3=18–20; **HST N out = 20+N** (HST1=21 … HST8=28).
- PortRoute (info 0x07) copies go to physical outputs only — a route from an input to another HST's output does NOT make the traffic appear on that HST's PC-facing capture (tested Dec 17: nothing arrived). Each PC substream "mioXM HST N" is its own input port's tap (+ echoes of what you send out that port).
- USB-host controller params aren't in the CLI; use the library:
```python
import importlib.util, importlib.machinery
loader = importlib.machinery.SourceFileLoader("mioctl", "/home/tour/opencode/mioctl/src/mioctl")
spec = importlib.util.spec_from_loader("mioctl", loader)
m = importlib.util.module_from_spec(spec); loader.exec_module(m)   # SourceFileLoader needed: file has no .py ext
mio = m.mioX(); mio.connect("mioX")
v = mio.getUsbInfo(1, 0x23, fmt="o")    # MultiMax (GLOBAL — the n arg is cosmetic for this ID)
# SET: arg1=makearg((0x4,0x03,0x03,0x04,0x04,0x01,0x08,n)); iarg=makearg(bytes([infoid,val]))
#      arg2=makearg(bytes([0x3,0x1])+iarg); mio.call(m.cmdFl.SET, m.cmdId.PHYSPORT, [arg1,arg2])
```
- `mioctl device --reboot` = power-cycle the mio (also power-cycles both APCs — bus-powered off it). **The PC must be rebooted too** after a mio power-cycle. (A plain PC reboot also power-cycles the mio if it's bus-powered from the PC — that's all the Dec 17 fix needed.)

## Tour PC / audio
- Debian 13 trixie, Pentium E2200 2×2.2 GHz, 2 GB RAM. REAPER v7.86 `/opt/REAPER/reaper`, config `~/.config/REAPER/`.
- **PipeWire quantum forced to 512** in `~/.config/pipewire/pipewire.conf.d/10-quantum.conf` (`default.clock.force-quantum = 512`). Was 128 → Surge XT screech (underrun burst, not a crash) on first play. ~11 ms is live-safe and still fine for stage monitoring.
- Audio: REAPER ↔ Behringer UMC202HD via PipeWire-JACK (auto-linked by wireplumber). `reaper.ini` `vstpath=~/.vst;~/.vst3`.
- **Surge XT 1.3.4** installed (`/usr/lib/vst3/Surge XT.vst3`, symlinked into `~/.vst3/`). Runs ~10% of one core on simple patches — square/saw/dirty-bass territory is cheap DSP; keep patches to 1–2 oscs, cap polyphony ~16.
- **APCKey25Editor** (with Target Device selector Auto/Key25/mini for router use) deployed at `~/Desktop/APCKey25Editor` (unstripped debug build, 102 MB — fine).
- `start-reaper.sh`: on boot → mio `load 3` retry loop → Key25 unbind/bind **no-op** (Key25 is on the mio now, grep finds nothing on PC USB; harmless, leave it) → launch REAPER.

## ⚠️ Load-bearing assumptions (if any breaks, the system degrades silently)
| # | Assumption | Evidence | If wrong → |
|---|-----------|----------|------------|
| T1 | **mio MultiMax (0x23, GLOBAL) = 8 is required** — at 1 the Key25 loses its Control interface (keys-only). | Dec 17: with =8 both devices on mio, keys + control alive (user-confirmed); earlier =1 states showed dead Control. | Symptom: keys fine, knobs/pads/LEDs dead through mio. Fix: set 0x23=8 (library call above), verify, `load 3` to re-sync preset. |
| T2 | REAPER's global MIDI map matches on (channel, CC#) only — device field ignored. | Proven empirically 2026-12-15. | Verify after any REAPER update. |
| T3 | Key25 knobs = ch0 CC48–55 relative; mini faders = ch0 CC48–56 absolute; neither firmware has a channel setting. | Protocol PDFs + rig. | Firmware update shifting range/channel → remap misses, clash returns silently. |
| T4 | **Pins hold:** the three reservations (K25 p1→HST1, mini p1→HST2, K25 p2→HST3) keep the layout deterministic; the quad remap set covers HST 1/2 in (+ HST 5 in fallback). Pins are GLOBAL, survive preset loads and cold boots. | Dec 17 late: un-pinned auto-allocation drifted (mini HST 2→HST 5 across one power cycle); after pinning, layout identical across 3+ reboots incl. full power cycles; `usbhost --list` intact every time. | If a pin is lost/clobbered, the device silently auto-allocates and faders may revert to ch1 (clash) or knobs may land on a remapped port (knobs move volumes). Check `usbhost --list` (expect exactly 21/22/23); re-set with the syntax in gotchas. Physical socket swaps are fine — pins bind device→virtual port, not cable position. |
| T5 | REAPER auto-repairs its JACK MIDI links at startup from its own config. | Observed multiple times (post-reboot) 2026-12-16/17. | If a link is missing after boot: `pw-link "Midi-Bridge:mioXM HST N (capture)" "REAPER:MIDI Input M"`. |

## Witness / test scripts (re-scp after every reboot — /tmp is tmpfs)
```python
# /tmp/opencode/sweep.py — listen on all 8 HST inputs, 30–45s, user plays everything
import mido, threading, time
msgs = {}; lock = threading.Lock()
def make_cb(name):
    def cb(msg):
        with lock: msgs.setdefault(name, []).append((time.time()-t0, str(msg)))
    return cb
t0 = time.time(); inputs = []
for i in range(1, 9):
    name = "mioXM:mioXM HST %d 28:%d" % (i, 3+i)   # re-list mido.get_input_names() first — client num changes
    try: inputs.append(mido.open_input(name=name, callback=make_cb("HST %d" % i)))
    except Exception as e: print("[open] %s: %s" % (name, e))
time.sleep(45)   # wiggle.py = same but 30s + prints per-port channel histogram for fader tests
# ... print per-port message counts by type (note_on/control_change/...) + samples
```
- rtmidi port names are `mioXM:mioXM HST N 28:x` — **the "28" client number can change after reboots**; always re-list with `mido.get_input_names()` before hardcoding. This mido build has no `.read()`; use `callback=`.
- LED test: `note_on ch0 note=0x10 vel=64` to an output port = bright pad (row 2); `vel=0` reliably darkens RGB pads (`80 nn 00` does NOT).
- Hardware presses arrive velocity 127; device echo mirrors sent traffic back onto capture (filter by vel).
- Fader channel check: `wiggle.py` prints `channels seen: {'0': N}` per port — ch1 shows as `channel=0`, a working remap shows `channel=1`.

## REAPER global MIDI map — `~/.config/REAPER/reaper-kb.ini` (tour)
- **Loads at REAPER startup ONLY.** Any change: `pkill -x reaper; sleep 5; setsid ~/opencode/start-reaper.sh >/dev/null 2>&1 < /dev/null &` (~20–30 s bounce).
- Format: field1 = status byte (176=CC ch1, 144=note ch1); B=(high<<7)|cc; high bytes are creation-time artifacts, ignored in matching (T2).
- Volume lines: `KEY 176 <(high<<7)|cc> <12+8N> 0` (master=12, t1=20 … t8=76). Note lines: `KEY 144 <(127<<7)|note> <actionID> 0`.
- **Faders are ch2** (hardware remap live Dec 17) and the map matches: verified 2026-12-17 — all 9 fader volume lines are **177** (CC ch2): master CC56 + tracks 1–8 CC48–55; zero 176 lines left. Key25 knobs stay free on ch1 for filter-sweep mapping (add `KEY 176 …` lines there later).
- A temp proof line (`KEY 176 1216 40861 0`, CC64→next tab) was removed 2026-12-16 — confirm it's still gone before relying on the map.

## APC light controller — tab indicator + at-start light + pad-clear-on-stop (ADDED 2026-12-17 late)

**What:** both APCs' single-color **track buttons (RED)** + **scene buttons (GREEN)** light to show which REAPER project tab is focused. Tab N → button N: tabs 1–8 = track (red), tabs 9+ = scene (green); both devices lit together. Lights-only (no press→tab — the old bidirectional controller is retired). Verified live 2026-12-17: follows tab switches from any source, old button turns off, clean state, ~0.5 s response. **Plus an at-start safety light:** Scene 1 (green) shows whether the focused song's edit cursor is sitting at its start (1.1.00), so you can confirm a track is ready to launch before hitting play. **Plus pad-clear-on-stop:** whenever transport goes playing→stopped, every RGB pad on both APCs is wiped dark — a clean slate after your "stop all clips" buttons (or any other stop).

**How it works (`tablight.py`, external daemon):**
- **Tab state = reapy RPC, READ-ONLY**, one well-behaved persistent client. Steady-state is 3 cheap calls/poll every 0.5 s — `GetProjectName(0)` (focused tab) + `GetCursorPosition()` (at-start) + `GetPlayState()` (stop detection); full tab re-enumeration only every 15 s or when the focused project leaves the cached list (tab set changed). Kept deliberately low-rate — see wedge note below.
- **LEDs = DIRECT rtmidi writes to the mio HST output ports** (NOT through REAPER): Key25 → `mioXM HST 3` (Control iface), mini → `mioXM HST 2` (if1).
- Bytes (single-LED buttons, always ch0): `90 <note> <vel>`, vel 0=off / 1=solid / 2=blink. Key25 track 0x40–0x47 + scene 0x52–0x56; mini track 0x64–0x6B + scene 0x70–0x77 (PROTOCOL.md §3/§4).
- **Startup = full resync** (clear every button on both devices, then light the focused tab) so no stale latches survive a restart; re-resyncs whenever the tab *set* changes.
- **At-start indicator (ADDED 2026-12-17): Scene 1 green = focused song's edit cursor is at 1.1.00** (~0 s). ON only while the cursor sits at the top; OFF whenever it's anywhere else — including a manual cursor move while stopped (verified live: cursor start→8s→0 toggled the light off then on, ~1 s response). Read via reapy **`GetCursorPosition()`** (the edit cursor) — **NOT `GetPlayPosition()`** (transport playhead), which stays at 0 and ignores a manual cursor move while stopped (that mismatch cost one test cycle). Adds a 2nd cheap call/poll (`GetCursorPosition()`); still well within wedge-safe rate. Scene 1 is permanently free because the show runs ≤8 songs, so tabs only ever occupy red track buttons.
- **Pad-clear-on-stop (ADDED 2026-12-17): transport stop wipes every RGB pad on both APCs.** The daemon polls `GetPlayState()` and, on a playing→stopped transition (state 1/2 → 0), blasts a vel-0 note-on to every pad note — Key25 `0x00–0x27` (40) + mini `0x00–0x3F` (64). Vel-0 = black = off **regardless of the channel a pad was lit on**, so one encoding clears pads however REAPER lit them. Trigger is "any transport stop" (the user's two "stop all clips" buttons, spacebar, or a song reaching its end) — chosen over matching specific button MIDI for simplicity + robustness. Also runs in `resync()` so startup is a clean pad slate too. Independent of the tab/at-start lights (pad note ranges don't overlap button notes). Verified live 2026-12-17: sentinel pads lit, brief play→stop → all pads dark on both (~0.7 s after stop).

**Files / boot chain:** `/home/tour/opencode/reap/tablight.py` (daemon — runs on **system python3**, which has rtmidi; reapy is pulled from the reap venv via sys.path) · `/home/tour/opencode/start-tablight.sh` (waits for a full reapy RPC round-trip, then runs the daemon under a restart loop → `/tmp/opencode/tablight.log`) · `~/.config/autostart/tablight.desktop` (starts it at login alongside `reaper.desktop`). Source copies in this repo: `tablight.py`, `start-tablight.sh`.

**Cold boot (verified 2026-12-17):** both autostart entries fire on their own after login — `reaper.desktop` then `tablight.desktop`; nothing is started by hand. Known **benign** hiccup: REAPER can pop an **"errno 32 broken pipe"** MIDI dialog during cold-boot enumeration (the bus-powered mio re-enumerates just as REAPER opens its handles). While that modal is up, REAPER's main thread is blocked → reapy RPC hangs → the launcher's "wait for a full round-trip" guard correctly holds off. **Just dismiss the dialog** — the daemon auto-starts the moment REAPER is responsive and follows tabs on its own afterward (log shows one clean `resync -> N tabs, active tab X`). No other action needed.

**⚠️ Send-path gotcha (cost real time):** REAPER's `SendMIDIMessageToHardware` / reapy `apc_send` do **NOT** reach the mio — no data light, no LEDs, for both hex-string and raw-byte encodings. Direct rtmidi to the HST output port works immediately (verified: pads + track + scene on both devices). So ALL LED output bypasses REAPER; REAPER is used only to *read* the focused tab.

**⚠️ reapy wedge caution:** ad-hoc reapy connect/disconnect + sends were observed to disable REAPER's MIDI (the "wedge factory" above). The daemon minimizes this: single persistent read-only client, low call rate, reconnect-on-error. If REAPER MIDI dies mid-show → reboot (or bounce REAPER); the daemon auto-resyncs when reapy returns.

**Retired:** `apc_tabd2.py` (Key25-only bidirectional controller — tab→cumulative red track LEDs + pads-metronome + knob→volume + arrows + press→tab) is **disabled** (`~/.config/autostart/tabd.desktop.off`) and superseded by `tablight.py`. It also used the broken REAPER send path and matched ports by ALSA short-name `"0,1"` (invalid behind the mio). v1 `apc_tabd.py` + `key25bridge` (direct rawmidi `hw:3,0,1`) predate the mio. Keep both as reference only.

## Failure patterns & rules of thumb
- **reapy wedge factory:** any client that times out / dies mid-call leaves BrokenPipe in REAPER's accept loop → zombie listener on 2307, no banner, "Can't reach distant API" local fallback. UI can look completely normal while MIDI input + RPC are dead. Reboot or REAPER restart clears it. **Rule: after a REAPER restart let a well-behaved client be the first.**
- **Key25 USB is flaky** (3+ drops 12-15; input endpoint can die with output alive — pads still animate). Reboot clears it. User reboots tour themselves mid-session ("No route to host" windows are expected).
  - **Variant seen Dec 17 late: partial enumeration** — after a power cycle the Key25 came up with only **3 of its 4 interfaces** (`usbhost --connected` still reports the device's nominal "Input ports: 4", so you must cross-check against the output-port device scan: count `uid≠0` on ports 21–28 — expect four for Key25 + two for mini). Symptom: keys fine, faders fine, **Control (knobs/pads/LEDs) simply gone**. Cure: plain PC reboot (re-enumerates everything); it has not recurred since.
- REAPER on tour dies silently at times too (no segfault trace); just restart via `~/opencode/start-reaper.sh`.
- **Reboot is the standard recovery for interfered-with USB audio** — when udev/unbind/bind/PipeWire juggling leaves a device in a weird state, don't debug it at the rig; reboot.
- **PC must be rebooted after a mio power-cycle** (USB comes back in a state the OS dislikes otherwise). A plain PC reboot also power-cycles a bus-powered mio — use that when possible (it's all the Dec 17 fix needed).
- **AKAI devices (Key25/mini) in a weird state need a power cycle to be reassigned their old device numbers.**
- **PipeWire restarts kill all links and can leave REAPER's ports stale** — bounce REAPER too, then verify `pw-link -l`.
- `/tmp` is wiped on every tour reboot — re-scp witness scripts after each boot.

## Shell gotchas (ssh into tour)
- `pkill -f start-ccshift` kills its own ssh shell — use the `[s]tart-ccshift` bracket trick, and split kill/restart into separate ssh calls.
- Backgrounded `setsid … &` keeps the ssh pipe open → expect a timeout; output is still valid.
- tour sudo pw 8497.

## Historical: ccshift JACK proxy (REMOVED 2026-12-16 — kept for reference)
The pre-mio solution: Key25 direct to PC, `ccshift` JACK client rewrote ch0 CC48–55→CC64–71 between `Key25 Control (capture)` and REAPER. Superseded by the mio hardware remap; binary/source/wrapper/autostart all removed from tour. Source kept in this repo (`ccshift.c`). **Fallback if the hardware remap ever stops applying:** adapt ccshift.c to shift CHANNEL (0xB0→0xB1) on the mini's HST path instead of CC number.

### pipewire-jack MIDI buffer rules (HARD-WON — do not relearn these the slow way)
The JACK MIDI port buffer is **NOT a raw byte array** (pipewire-jack 1.4.5, `pipewire-jack/src/pipewire-jack.c`):
```c
struct midi_buffer { uint32_t magic;      /* 0x900df00d */
                     int32_t  buffer_size; uint32_t nframes;
                     int32_t  write_pos;  uint32_t event_count; uint32_t lost_events; };
/* then: struct midi_event { uint16_t time; uint16_t size; union { uint32_t byte_offset; uint8_t inline_data[4]; } } list, then byte area */
```
1. **Raw offset-0 writes clobber the magic → the whole buffer is silently discarded every cycle.** Use `jack_midi_event_write/get_event_count/event_get` — all exported from tour's libjack.
2. The server initializes the client's OUT midi buffer ONCE (`p->zeroed` guard) and never clears it → the client MUST zero its own out buffer's `event_count`/`write_pos` at the top of every process callback, or events accumulate and re-deliver forever.
3. Input buffers ARE rebuilt by the server each cycle — no accumulation on input.

JACK gotchas (pipewire-jack 1.4.5): MIDI port type string = `"8 bit raw midi"`; **MIDI-only clients are NOT scheduled** → register dummy unlinked audio ports to force the pod into the process graph; write output only inside the RT callback.

## Reference docs (in this folder)
- `PROTOCOL.md` — consolidated Key25+mini protocol, verified against both PDFs page-by-page (palette, CC/note maps, doc quirks). Appendix A = Key25 USB/ALSA port correspondence; Appendix B = field observations (device echo, vel-0 darkens RGB pads, intro sysex).
- `pdfs/` — all learned PDFs **plus pdftotext extracts**: APC Key 25 mk2 protocol v1.1 + guide v1.2; APC mini mk2 protocol v1.0 + guide v1.7; REAPER User Guide 7.83c + What's New r2; iConnectivity Common Sysex Commands TNG Rev 1b15 (the mio protocol — USB host controller params at §"Parameters for USB Host Controller Ports", IDs 0x20–0x24; RemapChannelIn/Out = PortChnInfo 0x10/0x11, sub-ID/value pairs, channels 1–16).
- OpenCode session DB (`~/.local/share/opencode/opencode.db` on mx) holds the full Dec 15–17 conversation history — `session_message.data` JSON, searchable with LIKE; the Dec 15 ch2-proven window is in session `ses_d853e62eeffeK8TvJCvYBXqLlY` (this tour chat).
