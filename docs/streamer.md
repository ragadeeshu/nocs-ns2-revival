# Streamer firmware (LOLIN D32 Pro)

[airplay-esp32](https://github.com/rbouteiller/airplay-esp32) v0.3.0 with a board profile
and a patch for this speaker.

## Build and flash
```sh
./setup-tools.sh                  # once: local toolchain under tools/
streamer/setup.sh                 # fetch airplay-esp32 at the pinned revision, link board files, apply the patch
streamer/build.sh                 # first build also fetches the ESP32 toolchain into tools/
streamer/build.sh -t upload --upload-port /dev/cu.usbserial-XXXX   # USB, 3V3 wire disconnected
streamer/build.sh -t uploadfs --upload-port /dev/cu.usbserial-XXXX # web UI files
```

The log on USB (115200) shows the clocks and a pin self-test about 2 s after power-on:
```
nocs_clock: clocks locked: APLL 90.3168 MHz, MCLK 11.2896 MHz on GPIO 21, BCLK 2.8224 MHz, LRCK 44.1 kHz inverted (left = high)
nocs_clock: self-test OK: MCLK 11.2872 MHz, BCLK 2.8218 MHz, LRCK 44.100 kHz, ratios 255.945 / 63.987, data 0 edges/s
```
- **What it measures:** the self-test counts edges on the output pins with the pulse
  counter.
- **The small deficit:** about 0.02 % on MCLK and BCLK is measurement overhead. The
  ratios are exactly 256 and 64 by construction.

## Set up
1. **Wi-Fi:** on first boot the board opens an open Wi-Fi network, `Nocs-Setup`. Join it
   and enter your network on the captive page, or at http://192.168.4.1.
2. **Name:** it appears in AirPlay as "Nocs NS2". To rename it, use the web UI on
   http://nocs-ns2.local (Configuration), or:
   ```sh
   curl -X POST -d '{"name":"Kitchen"}' http://nocs-ns2.local/api/device/name
   curl -X POST http://nocs-ns2.local/api/system/restart     # the name applies after a restart
   ```
   The hostname follows the name: "Kitchen" becomes `kitchen.local`.
3. **Mount it:** move the board to the speaker's 3.3 V (see [Hardware](hardware.md)) and
   close the speaker.

## Updates over Wi-Fi
```sh
streamer/build.sh
curl -X POST --data-binary @streamer/airplay-esp32/.pio/build/nocs/firmware.bin http://<name>.local/api/ota/update
```

## What the patch changes (`streamer/patches/0001-nocs.patch`)
- **Left-justified, 32-bit slots, left channel while the word clock is high.** These are
  the speaker's DSP input conventions.
  - The ESP32 I2S driver's `ws_pol` only moves the frame start on the original ESP32, so
    the word-clock output is inverted in the GPIO matrix instead.
- **Clocks from the audio PLL, exactly 256 : 64 : 1** (`main/audio/nocs_clock.c`).
  - The driver's default source, PLL_F160M with a fractional divider, adds jitter to the
    speaker's AUX converter clock.
  - The patch raises the APLL to 90.3168 MHz and divides the I2S0 data port by 8 and 4.
  - It runs I2S1 as the master-clock generator: its bit clock, APLL/4/2, goes out on
    GPIO 21.
  - It has to be done this way because the original ESP32 routes I2S0's own MCLK only to
    GPIO 0/1/3.
- **Clocks from power-on.** Upstream opens the I2S output only once AirPlay has a network.
  Here it starts at boot, so AUX works without Wi-Fi.
- **Fixed 44.1 kHz.** Upstream retunes the clock to the source's rate; the speaker's DSP
  is configured for 44.1 kHz only. AirPlay is 44.1 kHz anyway, and anything else is
  resampled.
- **No W5500 Ethernet dependency.** `wiznet_common` 1.1.0 does not compile against
  PlatformIO's ESP-IDF 6.1.0, and this board has no Ethernet.

Board profile (`streamer/user_platformio.ini`, `streamer/sdkconfig.user.nocs`):
- based on the Loud-ESP32 profile, whose amplifier-enable pin (GPIO 13, high while playing)
  drives `NIRQ`;
- 16 MB flash;
- Bluetooth, Ethernet and the display are off.

## Diagnostics
- `NOCS_ENV=nocs-nowifi streamer/build.sh` is the same firmware with the radio switched
  off after start-up, for telling Wi-Fi interference apart from other noise.
- `http://<name>.local/api/system/info` shows RSSI, uptime and the reset reason. A
  `brownout` reset would point at the 3.3 V rail.
