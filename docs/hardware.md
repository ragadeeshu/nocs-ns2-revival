# Hardware

## 1. Open the speaker and unplug the module
- **Which speaker:** only the active one, the one with the power inlet and connectors.
  Open its cabinet and take out the electronics.
- **The module:** the dead BridgeCo module is a small green board carrying a Wi-Fi card
  (`CR870-2N`). It plugs into connector **J200** on the mainboard. Unplug it and keep it.
  - It must stay out: it drives the same clock and data lines as the new board.
  - Its antenna is not used afterwards.

![Component side: J200 (module connector) and the chips](../images/annotated/top-chips.jpg)

## 2. Solder five wires to the test pads
All five pads are labelled test points on the **back** of the mainboard, in one cluster
near the old module connector. Check each against the silkscreen next to it.

![Back side: the five pads with their D32 Pro GPIOs, and the JTAG header P210](../images/annotated/back-pads.jpg)

| Pad | Signal | Goes to |
|---|---|---|
| `AMP_MCLK` | master clock, 11.2896 MHz | DSP pin 25 (DAO_MCLK), AUX converter SCKI, amplifier MCLK (via 100 Ω) |
| `BR_BCLK` | bit clock, 2.8224 MHz | DSP DAI1 SCLK (pin 8), AUX converter BCK |
| `BR_LRCK` | word clock, 44.1 kHz | DSP DAI1 LRCLK (pin 6), AUX converter LRCK |
| `BR_SD` | digital audio in | DSP DAI1_DATA0 (pin 10) |
| `NIRQ` (`NIR0`) | "streaming now" | microcontroller PC5, which has a pull-down |

The new board supplies all three clocks, for AUX too. That is why AUX is dead on a speaker
with a dead module.

## 3. Prepare the D32 Pro
- **Headers:** solder **female** 1×20 headers, cut to 16, where the board's male headers
  would go. The wires then plug straight in.
- **Antenna:** the board's own PCB antenna is used, and it streams fine from inside the
  closed cabinet. Ours read −42 dBm with the cabinet open.

![D32 Pro with female headers](../images/d32pro-headers.jpg)

## 4. Wire it
| D32 Pro | Speaker |
|---|---|
| GPIO 21 | `AMP_MCLK` |
| GPIO 26 | `BR_BCLK` |
| GPIO 25 | `BR_LRCK` |
| GPIO 22 | `BR_SD` |
| GPIO 13 | `NIRQ` |
| GND | JTAG header P210 pin 6 |
| 3V3 | JTAG header P210 pin 1 (square pad) |

- **Pin choice.** The five GPIOs are free on the D32 Pro and harmless at boot. The board's
  SD card (4/18/19/23) and display connector (12/14/27/32/33) are not used.
- **Power.** The board runs from the speaker's 3.3 V rail, through the JTAG header's pin 1.
  That rail carries the board with Wi-Fi streaming.
  - **Never connect USB while the 3V3 wire is attached.** For flashing over USB, disconnect
    3V3 and keep GND and the signal wires.
  - Keep the speaker switched on whenever the board is powered with its signal wires
    attached. Otherwise the outputs feed the unpowered speaker's chips through their
    input pins.
  - After the first flash, updates go over Wi-Fi.
- **JTAG header.** It is used twice: power for the D32 Pro, and JTAG for the speaker
  firmware. Plug the Pi's wires onto pins 2–5 next to the D32 Pro's power wires.

![Board inside the cabinet](../images/installed.jpg)

## Optional: speaker log
The speaker's microcontroller prints a log on the 4-pin service connector at 115200 8N1
(3.3 V levels). Any USB-UART adapter works: connect GND and the adapter's RX to the
connector's TXD. With the patch installed, it prints lines such as
`nocs: audio up, input AUX` and `nocs: input digital (auto)`.
