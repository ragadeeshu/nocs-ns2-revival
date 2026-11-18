# Nocs NS2 Air Monitors: AirPlay 2 and AUX without the BridgeCo module

The Nocs NS2 Air Monitors (2011) are stereo AirPlay speakers. When their BridgeCo Wi-Fi
module dies, the whole speaker goes silent, AUX included:
- the module was the audio clock master for the entire signal chain;
- the main microcontroller's firmware never brings the audio up until the module reports
  ready.

This repo replaces the module with a €14 ESP32 board and a small patch to the speaker's
own firmware. Everything original is kept: the microcontroller, the Cirrus DSP with
Nocs's factory tuning, the amplifier and the AUX input.

![The pair on the desk](images/finished.jpg)

**You end up with**
- AirPlay 2 (multi-room, HomeKit pairing) from an ESP32 inside the speaker.
- AUX working again.
- Automatic input switching: AirPlay while it plays, AUX otherwise. The Setup button
  overrides it.
- A quiet front LED: on while starting, blinking on a fault, off otherwise.
- The original IR remote, if you have one: volume, mute and source.

## What you need

| Part | Purpose | Approx. cost |
|---|---|---|
| [LOLIN D32 Pro V2](https://www.wemos.cc/en/latest/d32/d32_pro.html): ESP32-WROVER, 16 MB flash, 8 MB PSRAM | AirPlay 2 receiver and the speaker's audio clocks. The plain D32 has no PSRAM and will not do | €14 |
| 2 × 1×20 female headers, 2.54 mm | solder to the D32 Pro instead of its male pins | €1 |
| Hookup wire and Dupont jumper wires | five pad wires and two power wires | €3 |
| Raspberry Pi with a 40-pin header (any model with GPIO), 6 jumper wires | JTAG adapter, to back up and patch the speaker's microcontroller | borrowed or owned |
| Optional: 3.3 V USB-UART adapter | read the speaker's log on its service connector | €6 |

Skills: through-hole soldering on five labelled test pads (no fine-pitch work), and the command
line. A Mac or Linux machine builds everything; the Pi only runs OpenOCD.

## Steps
1. [Hardware](docs/hardware.md): open the speaker, unplug the dead module, and solder five
   pad wires.
2. [Streamer firmware](docs/streamer.md): build and flash AirPlay 2 to the D32 Pro, then
   wire it in.
3. [Speaker firmware](docs/speaker-firmware.md): back up the speaker's microcontroller over
   JTAG, then build and flash the patch.
4. Close it up. If anything misbehaves, see [Troubleshooting](docs/troubleshooting.md).

Alternative: [Atom Lite, AUX only](docs/atom-lite.md). A smaller ESP32 without PSRAM
supplies the clocks, so AUX works, but there is no streaming.

How the speaker works and what exactly the patches change: [Reference](docs/reference.md).

## Repo layout

| Path | Contents |
|---|---|
| `speaker-firmware/` | patch for the speaker's LM3S800 (`nocs.c`), build, backup, RAM test and flash tools, OpenOCD config for a Raspberry Pi |
| `streamer/` | board config and patch for [airplay-esp32](https://github.com/rbouteiller/airplay-esp32), fetched at a pinned revision |
| `atomclock/` | clock-only firmware for an M5Stack Atom Lite (the AUX-only alternative) |
| `setup-tools.sh` | project-local toolchain under `tools/`: PlatformIO, ARM GCC, Python packages |
| `docs/`, `images/` | this guide |

## Safety and scope
- **Firmware version.** The speaker patch is written for firmware `vM1.0`
  (2011-11-10). `build.py` checks your backup's fingerprint and refuses any other version.
- **Undo.** Your backup restores the original firmware: `flash.py restore`.
- **Power.** Never power the ESP32 from USB and from the speaker's 3.3 V at the same time.
- No Nocs firmware is included here. You read your own speaker's firmware over JTAG, and
  that copy is both your backup and the input for the patch.

## Licences
- `streamer/patches/` modifies airplay-esp32 and is GPL-3.0, like airplay-esp32 itself,
  with its Espressif linking exception.
- The airplay-esp32 source is fetched by `streamer/setup.sh` and is not stored here.
