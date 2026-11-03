# Reviving a Nocs NS2 Air Monitor

A 2011 AirPlay speaker whose network module is dead. The goal: make it play again as a
"dumb" speaker — keeping the original MCU, DSP, amplifier and factory tuning — instead
of gutting it and dropping in a replacement board.

Entry for the [SweClockers x ASUS](https://projekt.sweclockers.com/asus) contest,
track **"Rädda något"**. See [COMPETITION.md](COMPETITION.md).

## The patient

Right/active speaker, mainboard `NOCS NS2 VM1.0 MAINBOARD A16-60201-1` (sticker V1.03).

| Ref | Part | Role |
|---|---|---|
| U211 | TI Stellaris LM3S800 (Cortex-M3) | system MCU |
| U210 | Cirrus Logic CS48520 | audio DSP (RAM-based, reloaded every boot) |
| U201 | TI TAS571x | class-D amp, I2S in, I2C config, boots muted |
| U209 | TI PCM1808 | stereo ADC for the AUX path |
| U207 | TL072 | AUX input buffer |
| J200 | board-to-board | link to the (dead) AirPlay module |

Signal chain: `module --I2S--> DSP --I2S--> amp --> drivers`, with
`AUX --> TL072 --> PCM1808 --I2S--> DSP` as the analog path.

## Where it stands

**The fault is understood.** The board is healthy — 18 V and 3.3 V rails good, MCU boots
cleanly every time, I2C works both ways. But both speaker outputs sit at **0 V**: the amp
is held in shutdown. Audio bring-up (`BCO_Init`) is a function the firmware **never
calls**, so the DSP is never configured and the amp never unmutes. Nothing plays from any
source — which is why AUX was always silent too, independent of source selection.

Remaining unknown: *what gates that call*. It lives in the LM3S800's flash.

Full evidence and every disproved hypothesis: [FINDINGS.md](FINDINGS.md).

## Tools in this repo

| File | Purpose |
|---|---|
| `capture.py` | timestamped UART logger (115200 8N1), gated on a control signal |
| `probe.py` | hunts for an interactive console; inert probes only |
| `stellaris_bl.py` | hunts for a TI serial bootloader; PING/GET_STATUS only, never erase |
| `loopback.py` | adapter self-test, to tell "board is silent" from "my rig is broken" |
| `find-jtag-pins.sh` | brute-forces JTAG signal order in software, no rewiring |
| `openocd-pi-lm3s800.cfg` | Raspberry Pi as a bit-banged JTAG adapter |
| `dump-firmware.sh` | read-only flash dump (halt + dump_image, no write/erase/unlock) |
| `tokens.py` | sums Claude Code token usage for the contest form |
| `logs/` | every capture, including the failures |

## Method note

Early runs produced **fake negatives** — the board was power-cycled outside the listening
window, and silence got misread as "the board doesn't do that". Every probe since is
**gated on a control signal**: it waits for proof the trigger actually happened and
aborts rather than report a negative it cannot back up.
