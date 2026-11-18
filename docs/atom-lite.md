# Alternative: M5Stack Atom Lite, AUX only

An Atom Lite (ESP32-PICO-D4) can supply the speaker's clocks without streaming:
- it has the original ESP32's audio PLL, so its clocks are as clean;
- it has no PSRAM, so it cannot run AirPlay.

You get AUX, a test tone on the digital input, and the same automatic switching, triggered
by the tone. It needs the same five pad wires and the same speaker-firmware patch.

| Atom Lite | Speaker |
|---|---|
| G22 | `AMP_MCLK` |
| G19 | `BR_BCLK` |
| G23 | `BR_LRCK` |
| G33 | `BR_SD` |
| G25 | `NIRQ` |
| 3V3, GND | JTAG P210 pins 1 and 6 |

The Atom's female header sockets take the pad wires directly.

```sh
./setup-tools.sh
PLATFORMIO_CORE_DIR=$PWD/tools/pio-core tools/venv/bin/pio run -d atomclock -t upload --upload-port /dev/cu.usbserial-XXXX
```
Flash over USB with the 3V3 wire disconnected, then move the Atom to the speaker's 3.3 V.

**How it works** (`atomclock/src/main.cpp`):
- **Clocks:**
  - The APLL runs at 90.3168 MHz.
  - I2S0 in standard mode outputs its bit clock as MCLK (APLL/4/2 = 11.2896 MHz).
  - I2S1 runs the bit clock (/8/4), the word clock and the data, with 32-bit slots,
    left-justified.
- **Self-test:** at every boot the Atom measures its own pins with the pulse counter.
- **Format check:** serial `F` decodes the data line at a slowed clock, checking the
  format and that edges only change while the bit clock is low.
- **Button:** toggles a 441 Hz tone at −20 dBFS, and G25 follows it.
- **LED:** green = clocks OK and silence, cyan = tone, red = clock fault.
- **Serial commands (115200):**

  | Key | Action |
  |---|---|
  | `m` | measure |
  | `p` | precise measurement |
  | `u` | DMA underrun check |
  | `T` | toggle the tone |
  | `+` / `-` | tone level |
  | `k` | master-clock mode |
  | `L` | load test |
  | `t` / `S` | timestamp, and APLL trim with `calibrate.py` |

- `calibrate.py` fits the Atom's crystal against your computer's NTP-disciplined clock. It
  prints the APLL trim for the best ppm.

Left/right only matters for stereo sources, and the Atom only sends a mono tone. If you
extend it to stereo, invert its word-clock output as the streamer patch does.
