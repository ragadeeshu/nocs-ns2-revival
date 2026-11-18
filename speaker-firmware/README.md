# speaker-firmware: patch for the NS2's LM3S800

| File | Purpose |
|---|---|
| `nocs.c` | the patch: replaces five calls in the stock `main` loop (see [Reference](../docs/reference.md#the-speaker-patch-speaker-firmwarenocsc)) |
| `dump.py` | read-only backup of the 64 KB flash to `backup/lm3s800-flash.bin`, with a version check |
| `build.py` | compiles `nocs.c` (RAM and flash builds), redirects the calls, writes `build/patched-flash.bin` |
| `ramtest.py` | runs the patch from RAM in place of the stock loop: no flash writes |
| `flash.py` | `verify` (read-only), `write` and `restore` for the three changed 1 KB pages |
| `pi.py`, `openocd-pi-lm3s800.cfg` | OpenOCD on a Raspberry Pi over SSH (`NOCS_PI=user@host`) |

Guide: [docs/speaker-firmware.md](../docs/speaker-firmware.md).
