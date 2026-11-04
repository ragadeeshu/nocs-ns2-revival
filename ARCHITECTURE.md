# LM3S800 firmware: authoritative reference

**Status: full audit completed 2026-11-04.** Every one of the 240 functions was read in
full and given a verdict in `firmware/audit.tsv` (177 confirmed, 59 renamed, 4 new;
confidence high for 198, medium 4, low 38, where low means C-library internals only).
This file supersedes earlier versions; the history of how each point was reached, including
the mistakes, is in `FINDINGS.md` and git.

Sources: `firmware/lm3s800-flash.bin` (sha256 `a78c9354…1ae70`, 64 KB, JTAG dump,
unprotected), Ghidra 12.2 exports in `firmware/ghidra/`, per-function table
`FIRMWARE-MAP.md`, board photos in `images/`.

## Provenance
- Keil/RVCT build, TI StellarisWare driverlib (assert strings and line numbers match).
- Philips lineage: the iAP identity string is `HAV/DS9800W/12` (Philips Fidelio DS9800W
  AirPlay speaker) and the DSP enhancement is Philips *FullSound*. The firmware is derived
  from that reference platform.
- Wi-Fi/AirPlay module: BridgeCo (DM-series), card CR870-2N, label "BCO".

## Flash map
| Range | Contents |
|---|---|
| `0x0000-0x13ff` | bootloader (runs from a RAM copy) |
| `0x1400-` | application (own vector table) |
| `0x9730-0xccdf` | **factory DSP image, 13,744 bytes**, uploaded as 0x9730+0x928, 0xa058+0x2590, 0xcc40+0x98, 0xc5e8+0x658, 0xccd8+0x8 (byte counts; contiguous) |
| `0xcce0` | volume gain table, 64 x 32-bit |
| `0xcde0-0xcdf7` | DSP command addresses for volume/verify |
| `0xcdf8` | TAS5710 init table, 10 (reg,value) byte pairs |
| `0xce0c` / `0xce1c` | DSP input-routing blocks, 16 bytes each: source 1 / source 0 |
| `0xce2c` | DSP "beep" block |
| `0xce3c` | FullSound DSP command |
| `0xce88`, `0xcef8`, `0xcf40-0xd048` | EQ / test / loudness coefficient tables |
| `0xd370` | compressed RW-data init (0x84 B -> 0x160 B), see `rwdata.py` |
| `0xfc00-0xffff` | settings page (flash-emulated EEPROM) |

## RAM: key globals and their start-up values
Start-up values reconstructed by `rwdata.py`, which replicates the Keil decompressor.

| Address | Name | Start | Role |
|---|---|---|---|
| `0x2000005d` | `g_sys_ready` | 0 | master gate: every module and DSP write is skipped while 0 |
| `0x2000005e` | `g_powered_on` | 1 | main loop runs the module/LED tasks only when 1 |
| `0x2000005f` | `g_source_index` | **1** | 0 = AUX ("MP3"), 1 = AirPlay/iPod via module |
| `0x20000060` | `g_dsp_boot_skip` | 0 | non-zero makes `dsp_boot` a no-op |
| `0x20000061` | `g_muted` | 0 | |
| `0x20000063` | `g_pending_key` | 0 | queued key event |
| `0x20000068` | `g_led_period_ms` | 62 | LED blink period (500 once the module is up) |
| `0x2000008e` | `g_dsp_error_latched` | 0 | sticky DSP handshake failure |
| `0x2000008f` | `g_led_state` | 0 | LED state machine |
| `0x20000092` | `g_airplay_playing` | 0 | |
| `0x200000de` | `g_eq_settings` | | mode, DBB, FullSound, 5 bands |
| `0x200000e6` | `g_volume_per_source[2]` | | |
| `0x2000015c` | `g_bco_state` | 0 | module bring-up state (0-8) |

## Pin map (from `gpio_init_all`, cross-checked with photos where possible)
| Pin | Dir | Pull | Role | Evidence |
|---|---|---|---|---|
| PA0/PA1 | UART0 | | debug UART 115200 8N1 (also factory loopback test) | `uart0_init`, service header |
| PA2/PA4/PA5 | SSI0 | | SPI clock/RX/TX, mode 3, 800 kHz | `ssi_init` |
| PA3 | out | | **DSP chip select** (manual) | excluded from SSI pin set |
| PB0 | out | | **amplifier reset** | `dsp_boot`, `amp_init_tas5710` |
| PB1 | out | | **module reset** | `bco_reset_pulse` |
| PB2 / PB3 | out/in | | bit-banged I2C SCL / SDA | `i2c_bb_*` |
| PB4, PB5 | in | up | unused by code found | |
| PB6 | in | up | **module available**: gates the BCO state machine and aborts module reads when low | physical source unknown |
| PB7 | out | | driven high, never changed | role unknown |
| PC0-PC3 | alt | | JTAG | 6-pin header P210 |
| PC4 | out | | **module chip select** | |
| PC5 | in | **down** | **module message/ready line**: firmware treats HIGH as "message pending"; pull-down makes a dead module read LOW | `gpio_init_all` 0x514, bootloader same, test point `NIR0` |
| PC6 / PC7 | out | | **amber / green LED** | P406 silkscreen `AMBER / GREEN` |
| PD1 | out | | **DSP reset** | `dsp_reset_pulse` |
| PD2 | in | up | **DSP SCP_IRQ** (low = reply ready) | `dsp_read_status_cmp` |
| PD3 | in | up | **DSP SCP_BSY** (high = ready for write) | `dsp_wait_handshake` |
| PD4 | out | | power enable, low in standby | standby sequence |
| PD5 | in | up | **Reset button** | P205 `RST` |
| PD7 | (in) | | written by LED code but never configured as output: no effect | |
| PE0 | out | | power enable, low in standby | standby sequence |
| PE1 | in | up | **IR receiver** | `ir_receiver_init` |
| PE2 | in | none | **forces AUX**: high while in source 1 queues "Switch to MP3" | physical source unknown; not on AUX cable P50x (L/R/GND only) |
| PE3 | in | up | **Setup/WPS button**; held at power-on enters UART bootloader | P205 `WPS` |
| PE4 | in | up | **Power button** | P205 `POWER` |

## Buses
**SSI0** (polled; its interrupt is never enabled) is shared: PC4 selects the module, PA3 the DSP.

**Module protocol** (BridgeCo): byte stuffing `0xFF->27 01`, `0x27->27 27`. Packet types:
0 = command (4 bytes), 1 = register read (reply type 1 + 3 bytes), 2 = block write
(reg, len16, data), 3 = block read (reply type 3, len16, data). Registers seen:
`0x11` status (`0x21`='!' ready, `0x23/0x26` start OTA update, `0x25` needs reboot),
`0x45` CNE properties (`'R'`/`'W'`), `0x40` AirPlay control, `0x79` iAP tunnel,
`0x38` IP string, `0x6c` WPS (`PB_CFG`), `0xE3` command acknowledge, `0x2d` XMODEM.
All module writes are skipped while `g_sys_ready == 0`.

**DSP (CS48520) control port**: write = wait PD3 high, PA3 low, `0x80` + 4-byte address,
wait, 4-byte value, PA3 high. Read = wait PD2 low, PA3 low, `0x81`, 4 bytes. Every wait has
a 500 ms timeout that latches `g_dsp_error_latched`.

**I2C** (bit-banged on PB2/PB3, ACK ignored): `0x36` = TAS5710 (U201, marking confirmed);
`0x34` = written by mute/power code but **no matching device on the board** (one amp; U208
is an empty SOIC-8 footprint with 4.7 kOhm pull-ups, likely a depopulated EEPROM). Writes to
an absent `0x34` are silently ignored.

## Boot
**Bootloader** (always runs first, copies itself to RAM):
```
app image invalid  OR  Setup (PE3) held  ->  TI serial loader on UART0, 115200, no autobaud
settings[4] in {1,2}                     ->  XMODEM-CRC update over SPI from the module
otherwise                                ->  VTOR = 0x1400, start app
```
The serial loader's DOWNLOAD only accepts 0x1400 or the settings page.

**Application**: `main` -> `SysCtlClockSet(0x07803b40)` -> `boot_banner_and_hw_init`:
GPIO, I2C idle, DSP reset pulse, then on a cold boot (reset cause not WDT/SW) clears
`g_sys_ready` and pulses the module reset (PB1). Prints `Power On` + reset cause; `main`
prints the version banner. A soft power-on reruns only `boot_banner_and_hw_init`, hence the
shorter log after the power button.

## Module bring-up: `bco_init_state_machine` (gated on PB6 high)
| State | Action |
|---|---|
| 0 | mute amps; wait for PC5 HIGH -> print `BCO_Init_waitting_for_high=1` |
| 1 | -> 2 |
| 2 | send read request (type 1, reg 0) |
| 3 | read reply; PC5 still high -> 2, low -> 5. 15 s with no reply -> `Wait_for_Low1`, back to 0 once PC5 low |
| 5 | request status reg 0x11 |
| 6 | status byte `'!'` (0x21) -> 7, else 5. 15 s timeout -> `Wait_for_Low2` |
| 7 | after 3 s: `BCO_Init_wait4s`, **`g_sys_ready = 1`**, `dsp_boot()` (prints `DSP Error=1` on failure), set volume, **unmute amp**, configure properties |
| 8 | run `bco_message_handler` (messages when PC5 high) |

## DSP boot (`dsp_boot`)
```
PB0 low (amp held in reset) -> PD1 reset pulse
cmd 0x80 -> expect status (0,0,0,1) -> upload 0x9730 +0x928   -> expect (0,0,0,2)
cmd 0x80 -> expect (0,0,0,1)        -> upload 0xa058 +0x2590  -> expect (0,0,0,2)
cmd 0x40 -> expect (0,0,0,4)        -> upload 0xcc40 +0x98, 0xc5e8 +0x658, 0xccd8 +0x8
source routing block (0xce0c or 0xce1c) -> FullSound (stored setting) -> volume
amp_init_tas5710: PB0 pulse, I2C 0x36: 00=6c 05=40 1b=00 03=a0 08=30 09=30 1a=05 1c=00 05=20 07=ff
```
Any failed status read aborts immediately, leaving the amp in reset. The amp init ends
**muted** (`07=ff`); `amp_set_unmuted(1)` (reg 7 = 0x30 on 0x36) unmutes it afterwards.

## Sources
- **0 = AUX** (labelled "MP3"): DSP routing block `0xce1c`, volume applied in the DSP.
- **1 = AirPlay/iPod via the module**: routing block `0xce0c`, volume sent to the module,
  IR transport keys active.
- Start-up value is 1; `status_led_and_aux_task` switches to 0 whenever **PE2 is high** in
  source 1. Every boot we logged printed `Switch to MP3`, so PE2 was high.
- The module reporting AirPlay playback switches to 1.

## User interface
| Input | Short | Long |
|---|---|---|
| Power (PE4) | power on / standby | |
| Setup (PE3) | WPS (`PB_CFG`) | >5 s: module reset ("JB") |
| Reset (PD5) | factory reset of module + settings (only if module up) | >5 s: factory test mode (only if module up; loops forever without a UART loopback) |
| Setup+Power | >3 s: module shell -> TELNET | |
| IR remote (PE1) | source AUX/AirPlay, power, mute, volume, transport | |

Standby drives PE0, PD4, all reset lines, chip selects and bus pins low, then deep-sleeps
(wake on PE3/PE4). Any key in standby powers on.

LEDs: PC6 amber, PC7 green. Start-up state 0 toggles amber every 62 ms: the fast amber
blink seen whenever the module is absent.

## Settings page (0xFC00): layout and the values in this unit
| Byte | Meaning | Value in dump |
|---|---|---|
| 0x00 | volume, source 1 | 24 |
| 0x04 | bootloader update flag | 0 |
| 0x05 | volume, source 0 (AUX) | 24 |
| 0x07-0x0b | EQ bands | 0 |
| 0x0c | DBB | 1 |
| 0x0d | EQ mode | 1 |
| 0x0e | FullSound | 0 |
| 0x10 | muted at save | 0 |
| 0x11 | warm-restart marker (main writes 2) | 2 |
| 0x12 | skip unmute on warm restart | 0 |
| 0x13 | validity marker 0xd7 | 0xd7 |
These are the factory defaults, consistent with the factory reset logged on 2 Nov.

## Firmware defects and oddities found
- Bootloader `boot_settings_write` erases the settings page and writes back 32 uninitialised
  stack bytes: every OTA update wipes user settings (app then restores defaults).
- GPIO-B, GPIO-D and SSI0 interrupt handlers exist but those interrupts are never enabled.
- UART0 receive data is buffered and never read.
- LED routines write PD7, which is never configured as an output.
- I2C ACK is ignored; writes to the absent device at 0x34 are silent.
- Long Reset with the module up enters a factory test loop that needs a UART loopback.
- `power_rail_ctrl` calls around standby point at an empty function.

## Failure chain (current understanding)
```
module never sends its first message (PC5 stays low, held by the MCU's own pull-down)
 -> bco_init_state_machine never leaves state 0
 -> g_sys_ready stays 0, so every DSP and module write is skipped
 -> dsp_boot never runs, the DSP image is never uploaded, amp init/unmute never happen
 -> silence on every source, including AUX (which is the selected source)
```
Forcing `g_sys_ready` and calling `dsp_boot` over JTAG gets past the gate, but the DSP does
not raise SCP_IRQ (PD2) after the boot command, so `dsp_boot` aborts at its first status
read. The DSP worked in the two runs where the module was alive. **Open: what the DSP needs
from the module side** (see FINDINGS.md).

## Open hardware questions (need the board)
1. What drives **PE2** (forces AUX)? Not on the AUX cable.
2. What drives **PB6** (module-available gate)?
3. Which rails do **PE0** and **PD4** switch, and what is **PB7**?
4. Is there anything at I2C **0x34**? (Code expects it; photos show none.)
5. Identity of **U203** (QFN near J200; marking unreadable in photos).
