# mioXM routing for the two AKAI APCs

This directory holds the **iConnectivity mioXM routing** that puts both APCs
(AKAI **Key 25 mk2** + **mini mk2**) on a single USB cable behind one mio, with
no CC clashes and a layout that is deterministic across reboots.

```
Key25 mk2 ─USB─> mioXM physical socket 1 ─┐
                                          ├─USB─> PC (ALSA card "mioXM")
mini  mk2 ─USB─> mioXM physical socket 2 ─┘        │
                                                   v
                    PipeWire Midi-Bridge (alsa seq) -> JACK links -> REAPER
```

## Contents
- `setup.sh` — one-shot script that configures a fresh/clean mio to exactly
  this routing (pins + remaps + MultiMax), then saves it as preset slot 3.
- `mioctl/` — the [mioctl](https://github.com/lj0/mioctl) CLI tool used to talk
  to the mio from Linux (vendored, unmodified; see its own `README.md` + `COPYING.md`).

## The three moving parts

### 1. USB-host PINS — determinism
Without pins, the mio auto-allocates each device interface to a virtual port in
an order that can drift across power cycles (observed: the mini drifted
HST 2 → HST 5 after one full power cycle; the Key25 once enumerated only 3 of
its 4 interfaces). PINS reserve each key interface to a **fixed** internal
output port, so the layout is identical every boot:

| internal out port | pinned device interface     | lands on |
|-------------------|-----------------------------|----------|
| 21                | Key25 `[09e8:004e]` port 1 (keybed)   | HST 1 |
| 22                | mini  `[09e8:004f]` port 1 (faders/pads)| HST 2 |
| 23                | Key25 `[09e8:004e]` port 2 (Control)  | HST 3 |

Pins are **GLOBAL** — they survive preset loads *and* cold boots. Verify with
`mioctl usbhost --list` (expect exactly ports 21/22/23).

### 2. CC ch1 → ch2 REMAPS — the clash fix
Both devices put their controls on MIDI channel 0 (ch1):
- Key25 knobs = **relative** CC48–55 (we want these free for filter sweeps)
- mini faders = **absolute** CC48–56 (we want these as track volumes)

Left alone they collide. The mio remaps the mini's channel 0 → channel 1
(ch2) so REAPER sees faders on a different channel from the Key25 knobs. The
working set applies `CONTROL_CHANGE ch1→ch2` on:

| port | meaning |
|------|---------|
| HST 1 in (9)  | Key25 keybed input |
| HST 2 in (10) | mini fader/pad input (the one that matters for faders) |
| HST 5 in (13) | drift fallback (covers the auto-alloc case before a pin holds) |
| mini out (22) | mini's output port |

> **Gotcha:** channel remaps **latch at device enumeration**. Setting one while
> the device is attached does not change live traffic — plan for it to land
> across a reboot.

### 3. MultiMax (0x23, GLOBAL) = 8
Required for BOTH devices behind the mio. At the default of 1 the Key25 loses
its **Control** interface (keys only — knobs/pads/LEDs die). There is no CLI for
this parameter; `setup.sh` sets it through the mioctl library directly.

## Resulting REAPER view
| mio virtual port | carries                          | arrives at REAPER as |
|------------------|----------------------------------|----------------------|
| HST 1 (pinned)   | Key25 keybed (notes ch0)         | notes ch1            |
| HST 2 (pinned)   | mini faders CC48–56, pads, LEDs out | **faders CC ch2** (remapped), pads/buttons notes ch1 |
| HST 3 (pinned)   | Key25 Control (knobs CC48–55 rel, pads, LEDs out) | knobs/pads/notes ch1 (free for sweeps) |

## Using it
```sh
# one-time setup on a clean mio (both APCs plugged into sockets 1 & 2):
./setup.sh            # then power-cycle the mio + reboot the PC

# afterwards, reaper/start-reaper.sh auto-loads preset slot 3 at every boot.

# inspect any time:
mioctl/mioctl usbhost --list     # pins
mioctl/mioctl remap --all        # channel remaps
mioctl/mioctl preset --list      # slots (3 = "both akais ch2 remap")
```

See `../CONTEXT.md` for the full history, failure patterns, and load-bearing
assumptions; `../PROTOCOL.md` for the APC wire protocol.
