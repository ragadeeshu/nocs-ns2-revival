# NOCS NS2 Air Monitor — UART findings

Port: `/dev/cu.usbserial-0001` (CP2102), **115200 8N1**, listen-only (adapter RX -> board TXD).
Board TXD pad on the 4-pad header next to U211 (LM3S800) is confirmed working.

Only a **DC power cycle** produces a cold boot log. The front power button is a soft
function handled by firmware and does not reproduce the full banner.

## Cold boot (DC power applied) — 2026-11-02

```
Power On
SysCtlResetCauseReason = 0x0
nocs Firmware Version is vM1.0
Update Time is 2011-11-10
MasterVolume=0
MasterVolume=0
MasterVolume=24
Switch to MP3
```

Leading bytes `00 c0 00` are the line settling as the rail comes up, not data.

- `ResetCauseReason = 0x0` -> clean power-on; no watchdog loop, no brownout.
- MCU sets MasterVolume=24 unaided -> it is configuring the DSP/amp over I2C by itself,
  with no help from the AirPlay module. Good for the "keep the original brain" plan.
- `Switch to MP3` -> firmware selects the network/AirPlay source at boot. Never AUX.

## Interaction test (running firmware, no DC cycle)

| Action | Log output |
|---|---|
| power button (1st press) | `Power Down` |
| power button (2nd press) | `\x00`, `Power On`, `SysCtlResetCauseReason = 0x0` **then stops** |
| setup button | `WPS key enable1` |
| reset button, short press | `Reset1` |
| reset button, long press | *(nothing)* |
| AUX cable inserted | *(nothing)* |
| AUX connected to phone, audio playing | *(nothing)* |
| AUX unplugged | *(nothing)* |

### Conclusions
1. **No jack detect.** AUX insertion and audio are entirely invisible to the MCU.
   Nothing in the user-accessible controls triggers a source change.
2. **Source is stuck on MP3.** The DSP is told to listen to the dead module's input.
   This is the leading explanation for AUX silence.
3. **Setup button = WPS**, i.e. still bound to the Wi-Fi module.
4. **Soft power-on boot is truncated** vs cold boot — stalls after the reset-cause
   line. Unexplained; may share a cause with the audio problem.

## UART is output-only (tested 2026-11-02)

With adapter TX wired to the board's RXD pad, 13 inert probes (`CR`, `LF`, `CRLF`,
`?`, `help`, `h`, `HELP`, `menu`, `version`, `status`, `ESC`, `Ctrl-C`, `Tab`) all
returned **zero bytes**. The run was gated on first seeing a cold boot log, which
arrived byte-identical at 167 bytes, so the RX path was proven good before any probe
was sent. There is no debug console and not even character echo.

Also settled: the truncated boot seen earlier is specific to the **soft** power-button
cycle. Cold DC power-ons are reproducible and always emit the full banner.

## Binary service protocol hunt (in progress, 2026-11-02)

The 4-pin UART header is routed to a **service connector on the back of the cabinet**,
3.3V included. That is a factory service/firmware-update port, which argues strongly
for a bidirectional binary protocol even though no ASCII console exists. TI shipped a
standard Stellaris serial bootloader that autobauds on `0x55 0x55` and replies with a
single byte `0xCC` (ACK) or `0x33` (NAK) — invisible to ASCII probing.

All four candidate states have now been tested and none responds: **there is no
serial bootloader reachable on this port.**

`stellaris_bl.py` hunts for it. It can only ever send PING (0x20) and GET_STATUS
(0x23); DOWNLOAD, SEND_DATA, ERASE, RUN and RESET are deliberately not implemented, so
it cannot modify flash.

| State tested | Result |
|---|---|
| cold DC power-on, sync blasted throughout | **no bootloader.** 167 bytes, all normal boot log |
| standby (soft power-off) | **no bootloader.** Trigger confirmed via `Power Down`, 60s of sync, zero response |
| button held during power-on | **no bootloader.** Setup and reset both held through power-on, 493 bytes, all normal boot output |
| MCU powered from service connector 3.3V alone | **no bootloader.** 90s+, zero bytes. The 3.3V pin appears to be an LDO *output* (board supplies 3.3V to the service tool), not a power input |

Watch out: `0x33` is ASCII `'3'` and matched on the `3` in `Switch to MP3`, producing a
false NAK hit. The detector now ignores `0x33` inside a >90%-printable chunk.

### Methodology note
Three runs were wasted on timing — the board was power-cycled outside the capture
window, producing fake negatives. Every probe script is now **gated on a control
signal** (`--wait-boot`, `--wait-text`): it waits to observe proof the trigger actually
happened, and aborts rather than report a negative it cannot back up.

## The audio init path — `BCO_Init` (seen once, 2026-11-02)

One run, and so far only one, produced the audio subsystem actually initialising:

```
[119.36] BCO_Init_waitting_for_high=1
[123.20] BCO_Init_wait4s=1
[123.74] MasterVolume=24
         Fullsound Off
[124.24] DMxxxxStatus (Reg 17) [2]=21
         DMxxxxStatus (Reg 17) [3]=0
[127.59] EEPRom_clear
         MasterVolume=24
```

Why this matters:
- **`BCO_Init_waitting_for_high`** — firmware waits for a line to go HIGH before
  bringing up audio, then deliberately waits 4 s. This is almost certainly the
  handshake with the AirPlay module, i.e. the answer to "what is the MCU waiting for".
  If that line can be driven, audio init may complete with the module absent.
- **`DMxxxxStatus (Reg 17)`** — MCU *reads back* an audio chip register over I2C, so
  the bus works in both directions and the chip ACKs.
- **`Fullsound Off`** — DSP feature toggle (FullSound = Philips enhancement licensing).
- **`EEPRom_clear`** — non-volatile settings storage exists and got wiped.

### Trigger: not yet identified
| Hypothesis | Tested | Result |
|---|---|---|
| long reset press on a running board | yes | nothing (8 bytes, `Reset1` only) |
| reset held through power-on | yes | plain 167-byte boot, no `BCO_Init` |
| boot following an abnormal/truncated boot | **not yet** | — |

Ruling out reset-hold: the boot at t=132.77 in the `btnhold` run printed
`Reset\r\nReset1` — that is the reset-held-at-power-on signature. The boot at
t=109.0 that *preceded* `BCO_Init` had no such line, so it was a plain power-on.

Current hypothesis: `BCO_Init` is a **recovery path** that runs on the boot following
an abnormal one. In the `btnhold` run the preceding boot (t=55.8, setup held) was
truncated — `Power On` + reset cause then nothing, the same truncation seen after a
soft power-button cycle.

## ROOT CAUSE (strong candidate, 2026-11-02)

**The amp never leaves shutdown, because audio bring-up never runs.**

Measured with the speaker powered and fully booted:

| Point | Reading |
|---|---|
| main supply | ~18 V (present) |
| 3.3 V rail | ~3.3 V (present) |
| both speaker output terminals, to GND | **0 V** |

A bridged class-D on an 18 V rail parks each output at ~Vcc/2 (~9 V) while switching
and 0 V in shutdown. Rails are healthy, so 0 V means the TAS571x is genuinely held
in shutdown — not unpowered.

This gives one coherent explanation for the entire fault:

`BCO_Init_waitting_for_high` is the firmware waiting on a handshake line before it
initialises audio. With the AirPlay module dead that line never goes high, so audio
bring-up never runs: DSP unconfigured, amp never unmuted, **nothing plays from any
source**. `MasterVolume` / `Switch to MP3` print every boot because they are just
bookkeeping; the real audio init (`BCO_Init` -> `Fullsound` -> `DMxxxxStatus`) ran
exactly **once in eleven boots**. This also explains AUX silence independently of
source selection.

### Why it fired once and never again
With the module unplugged the handshake input likely **floats**. A floating CMOS input
reads high or low depending on noise and leakage, so `BCO_Init` running once was
probably the line floating high by chance — not a gesture we failed to identify.
Five gestures were tested (long reset press, reset held through power-on x2,
setup held through power-on, boot-after-truncated-boot) and none reproduced it.

Note the setup-held boot is itself non-deterministic: once it printed
`Power On` + reset cause (40 bytes), another time it printed nothing at all.

### Boot-prefix tells cold from soft power-on
- cold boot (DC applied): prefix `\x00\xc0` or `\x00\x80`, then `\x00`, full banner
- soft power-on (power button): prefix `\x00` only, prints `Power On` + reset cause
  and **nothing else** — no banner, no `MasterVolume`, no `Switch to MP3`

This is deterministic (observed 3x consecutively) and is **not** a fault. It also means
the first boot in the `btnhold` run was a *soft* power-on, not the setup-hold assumed
at the time, so the "boot after truncated boot" hypothesis was built on a misreading.

### Floating-input theory: not supported so far
5 further clean cold boots produced byte-identical logs and no `BCO_Init`. Running
total ~16 boots, **1 hit**, no reproducible trigger. Five hypotheses tested and dead.
Black-box probing of the trigger has been exhausted; further guessing has poor
expected value.

### Module presence makes NO difference (2026-11-02)
Three cold boots — module connected with antenna attached, module unplugged from
J200, module re-seated — produced **byte-identical** 167-byte logs.

This undercuts the "handshake with the AirPlay module" reading:
- The MCU cannot detect whether the module is present at all.
- Whatever `BCO_Init_waitting_for_high` polls is therefore almost certainly **not**
  the module, and not a J200 line.
- No BCO-related output appears in any configuration across ~19 boots, which suggests
  `BCO_Init` is **never called** on a normal boot, rather than being called and timing
  out silently.

So a pull-up on a J200 line would not have fixed this. The open question is no longer
"why doesn't the line go high" but **"what calls `BCO_Init`, and why isn't it reached"**.
That is a firmware question, answerable only by reading the firmware.

Antenna attachment made no difference either, as expected — the gate is not RF-related.

### The project now reduces to one task
**Find out what calls `BCO_Init` and why it is never reached.** Audio bring-up is the
only thing standing between a healthy board and working sound: the DSP never gets
configured and the amp never leaves shutdown. The call site is in LM3S800 flash.

Route: **Raspberry Pi as a bit-banged JTAG adapter** via OpenOCD — no purchase needed.
See `openocd-pi-lm3s800.cfg` and `dump-firmware.sh` (halt + dump_image only; no erase,
no write, no unlock).

## Where this leaves us

The firmware cannot be driven from outside. `Switch to MP3` at boot means the DSP is
already configured to listen to the **module's I2S input on J200** — which reframes the
problem usefully: rather than fight to switch the source to AUX, feed the source the
DSP has already selected, by injecting I2S at J200. That keeps the factory tuning
intact and needs no firmware change at all.

## Open questions
- How did the original product ever switch to AUX? Candidates: a command from the
  AirPlay module over J200, or a path not exposed on the user controls.
- Does the MCU actually finish configuring the DSP and **unmute** the TAS571x, or does
  it stop short because the module never reports ready? `MasterVolume=24` suggests it
  gets at least that far.
- I2S clock topology at J200: was the module master or slave? Decides whether an
  injected source needs to generate BCLK/LRCLK or follow the board's.
- Where is the DSP program stored: LM3S800 flash, or the module?

## "BCO" identified — it IS the Wi-Fi module (2026-11-03)

Photo `images/board-01.jpg` shows the Wi-Fi card's label:

```
Model: CR870-2N  Mfg 100
IC: 4491A-CR8702N
FCC ID: PPQ-CR8702N          BCO
```

**`BCO` is printed on the module.** So `BCO_Init_waitting_for_high` is the firmware
waiting on the *module's* ready line, exactly as originally suspected — the handshake
reading was right even though the floating-pin explanation was wrong.

### What this changes
The single successful `BCO_Init` was most likely the **module briefly coming alive**,
not a floating input. That reframes the module from "dead" to "intermittent", and makes
these worth checking before any firmware work:
- Is the module getting power through J200 at all?
- Do the module's own regulators produce their rails?
- Does its ready line ever assert?

A module that is merely unpowered (failed regulator, bad solder joint, corrosion on the
J200 contacts) would be a far cheaper fix than patching firmware.

Note the board stack: mainboard (blue) -> green daughterboard `NM-102-BB` / `BTI ML-2`
-> Wi-Fi card `CR870-2N`, under a shield marked `V92.1000`.

### Still not located
No 6-pin JTAG-style header appears in any of the five photos. The four plated holes
beside U211 are the UART header (`GND / RXD / TXD / 3.3V`, visible in `board-04.jpg`).

## FIRMWARE DUMPED AND ANALYSED (2026-11-03)

64 KB read over JTAG via Raspberry Pi 2 + OpenOCD. **Flash was not read-protected.**
`firmware/lm3s800-flash.bin`, sha256 `a78c9354...1ae70`. Chip: LM3S800 rev C2, Sandstorm.

JTAG header pin map (6-pin, pin 1 = square pad):
`1=3.3V  2=TCK  3=TMS  4=TDI  5=TDO  6=GND`

### Layout
The first **0x1400** bytes are a bootloader. The reset handler sets VTOR to 0x1400 and
jumps to the application there. The bootloader runs part of itself from RAM
(`0x20000601`, `0x20000719`, `0x2000075f`) so it can erase flash — i.e. the firmware is
field-updatable, which is what the service connector is for.

### Why string-reference searching initially failed
The code takes string addresses with **ADR** (`ADD Rd, PC, #imm`), not via literal
pools, so the addresses never appear as 32-bit words anywhere in the image. `analyze.py`
now searches for ADR/ADR.W as well as literal pools.

### "BCo" is BridgeCo
The module is a **BridgeCo** (DM-series) AirPlay/network audio module — hence
`DMxxxxStatus`, `BCo SPI Crashed`, `BCo Firmware Version`, `BCo_STATUS_NEEDS_REBOOT`.
The MCU talks to it over **SPI**, not a simple ready line. `DMxxxxStatus (Reg 17)` is a
register read from the BridgeCo chip — **not** from the DSP or amp as previously assumed.

### THE HANDSHAKE PIN IS PC5
Two independent sites confirm it:

```
00002ef8  movs r1, #0x20                  ; mask = bit 5
00002efa  ldr  r0, [pc, #0x340]           ; [0x0323c] = 0x40006000  (GPIO_PORTC)
00002efc  bl   #0x4c88                    ; GPIOPinRead(PORTC, 0x20)
00002f08  cbz  r0, #0x2f1e                ; low  -> skip
00002f0a  adr  r0, -> "BCO_Init_waitting_for_high=1"
```

```
00008c8c  movs r1, #0x20
00008c8e  ldr  r0, [pc, #0x2b8]           ; [0x08f48] = 0x40006000  (GPIO_PORTC)
00008c90  bl   #0x4c88
00008c9c  cbz  r0, #0x8ca6
00008c9e  adr  r0, -> "GetBCHost_NIRQPin High"  ; then returns early
```

**PC5 = BridgeCo NIRQ, active low.** High = nothing pending; low = module asserting,
firmware then reads register 0x11 over SPI. `BCO_Init` sits inside a 9-state machine
dispatched by `tbb [pc, r0]` at 0x2ee4.

### A second audio source exists in firmware
`Switch to iPod_iPhone` (0x05838) alongside `Switch to MP3` and `Auto Switch to AirPlay`.
The switch routine writes registers 0xDE/0xDF/0xE1/0xE2 on a device addressed as `0x48`:

```
movs r2, #0 ; movs r1, #0xe2 ; movs r0, #0x48 ; bl #0x8ff0   ; select register
movs r0, #5                  ; bl #0x9140                     ; write value
```

If those writes can be replayed or the path forced, the factory tuning stays intact.

## BREAKTHROUGH: the gate is open (2026-11-03)

### PC5 is floating, not driven
Live register reads on the running MCU (`read-gpio.sh`):

| Register | Value | Meaning |
|---|---|---|
| `GPIOCDIR` | `0xD0` | PC4/6/7 outputs, **PC5 input** |
| `GPIOCAFSEL` | `0x0F` | PC0-3 = JTAG |
| `GPIOCPUR` | `0xCF` | pull-ups on PC0,1,2,3,6,7 — **none on PC5** |
| `GPIOCDATA` | PC5 = **LOW**, 15/15 samples | the stuck line |

Enabling the MCU's *internal* pull-up (`GPIOCPUR |= 0x20`) lifts PC5 cleanly HIGH and
holds it. **Nothing is driving PC5 low — it floats.** The dead module simply never
drives the pin, and the board has no pull-up because the design relied on the module.

### The firmware advanced for the first time
With the pull-up held on, the UART produced output never seen in ~20 prior boots:

```
[   5.80] BCO_Init_waitting_for_high=1
[  20.78] Wait_for_Low1=1
```

Confirmed root cause, and confirmed the mechanism.

### The next gate is SPI, not GPIO
State 3 of the `BCO_Init` machine (handler 0x2f86) then does:

```
00002fc0  ldr  r0, [0x200000f0]   ; now
00002fc4  ldr  r1, [0x20000108]   ; timestamp
00002fcc  movw r1, #0x3a98        ; 15000 ms -> the observed 15 s loop period
00002fdc  adr  r0, -> "Wait_for_Low1=1"
00002fe2  bl   #0x916c            ; read a byte over SPI
00002fee  cmp  r0, #0xff
00002ff2  b    #0x2ed8            ; 0xFF -> restart the state machine
```

With no module the SPI read returns `0xFF` and the machine restarts every 15 s, exactly
as observed. A pull-up cannot satisfy this; the firmware now wants a conversation.

Packet shape is visible in the code: byte 0 = type (1 or 3), then 3 bytes, with
payload length = `b3<<8 | b2`, then that many bytes. `PC4` is an MCU **output** driven
during the exchange (`GPIOPinWrite(PORTC, 0x10, 0x10)`) — presumably host-ready or CS.

### State machine map
`tbb [pc, r0]` at 0x2ee4, state variable at **`0x2000015c`**:

| State | Handler |
|---|---|
| 0 | 0x02ef2 |
| 1 | 0x02f20 |
| 2 | 0x02f3a |
| 3 | 0x02f86 |
| 4 | 0x02f1e |
| 5 | 0x030b2 |
| 6 | 0x030e2 |
| 7 | 0x030e0 |
| 8 | 0x030de |

Main init at 0x9440 sets the state variable to 0 on the failure path and **8** on the
success path, alongside `BCO_start_up_finished=1` and flag `0x200000e8`.

### Two ways forward
1. **Patch the firmware** so audio bring-up runs without the module. Low risk now: flash
   is unprotected, we have a byte-exact backup, and there is a field-update bootloader.
2. **Emulate the BridgeCo module** over SPI with the ESP32. Keeps firmware stock but
   requires reverse-engineering the packet protocol.

Next cheap experiment: poke the state variable at `0x2000015c` over JTAG (RAM write, no
flash change) and see which state actually brings up the DSP and amp.

## The master gate: `0x2000005d` (2026-11-03)

Tracing why audio writes do nothing revealed a single flag that gates **everything**:

```
; 0x8ff0 -- module SPI helper              ; 0x3500 -- DSP programming helper
00008ff8  ldr  r0, [0x2000005d]            0000350e  ldr  r0, [0x2000005d]
00008ffc  cbnz r0, #0x9000                 00003512  cbnz r0, #0x351a
00008ffe  pop  {r4,r5,r6,pc}   ; no-op     00003514  movs r0, #0
                                           00003516  pop  {...,pc}   ; no-op
```

`0x2000005d` is set to 1 **only** on the BCO success path (0x94ac) and cleared on the
failure path (0x94c8). With the module dead it is always 0, so every DSP and amp write
in the firmware is silently discarded. That is the real reason the amp never leaves
shutdown — not the source selection, and not the amp itself.

Correction to an earlier reading: `movs r0, #0x48 ; bl #0x8ff0` is **not** an I2C write
to address 0x48. `0x8ff0` is the SPI helper for the module and `0x48` is a BridgeCo
*command byte*. PC4 is the module's chip select.

### DSP programming path
`0x3500(blob, count)` sends 4-byte words over SPI with **GPIO_PORTA bit 3** as chip
select. The blob at `0x0000ce0c` is Cirrus command format:

```
0ce0c  f0 00 00 29  00 00 00 02  f0 00 00 2a  00 00 00 01
0ce1c  f0 00 00 29  00 00 00 04  f0 00 00 2a  00 00 00 03
```

### Second handshake: PD3 (DSP ready)
`0x388c` waits for **GPIO_PORTD bit 3**, 500 ms timeout (0x1f4), error flag at
`0x2000008e`. Live read of Port D:

| Register | Value | Meaning |
|---|---|---|
| `GPIODDIR` | `0x12` | PD1/PD4 outputs, **PD3 input** |
| `GPIODPUR` | `0xFD` | pull-up **is** enabled on PD3 |
| `GPIODDATA` | `0xF3` | **PD3 LOW**, 6/6 samples |

Unlike PC5, PD3 is low *despite* an enabled pull-up, so it is **actively driven low** —
the DSP reporting not-ready, presumably because it is still in reset and unprogrammed.

### Runtime experiments done (all RAM/register only, no flash writes)
| Experiment | Result |
|---|---|
| hold PC5 pull-up | firmware advances: `BCO_Init_waitting_for_high=1`, `Wait_for_Low1=1` |
| toggle PC5 | loops every 15 s; next gate is SPI, not GPIO |
| poke state = 8 | `BCo SPI Crashed` at ~10 Hz — every BCO path needs a real module |
| call 0x5509 (source switch) | runs, but all writes no-op while `0x2000005d` is 0 |
| set `0x2000005d` = 1, call 0x5509 | DSP path **does** execute; then times out waiting on PD3 |

### Next
Find and run the `DSP_reset` sequence so the CS48520 releases PD3, then re-run the
audio path. If that works, the fix is a small firmware patch: set `0x2000005d` without
requiring the module.

## THE DSP PROGRAM IS IN THE MCU FLASH (2026-11-03)

`0x36a8` is the complete DSP boot sequence:

```
000036b4  movs r1, #1
000036b8  ldr  r0, = 0x40005000 (GPIO_PORTB)
000036ba  bl   #0x4dd0                ; PB0 low = DSP reset
000036e6  movw r1, #0x928             ; 2344
000036ea  ldr  r0, = 0x00009730
000036ec  bl   #0x3500                ; upload block 1 over SPI
00003720  movw r1, #0x2590            ; 9616
00003724  ldr  r0, = 0x0000a058
00003726  bl   #0x3500                ; upload block 2
```

So the **factory DSP program and tuning live in the LM3S800's flash**, roughly
`0x9730`-`0xc5e8` (~12 KB) — not on the module. That answers one of the original open
questions, and it means the tuning is already preserved in `firmware/lm3s800-flash.bin`.

Pin map so far:
| Pin | Role |
|---|---|
| PC5 | BridgeCo module NIRQ (input, no pull-up) |
| PC4 | module SPI chip select (output) |
| PA3 | DSP SPI chip select (output) |
| PB0 | DSP reset (output) |
| PD3 | DSP ready (input, pull-up enabled) |

### Calling 0x36a8 over JTAG produced the audio config path
After a clean power cycle, with `0x2000005d`=1 and `0x20000060`=0:

```
VariableReg[92]:5==  N O N E
VariableReg[93]:6==  F A L S E
VariableReg[101]:7== s h a r e d
GetBCHost_NIRQPin High
MasterVolume=24
Fullsound Off
MasterVolume=24
```

`MasterVolume=24` + `Fullsound Off` are exactly the lines from the single lucky
`BCO_Init` run on 2 November — i.e. the audio configuration path executed.

State afterwards: PC5 HIGH (driven, with no pull-up enabled — the module is doing it),
PD3 HIGH (DSP ready), PB0 HIGH (DSP out of reset), `0x2000008e`=0 (no DSP error).

PC5 driving itself high supports the **intermittent module** theory over "dead module".

## AMP IS ALIVE — audible output achieved (2026-11-03)

Holding `0x2000005d` non-zero broke the vicious circle and the speaker produced its
first sound: **a crack and a pop every ~6 seconds**, synchronous with the `DSP_reset`
cycle. The output stage is driving the drivers — the TAS571x is out of shutdown for the
first time. Earlier in the session brief AUX audio was also heard.

### The vicious circle
```
0x2000005d = 0  ->  0x3500 no-ops   ->  DSP never programmed
unprogrammed DSP ->  verify fails   ->  DSP_reset
DSP_reset calls 0x36a8, which also no-ops, then clears the flag again
```
Any non-zero value satisfies every check (all are `cbz`/`cbnz`), so the flag value
itself does not matter.

### Why it still resets every ~6 s
`0x362c` (the verify) short-circuits when the flag is clear:
```
00003638  ldr  r0, [0x2000005d]
0000363c  cbnz r0, #0x3642
0000363e  movs r0, #0          ; flag clear -> trivially "passes"
00003642  movs r0, #1
00003644  bl   #0x388c         ; wait for PD3, 500 ms timeout
00003648  cbz  r0, #0x364c
0000364a  movs r6, #1          ; timeout -> error -> DSP_reset
```
So the verify only began failing once we set the flag, because that is when it started
actually talking to the DSP. **The DSP does not complete its PD3 handshake.**

`0x3500` calls the same wait and **ignores the return value**, so the DSP program has
been transmitted regardless of whether the DSP was listening. Programming was never
actually confirmed.

### Runtime experiment log (all RAM/register only)
| Attempt | Result |
|---|---|
| hold flag only | `DSP_reset` loop every ~6 s; brief AUX audio earlier |
| park MCU in spin loop after 0x36a8 | no LED, no audio — main loop is required |
| return into firmware via LR | crashed: LR pointed into a delay function whose frame was gone |
| hold flag + park BCO state 4 | **pops every 6 s — amp confirmed live**, no music |
| call source switch with full context save/restore | `MasterVolume=0`, LED solid then off |

### Open question that now matters most
Why does the DSP not assert PD3? Candidates:
- the DSP's master clock may have been supplied by the module (dead module = no clock)
- the reset/boot sequence needs something else we have not replicated
- the program upload is not actually landing

A scope on the CS48520 clock pins would settle the first, and it is the one that decides
whether the factory-tuning plan survives at all.

## The real blocker: PD2 never goes low

`0x388c` waits on **two different lines** depending on its argument:

| arg | waits for | mask |
|---|---|---|
| `r0 = 1` | **PD3 HIGH** | 0x8 |
| `r0 != 1` | **PD2 LOW** | 0x4 |

and it has a *sticky* failure at the top:

```
00003894  ldr  r0, [0x2000008e]   ; DSP error flag
00003898  cbz  r0, #0x389e
0000389a  movs r0, #1
0000389c  pop  {r4, r5, r6, pc}   ; once failed, fail forever
```

Measured on a clean boot:

| Line | State | Samples |
|---|---|---|
| PD3 (wait for HIGH) | **HIGH** — would pass | 66/66 |
| PD2 (wait for LOW) | **HIGH — stuck** | 70/70 |

PD2 is an input with its pull-up enabled, so nothing is pulling it down. The wait for
PD2 LOW therefore times out after 500 ms, latches `0x2000008e`, and every subsequent
wait — including the verify's PD3 waits, which would otherwise pass — returns failure
instantly. That cascade is what drives the `DSP_reset` loop every ~6 s.

**The CS48520 never responds on its handshake lines.** Pin roles so far:

| Pin | Role |
|---|---|
| PC5 | module NIRQ (input, no pull-up) |
| PC4 | module SPI chip select (output) |
| PA3 | DSP SPI chip select (output) |
| PB0 | DSP reset (output) |
| PD3 | DSP handshake, waited HIGH (input, pull-up) |
| PD2 | DSP handshake, waited LOW (input, pull-up) — **stuck high** |

### Leading hypothesis
The DSP may have no master clock. If the BridgeCo module supplied MCLK for the CS48520,
a dead module means the DSP cannot run at all, which would explain silence on both
handshake lines regardless of how often it is reset or reprogrammed.

**Next diagnostic: scope the CS48520 clock pins.** This decides whether the
keep-the-factory-tuning plan is viable at all.

### Fallback if the DSP cannot be revived
Bypass it: feed I2S straight to the TAS571x and configure the amp over I2C directly
(ESP32 as the source). That guarantees sound and keeps the original amplifier and
drivers, but loses the factory DSP tuning — the crossover/EQ would have to be
reimplemented in the source.

## WHY THE WORKING AUDIO COULD NOT BE REPRODUCED (2026-11-03)

The module was **alive** during that run. Only `logs/20261103-134643-115200-dspinit.log`
contains decoded BridgeCo property data:

```
VariableReg[92]:5==  0x4e 0x4f 0x4e 0x45 0x00       -> "NONE"
VariableReg[93]:6==  0x46 0x41 0x4c 0x53 0x45 0x00  -> "FALSE"
VariableReg[101]:7== 0x73 0x68 0x61 0x72 0x65 0x64  -> "shared"
GetBCHost_NIRQPin High
```

A dead module returns 0xFF; it cannot produce ASCII "NONE"/"FALSE"/"shared".
`GetBCHost_NIRQPin High` means PC5 was driven high **by the module**, with no pull-up
enabled by us.

| Run | `DMxxxxStatus (Reg 17)` | Module |
|---|---|---|
| 2 Nov, the single lucky `BCO_Init` | `[2]=21 [3]=0` | **alive** |
| 3 Nov, the run with ~1 min of AUX audio | property strings decoded | **alive** |
| every other run | `[2]=ff [3]=ff` | dead |

### Consequence: the root cause is one level deeper
PC5 floating is a real firmware-side blockage, but it floats **because the module is not
running**. The underlying fault is that the module **intermittently fails to start** —
roughly 2 successes in ~20 attempts.

This also explains PD2 without needing a scope: when the module runs the DSP completes
its handshake; when it does not, PD2 stays high forever. The DSP appears to depend on
the module being alive, consistent with the module supplying its master clock.

### Highest-value next step (cheap, still untested)
Module power diagnostics, deferred earlier because the component side faces the mainboard:
1. **Thermal** — 60 s powered, then touch the Wi-Fi card shield. Cold = not powering up.
2. **Test points on the exposed face** — `TP40`, `TP22`, `TP25`, `TP26` (see
   `images/board-01.jpg`) — any DC rail?
3. **J200 with the module removed** — is the mainboard feeding it at all?

A marginal supply, cracked joint, or dirty J200 contacts would fix everything at once and
fits "works twice out of twenty".

## Module liveness watch after cleaning J200 (2026-11-03)

Mainboard **does** supply voltage on J200 pins, so the module's supply side is present.
A little residue was found near J200 and cleaned off.

`module-watch.sh` polled PC5 across ~6 power cycles over 4 minutes (PC5 has no pull-up,
so HIGH = module driving it). Full log: `logs/20261103-modulewatch.log`.

**Result: `PC5=low` on all 60 passes. The module never came alive.**

Cleaning did not help. Combined with ~2 successes in ~20 earlier attempts, the module
looks genuinely faulty rather than merely dirty.

## Clock hypothesis — re-examined, NOT established (2026-11-03)

Prompted by a request to double-check, the "DSP has no master clock" conclusion was
reviewed and found **over-stated**.

### Test performed
PD2's pull-up is enabled by firmware (`GPIODPUR = 0xFD`). If PD2 were a module-driven
handshake like PC5, disabling the pull-up should let it float low and satisfy the wait.

```
PUR before: 0xfd
PD2 with pull-up on:  HHHHHHHHHH
PD2 with pull-up off: HHHHHHHHHHHHHHHHHHHHHHHHHHHHHH   (30 samples)
PUR restored: 0xfd
```

PD2 stays high without the internal pull-up — so it is **not** floating like PC5.

### Why this is inconclusive
Two explanations fit equally well and cannot be distinguished from the MCU side:
1. the DSP is actively driving PD2 high, or
2. there is an **external pull-up resistor** on the board.

An external pull-up on a handshake line is ordinary design practice.

### Current standing of the clock hypothesis
**For:** no oscillator visible in crops around U210/U201/the ADC area; the only
accounted-for clock is the MCU's 7.3728 MHz, which is not an audio rate; the DSP never
completes a handshake; audio worked exactly twice, both with the module alive.

**Against / unaddressed:** only part of one side of the board has been examined; the
CS48520's clock input has not been traced; "the firmware's wait times out" is not the
same as "the DSP is unresponsive"; the PD2 test did not discriminate.

**Status: plausible hypothesis, not established.** Settling it needs a scope on the
CS48520's clock pins, or a confirmed visual sweep of the whole board for an oscillator.

## CLOCK HYPOTHESIS REFUTED (2026-11-03)

A silver can on the **back** of the mainboard is marked **`24.576`** — exactly an audio
master clock rate (512 x 48 kHz). None of the photos covered that side, which is why it
was missed.

**The board has its own audio clock. The module never supplied it.** The hypothesis that
the DSP was unclocked because the module was dead is **wrong**, and the proposed fix
(add an external oscillator) addressed a non-problem.

This is the better outcome: the DSP should be clocked, so it ought to be revivable.

### So why does the DSP not respond?
It is out of reset (PD1 high, PORTD reads 0xff) and fails its very first status read in
`0x36a8`. Remaining candidates, in order of cheapness to test:
1. **The oscillator is not actually running** — dead, or gated by an enable line.
2. **The DSP is not powered** — its supply rails were never measured.
3. **The DSP is faulty.**
4. The boot sequence needs something not yet replicated.

Next measurements (scope + meter, both available):
- Scope the 24.576 MHz can: is it oscillating? If it is a 2-pad crystal rather than a
  4-pad active oscillator, it only runs if the chip driving it is alive.
- Meter the CS48520 supply pins.

### Methodology note
This is the second revision of the clock claim: first asserted as a conclusion from two
photo crops, then downgraded to a hypothesis when challenged, now refuted by a part on
the unphotographed side of the board. The lesson is that "not visible in the images I
have" was never evidence of absence.

## Board back side: labelled test points (2026-11-03)

Photos `images/mainboard-back-01/02.jpg`, crop `images/crops/back-signal-labels.png`.
The solder side carries **named silkscreen test points** — a significant practical find.

| Label | Meaning |
|---|---|
| `BR_BCLK` `BR_LRCK` `BR_SD` | BridgeCo module -> DSP I2S |
| `AMP_MCLK` `AMP_CLK` `AMP_LRCLK` `AMP_SDIN` `AMP_MCLK1` | DSP -> amp I2S |
| `NIR0` | module NIRQ (the PC5 line) |
| `TXD1` `RXD1` | a second UART (with R213) |
| `Y201` | **24.576 MHz crystal**, load caps C284/C285 |

Also now legible: **U201 is a TAS5710**.

`Y201` is a **passive 2-pad crystal**, so it only oscillates if the chip driving it is
alive — almost certainly the CS48520 (the TAS5710 takes an MCLK input, it has no crystal
oscillator). That makes it a direct probe of whether the DSP is running.

### Why this matters practically
Both audio buses are exposed on labelled vias, so **I2S can be injected without touching
the fine-pitch J200 at all**:
- inject at `BR_*` to feed the DSP as though from the module (keeps the factory tuning,
  but still needs the DSP programmed)
- inject at `AMP_*` to drive the TAS5710 directly, **bypassing the DSP entirely** —
  the fallback plan, now a matter of soldering four labelled wires

### Next measurements (scope, both trivial now)
1. **Y201 pads** — oscillating at 24.576 MHz? If yes the DSP's oscillator is running and
   the chip has power; if no, the DSP is not running.
2. **`AMP_MCLK` test point** — if the DSP is emitting a master clock to the amp, it is
   alive and the problem is narrower than feared.

## Offline firmware mapping with Ghidra (2026-11-03, speaker unavailable)

Ghidra 12.2 headless (JDK 25) now analyses the dump: 238 functions, full call graph,
string cross-references. Scripts in `ghidra_scripts/`, exports in `firmware/ghidra/`
(`functions.tsv`, `strings-xrefs.tsv`, `fingerprints.tsv`). The native decompiler is
not shipped for macOS and must be built locally (pending).

### Closed: there is NO UART0 command protocol
`app_UART0_Handler` (0x8b10) stores received bytes into a 50-byte buffer at
`0x20000424` and, on the receive-timeout interrupt, sets `0x2000015f = 5`. That flag is
read by exactly one function, `0x8b80`, which is called only from **SysTick** and merely
decrements it to zero — a "UART recently active" countdown. **Nothing reads the buffer.**
The application buffers UART0 input and never parses it: dead code from a dev console.
This retroactively explains every silent probe on 2 November.

### Toolchain and layout
- Built with **Keil/RVCT** (`__scatterload` idiom at 0x14cc, `..\driverlib\` Windows paths).
- `main` = **0x9434**. First call: `SysCtlClockSet(0x07803b40)` — the exact RCC value
  OpenOCD reported.
- Bootloader (0x0–0x1400) uses **SSI0 + the flash controller (0x400fd000)**: it receives
  firmware **over SPI from the BridgeCo module** and programs flash. Field updates came via
  Wi-Fi through the module. That is why `"FirmwareDownload/Source2"` lives in the
  bootloader and why no UART bootloader exists.
- `0x47f0` (646 B) is the GPIO initialisation — writes PUR for ports C and D; this is
  where PC5 is left without a pull-up.

### Identified from string xrefs / fingerprints
| Addr | Role |
|---|---|
| 0x2d38 | configures module properties: `/CommunicationSettings/Shell` = `UART1` / `TELNET`, so `TXD1/RXD1` is the **module's shell** routed via the MCU |
| 0x348c | `write cne %s = %s` |
| 0x3bd8 | `EEPRom_clear` |
| 0x3c38 | EQ settings (`DSC`/`DBB`) |
| 0x4598 | FullSound on/off |
| 0x5050 | boot banner + HW init (`Power On`, reset cause) |
| 0x6504 | `bco_read_register` (reg 0x11 = `DMxxxxStatus`) |
| 0x65b8 | BridgeCo message handler (`VR[]`, `AirPlay Stop`, `BCo SPI Crashed`) |
| 0x7930 | Timer0A periodic task (Port D/E access) |
| 0x6bec | GPIO-E interrupt body (buttons) |
| 0x7b68 | `Auto Switch to AirPlay` |
| 0x9388 | `SetAirPlayVolume` |
| 0x8100 / 0x7f14 / 0x86d0 / 0x7524 / 0x8a9c | SysCtlClockSet / SysCtlPeripheralEnable / timers init / SSI init / UART0 init |

## CORRECTION: the amp never left shutdown; the pops were resets (2026-11-04)

Full decompilation of `dsp_boot` shows **PB0 is the TAS5710 reset line**, and
`dsp_boot` drives it **low as its very first action**. The amplifier is only configured
(`amp_init_tas5710`, 10 I2C writes to address 0x36) at the **very end** of a fully
successful DSP boot.

So the "crack and pop every ~6 s" was **not** the amp coming alive. Each failed
`dsp_boot` retry pulled the amp into reset, the outputs clicked, and the boot aborted at
the first DSP status read, before the amp was ever configured. The earlier entry
"AMP IS ALIVE" is wrong. The amp has never left shutdown except in the two runs where the
module was alive and the whole DSP boot succeeded.

The crystal question is also settled by evidence already in hand: in the module-alive run
the DSP accepted its program and audio played, so the DSP and its clock work. The open
question is narrower: **why does the DSP only answer its first status read when the
module is alive?**

## Audit pass: corrections to earlier conclusions (2026-11-04)

Every function name was re-checked against its full decompiled body. Errors found and
fixed, with the conclusions they affected:

1. **A UART serial bootloader DOES exist** (2 Nov conclusion was wrong). The bootloader's
   reset logic: if the app image at 0x1400 looks invalid **or the Setup button (PE3) is
   held at power-on**, it starts TI's serial boot loader on UART0 at a fixed 115200 baud
   (no `0x55 0x55` autobaud). Our probes never reached it: with a valid app it only runs
   with Setup held, and our sync bytes are not part of its protocol.
2. **The silent Setup-held boot on 3 Nov was this bootloader**, not a "truncated boot".
3. **The amp is configured muted.** The amp-init table ends `07=ff` (master volume = mute).
   Unmuting is a separate call, `amp_set_unmuted(1)` (was misnamed `led_or_mode_set`),
   in BCO state 7. It writes reg 7 on **two** I2C addresses, 0x34 and 0x36. What sits at
   0x34 is open (only one TAS5710, U201, is visible).
4. **The source switch does not write DSP or module registers.** `bco_send_cmd(0x48, 0xDF, 0)`
   sends a module command; the following call (was misnamed `bco_send_value`) only polls
   module register 0xE3 until it reports the expected value. These are module operations.
5. Smaller renames: IR-remote decoder (`ir_code_to_key`, PE1), `SysCtlLDOSet`,
   `SysCtlResetCauseClear`, `systick_init_1ms`, `iap_rx_byte`/`iap_frame_dispatch`,
   `dsp_write_cmd`, `boot_copy_to_ram`.

### Confidence after the audit
- **High** (verified against code): failure chain via PC5/`g_sys_ready`; DSP boot sequence;
  amp init + separate unmute; pin roles below; bootloader decision tree; button map.
- **Medium**: names of TI driverlib functions (matched by register offsets, not source);
  identity of the second I2C device at 0x34.
- **Group labels only**: ~25 C-runtime helpers (`rt_internal_*`).

## Full audit, pass 2 (2026-11-04): corrections

Every function was re-read in full from per-function evidence cards
(`firmware/ghidra/audit-cards.txt`: decompiled C plus every referenced constant, resolved).
Verdicts in `firmware/audit.tsv`. `ARCHITECTURE.md` was rewritten as the authoritative
reference. Corrections to statements made earlier in this file:

| Earlier statement | Correction | Evidence |
|---|---|---|
| PC5 has no pull-up and *floats* | firmware sets a **pull-down** on PC5 (GPIOPDR, offset 0x514); a dead module reads LOW by design. "Nothing drives PC5" still holds | `gpio_init_all`, bootloader `boot_spi_init` |
| bootloader enables a pull-*up* on PC5 | it is a pull-**down**, same as the app | offset 0x514 = PDR |
| PC5 is NIRQ, active low, high = nothing pending | the firmware treats PC5 **high = message pending**, low = idle | `bco_message_handler`, `module_poll` |
| "Switch to MP3" at boot = DSP listening to the module | source 0 ("MP3") is **AUX**; source 1 is AirPlay. Start-up source is 1 and the code switches to AUX because **PE2 reads high** | volume/transport/switch code; RW-data start values |
| AUX insertion invisible, no jack detect | **PE2 forces AUX** when high in source 1. With the speaker already on AUX nothing logs. PE2 is not on the AUX cable (P50x = L/R/GND), so its source is open | `status_led_and_aux_task`, photo |
| DSP image ~12 KB, counts in words | **13,744 bytes**, counts are bytes; five contiguous uploads tile 0x9730-0xccdf | `dsp_upload` loop |
| `dsp_boot` turns FullSound on | it applies the stored setting (default off), matching `Fullsound Off` in logs | `fullsound_set` |
| the UART loader cannot overwrite the bootloader | DOWNLOAD refuses it in practice; an unreachable SEND_DATA branch would erase 0x0-0x13ff | `boot_uart_serial_loader` |
| LED pins PC6/PC7/PD7 | PD7 is never an output; LEDs are **PC6 = amber, PC7 = green** | `gpio_init_all`, P406 silkscreen |
| the "third boot" in the `btnhold` run was a reset-hold boot | it was the **factory reset** (short Reset with the module alive) re-running HW init; the code reproduces the logged sequence line for line | `key_event_handler` case 0x15 |
| `SysCtlPeripheralReset`, `rt_memclr`, `bss_clear`, `flash_settings_init`, `uart_putc`, `buttons_porte_scan`, I2C helpers | renamed: `SysCtlPeripheralDisable`, `cpu_enable_irq`, `IntMasterEnable`, `flash_timing_init`, `uart_write`, `status_led_and_aux_task`, START/STOP/write/read-ACK | bodies |

### New facts from this pass
- **Start-up RAM values** reconstructed by replicating the Keil decompressor (`rwdata.py`):
  `g_powered_on=1`, `g_source_index=1`, `g_led_state=0`, `g_led_period_ms=62`. State 0 toggles
  the amber LED every 62 ms, which is **the fast amber blink** observed since day one.
- **Settings page in this unit** = factory defaults (volumes 24, DBB 1, mode 1, FullSound off,
  marker 0xd7). Update flag 0, so the bootloader is not stuck in an OTA update.
- **Every cold boot resets the module** (PB1) after ~2 s; module writes and `module_poll` only
  run once `g_sys_ready` is set.
- **Firmware lineage**: iAP identity `HAV/DS9800W/12` = Philips Fidelio DS9800W.
- **Bootloader bug**: OTA updates wipe the settings page.
- **Dead code**: GPIO-B/GPIO-D/SSI0 interrupt handlers (never enabled), UART0 RX buffer
  (never read), several module helpers in the bootloader (no callers).
- **Factory test trap**: long Reset with the module up loops forever without a UART loopback.
- **Photos**: U201 = TAS5710 confirmed; U208 empty SOIC-8 with 4.7 kOhm pull-ups (likely
  depopulated EEPROM); no device for I2C address 0x34; P205 buttons and P406 LEDs match the code.

### Open hardware questions (for the bench)
PE2 source (forces AUX), PB6 source (module-available gate), what PE0/PD4/PB7 switch,
anything at I2C 0x34, identity of U203.

## Full audit, pass 3 (2026-11-04): corrections

Pass 2 still produced corrections, so pass 3 went over everything again with new tools:
- `CleanData.java` clears instructions that Ghidra had decoded inside the DSP image and
  tables, so they can no longer create bogus references.
- `CoverageExport.java` classifies every flash byte (`firmware/ghidra/coverage.tsv`).
  Result: no code outside a function. Every unclaimed byte in the code region is a string
  or a C-library table.
- `dataflow.py` checks that the C runtime touches no peripheral or app global, lists the
  writers and readers of each key global, and builds a pin matrix.
- Every claim in `ARCHITECTURE.md` was checked against the binary.
- The TAS5710 datasheet and the CS485xx hardware user's manual (DS734UM7) were read for the
  amp init and DSP boot.

| Earlier statement | Correction | Evidence |
|---|---|---|
| Pass 2: every function "read in full" | overstated. 22 cards were read truncated (13 app/driverlib, 9 C-library internals). Pass 3 re-read the 13 in full | session transcript, `readcards.py` line limit |
| 240 functions | **253**. The 13 new ones are 10 bootloader helpers (flash erase/program, trampolines, SysTick LED tick, checksum, NAK) and 3 Keil runtime routines | `functions.tsv`, `audit.tsv` (verdict `new`, "pass 3") |
| IR decoder uses NEC-style timing | it is **Philips RC-5**: half-bit 655-1065 us, full bit 1556-1966 us, 13 bits after the start bit, toggle bit for repeats. Keys are address x 128 + command, e.g. mute = system 16, command 13 | `ir_decode_edge`, `ir_code_to_key` |
| SPI runs at 800 kHz | 800 kHz is requested; the integer divider gives **921.6 kHz** | `ssi_init`, driverlib `SSIConfigSetExpClk` |
| `strcat` | custom append that returns the resulting **length**. Renamed `strcat_len`; with that, `bco_write_cne` sends the right length | disassembly at `0x91dc` |
| cold vs warm boot depends on the reset cause | the warm branch also needs settings byte `0x11 == 1`. Only a save-and-reset block writes 1, and its trigger byte is never set anywhere. **Every boot is cold** | `main`, `boot_banner_and_hw_init`, pool scan for `0x200000c5` |
| standby wakes on PE3/PE4 | the IR pin's interrupt also stays armed, so the remote wakes the MCU too, for a 200 ms window | `enter_low_power`, `app_GPIOE_Handler` |
| PB4, PB5 unused | PB4, PB5 **and PD0** are inputs with pull-ups and are never read | `gpio_init_all` |
| Setup short press = WPS | WPS and the Setup long press both need the module up, like the Reset button | `key_event_handler` cases 0x10, 0x11 |
| TAS5710 init follows the datasheet | it skips the 50 ms wait after the trim write. It exits shutdown with `0x20` where the datasheet says `0x00` (bit 5 is reserved) | `amp_init_tas5710`, TAS5710 datasheet |

### New facts from this pass
- **DSP boot confirmed against the CS485xx manual.** `dsp_boot` is the documented slave-boot
  flow: SLAVE_BOOT `0x80000000` and BOOT_START 1, the first .ULD and BOOT_SUCCESS 2, the
  same for a second .ULD, then SOFT_RESET `0x40000000` and APP_START 4. `0x80`/`0x81` are the
  DSP's SPI write/read address bytes. The firmware's reset and BSY timing meet the manual.
- **What the DSP needs before it answers.** It latches its boot-mode straps at the rising
  edge of reset; slave SPI needs HS2 = 1, HS1 = 0, HS0 = 1. On the CS48520 those straps are
  shared pins: pin 20 (audio data out), pin 27 and pin 26. It also needs a clock on XTI,
  pin 44. These are the measurements for the "DSP only answers with the module alive"
  question.
- **DSP watchdog.** With `g_sys_ready` set, `module_poll` re-writes the volume to the DSP
  every 200 ms. On a handshake timeout it prints `DSP reset`, reruns `dsp_boot` and restarts
  module bring-up from state 0.
- **Latent bugs**, none of which explains the silence:
  - BCO state 1's 1 s check is inverted, so a stall of over 1 s there leaves it stuck.
  - `bco_read_register` never initialises its retry counter.
  - `dsp_send_cmd5` stores two bytes at one offset; this is harmless with zero arguments.
  - `iap_report_settings` is missing two `break`s.
- **Boot-time loopback check.** Before UART init, PA1 is driven low and PA0 read once. If PA0
  is low (TX looped to RX), the green LED lights.
- **Small details:**
  - Restored volumes are clamped to 19-32.
  - PD4 and PE0 get 8 mA drive.
  - State 7 waits 6 s instead of 3 after a Setup long press (ad-hoc mode).
  - The `0x34` I2C writes (register 7 = 0 on unmute, register 5 = `0x9c` on power-down) do
    not fit a TAS5710, which supports "left over from the Philips design".
- **Full writer list for `g_sys_ready`** is in `ARCHITECTURE.md`. Only state 7 (with
  `bco_configure_properties`) sets it on a reachable path.

### Open hardware questions (for the bench)
Unchanged from pass 2, plus: DSP strap levels on pins 20/26/27 at the PD1 rising edge, and a
clock on XTI (pin 44), each with and without a live module.

## The DSP boots without the module; it stalls about 5 s later (2026-11-04)

The owner asked two things, assuming the module stays unplugged: what in the code keeps the
boot waiting, and how do the working and non-working boots differ. Answering the second
question meant re-reading every capture against the decompiled code. That reversed a
conclusion we had carried since 3 November.

### Why the boot waits forever without the module
- `bco_init_state_machine` state 0 waits for PC5 to go high. There is no timeout. With
  nothing driving PC5, the MCU's own pull-down holds it low.
- Only state 7 sets `g_sys_ready`, calls `dsp_boot` and unmutes the amp. The only other
  paths are the dead warm-restart branch in `main` and the DSP watchdog in `module_poll`,
  which itself needs `g_sys_ready`.
- If PB6 reads low, the machine does not even run state 0.
- Meanwhile the amp sits in reset (PB0 low since `gpio_init_all`), state 0 writes "mute" to
  it on every pass, and the LED shows the fast amber blink.

There is no module-absent mode anywhere in the firmware. The wait is by design, not a fault.

### The boots we have
| Run | Module | What we did | DSP boot | Afterwards |
|---|---|---|---|---|
| ~17 normal cold boots, 2-3 Nov | dead or unplugged | nothing | never runs | stuck in state 0, silent |
| 2 Nov, `btnhold` boot at 106.7 s | **alive** (status `!`) | nothing | succeeded at 123.7 s | owner pressed Reset 4 s later (factory reset) |
| 3 Nov, PC5 pull-up tests | dead | forced PC5 high | never runs | states 0-3, `Wait_for_Low1` every 15 s |
| 3 Nov 13:46, `dspinit` | **alive** | firmware had already reached state 8 by itself; we re-ran `dsp_boot` and parked the CPU | succeeded | AUX had been playing; it stopped |
| 3 Nov 13:55-14:09, `audioup2/4/5`, `audiohold` | dead (status `ff`, PC5 never high) | held `g_sys_ready` = 1 | **succeeded 51 times, failed 0 times** | `DSP_reset` about 5.4 s after every boot |

### What the logs show that we missed
- `Fullsound Off` is printed only by `fullsound_set`. `dsp_boot` calls it only after all
  five boot checks pass: BOOT_START, BOOT_SUCCESS twice, APP_START. Each check needs the
  DSP to pull SCP_IRQ low and return the right 4-byte message, so a silent DSP cannot pass
  by accident. The line after it, `MasterVolume=24`, is `dsp_boot`'s own volume write,
  followed unconditionally by `amp_init_tas5710`.
- In the four forced runs with a dead module, every `DSP_reset` is followed half a second
  later by that complete sequence. **The DSP answered SLAVE_BOOT and took the whole image
  51 times without the module.**
- After each boot, the 200 ms volume check in `module_poll` succeeds for about 5 s (around
  24 writes). Then a write times out, because SCP_BSY stays low for over 500 ms. The manual
  defines BSY low as "the DSP has not consumed the last word". The DSP's software has
  stopped servicing its control port. The manual also says the DSP's watchdog resets the
  whole chip if its software stops kicking it. The cleanest run (`audiohold`, only the
  ready flag held) cycles every 5.9 s.
- None of the forced runs could ever have produced sound. `amp_init_tas5710` ends with the
  amp muted, and only state 7 unmutes it. The "crack and pop every 6 s" is the amp reset
  (PB0) at the start of each re-boot.
- The 3 Nov AUX audio came from the firmware's **own** bring-up with a live module. The
  capture opens with `VariableReg` (only printed in state 8) and `GetBCHost_NIRQPin High`
  (only printed with `g_sys_ready` set), before our JTAG call. Our call re-ran `dsp_boot`,
  which leaves the amp muted, and parked the CPU. That ended the audio. With the module
  alive the DSP had kept running for tens of seconds without a `DSP_reset`.

### What the DSP configuration says it needs
The first configuration block the firmware uploads (`0xcc40`, 0x98 bytes) consists of
hardware configuration messages. Decoded with the manual's tables 4-2 to 4-7 and 6-2:

| Message | Meaning |
|---|---|
| `8180001c ffffdfff`, `8180001d ffffdfff` | output port mode 1: **DAO_MCLK is an input**; the DSP generates DAO_SCLK and DAO_LRCLK from it |
| `81800010..14 feef0000` + `81400010..14 00001f00` | all input channels: left-justified 24-bit |
| `81000015 15580000` | chip = CS48520; **both input data lines are clocked by DAI2_SCLK/DAI2_LRCLK** |
| `81000001 1`, `81000027 0`, `81000044 15`, `d50000xx` | not in the hardware manual (application settings) |

The last block (`0xccd8`, `81000000 00011001`) sits where the manual's flow puts KICKSTART.
The manual: the DAO port "may master these clocks if MCLK is provided", and after KICKSTART
"the application locks the PLL and begins processing audio".

So the DSP core runs from its own crystal (Y201, 24.576 MHz), which the 51 boots prove.
But its audio ports need clocks from outside:
- a master clock on DAO_MCLK (pin 25)
- bit and word clocks on DAI2_SCLK/DAI2_LRCLK (pins 18/17)

### Leading hypothesis: the module was the audio clock master
- **The firmware configuration.** As decoded above, the DSP's audio ports wait for
  external clocks.
- **The board.** The back-side photo puts the `AMP_MCLK` test pad in the cluster with
  `BR_BCLK`/`BR_LRCK`/`BR_SD` and `NIRQ`, the module's signals, at the connector edge.
  `AMP_MCLK1` sits near the amp.
- **The sample rate.** Y201 is a 48 kHz-family crystal, while AirPlay streams at 44.1 kHz.
  A design where the module clocks the whole audio chain fits that.

Without the module's clocks, the DSP's audio engine has nothing to run on. About 5 s after
KICKSTART it stops servicing the control port, consistent with its watchdog, and the
firmware reboots it in a loop. This would also explain why AUX never played without the
module: the AUX ADC and the amp would be unclocked too.

This is a hypothesis. The photos cannot show where pins 25, 17 and 18 go.

### Decisive bench test (scope only, module unplugged)
1. `AMP_MCLK` and `AMP_MCLK1` pads: is there a clock?
2. `BR_BCLK` and `BR_LRCK` pads: is there a clock?
3. Optional: `AMP_CLK`/`AMP_LRCLK` in the 5 s after a forced DSP boot.

No clock on the MCLK pads, and none on the BR pads, would confirm it. The fix would then be
to supply those clocks, for example from the ESP32 as an I2S master. That also needs a
firmware patch or module emulation to get past the state-0 gate and unmute the amp.

### Corrections to earlier statements
| Earlier statement | Correction |
|---|---|
| "The real blocker: PD2 never goes low", "the CS48520 never responds" (3 Nov) | PD2 was measured at rest. SCP_IRQ is only low while the DSP has a message waiting, so high at rest is normal. The DSP answered every boot we forced |
| `dsp_boot` "aborts at its first status read" (4 Nov correction, `ARCHITECTURE.md`) | it completed all 51 times with a dead module |
| "the amp never left shutdown" in the forced runs (4 Nov) | the full amp init, including the shutdown exit, ran after every boot, but the master volume stayed muted. Whether the amp actually ran is unknown; it needs I2S clocks |
| pass 3: check the DSP boot straps and XTI clock (pins 20/26/27/44) | moot: the DSP boots in SPI slave mode, so the straps and its core clock are fine |

## Can the clocks be fixed in firmware, and can the photos trace them? (2026-11-04)

### More of the DSP configuration, decoded with AN298
Cirrus's firmware manual AN298 (`datasheets/an298/`, downloaded from Cirrus's CDN) documents
the OS-manager words (`0x8100xxxx`) that the hardware manual does not:

| Word (block) | AN298 meaning |
|---|---|
| `81000044 00000015` (`0xcc40`) | PLL_STANDARD_CONFIG: **XTI reference = 24.576 MHz** (Y201), DSP core 152 MHz |
| `81000001 00000001` (`0xcc40`) | IO_CONFIG: 4-channel PCM input mode |
| `81000003 00000001` (`0xc5e8`) | **SAMPLE_RATE = 44.1 kHz** |
| `81000002 00000007` (`0xc5e8`) | OUTPUT_MODE_CONTROL 3/2 (default) |
| `81000000 00011001` (`0xccd8`) | KICKSTART: bit 0 kick-start, bit 12 GPIO updates, bit 16 malloc-failure reports. **Bit 8 (hardware watchdog) is clear** |

Consequences:
- **The audio chain runs at 44.1 kHz, but the only audio crystal is 24.576 MHz**, a 48 kHz
  family clock that divides to 48 kHz rates, not 44.1. The 44.1 kHz master and bit clocks
  must come from elsewhere. With the firmware making DAO_MCLK and the DAI2 clocks external
  inputs, the module is the only candidate on the board. The clock hypothesis is now backed
  by the firmware itself, not only by a test-pad position.
- **Correction:** the 5 s stall is **not** the DSP watchdog, which is left disabled. A better
  candidate from AN298: the DSP can raise an unsolicited message (malloc failure, PLL out of
  lock) by pulling SCP_IRQ low and then wait for the host to read it. The MCU firmware never
  reads the DSP after boot, so a waiting DSP would stop accepting writes. Bench check:
  watch PD2 in the seconds after a forced boot. If it drops before the stall, read the
  8-byte message over JTAG.

### Firmware options
- **MCU side: certainly possible.** Skip the state-0 wait, set the ready flag, boot the DSP,
  unmute the amp, stop polling the module. Flash is unprotected and backed up, and most of
  it can be tried RAM-only over JTAG first.
- **DSP side: possible in principle, values undocumented.** The hardware manual says
  DAO_MCLK "is firmware configurable to be either an input (slave) or an output (master)"
  using the internal PLL. It also says the input ports "may also be reconfigured to use the
  DAO serial output clock pins". Neither manual gives the configuration words for these.
  Table 6-2 lists only the two slave-MCLK modes. Finding them means experimenting over JTAG.
  That is safe to try, because the DSP is RAM-based and a reset undoes everything.
- **What firmware cannot do:** the DSP's DAI clock pins are input-only. If the AUX ADC is a
  clock slave wired only to the module's clock lines, no firmware change can clock it. That
  case needs a jumper wire, or an external clock such as the ESP32.
- **Sample-rate cost:** a self-clocked DSP can only make 48 kHz-family clocks from Y201. The
  DSP would then run at 48 kHz instead of the 44.1 kHz its tuning was set up for. Any filter
  frequencies in the factory tuning would shift up by about 9 %.

Which of these applies depends on the board wiring, so the photos were checked next.

### What the photos establish, and where they stop
Full-resolution crops of `mainboard-back-01.jpg`, which despite its name shows the component
side:
- **U210 (CS48520) orientation:** pin-1 dot at bottom-left with the text upright. Pins
  1-12 run along the bottom left to right, 13-24 up the right side, 25-36 along the top right
  to left, and 37-48 down the left side. Several features fit this numbering:
  - C291 decouples the top of the right side (pin 24, VDDIO2).
  - A ferrite bead (FB204) sits by the bottom-left corner (pin 48, VDDA).
  - Two plated holes beside the lower left side match XTI/XTO (pins 44/45) going to Y201 on
    the back.
  - 100 Ohm series resistors line the audio-port sides.
- **Where the clock pins are:** DAO_MCLK (pin 25) is the right-most pin of the top row.
  DAI2_LRCLK and DAI2_SCLK (pins 17/18) are the 5th and 6th from the bottom on the right
  side. XTAL_OUT (pin 43) is 7th from the top on the left side.
- **U209 = PCM1808** next to U207 (TL072). Its text reads bottom to top, so pin 1 is at the
  bottom-right. Pins 1-7 run up the right side and 8-14 down the left side, which fits the
  decoupling caps on its right and the analog parts on its left. SCKI is pin 6, LRCK pin 7,
  BCK pin 8, and the mode pins MD0/MD1/FMT are pins 10/11/12. The mode pins have internal
  pull-downs, so if left unconnected the ADC is a clock slave in I2S format.
- **Where tracing stops:** the clock pins run a few millimetres on the surface and drop into
  vias, continuing on inner layers of a multilayer board. No photo of the outer layers can
  follow them. The PCM1808 area is also out of focus in the only straight-on shot, so its
  mode-pin strapping cannot be read.

### Tracing the nets with the multimeter instead (board unpowered, resistance mode)
Expect about 100 Ohm instead of 0 where one of the series resistors sits in the path. Chip
pins are 0.5 mm pitch (0.65 mm on the PCM1808), so a needle on the probe helps; the test
pads on the back are easy.

| Check | Probe | Tells us |
|---|---|---|
| Master clock | DSP pin 25 to `AMP_MCLK`, `AMP_MCLK1`, TAS5710 pin 15 (MCLK), PCM1808 pin 6 (SCKI) | whether the DSP's master-clock pin feeds the amp and the ADC |
| Crystal output | DSP pin 43 (XTAL_OUT) to the same points | whether the 24.576 MHz is already distributed |
| Input clocks | DSP pins 18/17 to `BR_BCLK`/`BR_LRCK` and PCM1808 pins 8/7 | whether the module clocked the ADC |
| Output clocks | DSP pins 23/21 to `AMP_CLK`/`AMP_LRCLK`, TAS5710 pins 21/20 | confirms the DSP clocks the amp |
| ADC mode | PCM1808 pins 10/11/12 to GND (pin 5) and to 3.3 V (pin 4) | ADC is clock master or slave, I2S or left-justified |

If pin 25 reaches the amp and ADC master-clock inputs, and the ADC is a master (or its
bit/word clocks join the DSP's output clocks), the fix can be firmware only. If the ADC is a
slave on the module's clock lines, one or two jumpers or an external clock are needed.

## Bench: clock continuity checks (2026-11-05)
Board unpowered, multimeter in resistance mode. Pin numbering and positions as in
ARCHITECTURE.md, "Board parts and probe points".

| From | To | Reading | Meaning |
|---|---|---|---|
| U210 DSP pin 25 (DAO_MCLK) | U201 amp pin 15 (MCLK) | 100 Ohm | same net through one 100 Ohm series resistor: whatever drives the DSP's master-clock pin also clocks the amp |
| U210 DSP pin 25 (DAO_MCLK) | U209 converter pin 6 (SCKI) | direct (~0 Ohm) | the AUX converter's system clock is the same net: one master clock serves DSP output port, converter and (through 100 Ohm) amp |
| U210 DSP pin 25 (DAO_MCLK) | `AMP_MCLK` pad (back side, in the module-signal cluster by J200) | direct | the module-side test pad is on the master-clock net |
| U210 DSP pin 25 | U210 DSP pin 43 (XTAL_OUT) | open | **the DSP's crystal output does not drive the master clock** |
| U210 DSP pin 25 | some other DSP pins | ~1 kOhm | most likely a path through the chip's internal protection diodes, not a real connection; a real resistor reads the same with the probes swapped |

**What this establishes.** One master-clock line feeds the DSP's output port (pin 25), the
AUX converter's system clock (U209 pin 6) and, through 100 Ohm, the amp (U201 pin 15). It
runs to the `AMP_MCLK` pad among the module's signals, and it is not driven by the DSP's
crystal output. The firmware configures the DSP to receive this clock, at 44.1 kHz rates
that the 24.576 MHz crystal cannot produce.

So the master clock came from the module side of the board. With the module gone, nothing
drives it:
- The DSP's output port has no clock, which fits the stall about 5 s after every forced boot.
- The AUX converter has no system clock.
- The amp has no master clock.

That is why AUX never played without the module, independent of the firmware gate. Still
open is which part drove it: a J200 contact, or U203, the unidentified chip next to the
connector.

**Fix routes this opens:**
1. **Jumper: DSP pin 43 (XTAL_OUT, 24.576 MHz) to the master-clock line**, for example at
   the `AMP_MCLK` pad. Then send documented DSP configuration words:
   - output clock ratio 512 Fs (DS734UM7 table 6-4, value 5: `8100002D/2E 00007713`,
     `8180001C FFFFFF8F`, `8140001C 00000020`)
   - SAMPLE_RATE 48 kHz (`81000003 0`)

   Without the ratio change the DSP's default 256 Fs ratio would run at 96 kHz.
   24.576 MHz is 512 x 48 kHz. The converter auto-detects 512 Fs in slave mode, and the
   TAS5710 accepts it. The factory tuning would run about 9 % high in frequency.
2. **Firmware only: make DSP pin 25 an output** generated by the DSP's PLL. The manual says
   this is possible, but neither Cirrus document gives the configuration word.
3. **External clock**, for example the ESP32.

All three still need the MCU firmware patched past the module wait, and the converter's bit
and word clocks are still to be traced.

Second round (2026-11-05):

| From | To | Reading | Meaning |
|---|---|---|---|
| U210 DSP pin 25 (master clock) | a J200 contact | beep | **the module supplied the master clock** |
| U209 converter pins 10, 11 (MD0, MD1) | U209 pin 5 (GND) | connected | **the converter is a clock slave**; it needs bit and word clocks from outside |
| U209 converter pin 8 (BCK) | a J200 contact | beep | **the module supplied the converter's bit clock** |
| U209 converter pin 7 (LRCK) | J200 | no beep | not direct; may pass a series resistor (no beep at ~100 Ohm), to be measured in resistance mode |
| U210 DSP pins 18/17 (DAI2_SCLK/LRCLK) | `BR_BCLK`/`BR_LRCK` pads | 1 kOhm or more | not a direct connection |
| U210 DSP pins 18/17 | U209 pins 8/7 | nothing notable | not connected |

**Confirmed: the module was the clock master for the whole audio chain.** It supplied the
master clock to the DSP's output port, the converter and the amp, and the bit clock to the
converter. Without it the AUX converter cannot run at all, whatever the firmware does.

**Does not fit yet:** the firmware configures both DSP input data lines to be clocked from
DAI2_SCLK/DAI2_LRCLK (pins 18/17), yet those pins show no connection to the converter or
the BR pads. Either the count was off, or the input clocks reach the DSP on the DAI1 clock
pins (6/8) and the register decode is wrong somewhere. To check next:
- DSP pins 6 and 8 against converter pins 7/8 and the BR pads.
- Converter pin 7 and the BR pads in resistance mode.
- Where the converter's data output (pin 9) goes: a DSP input or the module.

Third round (2026-11-05):

| From | To | Reading |
|---|---|---|
| U210 DSP pin 6 (DAI1_LRCLK) | U209 converter pin 7 (LRCK) | connected |
| U210 DSP pin 8 (DAI1_SCLK) | U209 converter pin 8 (BCK) | connected |
| U209 converter pin 8 (BCK) | `BR_BCLK` pad | connected |
| U209 converter pin 7 (LRCK) | `BR_LRCK` pad | connected |
| U209 converter pin 9 (DOUT) | U210 DSP pin 15 (DAI2_DATA0) | 33 Ohm |

**The audio clock and data wiring, as measured:**
- **Master clock (module, J200):** to DSP pin 25 (DAO_MCLK) and converter pin 6 (SCKI),
  and through 100 Ohm to amp pin 15 (MCLK). Test pad `AMP_MCLK`.
- **Input bit/word clock (module, pads `BR_BCLK`/`BR_LRCK`):** to DSP pins 8/6 (DAI1
  clocks) and converter pins 8/7.
- **AUX audio data:** converter pin 9, through 33 Ohm, to DSP pin 15 (DAI2_DATA0).
- **AirPlay audio data** (`BR_SD`): presumably DSP pin 10 (DAI1_DATA0); not yet measured.
- **DSP to amp:** pins 23/21/20 to amp pins 21/20/22; not yet measured. The amp pads are
  `AMP_CLK`/`AMP_LRCLK`/`AMP_SDIN`.

**Correction to my configuration decode:** the input clocks arrive on DSP pins 6/8 (DAI1),
not 17/18 (DAI2). The firmware's register-0x15 value worked on this board with a live
module, so it must select pins 6/8. Either the manual's table 4-5/4-6 labels are swapped or
I misread the field. The wiring settles it either way.

**The module supplied all three clocks (master, bit, word) for the whole audio chain.**

### Fix plan: replace the module's three clocks
**Option A, the DSP becomes the clock master.** Three jumper wires:
1. DSP pin 43 (XTAL_OUT, 24.576 MHz) to the master-clock line, for example the `AMP_MCLK`
   pad. A small series resistor (33-47 Ohm) at the source is good practice.
2. The DSP's output bit clock (pin 23, likely the `AMP_CLK` pad) to `BR_BCLK`.
3. The DSP's output word clock (pin 21, likely the `AMP_LRCLK` pad) to `BR_LRCK`.

Plus documented DSP configuration words sent at boot, and the MCU patch past the module
wait:
- output clock ratio 512 Fs (DS734UM7 table 6-4, value 5)
- SAMPLE_RATE 48 kHz

Rates check out:
- **Amp:** TAS5710 MCLK range 2.8224-24.576 MHz, 512 Fs listed, auto-detects.
- **Converter:** auto-detects 512 Fs in slave mode, needs 64 BCK per frame, which DAO
  value 5 gives.

Cost: the factory tuning runs at 48 kHz instead of 44.1, so about 9 % high in frequency.
The module must then stay unplugged, since it would fight these clocks.

**Option B, an external clock source** (ESP32 or similar) drives the three module lines at
44.1 kHz with an 11.2896 MHz master clock (256 Fs, the DSP's default ratio). The factory
tuning stays exact and the DSP configuration is unchanged; only the MCU patch is needed.
It needs a microcontroller pin that can output the master clock.

### Revised fix plan (2026-11-05): no fine-pitch soldering
The owner rules out soldering to DSP pin 43 (0.5 mm pitch), so Option A as written is out.
Remaining routes:

**C. The DSP generates the master clock on pin 25 itself.** The hardware manual says
DAO_MCLK can be an output from the internal PLL. No configuration word for it exists in
DS734UM7, AN298, or the CS4953xx manual's equivalent table: every row there lists MCLK as
slave. It would have to be found by experiment over JTAG, which is safe because the DSP
is RAM-based and a reset undoes everything:
- boot the DSP with a modified hardware-configuration block
- watch the `AMP_MCLK` pad with the scope
- try candidate bits in the DAO control registers 0x1c/0x1d

The bit and word clocks would then come from the DSP's own output clocks via two
pad-to-pad jumpers on the back (`AMP_CLK` to `BR_BCLK`, `AMP_LRCLK` to `BR_LRCK`), if those
pads are confirmed. The setting may not exist; this costs time, not money.

**B. External clock source on the big back-side pads** `AMP_MCLK`, `BR_BCLK`, `BR_LRCK`
plus GND: 11.2896 MHz master clock, 2.8224 MHz bit clock (64 Fs), 44.1 kHz word clock.
This keeps the factory tuning exact and leaves the DSP configuration untouched.
- **An ESP32** can output an I2S master clock only on GPIO0, GPIO1 or GPIO3. Check whether
  the Atom Lite breaks out GPIO0; if not, a standard ESP32 dev board does.
- **Or no microcontroller at all:** an 11.2896 MHz 3.3 V oscillator and a binary counter
  chip dividing by 4 and by 256. That gives all three clocks, locked together.

Both routes still need the MCU firmware patched past the module wait, and the amp unmuted.

### Clock-source options with parts on hand, and how to test route C (2026-11-05)
**Route B with on-hand parts** (Atom Lite ESP32, Raspberry Pi 1/2):
- **Atom Lite: probably, via a trick.** The ESP32's dedicated I2S master-clock output exists
  only on GPIO0/1/3. As far as I know the Atom Lite breaks out none of them (G19, G21, G22,
  G23, G25, G33, Grove G26/G32). The workaround is the I2S peripheral's parallel mode: one
  DMA pattern clocked out on three pins, so the master, bit and word clocks come from one
  counter and stay exactly locked. This technique is common for LED and display drivers but
  not yet proven for this board. Check the frequencies with the scope before connecting.
- **Raspberry Pi 1/2: not suitable as the clock source.** It can be an I2S master for the
  bit and word clocks and output a master clock on GPIO4, but these come from separate
  fractional dividers off the same PLL. They do not stay locked at exactly 4x and 256x, and
  the PCM1808 needs its system clock synchronous with the word clock. A Pico (RP2040 PIO)
  would do it trivially. The Pi 2 stays as the JTAG adapter, needed for the MCU patch anyway.

**Route C, the DSP as master-clock source: evidence and test.**
- **What says it exists:** DS734UM7 section 6.1, "DAO_MCLK is ... firmware configurable to
  be either an input (slave) or an output (master). If MCLK is to be used as an output, the
  internal PLL must be used. As an output MCLK can be configured to provide a 128Fs, 256Fs,
  or 512Fs clock". Table 6-1 lists pin 25 as I/O. Section 1.3.12 says the clock manager's
  OVFS clock "feeds the DAO block which has dividers to generate the DAO_MCLK, DAO_SCLK, and
  DAO_LRCLK".
- **What is missing:** the configuration word. Every documented mode, here and in the
  CS4953xx manual, has MCLK as slave. The silicon can do it; whether the DSP's firmware
  exposes it is unknown.
- **Test, module unplugged, all reversible:**
  1. Baseline: scope `AMP_MCLK`, `BR_BCLK`, `BR_LRCK` with the speaker on. Expect no clock,
     which directly confirms the diagnosis.
  2. Read the DSP's DAO control registers 0x1c/0x1d back over JTAG, using the OS read
     request `0x81C0HHHH` (AN298), to see which bits are in use.
  3. Run SOFT_RESET, wait for APP_START, then send the firmware's hardware-config block with
     one extra candidate bit set, then the firmware config and KICKSTART. Watch
     `AMP_MCLK`. Candidates are the bits around bit 13, which switches the bit and word
     clocks to master, plus the divider registers 0x2d/0x2e.
  4. Success means three things:
     - a clock on `AMP_MCLK` (its frequency shows whether the DSP made 44.1 or 48 kHz-family
       clocks)
     - bit and word clocks on `AMP_CLK`/`AMP_LRCLK`
     - no more `DSP_reset` about 5 s after boot

  A power cycle undoes everything. With the module unplugged nothing else drives that line,
  so a wrong bit cannot cause contention. Needs a JTAG script that runs the DSP boot steps
  with a modified block placed in MCU RAM.

## Software-only clock tests over JTAG (2026-11-05)
Tool: `dsplab/dsplab.py`. A tiny call-table executor sits in spare MCU RAM and calls the
firmware's own DSP functions. Each run hardware-resets and fully re-boots the DSP. The amp
is read over a JTAG bit-banged I2C. Module unplugged, RAM-only, no flash writes. UART log:
`logs/20261105-132625-115200-dsplab.log`.

| Test | Result |
|---|---|
| DSP boot (factory config) | all five boot checks passed, in every one of ~170 boots this session |
| DSP busy/message lines after boot | busy high, message line high, at every step through KICKSTART |
| **Stall test**: one write every 0.6 s for 12 s, minimal boot (no FullSound / volume writes) | **no stall**: every write accepted, lines stayed high |
| DSP register read-back (OS read request `0x81C0HHHH`), including documented variables 0x0003/0x0044/0x0001 | no reply within 500 ms |
| Amp I2C | works: ACKs, reads back what the firmware wrote (07=ff, 05=20, 00=6c) |
| Amp error register 0x02 with no clocks | 0x01 (reserved bit only). Its errors flag clock *changes*, not absence, so it is no detector |
| Amp clock register 0x00 with no clocks | a written 0x00 stays 0x00, so no auto-detection is happening (negative control) |
| **Scan**: OR each single bit 0-31 into DSP registers 0x1b, 0x1c, 0x1d, 0x2d, 0x2e (160 boots) | **none** made the amp's clock register change |

Conclusions:
- **No single-bit setting found** that makes the DSP drive its master clock. This is not
  proof that none exists:
  - the detector has no positive control
  - a master-clock mode may need a multi-bit field, a cleared bit, or another register
- **The 5 s stall from 3 Nov is not caused by the boot itself.** A minimal boot plus
  periodic writes ran 12 s without it. It needs something in the firmware's full sequence:
  FullSound/volume writes, the 200 ms verify value, or main-loop activity. The earlier
  link "no clock, therefore stall" is withdrawn; the stall is unexplained.
- **Route B (external clock) is now the practical path.** It also provides the missing
  positive control: with real clocks on the pads, the amp detector, the DSP and AUX audio
  can all be checked, by ear if need be.

Tool bug found and fixed during the run: after an amp check the MCU could be left halted
inside an interrupt handler, and the next boot then ran in handler mode with SysTick
blocked, so it hung. `run_routine` now always re-halts in thread mode first. Recovery was a
JTAG core reset (`reset run`), which rebooted the firmware normally.

### The 5 s stall explained: a 32-message queue the DSP never drains (2026-11-05)
`dsplab.py flood 80`: after a minimal boot (2 routing-block messages), 80 back-to-back
volume writes. The first 30 were accepted; from write 31 on, every write timed out with
SCP_BSY stuck low. That makes **32 messages, then the receive side is full**, and it is the
same on every run.

The 3 Nov numbers fit exactly:
- The firmware's own `dsp_boot` sends 9 messages: routing block, FullSound, and volume
  twice.
- `module_poll` then writes the volume every 200 ms. The remaining 23 slots fill in about
  4.6 s, which matches the `DSP_reset` about 5.4 s after each boot.
- The minimal 12 s test (2 + 20 messages) stayed under the limit, which is why it did not
  stall.

Together with the unanswered read requests: after KICKSTART, **the DSP accepts messages
but never processes them.** The likely reason is that its audio engine has no clock to run
on, because the module supplied the clocks. With the module alive, 3 Nov, there was no
stall. This also gives a software detector that needs no amp: a DSP that accepts more than
30 writes after boot is processing.

### Route C scans, second round: clear single bits, both detectors (2026-11-05)
AND-clear each single bit 0-31 of DSP registers 0x1b, 0x1c, 0x1d, 0x2d, 0x2e (160 boots).
Every boot passed. In every case the DSP still accepted exactly 30 writes and the amp's
clock register stayed at its written 0x00. Together with the set-bit scan, all 320
single-bit changes to the five DAO-related registers are negative. A blind search of
multi-bit fields is not practical without documentation. The firmware's DSP configuration
contains no GPIO messages (OS indices 0x3b-0x3d), so pin 25 is not used as a DSP GPIO
either.

**Status:** a firmware-only clock from the DSP is not found and unlikely to be found
blind. Route B (external clocks on `AMP_MCLK`, `BR_BCLK`, `BR_LRCK`) remains the path.
Earlier logs also rule out "the dead module still supplies clocks": the stall happened
with the dead module plugged in (`audioup2/4`, 3 Nov).

## Atom Lite clock generator works (2026-11-05)
`atomclock/` (PlatformIO, built with the repo-local toolchain in `tools/`) turns the Atom
Lite into the three clocks the dead module used to supply.

**Design.** The ESP32's I2S0 runs in parallel (LCD) output mode from the audio PLL, which
is set to 90.3168 MHz: sdm2=5, sdm1=8, sdm0=28, o_div=0, the same coefficients ESP-IDF
itself computes. The dividers are clkm 2, then bck 2, then the parallel mode's own /2:
- **Master clock (G22):** the I2S sample clock itself (WS/WR signal), 11.2896 MHz =
  256 x 44.1 kHz.
- **Bit clock (G19):** a looping 256-sample DMA pattern, changing every 2 samples.
- **Word clock (G23):** the same pattern, changing every 128 samples.

The bit and word clocks change on sample-clock edges, so all three are locked by
construction. The CPU is not involved after start-up.

**Self-test, no scope.** The output pads keep their input buffers, and the pulse counters
count their own edges:

| Signal | Target | Measured |
|---|---|---|
| master clock | 11.2896 MHz | 11.28 MHz (2 ms window) |
| bit clock | 2.8224 MHz | 2.8217 MHz (10 ms window) |
| word clock | 44.100 kHz | 44.100 kHz (500 ms window) |

Ratios measured 255.8 and 63.99 against 256 and 64. The shortfall is the fixed start/stop
overhead of the short counting windows; the 500 ms word-clock reading is exact.

**Dead ends on the way:**
- 16-bit parallel data appears on I2S data outputs 8-23, not 0-15.
- In parallel mode the sample rate is half the bit-clock divider output.
- `clkm_div_num` 1 behaves like 2.
- bck divider 1 doubles the rate but the DMA cannot keep up: the pattern breaks, giving
  44.97 kHz and wrong ratios.
- So a master clock built from a data bit toggling every sample (needs 22.58 MHz samples)
  is not feasible. Using the WS sample clock as the master clock is.

**Not measurable without a scope:** the master clock's duty cycle (the TAS5710 wants
40-60 %) and jitter.

**Next (needs soldering, next week).** Wire G22 to `AMP_MCLK`, G19 to `BR_BCLK`, G23 to
`BR_LRCK`, and GND to ground, with the module unplugged. Then boot the DSP and unmute the
amp over JTAG and play AUX. The DSP accepting more than 30 writes after boot, and the amp's
clock register auto-filling, also become checkable.

**Follow-up: precise self-measurement.** The atomclock `p` command subtracts a short
counting window from a long one, so the fixed start/stop overhead cancels.

| Signal | Target | Overhead-free, 5 runs | Spread |
|---|---|---|---|
| master clock | 11.2896 MHz | 11.2884-11.2941 MHz | -106 to +396 ppm |
| bit clock | 2.8224 MHz | 2.82233-2.82257 MHz | -25 to +61 ppm |
| word clock | 44.100 kHz | 44.0999-44.1001 kHz | +-2 ppm |

The ratios averaged 256.04 and 64.001. The scatter is random around zero and shrinks in
proportion to window length: 2 ms windows, 9 ms windows and 500 ms windows respectively.
That is the 1 microsecond resolution of the ESP32 timer, not the clocks. The earlier
-250 ppm bit-clock reading was the fixed overhead of the simple method.

**For fun: making it more exact (2026-11-05).**

*Better meter.* The counting windows now use the CPU cycle counter (240 MHz, about 4 ns)
instead of the 1 microsecond timer. The timing loop runs from internal RAM with a warm-up
pass, because the first pass from flash was skewed by cache misses. Over four runs, against
what the PLL setting predicts:

| Signal | Spread |
|---|---|
| master clock | -3 to +6 ppm (its 16-bit counter limits windows to 2.9 ms) |
| bit clock | -5 to +3 ppm |
| word clock | -5 to +5 ppm |

The ratios came out 256.00 and 64.000 every time.

*Absolute calibration.* `atomclock/calibrate.py` exchanged 1448 timestamp requests with
the Mac over 5 minutes. It kept the fastest 20 % of round trips (2.65 ms or less) and fit a
line. Result: **the Atom's crystal runs -0.92 ppm, +-0.11, against the Mac's
NTP-disciplined clock.**

| | Master clock | Error |
|---|---|---|
| before trim, sdm0 = 28 | 11,289,586 Hz | -1.22 ppm |
| after trim, sdm0 = 29 (now the firmware default) | 11,289,605 Hz | +0.47 ppm |

The word clock after trim is 44,100.02 Hz. One sdm0 step is 1.69 ppm, so +0.47 ppm is the
closest a single setting gets.

This holds at room temperature. The crystal will drift a few ppm when warm inside the
speaker, which is irrelevant for audio.

**Does load on the Atom matter? (2026-11-05)** After setup no CPU is involved: the PLL clocks
the I2S block, which loops its pattern by DMA from internal RAM. The only plausible
indirect effect is DMA starvation. The bit and word clocks would then stall while the
master clock runs on. Test, firmware commands `L` (load) / `u` (check) / `X` (control):
- **Load modes:** a task on the other core doing continuous 64 KB SRAM copies and float
  math, about 85 % busy; then additionally continuous Wi-Fi scans.
- **Starvation detector:** the I2S "transmit FIFO empty" interrupt flag, cleared and then
  checked after 3 s. Positive control: stopping the DMA for 5 ms sets it to 1. An earlier
  "control", the doubled bck rate, was invalid: it broke the I2S clocking itself, not the
  data supply, and did not set the flag.
- **Result:** no starvation at idle, under CPU and memory load, or under CPU, memory and
  Wi-Fi load (14 back-to-back checks, about 42 s). Frequencies stayed within the meter's
  scatter (within +11 ppm) and the ratios stayed 256.00 / 64.000 in every mode.

Not tested: jitter (needs a scope). Wi-Fi bursts could add supply noise, so the radio stays
off in the final build. The Atom resets when the Mac closes its serial port, a test-setup
quirk; the clocks restart about 1 s later.

## Atom Lite runs from 3.3 V into its 3V3 pin (2026-11-09)
**Setup.** USB unplugged, three wires:
- Pi pin 1 (3.3 V) to Atom 3V3, feeding past the Atom's own regulator
- Pi pin 9 to Atom GND
- Atom G33 (heartbeat) to Pi GPIO17

**Result.**
- **LED:** blue, then green. So the LED works on this supply, and the Atom's own word-clock
  check passed: 44.1 kHz +-1 %.
- **Heartbeat on the Pi:** `gpiomon` recorded 10 edges in 5 s, mean interval 0.501 s. That
  is the 1 Hz "clocks OK" pattern; the fault pattern would be 0.1 s.

**Conclusion.** The Atom does not need 5 V. What remains is to confirm the speaker's own
3.3 V rail has the headroom: about 50-80 mA for the Atom without radio.

**Next, no soldering.** The speaker's JTAG header P210 pin 1 (square pad) is its 3.3 V rail.
- Move the Atom's 3V3 wire from Pi pin 1 to P210 pin 1.
- Keep the Atom's ground on the Pi, which shares ground with the speaker through the JTAG
  cable.
- Power the speaker and read the heartbeat again.

If P210's 3.3 V passes through a series resistor (sometimes done for a JTAG reference pin),
the Atom would brown out harmlessly and the heartbeat would stop.

## `BR_SD` confirmed, and the solder plan (2026-11-09)
Continuity: pad `BR_SD` to U210 DSP pin 10 (DAI1_DATA0). That is the module's audio data
input, as presumed. The owner will solder cables to four back-side pads:

| Pad | Atom pin | Signal |
|---|---|---|
| `AMP_MCLK` | G22 | master clock |
| `BR_BCLK` | G19 | bit clock |
| `BR_LRCK` | G23 | word clock |
| `BR_SD` | G33 | audio data, held low (digital silence) until the data firmware exists |

Power comes from the JTAG header for now: P210 pin 1 (3.3 V) to the Atom's 3V3, and pin 6 to
GND.

**Firmware change for safety:** the test heartbeat moved from G33 to G21. If G33 still
carried the 1 Hz heartbeat, the DSP would read it as full-scale audio and thump on the
module input.

## Atom firmware: real audio data on `BR_SD` (2026-11-09)
While the pads were being soldered, the Atom firmware was reworked from "clocks plus a data
line held low" to a proper audio source.

**Design.**
- **I2S1** is a standard I2S master and drives three pins:
  - bit clock on G19: APLL / 8 / 4 = 2.8224 MHz;
  - word clock on G23: 2 x 32 bits per frame, so 44.1 kHz;
  - data on G33: left-justified 24-bit, the format the speaker's firmware sets for the DSP inputs.
- **I2S0** only makes the master clock on G22. I2S1 cannot route its own master clock to any pin
  the Atom exposes.
  - New default: I2S0 in standard mode, whose bit clock (APLL / 4 / 2) is a plain divided
    11.2896 MHz. Its duty cycle is 50 % by construction, and it needs 1.4 MB/s of DMA.
  - The parallel-mode clock measured on 2026-11-05 remains as a fallback (serial `k`). It needs
    22.6 MB/s of DMA.
- Both blocks divide the same APLL by integers, so the 256 : 64 : 1 ratios are exact.
- **Audio:** a looping 400-frame DMA buffer.
  - Silence by default.
  - The Atom's button (G39) toggles a 441 Hz test tone at -20 dBFS, the same on both channels;
    serial `+` and `-` change the level in 6 dB steps.
  - LED: green = silence and all checks ok, cyan = tone, red = fault.

**Self-measurement on USB (no speaker attached):**
| Check | Result |
|---|---|
| precise master clock | 11.28962 MHz, ratios 256.000 / 64.000 across the two I2S blocks |
| data line, silence / tone | 0 / about 510 000 rising edges per second |
| DMA underruns, idle, CPU + memory load, Wi-Fi scanning | none, on either block |
| fallback master clock (`k`) | also locked, ratios 255.9 / 64.0 on the quick meter |

**Format check (serial `F`).**
- I2S1 is slowed to a 5.6 kHz bit clock and plays two known words; the CPU polls the three pins
  and decodes the frames.
- The first run "failed": 17 % of data changes appeared while the bit clock was high.
  - Cause: my sampling. The bit clock and the data pin are in two different input registers,
    read about 100 ns apart, so an edge between the two reads was misclassified. The word clock,
    read from the same register as the bit clock, never showed it.
  - Fix: read the data register first. A change on the falling edge is then always classified
    as low, and a change on the rising edge (the real fault) always as high.
- After the fix, two runs passed:
  - all 140 data changes and all 10 word-clock changes happen while the bit clock is low, so
    the data is valid on the rising edge;
  - 32 bit clocks per half;
  - each half decodes exactly to `12345600` or `ABCDEF00`, MSB on the first rising edge after
    the word-clock change (left-justified, not Philips I2S).
- The first buffer word goes out with the word clock **low**.
  - The DSP manual contradicts itself on polarity: its left-justified figure says "left = high",
    its Table 4-4 says "left = low by default".
  - The test tone is identical on both channels, so this only matters for stereo later.

## First sound: AUX plays (2026-11-09)
Soldered: `AMP_MCLK`, `BR_BCLK`, `BR_LRCK`, `BR_SD` to the Atom (G22, G19, G23, G33). The Atom
is powered from JTAG P210 pin 1 / pin 6, and the module is unplugged.

| Test (JTAG, `dsplab/dsplab.py`) | Before, no clocks (2026-11-05) | Now, Atom clocks |
|---|---|---|
| `flood 60`: back-to-back DSP writes after boot | first handshake timeout at write ~31 (queue full) | **all 60 accepted** |
| DSP read-back of OS variables 0x0003 / 0x0044 / 0x0001 | no reply within 500 ms | **1 / 0x15 / 1**: 44.1 kHz, PLL setting, PCM input mode, exactly as configured |
| DSP output-port registers 0x1b / 0x1c / 0x1d / 0x2d | no reply | `1` / `0x72f` / `0x72f` / `0x7703` |
| amp error register after clearing | 0x01 (reserved bit; meaningless with no clocks) | 0x01: no clock errors with clocks running |
| amp clock register 0x00 after writing 0 | stays 0 | stays 0: not auto-updated, so it is no detector either way |

**Bring-up without the stock state machine.** Forcing BCO state 7 would let the firmware do it
all, but with the module unplugged its 200 ms `module_poll` reads a status byte from a floating
SPI line. The values 0x23/0x26 write settings byte 4 = 1 and enter the bootloader, which would
make every later boot wait for an XMODEM update from the module. So the new `play` mode runs
state 7's audio steps through the call-table executor and leaves the CPU parked:
`dsp_boot` (AUX route, FullSound from settings), `set_master_volume(20)`, `amp_set_unmuted(1)`.

Result:
- `dsp_boot` returned 0, the amp is out of shutdown (0x05 = 0x20) and unmuted (0x07 = 0x30).
- The speaker's UART printed `MasterVolume=24`, `Fullsound Off`, `MasterVolume=24`,
  `MasterVolume=20`.
- A volume write more than a minute later was accepted. The DSP no longer stalls after 5 s.
- **The owner hears AUX.** The original DSP tuning, original amp, no module.

`route sd` then switched the DSP input to `BR_SD` for the Atom's test tone.

**The Atom's test tone plays** (same day). With the input on `BR_SD`, a press on the Atom's
button gave a **clean, steady 441 Hz tone**, as the owner described it. The left-justified
24-bit format, the bit alignment and the level are therefore right, and the module's digital
input path (pad `BR_SD`, DSP pin 10) works. Both inputs are proven: AUX and digital.

Not yet tested:
- **Channel order.** The tone is the same on both channels. The Atom's first buffer word goes
  out with the word clock low.
- **The state after a power cycle.** Everything here is RAM and JTAG: after a power cycle the
  stock firmware waits for the module again. Making it permanent needs a flash patch.

## Firmware patch, tested from RAM (2026-11-09)
Design and code: `patch/README.md`, `patch/nocs.c`. Five calls in `main` go to 1.3 KB of new
code:
- audio comes up without the module;
- only the DSP watchdog remains of the module poll;
- the LED is off except while starting, after a failure, and for input-change flashes;
- Setup cycles the input: automatic, AUX, digital;
- automatic mode follows PC5 (pad `NIR0`), which the Atom drives high while it sends audio.

The owner chose: a fifth wire (Atom G25 to `NIR0`) is fine; there is no IR remote, so volume
is not worth further work; the confirmation flashes are fine.

`patch/ramtest.py` ran the RAM build in place of the stock main loop, after a normal stock
boot. Every behaviour passed:
- boot to AUX;
- the Setup cycle with its flashes;
- the digital input playing the Atom's tone;
- standby and wake;
- no DSP watchdog resets.

Automatic switching was simulated over JTAG: PC5 was turned into an output and driven high
for 4 s, then low. The log showed `input digital (auto)`, then `input AUX (auto)`. A read-only
check showed the three target flash pages still holding the original firmware.

## Patch written to flash (2026-11-09)
`patch/flash.py write`, with the owner's go-ahead, behaves as follows:
- It halts the CPU and aborts unless it is confirmed halted.
- It writes the two new-code pages (`0xd400`, `0xd800`) first, then `main`'s page (`0x9400`)
  last. Each page is verified by read-back, and the run stops on a failed verify, so a partial
  write leaves the stock code running.

All three were written and verified. After the reset, the speaker's log shows `nocs: patched
firmware, no module` and `nocs: audio up, input AUX` 0.6 s after `Power On`. Undo with
`patch/flash.py restore`, which rewrites `main`'s page first.

**Cold boot passed** (same day). With mains unplugged and plugged back in, the Atom (on the
speaker's 3.3 V) and the speaker started together. The owner saw the LED amber, then off, and
AUX played. Log:
- the rail coming up at 408.7 s;
- `Power On` at 411.0 s;
- `nocs: audio up, input AUX` at 411.7 s.

That is about 3 s from power to audio, with no JTAG and no module. The speaker now works on
its own.

**Automatic switching works on the real wire** (same day). The fifth wire runs from Atom G25 to
pad `NIR0`. The Atom firmware drives G25 high while it sends audio. The owner confirmed that
switching the Atom's tone on moves the speaker to the digital input by itself, and switching
it off moves it back to AUX. The input design is now complete: AUX, digital, automatic, and
the manual override on Setup.

## Streaming source fitted (2026-11-16/17)
The Atom Lite is replaced by a LOLIN D32 Pro V2 (ESP32-D0WD-V3, 16 MB flash, 8 MB PSRAM)
running airplay-esp32 v0.3.0 with our patches. Details are in `streamer/README.md`.
- **Wiring:**

  | D32 Pro | Speaker |
  |---|---|
  | 21 | `AMP_MCLK` |
  | 26 | `BR_BCLK` |
  | 25 | `BR_LRCK` |
  | 22 | `BR_SD` |
  | 13 | `NIR0` |
  | 3V3, GND | JTAG P210 pins 1 and 6 |

  No change to the speaker firmware patch was needed.
- **Clocks:** from the audio PLL, with a master-clock generator on I2S1, started at power-on.
  The pin self-test at every boot reads 44.100 kHz, ratios 256 / 64.
- **Faults found and fixed on the way:**
  - The upstream firmware opened its I2S output only once Wi-Fi was up, which would have
    left AUX dead without a network.
  - Left and right were swapped on the digital input. The I2S driver's `ws_pol` did not help
    on the ESP32; inverting the WS output in the GPIO matrix did.
  - AUX buzzed while the board ran from the Mac's USB with a grounded AUX source: a ground
    loop. It is absent on the speaker's own 3.3 V.
- **Result:** AirPlay 2 as "Kontor", AUX, and automatic switching between them; the board
  has run from the speaker's 3.3 V with Wi-Fi up. The speaker is closed up.
- **Remaining:** the 18 V adapter (a KingWall AS600-180-AA330, 18 V 3.3 A, 5.5 x 2.1 mm)
  has coil whine. Replacement candidate: Mean Well GSM60B18-P1J, class II like the
  original.
