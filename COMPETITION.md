# SweClockers x ASUS — submission plan

Source: https://projekt.sweclockers.com/asus (form: /asus/lamna-in)
Prize: ASUS ProArt P16 (~73 000 kr). Community voting decides.

## Dates
| | |
|---|---|
| Challenge opened | 16 October 2026 |
| **Submission deadline** | **30 November 2026** |
| Voting | 1–13 December |
| Winner announced | 17 December |

Submissions stay editable until voting opens on 1 December, so submit early and keep
refining. As of 3 November there are **27 days left**.

## Track
**"Rädda något"** — restore/rescue something old. Direct fit: a 2011 AirPlay speaker
whose network module is dead, revived as a dumb speaker keeping the factory DSP tuning.

## Form fields and limits
| Field | Limit | Status |
|---|---|---|
| Rubrik (title) | 120 chars | todo |
| I en mening (one-line) | 160 chars | todo |
| Vad byggde du, och hur? | 8000 chars | draft from FINDINGS.md |
| **Vad gick fel på vägen?** | 4000 chars | **strong material already — see below** |
| Modeller och verktyg | 500 chars | Claude Opus 5 via Claude Code; OpenOCD; sigrok; pyserial |
| Hårdvara | 300 chars | Mac + CP2102; Raspberry Pi 2 as JTAG; M5 Atom Lite ESP32; scope + DMM |
| Tokens bearbetade lokalt | — | 0 |
| Tokens betalda i molnet | — | `./tokens.py` (real counter, not an estimate) |
| Bilder | 1–10, PNG/JPG/WebP/GIF, max 5 MB each | **see photo checklist** |
| Video på YouTube | optional | consider a short demo if sound happens |
| Länk till det du byggt | optional | public repo? |

## Two rules that matter
1. **"Arbetet ska vara gjort från 16 oktober."** Satisfied in full. The teardown and
   chip identification were done in late October and the debugging began 2 November —
   all inside the contest window. **No prior-work disclosure is required**, and the
   entry can be presented as work done entirely for the contest.
2. **"Du ska själv ha gjort projektet"** and must be able to prove it on request. The
   logs in `logs/`, this repo's history and the token counter all serve as evidence.

## Judging angle
*"Det bästa bidraget visar hela resan, också felen."* The journey — including failures —
is explicitly what wins. That is unusually well suited to this project, because the
debugging has been a chain of disproved hypotheses, and we have **timestamped machine
logs for every one of them**. Lean into that rather than presenting a clean narrative.

Top three finalists must document tokens, so keep `tokens.py` output current.

## Failure material already banked (for "Vad gick fel på vägen?")
All of these are evidenced in `logs/` and `FINDINGS.md`:
1. **Three capture runs wasted on timing** — board power-cycled outside the listening
   window, producing fake negatives. Fixed by gating every probe on a *control signal*
   and aborting rather than reporting an unbacked negative.
2. **False-positive bootloader hit** — `0x33` is ASCII `'3'` and matched the `3` in
   `Switch to MP3`. Detector now ignores `0x33` inside printable chunks.
3. **"No console" overstated** — 13 ASCII probes proved no *ASCII* console; the owner
   pointed out the header is a service connector, which reopened the question as a
   *binary* protocol. Four bootloader states then tested, all negative.
4. **Reset-hold hypothesis killed by its own control** — the `Reset`/`Reset1` signature
   showed the gesture never registered, so the "negative" was inconclusive.
5. **Boot-truncation red herring** — turned out soft power-on simply doesn't print the
   banner. Not a fault at all, and it invalidated a hypothesis built on it.
6. **The module theory died on evidence** — three boots (module present / removed /
   re-seated) were byte-identical, proving the MCU cannot detect the module and that
   `BCO_Init` is not waiting on it. Killed the cheap pull-up fix.
7. **~19 boots, one unreproducible success.** `BCO_Init` ran exactly once and five
   hypotheses failed to reproduce it.
8. **Too many background jobs** — the owner called out that instructions were flashing
   past; reworked to a single long-running logger read on demand.

9. **The firmware audit overturned five of my own conclusions.** A second, function-by-function
   pass found: PC5 is deliberately pulled *down*, not floating; the boot message I read as
   "listening to the dead module" actually selects AUX; the "no jack detect" conclusion was
   wrong (PE2 forces AUX); the DSP image size and units were wrong; and a log I had explained
   as a reset-hold boot was a factory reset. Each correction is backed by code and bench logs.
10. **A fact hiding in plain sight**: the fast amber blink from day one is literally the
    firmware's start-up LED state with a 62 ms period, recovered only by decompressing the
    firmware's RAM initialisation data.
11. **"Every function read in full" was itself overstated.** The third audit pass found that
    22 functions had been read from truncated printouts in pass 2. Pass 3 re-read them and
    turned up more corrections. The IR remote is Philips RC-5, not NEC. The SPI bus runs at
    921.6 kHz, not 800. A "strcat" returns a length. The firmware's "warm restart" path can
    never run. A coverage map now proves that no code sits outside a named function.
12. **For a day we believed the DSP was dead without the module; our own logs said
    otherwise.** One static measurement (the DSP's message line was high at rest, which is
    normal) became "the DSP never responds", and two later write-ups repeated it. Lining up
    the logs against the decompiled code showed 51 complete DSP boots with a dead module.
    The real failure is narrower: the DSP stalls about 5 s after starting, and its
    configuration points to missing audio clocks.
13. **The amp could not tell us the clock was missing.** The plan for a software-only test was
    to read the amplifier's clock-error flags over JTAG. They stayed clean with no clock at
    all, because they only flag clocks that *change*. The detector that did work came out of
    a side test: the DSP accepts exactly 32 messages and never processes them. That also
    explained the mysterious 5-second stall to the message.
14. **My own test tool hung the speaker's processor, twice over.** One run started inside an
    interrupt handler, where the 1 ms timer cannot tick, so every delay waited forever. A
    reset recovered it. A malformed command would have run every scan twice and thrown
    the results away; I caught and stopped it.
15. **The ESP32 clock generator took four wrong turns.**
    - The data came out on the wrong output lines.
    - A hidden divide-by-two halved every frequency.
    - Doubling the rate starved the DMA and scrambled the pattern.
    - A "control experiment" turned out to test something else entirely.

    The fix was to use the ESP32's own I2S sample clock as the master clock.
16. **"Why is the bit clock so far off?" It wasn't.** The 0.025 % error was my
    measuring window. Proving that took an overhead-cancelling method, then the CPU cycle
    counter. Then, for fun, calibrating the crystal against the Mac's network-synced clock.

17. **My format test failed, and the fault was in the test.** The Atom checks its own audio
    output by reading the pins with the CPU. It reported data changing on the wrong clock edge
    17 % of the time. The two pins sit in different registers read 100 ns apart, so the race was
    in my sampling. Reading them in the right order made the test unbiased, and it passed.

## Milestones so far
- **2026-11-03:** firmware dumped over JTAG with a Raspberry Pi, nothing bought.
- **2026-11-04:** firmware fully decompiled and audited three times: 253 functions, every
  one named.
- **2026-11-05:**
  - multimeter tracing proved the dead module was the clock master for the whole audio
    chain
  - the DSP boots fine without it (51 boots)
  - the 5 s stall is explained (full message queue)
  - the Atom Lite produces the three clocks: 44.100 kHz, locked, independent of CPU or
    Wi-Fi load, trimmed to +0.47 ppm against the Mac's clock
- **2026-11-09:** the Atom runs from 3.3 V alone, so it can take power from the speaker's
  rail.
- **2026-11-09:** the Atom sends real audio data: left-justified 24-bit, silence or a 441 Hz
  test tone from its button, format verified by decoding its own pins.
- **2026-11-09: first sound.** Four wires soldered, the Atom powered from the JTAG header, the
  DSP and amp brought up over JTAG with the firmware's own functions: **AUX plays**.
- **2026-11-09:** the Atom's 441 Hz test tone plays cleanly through `BR_SD`. Both inputs,
  AUX and digital, work.
- **2026-11-09: the fix is permanent.**
  - A 1.3 KB patch to the speaker's own firmware is in flash. It boots straight to audio
    without the module.
  - The LED stays off unless starting or failing.
  - The Setup button picks the input: automatic, AUX or digital.
  - It was tested from RAM first, then three 1 KB pages were written and verified.
  - A cold power cycle boots to AUX in about 3 s, with the LED amber, then off.
- **2026-11-09:** the fifth wire is in; automatic input switching works.
- **Next:** a streaming board to replace the Atom (`STREAMING.md`).

## Token log (`./tokens.py`, report the latest GRAND TOTAL)
| Date | Grand total | Note |
|---|---|---|
| 2026-11-09 | 779,494,903 | 709 M of it cache reads; 1,779 assistant turns |
| 2026-11-09 | 813,987,333 | first sound, AUX and the Atom's tone; 740 M cache reads; 1,916 turns |

The script reports 0 web searches although several were made, because these logs do not
record them. Token totals are unaffected.

## Photo checklist (1–10 images, 5 MB each)
Take these **as you go** — several cannot be recreated later.
- [ ] The speaker, intact, before work (the "patient")
- [x] Main board overview, silkscreen legible (`images/mainboard-back-01.jpg`)
- [x] Close-up of U211 (LM3S800), U210 (CS48520), U201 (TAS5710) (crops, `images/annotated/`)
- [ ] The 4-pin UART service connector on the cabinet back
- [ ] CP2102 wired to the board — the actual rig, wires and all
- [ ] **Terminal screenshot of the first boot log** (`Power On` … `Switch to MP3`)
- [ ] **Terminal screenshot of the `BCO_Init` capture** — the one-in-nineteen event
- [ ] Meter showing 0 V on the speaker outputs (the shutdown proof)
- [ ] The 6-pin JTAG header, and the Pi 2 wired to it
- [ ] The Atom Lite on the Pi's 3.3 V with its green LED (the power test)
- [ ] The multimeter on the back-side pads during the clock tracing
- [ ] **Now:** the four pads with wires soldered on, and the Atom wired in (the first-sound rig)
- [ ] Final working setup / ESP32 feeding I2S, if we get there

## Note on outcome
The contest rewards the journey, not only the result. Even if the speaker never plays,
a well-documented teardown that localises the fault to a specific firmware gate — with
logs proving every step — is a legitimate and competitive entry. Worth submitting either
way, and the deadline is before the project necessarily finishes.
