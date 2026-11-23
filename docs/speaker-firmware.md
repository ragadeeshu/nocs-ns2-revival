# Speaker firmware (LM3S800 patch)

The stock firmware only brings audio up after the BridgeCo module reports ready, and then
polls the module every 200 ms. The patch redirects five calls in `main` to 1.3 KB of new
code in unused flash. Everything else stays stock: standby, IR, volume storage, and the DSP
image with its FullSound tuning. Details are in [Reference](reference.md).

Install the streamer first (or the Atom Lite). Without its clocks the DSP stops
answering a few seconds after boot, and the patched firmware blinks the LED and keeps
rebooting the DSP.

## 1. JTAG with a Raspberry Pi
JTAG header **P210** is on the back of the mainboard; pin 1 is the square pad.

| P210 | Signal | Raspberry Pi (BCM GPIO / physical pin) |
|---|---|---|
| 1 | 3.3 V | **not to the Pi**. The D32 Pro's 3V3 wire goes here |
| 2 | TCK | GPIO 11 / 23 |
| 3 | TMS | GPIO 25 / 22 |
| 4 | TDI | GPIO 10 / 19 |
| 5 | TDO | GPIO 9 / 21 |
| 6 | GND | GND, e.g. pin 20, or through a free GND socket on the D32 Pro |

![JTAG wiring: Raspberry Pi header to P210](../images/jtag-wiring.png)

P210's position on the board is in the [back-side photo](hardware.md#2-solder-five-wires-to-the-test-pads).

- **On the Pi:** install OpenOCD with `sudo apt install openocd`. The Pi must be reachable
  over SSH with a key.
- **On your machine:** point the scripts at the Pi with `export NOCS_PI=pi@raspberrypi.local`.
- **What the scripts do:** they copy `speaker-firmware/openocd-pi-lm3s800.cfg` to the Pi
  and run OpenOCD there. It uses the `linuxgpiod` adapter at 100 kHz, which is slow but
  works on any Pi model.

## 2. Back up the original firmware
```sh
./setup-tools.sh                                   # once
tools/venv/bin/python speaker-firmware/dump.py     # -> backup/lm3s800-flash.bin
```
- **Read-only:** the dump halts the chip, dumps it and resumes.
- **Fingerprint:** it prints the SHA-256 of the code region. The patch is written for
  `4bc4c9ed…c417` (firmware `vM1.0`, 2011-11-10). The last 1 KB (0xFC00) holds per-unit
  settings and is excluded.
- **Keep this file safe:** it is your way back. A second dump never overwrites it.

## 3. Build
```sh
tools/venv/bin/python speaker-firmware/build.py
```
- **Toolchain:** compiles `nocs.c` with the local ARM GCC, once for RAM (live test) and once
  for flash at `0xD400`.
- **Call sites:** checks that the five call sites hold the expected stock instructions,
  redirects them and prints the disassembly.
- **Output:** `speaker-firmware/build/patched-flash.bin`. Three 1 KB pages differ from the
  original: `0x9400`, `0xD400` and `0xD800`.

## 4. Try it from RAM (optional, no flash writes)
```sh
tools/venv/bin/python speaker-firmware/ramtest.py
```
This resets the chip, lets the stock firmware boot, and then continues in the patch's
main loop from RAM. Everything behaves as flashed until the next power cycle.

## 5. Flash
```sh
tools/venv/bin/python speaker-firmware/flash.py verify    # read-only: which image do the three pages hold?
tools/venv/bin/python speaker-firmware/flash.py write     # halts, writes the three pages, verifies each, resets
```
- **Order:** `write` does the two new-code pages first and `main`'s page last. A failure
  before the last page leaves the stock code running.
- **Undo:** `flash.py restore` writes the three original pages back from your backup.

Then cold-boot the speaker (mains off and on): the LED should go amber for a few seconds,
then off, and AUX should play.

## Settings in `nocs.c`
- `NOCS_AUX_STEP`, the AUX level as a DSP volume step, applied at every start-up:

  | Step | 24 (stock) | 19 | 16 | 15 | 12 | **10** | 8 |
  |---|---|---|---|---|---|---|---|
  | dB | 0 | −5.5 | −9.0 | −12.0 | −17.1 | **−21.5** | −25.2 |

  - The default is step 10, chosen by ear. It gives a USB DAC (about 2 V line level) and a
    phone a usable range of their own volume controls; at the stock level both are far
    too loud.
  - To change it, edit, `build.py`, `flash.py write`.
- The input logic, LED patterns and key mapping are all in `nocs.c`, plain C calling the
  stock firmware by address.
