# LM3S800 firmware architecture

Reverse-engineered from `firmware/lm3s800-flash.bin`
(sha256 `a78c9354…1ae70`, 64 KB, read over JTAG, not read-protected).

Built with TI StellarisWare — driverlib assert strings for `flash.c`, `gpio.c`,
`i2c.c`, `interrupt.c`, `ssi.c`, `sysctl.c`, `timer.c`, `uart.c` are all present.

## Flash map
| Range | Contents |
|---|---|
| `0x00000`–`0x013ff` | **bootloader**. Reset handler sets VTOR to 0x1400 and jumps there. Parts copy themselves to RAM (`0x20000601`, `0x20000719`, `0x2000075f`) so flash can be erased — field-updatable. |
| `0x01400`– | **application**, own vector table |
| `0x09730` +`0x928` | **DSP program block 1** (2344) |
| `0x0a058` +`0x2590` | **DSP program block 2** (9616) |
| `0x0cce0` | **volume/gain table**, 32-bit entries indexed by volume (0x0, 0xa75, 0x10d3b, 0x3050c, …) |
| `0x0cde0` / `0x0cde4` | DSP command templates used by the volume and verify paths |
| `0x0ce0c` | 16-word DSP block sent by the `Switch to iPod_iPhone` path |

**The factory DSP program and tuning live in MCU flash**, not on the module — so they
survive in our dump regardless of the module's fate.

## Key RAM variables
| Address | Meaning |
|---|---|
| `0x2000005d` | **system-ready flag — the master gate.** `0x3500`, `0x362c` and `0x8ff0` all return immediately when clear, silently discarding every DSP and amp write. Set only on the BCO success path. Any non-zero value works (all checks are `cbz`/`cbnz`). |
| `0x2000005f` | current source index |
| `0x20000060` | non-zero makes `0x36a8` (DSP boot) return immediately |
| `0x2000008e` | **DSP error flag, sticky.** Once set, `0x388c` fails instantly forever until cleared. |
| `0x2000015c` | BCO_Init state machine state (0–8) |
| `0x2000005c` | current volume index into `0xcce0` |
| `0x200000e6` | per-source volume array |
| `0x200000f0` | millisecond tick |
| `0x20000324` | module SPI receive buffer |

## Pin map
| Pin | Direction | Role |
|---|---|---|
| PC5 | in, **no pull-up** | module NIRQ (active low). Floats with a dead module — the original blocker. |
| PC4 | out | module SPI chip select |
| PA3 | out | DSP SPI chip select |
| PD1 | out | **DSP reset** (pulsed low 10 ms, high 20 ms by 0x3588) |
| PB0 | out | driven low at the start of DSP boot; role not yet identified |
| PB2 / PB3 | out | driven during SPI sequencing |
| PD3 | in, pull-up | DSP handshake, waited **HIGH** |
| PD2 | in, pull-up | **DSP data-ready**, waited LOW with the DSP selected, immediately before reading its reply. Stuck high — the DSP never signals ready. |
| PC0–PC3 | alt fn | JTAG |

## Buses
One hardware **SSI0** engine (`0x40008000`) is shared; the device is selected by chip
select. Both the DSP path (`0x4e08`) and the module path (`0x9198`) funnel into `0x78f8`.

The module protocol uses **byte stuffing**: `0xFF` → `0x27 0x01`, `0x27` → `0x27 0x27`.
Packets are: type byte (1 or 3), then 3 bytes, with payload length `b3<<8 | b2`.

Volume is implemented **in the DSP**, not the amp: `0x8bc4` looks up a gain word in
`0xcce0` and sends it over SPI. The TAS571x behaves as a dumb power stage.

## Function map
| Address | Role |
|---|---|
| `0x36a8` | DSP boot — a **strict handshake**, see below |
| `0x3588` | DSP reset pulse on PD1 |
| `0x35bc` | send a 5-byte command (leading `0x80`) to the DSP |
| `0x37dc` | send `0x81`, read 4 status bytes, compare. Returns **0 on match, 1 on failure** |
| `0x3500` | send N words to the DSP over SPI (PA3 CS) |
| `0x362c` | DSP SPI transaction / verify |
| `0x388c` | handshake wait: arg 1 → PD3 HIGH, else PD2 LOW, 500 ms timeout, sticky error |
| `0x32f0` | verify wrapper: on failure prints `DSP_reset`, calls `0x36a8`, **clears the ready flag** |
| `0x8bc4` | set volume (prints `MasterVolume=%d`) |
| `0x8ff0` | send a command byte to the module (PC4 CS) |
| `0x9198` | module SPI byte with escaping |
| `0x7c08` | printf to UART0 |
| `0x5509` | `Switch to iPod_iPhone` path |
| `0x9440` | main init; sets the ready flag and state 8 on BCO success, clears both on failure |

## DSP boot is a strict handshake (0x36a8)
```
1. 0x3588            reset pulse on PD1 (low 10 ms, high 20 ms)
2. 0x35bc(0x80,...)  send command 0x80
3. 0x37dc(0,0,0,1)   read status, expect (0,0,0,1)   <-- ABORTS IF NOT
4. 0x3500(0x9730, 0x928)   upload program block 1
5. 0x37dc(0,0,0,2)   read status, expect (0,0,0,2)   <-- ABORTS IF NOT
6. 0x35bc(0x80,...)  command 0x80 again
7. 0x37dc(0,0,0,1)   expect (0,0,0,1)
8. 0x3500(0xa058, 0x2590)  upload program block 2
```

**Correction to an earlier note in FINDINGS.md:** it is *not* true that the program is
transmitted regardless of whether the DSP is listening. `0x3500` does ignore its own PD3
wait, but `0x36a8` aborts at step 3 when `0x37dc` fails. Since the DSP never responds,
**the DSP program has never actually been uploaded** in any attempt so far.

## GPIO pins written by the application
Recovered by decoding every `GPIOPinWrite` call site (heuristic — reads the `movs`
immediates preceding each `bl 0x4dd0`):

`PB0 PB1 PB2 PB3 PB6 PC3 PC4 PC5 PC6 PC7 PD1 PD3 PD4 PD7 PE0`

## The failure chain
```
module dead -> PC5 floats low -> BCO_Init never passes
             -> 0x2000005d never set
             -> every DSP/amp write silently discarded
             -> DSP never programmed, amp never unmuted
             -> silence from every source, AUX included
```
Forcing the flag breaks the first half, and the amp does come out of shutdown — but the
DSP still never answers on PD2/PD3, so `0x36a8` aborts at its first status read and the
DSP program is never uploaded.

A **24.576 MHz** can (512 x 48 kHz) sits on the *back* of the mainboard, so the board has
its own audio master clock and the module never supplied it. Why the DSP does not respond
is still open: the oscillator may not be running, the DSP may not be powered, or it may
be faulty.
