# Reference: how the NS2 works, and what the patches change

## Hardware
Active (right) speaker, mainboard `NOCS NS2 VM1.0 MAINBOARD A16-60201-1`.

| Ref | Part | Role |
|---|---|---|
| U211 | TI Stellaris **LM3S800**, Cortex-M3, 64 KB flash, 8 KB RAM | system MCU: power, buttons, IR, LED, DSP and amp control |
| U210 | Cirrus Logic **CS48520** | audio DSP; RAM-based, its 13.7 KB image is uploaded by the MCU at every boot |
| U201 | TI **TAS5710** | stereo class-D amplifier, I2S in, I2C control; drives both speakers of the pair |
| U209 | TI **PCM1808** | AUX ADC, clock slave (MD0/MD1 to GND) |
| U207 | TL072 | AUX input buffer |
| Y201 | 24.576 MHz crystal | DSP core clock (PLL to 152 MHz) only |
| J200 | board-to-board | BridgeCo DM-series AirPlay module (`CR870-2N` Wi-Fi card) |

![Component side](../images/annotated/top-chips.jpg)

Supply: 18 V, 3.3 A adapter with a 5.5 × 2.1 mm plug for the amplifier, and an on-board
3.3 V rail.

## Signal chain
```
                 AMP_MCLK (11.2896 MHz) ─┬─> DSP DAO_MCLK (pin 25) ──> DSP output port ──> TAS5710 (I2S)
 module / ESP32 ─┤                       ├─> PCM1808 SCKI
                 │                       └─> TAS5710 MCLK (100 Ω)
                 ├─ BR_BCLK, BR_LRCK ──────> DSP DAI1 (pins 8, 6) and PCM1808 BCK/LRCK
                 └─ BR_SD ─────────────────> DSP DAI1_DATA0 (pin 10)        "source 1"
 AUX ──> TL072 ──> PCM1808 DOUT ──(33 Ω)──> DSP DAI1 data (pin 15)          "source 0"
```
- **Who drives the clocks:** the DSP's hardware configuration makes its input port and
  DAO_MCLK clock **slaves**.
- **Consequence:** whatever sits on J200 provides the master, bit and word clocks for the
  whole chain, AUX included. With the module dead, nothing is clocked.
- **What the DSP's own clock does:** the DSP boots and runs from its own crystal. But
  without input clocks it stops servicing its control port after accepting about 32
  messages, about 5 s after boot.

The traced connections at the chips:

![CS48520 DSP pins](../images/annotated/dsp-u210-pins.jpg)

![PCM1808 AUX converter pins](../images/annotated/adc-u209-pins.jpg)

![TAS5710 amplifier pins](../images/annotated/amp-u201-pins.jpg)

DSP input format, from the firmware's configuration messages:
- left-justified, 24 bits in 32-bit slots, 64 fs;
- left channel while LRCK is high;
- 44.1 kHz (SAMPLE_RATE = 1).

## Why a dead module silences everything
- **The gate in the stock firmware.** The module state machine's state 0 waits for
  **PC5** (`NIRQ`, MCU pull-down) to go high. It has no timeout. Only state 7 sets the
  ready flag, runs `dsp_boot`, sets the volume and unmutes the amp.
- **The clocks.** Even when forced past that gate, there are no clocks (above).

## LM3S800 pin map

| Pin | Role |
|---|---|
| PA0/PA1 | UART0 log, 115200 8N1 (service connector) |
| PA2/PA4/PA5 | SSI0 SPI, shared by DSP and module (921.6 kHz, mode 3) |
| PA3 | DSP chip select |
| PB0 | amplifier reset |
| PB1 | module reset |
| PB2 / PB3 | bit-banged I2C SCL / SDA (TAS5710 at 0x36) |
| PB6 | "module available" (pull-up), gates the stock state machine |
| PC0–PC3 | JTAG (P210) |
| PC4 | module chip select |
| PC5 | module NIRQ (pull-down); with the patch: "digital input active" |
| PC6 / PC7 | LED amber / green |
| PD1 | DSP reset |
| PD2 | DSP SCP_IRQ (low = reply ready) |
| PD3 | DSP SCP_BSY (high = ready) |
| PD4, PE0 | power enables (low in standby) |
| PD5 | Reset button |
| PE1 | IR receiver, Philips RC-5 |
| PE2 | no pull, floats without the module. Stock: high while in source 1 means "switch to AUX" |
| PE3 | Setup button; held at power-on enters the UART bootloader |
| PE4 | Power button |

## Flash map (stock vM1.0)

| Range | Contents |
|---|---|
| `0x0000–0x13FF` | bootloader: TI serial loader on UART0 if the app is invalid or Setup is held at power-on; XMODEM update from the module if settings byte 4 is 1 or 2 |
| `0x1400–` | application |
| `0x9730–0xCCDF` | DSP image: two `.ULD` overlays, hardware config `0xCC40`, firmware config `0xC5E8`, KICKSTART `0xCCD8` |
| `0xCCE0` | volume gain table, 64 × 32-bit |
| `0xCE0C` / `0xCE1C` | DSP input routing: source 1 (BR_SD) / source 0 (AUX) |
| `0xD3F4–0xFBFF` | **free**; the patch lives at `0xD400` |
| `0xFC00–0xFFFF` | settings page: volumes, EQ, FullSound, validity marker |

DSP boot (`dsp_boot`) follows the CS485xx slave-boot flow:
1. PD1 reset pulse.
2. `SLAVE_BOOT` (0x80000000), first overlay; `BOOT_START` / `BOOT_SUCCESS` checks.
3. `SLAVE_BOOT`, second overlay.
4. `SOFT_RESET` (0x40000000), then `APP_START`.
5. The configuration blocks, the input routing, FullSound and the volume.
6. TAS5710 init over I2C. It ends muted, and `amp_set_unmuted(1)` writes register 7 = 0x30.

## The speaker patch (`speaker-firmware/nocs.c`)
Five `BL` instructions in `main` are redirected to new code at `0xD400`:

| Call site | Stock | Patch | Does |
|---|---|---|---|
| `0x94DA` | `settings_write_u8(0x11, 2)` | `nocs_init` | clears the patch state (RAM at `0x20001F00`), then the stock call |
| `0x94E8` | `bco_init_state_machine` | `nocs_task` | audio up without the module: `dsp_boot`, AUX level, amp unmute, retry every 2 s; input selection |
| `0x94F2` | `module_poll` | `nocs_poll` | only the DSP watchdog (rewrites one gain parameter every 200 ms, reboots the DSP on a handshake timeout); no module reads |
| `0x9520` | `status_led_and_aux_task` | `nocs_status` | stock bookkeeping, undoes the floating PE2's "switch to AUX", drives the LED |
| `0x9524` | `key_event_handler` | `nocs_keys` | Setup = input mode, IR volume and mute on both inputs, module-only keys ignored |

Why not just force the module state machine to state 7:
- with the module gone, `module_poll` reads its status byte from a floating SPI line;
- the values `0x23`/`0x26` set settings byte 4 and jump to the bootloader;
- every later boot would then wait for a firmware update from the module.

**Behaviour**
- **Inputs:** automatic is digital while PC5 is high, AUX otherwise, with a 200 ms
  debounce and the volume muted during the switch.
- **Setup button:** a short press cycles automatic → AUX → digital. A manual choice lasts
  until standby.
- **LED:** steady amber while audio starts, and amber blinking at 2 Hz for 15 s after a DSP
  failure. Otherwise off, standby included. An input-mode change gives two flashes: amber
  = AUX, green = digital, both = automatic.
- **Keys:**
  - The IR remote's volume and mute act on the DSP for both inputs, with the volume kept
    per input.
  - The source keys select AUX or digital; the same key again returns to automatic.
  - Ignored, because they only served the module: Setup long, Reset, Setup + Power, and
    transport keys.
- **AUX level:** the AUX volume is pinned to `NOCS_AUX_STEP` at every start-up, because the
  stock code clamps stored volumes to steps 19–32.

## The streamer's clocks (`streamer/patches`, `atomclock`)
```
APLL 90.3168 MHz  (sdm2 5, sdm1 8, sdm0 28, o_div 0: 40 MHz × 9.031684 / 4)
 ├─ I2S0 /8 = 11.2896 MHz ─ /4 ─> BCLK 2.8224 MHz, LRCK 44.1 kHz, data   (D32 Pro: GPIO 26/25/22)
 └─ I2S1 /4, bit clock /2 ─────> MCLK 11.2896 MHz                       (D32 Pro: GPIO 21)
```
- **Exact ratios:** both I2S blocks divide the same PLL by integers, so the ratios are
  exact. Only the phase between MCLK and BCLK is arbitrary, and the PCM1808 and the DSP
  accept that.
- **Why the APLL:** the default I2S clock source on the original ESP32 is PLL_F160M with a
  fractional divider, which gives cycle-to-cycle jitter of one 6.25 ns period. That clock
  would also drive the AUX converter.
- **Measured:** at every boot the firmware counts its own pin edges: 44.100 kHz, ratios
  256 / 64.
