# Streaming source: AirPlay 2 on a LOLIN D32 Pro

[airplay-esp32](https://github.com/rbouteiller/airplay-esp32) (v0.3.0, pinned in `setup.sh`)
on a LOLIN D32 Pro V2: ESP32-D0WD-V3 (revision 3.1), 16 MB flash, 8 MB PSRAM. The board
replaces the Atom Lite as the speaker's clock and digital-audio source.

## Wiring
| D32 Pro | Speaker | Signal |
|---|---|---|
| GPIO 21 | `AMP_MCLK` | master clock, 11.2896 MHz |
| GPIO 26 | `BR_BCLK` | bit clock, 2.8224 MHz |
| GPIO 25 | `BR_LRCK` | word clock, 44.1 kHz |
| GPIO 22 | `BR_SD` | audio data, left-justified, 32-bit slots |
| GPIO 13 | `NIR0` | high while playing: the speaker switches to this input |
| GND | JTAG P210 pin 6 | ground |
| 3V3 | JTAG P210 pin 1 | power, **only with USB unplugged** |

The I2S, enable and LED pins are those of the project's Loud-ESP32 profile. GPIO 21 is free
on the D32 Pro, and GPIO 5 is its LED. The board's SD card (4/18/19/23) and display
connector (12/14/27/32/33) pins are left alone.

## Changes to airplay-esp32 (`patches/`)
- **Left-justified data** (`I2S_STD_MSB_SLOT_DEFAULT_CONFIG`) instead of Philips I2S: the
  format the speaker's firmware configures the DSP inputs for.
- **Left while the word clock is high**, the convention of the speaker's inputs (AUX plays
  the right way round). Without it, AirPlay had left and right swapped.
  - The I2S driver's `ws_pol` did not fix it on the ESP32: it only sets `tx_right_first`,
    which moves the frame start but keeps left on WS low.
  - `nocs_clock.c` inverts the WS output in the GPIO matrix instead. The edges stay where
    they are, so the left-justified alignment is unchanged.
- **Clocks from the audio PLL.**
  - The driver's default is PLL_F160M with a fractional divider.
  - `nocs_clock.c` raises the APLL to 90.3168 MHz and divides I2S0 from it (MCLK 11.2896,
    BCLK 2.8224 MHz).
  - It runs I2S1 as the master-clock generator, its bit clock on GPIO 21: the scheme proven
    with `atomclock/`.
  - MCLK : BCLK : LRCK is exactly 256 : 64 : 1.
- **Fixed 44.1 kHz.** The firmware no longer retunes the clock to the source rate; other rates
  are resampled.
- **Clocks from power-on.** The I2S output starts right after board init, not once AirPlay
  has a network, so AUX works without Wi-Fi.
- **Clock self-test.** One second after start-up, the pulse counter measures the output
  pins and logs frequencies and ratios. First run on the board (2026-11-16): MCLK 11.2875 MHz,
  BCLK 2.8216 MHz, LRCK 44.100 kHz, ratios 255.95 / 63.98 (the residue is the 100 ms gate
  overhead), no data edges in silence. PSRAM: 8 MB found, 4 MB mapped.
- **Default name "Kontor"** (`settings.h`), so a settings reset keeps the speaker's name.
- **No W5500 Ethernet dependency.** `wiznet_common` 1.1.0 does not compile against
  PlatformIO's ESP-IDF 6.1.0, and this board has no Ethernet.

Board configuration: `user_platformio.ini` (env `nocs`, extends `loud-esp32`, 16 MB) and
`sdkconfig.user.nocs` (pins, 32-bit words, 44.1 kHz, LED, no Ethernet or display, no
Bluetooth).

## Bench notes
- **Ground loop.** AUX buzzed ("brrr") while the board was on the Mac's USB and the AUX
  source was grounded as well. It was silent with a phone on battery as the source, and silent
  with the board on the speaker's 3.3 V. The final setup (speaker power, no USB) has no
  loop. Diagnostic build for such cases: `NOCS_ENV=nocs-nowifi ./build.sh`, the same firmware
  with the radio switched off after start-up.
- **Power.** The board has run from the speaker's 3.3 V with Wi-Fi up (setup network).
- **AirPlay plays.** First stream on 2026-11-16. Left/right confirmed correct by ear on
  2026-11-17, after the WS inversion. The speaker is closed with the board inside, running
  from the speaker's 3.3 V.

## Build and flash
```sh
./setup.sh                 # clone at the pinned revision, link the board files, apply patches
./build.sh                 # build with the project-local PlatformIO (tools/pio-core)
./build.sh -t upload       # flash over USB
./build.sh -t uploadfs     # flash the web UI (SPIFFS)
```
On first boot the board opens a Wi-Fi network `Nocs-Setup` for entering the home network.

Updates over Wi-Fi, without USB or opening the speaker:
```sh
curl -X POST --data-binary @airplay-esp32/.pio/build/nocs/firmware.bin http://kontor.local/api/ota/update
```
