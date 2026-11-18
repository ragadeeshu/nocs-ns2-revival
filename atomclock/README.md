# atomclock: clock source for the NS2 on an M5Stack Atom Lite (AUX only)

Arduino/PlatformIO firmware: APLL-locked MCLK/BCLK/LRCK, left-justified data, a button-toggled
441 Hz test tone, the `NIRQ` "active" line, and pin self-tests.
- `monitor.py` is a small serial console.
- `calibrate.py` trims the APLL against your computer's clock.

Guide: [docs/atom-lite.md](../docs/atom-lite.md).
