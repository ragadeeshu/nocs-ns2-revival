# Firmware patch: the speaker without its Wi-Fi module

Status: **designed and built; not yet tested on the board, nothing written to flash.**

## What changes
The stock firmware brings audio up only after the BridgeCo module reports ready (BCO state
7). Then it polls the module every 200 ms. The patch redirects five calls in `main` to
1.3 KB of new code (`nocs.c`) in free flash at `0xd400`. Everything else stays stock and is
called by address: standby and wake, the IR decoder, volume storage, the DSP image and its
FullSound tuning.

| Call in `main` | Stock function | Replacement | Does |
|---|---|---|---|
| `0x94da` (once) | `settings_write_u8(0x11, 2)` | `nocs_init` | clears the patch state, then the stock call |
| `0x94e8` | `bco_init_state_machine` | `nocs_task` | state 7's audio steps without the module (`dsp_boot`, amp unmute); retries every 2 s; picks the input |
| `0x94f2` | `module_poll` | `nocs_poll` | only the DSP watchdog (`dsp_verify_or_reset` every 200 ms), no module reads |
| `0x9520` | `status_led_and_aux_task` | `nocs_status` | stock bookkeeping, then the LED; undoes the floating PE2's "switch to AUX" |
| `0x9524` | `key_event_handler` | `nocs_keys` | Setup = input mode; volume and mute on both inputs; module-only keys ignored |

Flash pages touched: `0x9400` (main), `0xd400`, `0xd800` (new code). The settings page
`0xfc00` is not touched. The bootloader checks only the application's stack pointer and
reset vector, not a checksum.

**Why not just force state 7?** With the module unplugged, `module_poll` reads a status byte
from a floating SPI line. The values `0x23`/`0x26` write settings byte 4 = 1 and jump to the
bootloader, and every later boot would then wait for an update from the module.

## Behaviour
- **Inputs.** AUX (DSP route `0xce1c`) and digital from the Atom on `BR_SD` (`0xce0c`).
  - **Automatic** (default): digital while PC5 is high, AUX otherwise. PC5 is test pad
    `NIR0`, the module's old message line, which has an MCU pull-down. The Atom drives it high
    (from G25) while it sends audio. A missing or unpowered Atom therefore means AUX.
  - Changes are debounced for 200 ms, and the volume is muted during the switch.
  - **Manual:** a short press on Setup cycles automatic -> AUX -> digital -> automatic. The
    remote's source keys pick AUX or digital; pressing the same key again returns to
    automatic. A manual choice lasts until the next standby.
- **LED** (PC6 amber, PC7 green):

  | State | LED |
  |---|---|
  | audio starting | steady amber |
  | DSP boot failed or watchdog fired (for 15 s after the last time) | amber blinking 2 Hz |
  | playing, idle, standby | off |
  | input mode changed | two short flashes: amber = AUX, green = digital, both = automatic |

- **Keys.**
  - **Power:** stock (standby and wake).
  - **Remote volume and mute:** now set the DSP on both inputs. The stock firmware sent the
    volume to the module in source 1. Volume is kept per input and saved at standby, as before.
  - **Ignored:** Setup long, Reset short and long, Setup+Power, and the remote's transport
    keys. These were WPS, module reset, factory reset, factory test, telnet and
    play/next/previous, all for the module.
- **No clocks.** Without the Atom the DSP stalls about 6 s after each boot, the watchdog
  re-boots it, and the LED blinks amber.

## Build and test
- `python3 patch/build.py`
  - compiles with the local `arm-none-eabi-gcc` (PlatformIO package in `tools/pio-core`);
  - links a RAM build (`0x20000c00`) and a flash build (`0xd400`);
  - checks that the five call sites hold the expected stock calls, redirects them, and
    disassembles the result;
  - writes `build/patched-flash.bin`.
- `python3 patch/ramtest.py`
  - resets the MCU so the stock firmware boots normally;
  - halts it in thread mode;
  - loads the RAM build and continues in `nocs_test_main`, main's loop with the
    replacements.

  This is the full behaviour with **no flash writes**; a power cycle undoes it.
- Flashing comes only after the RAM test passes and the owner agrees. It writes three
  pages over JTAG, and restoring means writing the same pages from
  `firmware/lm3s800-flash.bin`.

## Needs on the hardware side
- A fifth wire: Atom **G25** to pad **`NIR0`** (same cluster as the `BR_*` pads). Without it,
  automatic mode always plays AUX, and the digital input can still be chosen manually.
- Atom firmware with the G25 "active" output (`atomclock/`, built; flash it over USB with the
  speaker's 3.3 V wire removed).
