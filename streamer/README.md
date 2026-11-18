# streamer: AirPlay 2 for the NS2 on a LOLIN D32 Pro

Board profile and patch for [airplay-esp32](https://github.com/rbouteiller/airplay-esp32)
v0.3.0. The revision is pinned in `setup.sh`.

| File | Contents |
|---|---|
| `setup.sh` | clones airplay-esp32 into `airplay-esp32/` (git-ignored), links the board files, applies `patches/` |
| `build.sh` | builds with the project-local PlatformIO. Arguments are passed through (`-t upload`, `-t uploadfs`); `NOCS_ENV=nocs-nowifi` selects the diagnostic build |
| `user_platformio.ini` | env `nocs` (extends `loud-esp32`, 16 MB flash) and `nocs-nowifi` |
| `sdkconfig.user.nocs` | pins, 32-bit words, 44.1 kHz, LED, no Ethernet, display or Bluetooth |
| `patches/0001-nocs.patch` | left-justified output with left = high, APLL clocks and the MCLK generator (`nocs_clock.c`), clocks from power-on, fixed 44.1 kHz, pin self-test, default name, no W5500 dependency |

Guide: [docs/streamer.md](../docs/streamer.md).
