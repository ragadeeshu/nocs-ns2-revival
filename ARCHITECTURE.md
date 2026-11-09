# LM3S800 firmware: authoritative reference

**Status: audit pass 3 completed 2026-11-04.** 253 functions, all named, each with a
verdict in `firmware/audit.tsv` (176 confirmed, 56 renamed, 17 new, 4 corrected;
confidence high 211, medium 4, low 38, where low means C-library internals only).
`firmware/ghidra/coverage.tsv` shows no code outside a function; every unclaimed byte
in the code region is a string or a C-library table. Pass 3 also checked every claim in
this file against the binary and the TAS5710 / CS485xx datasheets.
Pass 2 said every function had been "read in full". That was overstated. 22 cards had been
read truncated: 13 application/driverlib functions and 9 C-library internals. Pass 3
re-read the 13 in full. The 9 C-library internals keep their group label at low confidence.
A later comparison of the boot logs (same day) found that the DSP does boot without the
module. The failure chain below was corrected accordingly; pass 3 had checked this file
against the code but not against the logs.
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
| `0x0000-0x13ff` | bootloader (runs from a RAM copy); serial-loader ACK/NAK bytes `00 cc` / `00 33` at `0x0f86` |
| `0x1400-` | application (own vector table) |
| `0x9730-0xccdf` | **factory DSP image, 13,744 bytes**, uploaded as 0x9730+0x928, 0xa058+0x2590, 0xcc40+0x98, 0xc5e8+0x658, 0xccd8+0x8 (byte counts; contiguous) |
| `0xcce0` | volume gain table, 64 x 32-bit |
| `0xcde0-0xcdf7` | DSP command addresses for volume/verify |
| `0xcdf8` | TAS5710 init table, 10 (reg,value) byte pairs |
| `0xce0c` / `0xce1c` | DSP input-routing blocks, 16 bytes each: source 1 / source 0 |
| `0xce2c` | DSP "beep" routing block: routed in for 200 ms at volume 30 when the LED state turns "connected" |
| `0xce3c` | FullSound DSP command |
| `0xce88`, `0xcef8`, `0xcf40-0xd048` | EQ / test / loudness coefficient tables |
| `0xd370` | compressed RW-data init (0x84 B reserved, 129 B used -> 0x160 B), see `rwdata.py` |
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
| `0x200000c5` | (save-and-reset trigger) | 0 | read by `main`, **never set by any code**: the save-and-reset path is dead |
| `0x200000d1` | `g_adhoc_request` | 0 | set by the Setup long press; state 7 then waits 6 s instead of 3 |
| `0x200000de` | `g_eq_settings` | | mode, DBB, FullSound, 5 bands |
| `0x200000e6` | `g_volume_per_source[2]` | | |
| `0x2000015c` | `g_bco_state` | 0 | module bring-up state (0-8) |

## Pin map (from `gpio_init_all`, cross-checked with photos where possible)
| Pin | Dir | Pull | Role | Evidence |
|---|---|---|---|---|
| PA0/PA1 | UART0 | | debug UART 115200 8N1. Before UART init, PA1 is driven low and PA0 read once: low (TX looped to RX) lights the green LED | `uart0_init`, `gpio_init_all`, service header |
| PA2/PA4/PA5 | SSI0 | | SPI clock/RX/TX, mode 3; requests 800 kHz, gets **921.6 kHz** (7.3728 MHz / 8) | `ssi_init` |
| PA3 | out | | **DSP chip select** (manual) | excluded from SSI pin set |
| PB0 | out | | **amplifier reset** | `dsp_boot`, `amp_init_tas5710` |
| PB1 | out | | **module reset** | `bco_reset_pulse` |
| PB2 / PB3 | out/in | | bit-banged I2C SCL / SDA | `i2c_bb_*` |
| PB4, PB5 | in | up | never read | |
| PB6 | in | up | **module available**: gates the BCO state machine and aborts module reads when low | physical source unknown |
| PB7 | out | | driven high, never changed | role unknown |
| PC0-PC3 | alt | | JTAG | 6-pin header P210 |
| PC4 | out | | **module chip select** | |
| PC5 | in | **down** | **module message/ready line**: firmware treats HIGH as "message pending"; pull-down makes a dead module read LOW | `gpio_init_all` 0x514, bootloader same, test point `NIR0` |
| PC6 / PC7 | out | | **amber / green LED** | P406 silkscreen `AMBER / GREEN` |
| PD0 | in | up | never read | |
| PD1 | out | | **DSP reset** | `dsp_reset_pulse` |
| PD2 | in | up | **DSP SCP_IRQ** (low = reply ready) | `dsp_read_status_cmp` |
| PD3 | in | up | **DSP SCP_BSY** (high = ready for write) | `dsp_wait_handshake` |
| PD4 | out | | power enable, low in standby; 8 mA drive with slew-rate control | standby sequence |
| PD5 | in | up | **Reset button** | P205 `RST` |
| PD7 | (in) | | written by LED code but never configured as output: no effect | |
| PE0 | out | | power enable, low in standby; 8 mA drive with slew-rate control | standby sequence |
| PE1 | in | up | **IR receiver**, Philips RC-5 | `ir_receiver_init`, `ir_decode_edge` |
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
`0x38` IP string, `0x32` and `0x25` status details, `0x5c`/`0x5e` Wi-Fi security and SSID
(factory test only), `0x6c` WPS (`PB_CFG`), `0xE3` command acknowledge, `0x2d` XMODEM.
Type-0 commands: `0x48 xx` system commands (ad-hoc, reboot, source, transport),
`0xe2` and `0x28`. All module writes are skipped while `g_sys_ready == 0`.

**DSP (CS48520) control port**: write = wait PD3 high, PA3 low, `0x80` + 4-byte address,
wait, 4-byte value, PA3 high. Read = wait PD2 low, PA3 low, `0x81`, 4 bytes. Every wait has
a 500 ms timeout that latches `g_dsp_error_latched`. The CS485xx manual (DS734UM7)
confirms `0x80`/`0x81` as the DSP's SPI write/read address bytes and PD3/PD2 as SCP_BSY
(low = busy, writes are lost) and SCP_IRQ (low = message ready).

**I2C** (bit-banged, PB2 = SCL, PB3 = SDA, ACK ignored): `0x36` = TAS5710 (U201, marking
confirmed); `0x34` = written by mute/power code but **no matching device on the board** (one
amp; U208 is an empty SOIC-8 footprint with 4.7 kOhm pull-ups, likely a depopulated EEPROM).
The `0x34` writes do not fit a TAS5710 either: unmute writes register 7 = 0 (+24 dB on a
TAS5710) and power-down writes register 5 = `0x9c` (shutdown bit clear). They are probably
left over from the Philips design. Writes to an absent `0x34` are silently ignored.

## Boot
**Bootloader** (always runs first, copies itself to RAM):
```
app image invalid  OR  Setup (PE3) held  ->  TI serial loader on UART0, 115200, no autobaud
settings[4] in {1,2}                     ->  XMODEM-CRC update over SPI from the module
otherwise                                ->  VTOR = 0x1400, start app
```
The serial loader's DOWNLOAD only accepts 0x1400 or the settings page.

**Application**: `main` -> `SysCtlClockSet(0x07803b40)` -> `boot_banner_and_hw_init`:
GPIO, I2C idle, DSP reset pulse, 1 s wait, then the "cold" branch: clear `g_sys_ready`,
1 s wait, module reset pulse (PB1). Prints `Power On` + reset cause; `main` prints the
version banner. A soft power-on reruns only `boot_banner_and_hw_init`, hence the shorter
log after the power button.

There is code for a "warm" restart that skips the module reset and jumps straight to BCO
state 8 with `g_sys_ready = 1`. It needs a software/watchdog reset **and** settings byte
`0x11 == 1`. Only `main`'s save-and-reset block writes that 1, and that block's trigger
(`0x200000c5`) is never set. `main` writes `0x11 = 2` on every boot. So every boot takes
the cold branch, and the warm branch is dead code. It would also be broken: it resets the
DSP but never re-runs `dsp_boot`.

## Module bring-up: `bco_init_state_machine` (gated on PB6 high)
| State | Action |
|---|---|
| 0 | mute amps (I2C writes on every pass); wait for PC5 HIGH -> print `BCO_Init_waitting_for_high=1` |
| 1 | -> 2 if at most 1 s has passed since state 0. The check is inverted (it was probably meant as a 1 s delay), so a stall of over 1 s here leaves the machine stuck in state 1 |
| 2 | send read request (type 1, reg 0) |
| 3 | read reply; PC5 still high -> 2, low -> 5. 15 s with no reply -> `Wait_for_Low1`, back to 0 once PC5 low |
| 5 | request status reg 0x11 |
| 6 | status byte `'!'` (0x21) -> 7, else 5. 15 s timeout -> `Wait_for_Low2` |
| 7 | after 3 s (6 s after a Setup long press): `BCO_Init_wait4s`, **`g_sys_ready = 1`**, LED period 500 ms, `dsp_boot()` (prints `DSP Error=1` on failure), set volume, **unmute amp**, configure properties |
| 8 | run `bco_message_handler` (messages when PC5 high) |

While `g_sys_ready` is set, `module_poll` runs every 200 ms. It first re-writes the current
volume to the DSP (`dsp_verify_or_reset`). If that write hits a handshake timeout, it prints
`DSP reset`, reruns `dsp_boot`, and drops back to state 0 with `g_sys_ready = 0`.

`g_sys_ready` is set to 1 only in state 7, in `bco_configure_properties` (called from
state 7) and in the dead warm-restart branch of `main`. It is cleared by the state 3/6
timeouts, `dsp_verify_or_reset`, `boot_banner_and_hw_init`, the module-reboot path in
`module_poll` (status `0x25` seen 3 times), and six key handlers: power off/on, Setup long,
Reset short and long, and Setup+Power.

## DSP boot (`dsp_boot`)
```
PB0 low (amp held in reset) -> PD1 reset pulse (low 10 ms, then 20 ms)
SLAVE_BOOT   -> expect BOOT_START   -> .ULD #1: 0x9730 +0x928   -> expect BOOT_SUCCESS
SLAVE_BOOT   -> expect BOOT_START   -> .ULD #2: 0xa058 +0x2590  -> expect BOOT_SUCCESS
SOFT_RESET   -> expect APP_START    -> config: 0xcc40 +0x98, 0xc5e8 +0x658, 0xccd8 +0x8
source routing block (0xce0c or 0xce1c) -> FullSound (stored setting) -> volume
amp_init_tas5710: PB0 pulse, I2C 0x36: 00=6c 05=40 1b=00 03=a0 08=30 09=30 1a=05 1c=00 05=20 07=ff
```
This is exactly the slave-boot flow in the CS485xx manual (DS734UM7, figure 2-2), with two
.ULD overlays. The message values match the manual's tables 2-2 to 2-4:

| Firmware bytes on SPI | CS485xx message |
|---|---|
| `80` + `80 00 00 00` | SLAVE_BOOT `0x80000000` |
| `80` + `40 00 00 00` | SOFT_RESET `0x40000000` |
| read `00 00 00 01` / `02` / `04` | BOOT_START / BOOT_SUCCESS / APP_START |

The firmware's timing meets the manual: at least 50 us after reset before SLAVE_BOOT, and
the BSY wait covers the PLL lock (under 200 ms). `dsp_send_cmd5` has a typo that stores two
bytes at the same offset. It is harmless because every caller passes zeros.

Any failed status read aborts immediately, leaving the amp in reset. The amp init ends
**muted** (`07=ff`); `amp_set_unmuted(1)` (reg 7 = 0x30 on 0x36) unmutes it afterwards.

The amp init deviates from the TAS5710 datasheet in two ways:
- **No wait after the trim write.** The datasheet requires at least 50 ms after `1b=00`; the
  firmware goes straight on.
- **Exit shutdown writes `0x20`.** The datasheet says write `0x00`; bit 5 of register 5 is reserved.

It worked on the runs with a live module, so neither seems fatal. The datasheet also needs
stable I2S clocks for 50 ms before shutdown exit. The amp's bit and word clocks come from
the DSP's output port, and in this configuration that port needs an external master clock
(see the failure chain below).

The first upload after APP_START (`0xcc40`) is the hardware configuration. Decoded with the
manual's tables 4-2 to 4-7 and 6-2:

| Message | Meaning |
|---|---|
| `8180001c ffffdfff`, `8180001d ffffdfff` | output port: **DAO_MCLK is an input** (pin 25); the DSP generates DAO_SCLK/DAO_LRCLK from it |
| `81800010..14 feef0000` + `81400010..14 00001f00` | all input channels: left-justified 24-bit |
| `81000015 15580000` | chip = CS48520; input clock source. The manual's table reads this as DAI2 clocks (pins 18/17), but the board wires the input clocks to the DAI1 pins 6/8 and audio worked, so in practice it selects pins 6/8 |
| `81000044 15` | PLL_STANDARD_CONFIG (AN298): XTI reference 24.576 MHz (Y201), core 152 MHz |
| `81000001 1` | IO_CONFIG (AN298): 4-channel PCM input mode |
| `81000027 0`, `d50000xx` | DAO data format / post-processing settings |

The firmware configuration block (`0xc5e8`) sets **SAMPLE_RATE = 44.1 kHz**
(`81000003 1`). The last block (`0xccd8`) is KICKSTART `00011001`: kick-start, GPIO
updates and malloc-failure reports on, **hardware watchdog off**.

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
| Power (PE4) | power on / standby | >5 s: same toggle |
| Setup (PE3) | WPS (`PB_CFG`) (only if module up) | >5 s: module reset ("JB"), then ad-hoc mode (only if module up) |
| Reset (PD5) | factory reset of module + settings (only if module up) | >5 s: factory test mode (only if module up; loops forever without a UART loopback) |
| Setup+Power | >3 s: module shell -> TELNET | |
| IR remote (PE1) | source AUX/AirPlay, power, mute, volume, transport | |

Buttons are scanned every 10 ms (Timer0). A short press fires on release after at least
100 ms. The IR remote is Philips RC-5: the decoder accepts half-bits of 655-1065 us and full
bits of 1556-1966 us (Timer1). Keys are address x 128 + command, and only volume up/down
auto-repeat.

Standby drives PE0, PD4, all reset lines, chip selects and bus pins low, gates Timer0/1,
UART0 and SSI0, and deep-sleeps. It arms falling-edge wake on PE3/PE4. The IR pin's
interrupt stays armed too, so remote activity also wakes the MCU for a 200 ms window. Any
key decoded while in standby powers on.

LEDs: PC6 amber, PC7 green. Start-up state 0 toggles amber every 62 ms: the fast amber
blink seen whenever the module is absent.

## Settings page (0xFC00): layout and the values in this unit
| Byte | Meaning | Value in dump |
|---|---|---|
| 0x00 | volume, source 1 (clamped to 19-32 at boot) | 24 |
| 0x04 | bootloader update flag | 0 |
| 0x05 | volume, source 0 (AUX) (clamped to 19-32 at boot) | 24 |
| 0x07-0x0b | EQ bands | 0 |
| 0x0c | DBB | 1 |
| 0x0d | EQ mode | 1 |
| 0x0e | FullSound | 0 |
| 0x10 | muted at save (only written by the dead save-and-reset block) | 0 |
| 0x11 | warm-restart marker: `main` writes 2 on every boot, only dead code writes 1 | 2 |
| 0x12 | skip unmute on warm restart (dead code only) | 0 |
| 0x13 | validity marker 0xd7 | 0xd7 |
These are the factory defaults written by `eeprom_clear`, consistent with the factory reset
logged on 2 Nov.

## Firmware defects and oddities found
- Bootloader `boot_settings_write` erases the settings page and writes back 32 uninitialised
  stack bytes: every OTA update wipes user settings (app then restores defaults).
- GPIO-B, GPIO-D and SSI0 interrupt handlers exist but those interrupts are never enabled.
- UART0 receive data is buffered and never read.
- LED routines write PD7, which is never configured as an output.
- I2C ACK is ignored; writes to the absent device at 0x34 are silent.
- Long Reset with the module up enters a factory test loop that needs a UART loopback.
- Two calls around standby (`stub_nop`, earlier called `power_rail_ctrl`) point at an
  empty function.
- Found in pass 3:
  - The warm-restart path in `main` and the save-and-reset block it depends on are dead
    code. The block's trigger byte is never set.
  - BCO state 1's 1 s check is inverted, so a stall of over 1 s there leaves the machine
    stuck.
  - `bco_read_register` never initialises its retry counter, so the 64-try limit depends
    on a leftover register value.
  - `dsp_send_cmd5` stores two bytes at one offset. This is harmless with the zero
    arguments it gets.
  - `iap_report_settings` is missing two `break`s. A request for DBB also reports the EQ
    mode and all five bands.
  - `amp_init_tas5710` skips the 50 ms wait after the trim write and sets a reserved bit
    when it exits shutdown.

## Failure chain (current understanding)
```
module never sends its first message (PC5 stays low, held by the MCU's own pull-down)
 -> bco_init_state_machine never leaves state 0 (no timeout, no module-absent mode)
 -> g_sys_ready stays 0, so every DSP and module write is skipped
 -> dsp_boot never runs and the amp is never unmuted (only state 7 does either)
 -> silence on every source, including AUX (which is the selected source)
```
Forcing past the gate over JTAG shows a **second, separate problem**:
- **The DSP boots fine without the module.** In four forced runs with a dead module,
  `dsp_boot` passed all five boot checks 51 times out of 51 (`Fullsound Off` after every
  `DSP_reset`).
- **About 5 s after each boot it stops accepting writes.** SCP_BSY stays low for over
  500 ms. The 200 ms check in `module_poll` then reboots it, in a loop that repeats about
  every 6 s.
- **With the module alive the DSP kept running and AUX played.**

The forced runs could not have made sound in any case, because nothing but state 7
unmutes the amp.

The DSP configuration above says what the DSP needs from outside: a master clock on
DAO_MCLK and bit/word clocks on DAI2. Its core runs from its own crystal (Y201).
**Bench-confirmed (2026-11-05): the module was the audio clock master.** DSP pin 25 beeps
to a J200 contact, the converter is strapped as a clock slave (MD0/MD1 to GND) and its bit
clock (pin 8) also goes to J200. DSP pin 25
connects directly to the converter's system clock, through 100 Ohm to the amp's master
clock, and directly to the `AMP_MCLK` pad by J200. It does not connect to the DSP's crystal
output (pin 43). The module was the audio clock master for the DSP, the AUX ADC and the
amp, or a part on its side of the board was. Two more things fit:
- **The sample rate.** The firmware tells the DSP the audio runs at 44.1 kHz, but the only
  audio crystal (Y201, 24.576 MHz) is 48 kHz-family. So 44.1 kHz clocks had to come from
  elsewhere.
- **The board.** The `AMP_MCLK` test pad sits among the module's signals on the board back.

Without those clocks the DSP's audio engine cannot run. **The stall about 5 s after boot
is a full message queue** (bench, 2026-11-05). The DSP accepts 32 messages after
KICKSTART and never processes them, so SCP_BSY then stays low. The firmware's boot sends
9 messages, and the 200 ms volume check fills the rest in about 5 s. The details are in FINDINGS.md, "The DSP boots without the module" and "Can the
clocks be fixed in firmware".

**Firmware fix options:**
- **MCU gate and unmute.** Patching these is straightforward.
- **DSP output master clock and input clocks.** The DSP can generate its own master clock
  and clock its inputs from its own output clocks. Neither manual gives the configuration
  words, so they need experimenting.
- **The AUX ADC.** If it is a clock slave wired only to the module's lines, firmware cannot
  clock it, and a jumper or external clock is needed.

The board wiring decides which applies. The photos cannot trace it, because the nets drop
into inner layers. A continuity check can.

## Board parts and probe points
Annotated photos: `images/annotated/`. They show which chip is which on the component side
(`top-chips.jpg`), the back-side test pads (`back-pads.jpg`), and close-ups of the pins to
probe on the DSP, amp and AUX converter. Positions below are for the component side held
with J200 at the top edge. Pin positions were measured on grid crops of the full-resolution
photos (`annotate.py`).

| Ref | Part | Role | Where |
|---|---|---|---|
| U211 | TI LM3S800 | MCU running the firmware | lower left of centre |
| U210 | Cirrus CS48520 | audio DSP | centre of the board |
| U201 | TI TAS5710 | class-D amplifier | right of the DSP; its heatsink is on the back |
| U209 | TI PCM1808 | AUX analog-to-digital converter | upper left, beside two tantalum caps |
| U207 | TL072 | AUX input op-amp | just below U209 |
| J200 | board-to-board connector | Wi-Fi/AirPlay module | top edge |
| U203 | unknown QFN | near the module | right of J200 |
| U208 | empty SOIC-8 footprint | probably an unfitted EEPROM | below the DSP |
| Y201 | 24.576 MHz crystal | DSP reference clock (firmware sets XTI = 24.576 MHz) | back side |
| P210 | 6-pin header | JTAG | back side |

**Finding pin 1** (all three chips have 0.5 or 0.65 mm pitch; a needle on the probe helps):
- **U210 DSP.** The dot is at the lower-left corner. Pin 1 is the left-most pin of the
  bottom row. Count left to right along the bottom (1-12), up the right side (13-24), right
  to left along the top (25-36), and down the left side (37-48).
- **U201 amp.** The marking is upside down and the dot is at the upper-right corner. Pin 1
  is the right-most pin of the top row. Count right to left along the top (1-12), down the
  left side (13-24), left to right along the bottom (25-36), and up the right side (37-48).
- **U209 converter.** The marking reads bottom to top. Pin 1 is the bottom pin of the right
  side. Count up the right side (1-7), then down the left side (8-14).

| Signal | U210 DSP | U201 amp | U209 converter | Back-side pad |
|---|---|---|---|---|
| master clock | pin 25: right-most, top row | pin 15: 3rd from top, left side | pin 6 (SCKI): 2nd from top, right side | `AMP_MCLK`, `AMP_MCLK1` |
| crystal out (24.576 MHz) | pin 43: 7th from top, left side | | | |
| input bit clock | pin 18 (DAI2_SCLK): 7th from top, right side | | pin 8 (BCK): top, left side | `BR_BCLK` |
| input word clock | pin 17 (DAI2_LRCLK): 8th from top, right side | | pin 7 (LRCK): top, right side | `BR_LRCK` |
| output bit clock | pin 23 (DAO_SCLK): 2nd from top, right side | pin 21: 9th from top, left side | | `AMP_CLK` |
| output word clock | pin 21 (DAO_LRCLK): 4th from top, right side | pin 20: 8th from top, left side | | `AMP_LRCLK` |
| converter mode | | | pins 10/11 (MD0/MD1), 12 (FMT): 3rd-5th from top, left side | |
| converter power | | | pin 4 = 3.3 V, pin 5 = GND: 4th and 3rd from top, right side | |

**Continuity checks, board unpowered.** About 100 Ohm instead of 0 means a series resistor
sits in between.
1. **U210 pin 25** to U201 pin 15, U209 pin 6 and the `AMP_MCLK` pad. This shows who shares
   the master clock.
2. **U210 pin 43** to the same three points. This shows whether the crystal clock already
   reaches them.
3. **U210 pins 18/17** to the `BR_BCLK`/`BR_LRCK` pads and U209 pins 8/7. This shows
   whether the module clocked the DSP input and the converter.
4. **U210 pins 23/21** to U201 pins 21/20 and U209 pins 8/7. This shows whether the DSP's
   own output clocks reach the converter.
5. **U209 pins 10, 11, 12** to pin 5 (GND) and pin 4 (3.3 V). Both mode pins low means the
   converter is a clock slave; either high means it makes its own clocks.

### Audio clock and data wiring (bench, 2026-11-05)
| Line | Source | Goes to |
|---|---|---|
| master clock | module (J200), pad `AMP_MCLK` | DSP pin 25, converter pin 6, amp pin 15 (via 100 Ohm) |
| input bit clock | module, pad `BR_BCLK` | DSP pin 8, converter pin 8 |
| input word clock | module, pad `BR_LRCK` | DSP pin 6, converter pin 7 |
| AUX audio data | converter pin 9 | DSP pin 15 (via 33 Ohm) |
| AirPlay audio data | module, pad `BR_SD` | DSP pin 10, DAI1_DATA0 (bench, 2026-11-09) |
| amp bit/word clock, data | DSP pins 23/21/20 (output port, DSP is master) | amp pins 21/20/22 (not measured) |

The module supplied all three clocks. Without it no part of the audio chain is clocked.
The fix plan is in FINDINGS.md, "Fix plan: replace the module's three clocks".

The replacement source is the Atom Lite (`atomclock/`): G22 to `AMP_MCLK`, G19 to `BR_BCLK`, G23
to `BR_LRCK`, G33 to `BR_SD`, all four from one audio PLL. It sends left-justified 24-bit data,
silence by default, and a 441 Hz test tone from its button (FINDINGS.md, "Atom firmware").

## Open hardware questions (need the board)
1. What drives **PE2** (forces AUX)? Not on the AUX cable.
2. What drives **PB6** (module-available gate)?
3. Which rails do **PE0** and **PD4** switch, and what is **PB7**?
4. Is there anything at I2C **0x34**? (Code expects it; photos show none.)
5. Identity of **U203** (QFN near J200; marking unreadable in photos).
6. **Decisive:** how are the audio clocks wired? Run the continuity checks in "Board parts
   and probe points" above.
   Powered, with the module unplugged, the scope can then confirm there is no clock on
   `AMP_MCLK` and `BR_BCLK`/`BR_LRCK`.
7. Does PD2 (SCP_IRQ) drop just before the DSP stalls after a forced boot? If so, read the
   DSP's unsolicited message over JTAG.
