# Streaming source to replace the Atom Lite (research, 2026-11-09)

Web research by a sub-agent, then reviewed against what we already know about this board.
The links are the sub-agent's sources; nothing here has been tested on the speaker.

## What the speaker needs from any source
- **Clock master:** MCLK 11.2896 MHz (256 fs), BCLK 64 fs, LRCK 44.1 kHz, running all the time.
  The AUX converter and the DSP depend on these clocks too.
- **Data format:** 24-bit left-justified. This is a DSP configuration message, so our firmware
  patch could also switch the `BR_SD` input to Philips I2S if a source needs it.
- **"Sending audio" signal:** a line to `NIR0`, for automatic input switching.
- **Power:** 3.3 V is available, but the rail's spare capacity is unknown. Wi-Fi peaks are
  240-340 mA, so measure first, or add an 18 V to 5 V buck converter on the amp supply.

## Findings
- **No ESP32 firmware does both AirPlay 2 and Spotify Connect.**
  - **[airplay-esp32](https://github.com/rbouteiller/airplay-esp32)** (v0.2.1, Sep 2026):
    - AirPlay 2 with multiroom, on ESP32/S2/S3/C5. No Spotify Connect; non-commercial licence.
    - Open dropout issues.
    - Philips 16-bit by default. Left-justified 32-bit slots (64 fs) are a small source change.
  - **[squeezelite-esp32](https://github.com/sle118/squeezelite-esp32)**:
    - AirPlay **1** only, Spotify Connect via cspot, and Bluetooth on classic ESP32 only. Needs
      PSRAM.
    - cspot broke at Christmas 2025 and was patched since; usable but fragile, Premium needed.
    - Philips I2S is hard-coded; one-line change to MSB/left-justified.
- **The clock source matters.** Classic ESP32 has the audio PLL (APLL) that gives our exact
  clocks. ESP32-S3 and C5 have no APLL, so they make MCLK with a fractional divider, which
  adds jitter (about 6 ns steps). That may be heard on the AUX converter. Our I2S0 trick puts
  MCLK on any GPIO, so the classic ESP32's MCLK-pin restriction does not apply to us.
- **Boards with U.FL (fits the old antenna if its plug is U.FL / I-PEX MHF1) and PSRAM:**
  - ESP32-DevKitC-VIE (WROVER-IE, classic ESP32 with APLL and Bluetooth), about EUR 10 at
    DigiKey/Mouser.
  - Seeed XIAO ESP32S3, 149 SEK at Electrokit, antenna included, no APLL.
  - ESP32-S3-DevKitC-1U-N8R8.
  - No M5Stack Atom variant has U.FL (the AtomS3R has PSRAM but no U.FL).
- **Raspberry Pi Zero 2 W:**
  - shairport-sync 5.6 (AirPlay 2) and librespot 0.8 (Spotify Connect) both run.
  - A Pi cannot output MCLK, so it would be an I2S slave to the Atom. Its left-justified slave
    mode is flagged unstable in the driver; Philips I2S slave is fine, so our DSP patch would
    set `BR_SD` to I2S, or the Atom would relay the data.
  - Needs 5 V at up to 0.6 A, so a buck converter.
  - No U.FL. A CM4/CM5 with the antenna kit has one, but needs a carrier board.
- **Arylic Up2Stream Pro v3/V4:** I2S master at exactly 11.288 MHz / 44.1 kHz, but Philips
  16-bit and AirPlay 1 only. AirPlay 2 needs their bigger HD DAC board.

## Recommendation
1. **One board, AirPlay 2, original antenna:** ESP32-DevKitC-VIE (classic ESP32, U.FL, PSRAM,
   APLL) running airplay-esp32, adapted to our clocking: I2S0 MCLK from the APLL, I2S1
   left-justified, the "active" line. Spotify works from iOS by AirPlay, but not as Spotify
   Connect.
   - The same board can run squeezelite-esp32 instead (AirPlay 1 + Spotify Connect +
     Bluetooth).
2. **AirPlay 2 and Spotify Connect together:** Pi Zero 2 W as I2S slave, with the Atom staying
   as clock master. More parts: a 5 V buck converter, no U.FL, and a custom device-tree
   overlay.

## Connectors (owner: no soldering to the board; the Atom's female sockets take the wires)
- **ESP32-DevKitC-VIE:**
  - Espressif lists versions with male or female pin headers. Retail units are normally male.
  - With male pins, female-to-female jumper wires join the existing male-ended cables to the
    pins.
  - No antenna is included. The module's IPEX socket takes U.FL/MHF1 plugs.
- **Seeed XIAO ESP32S3:** also sold pre-soldered (Seeed 102010634, male pins, antenna included,
  about EUR 7.30 ex VAT at Kiwi Electronics). No APLL.
- **Atom form factor:** the AtomS3R has the same female sockets and PSRAM, but no U.FL and no
  APLL. The classic-ESP32 "ATOM PSRAM" kit is discontinued.

## Swedish retailers, strict criteria (2026-11-09)
The owner buys only on certainties, so the criteria were tightened:
- **Clean clocks:** the original ESP32 only. Our two-I2S clock method is proven on it. The
  ESP32-S2 and P4 also have the APLL (per ESP-IDF `soc_caps.h`) but are untested by us.
- **AirPlay 2:** the airplay-esp32 reference memory, at least 4 MB flash and 4-8 MB PSRAM (the
  `wrover` build). Boards with 2 MB PSRAM are excluded.
- **Headers:** female sockets fitted, or headers supplied loose.

| Board | Where | Clocks | AirPlay 2 | Headers |
|---|---|---|---|---|
| Olimex ESP32-WROVER-DevKit-LiPo (4 MB flash, 8 MB PSRAM) | Electrokit 41020525, 175 SEK, in stock | yes | yes, reference memory | male, soldered, so 75 mm F-F ribbon 41020512 |
| Espressif ESP32-DevKitC-VE / -VIE (8 MB PSRAM) | DigiKey.se, about 136 SEK | yes | yes | male, almost certainly soldered |
| ESP32-CAM (4 MB PSRAM) | Electrokit, 179 SEK | yes | yes | male, soldered; no USB; camera uses most pins |
| LOLIN D32 Pro (WROVER, 8 MB PSRAM) | HiTechChain sold out; R-Pi.se closed | - | - | - |
| Waveshare ESP32-DEV-KIT-WROVER-E/IE, no headers | Waveshare only (not Swedish) | yes | yes | loose: the only board certain on all three |

Searched with nothing qualifying: OpenELAB (bare modules only). Kjell, Lawicel, Sizable,
m.nu and Distrelec could not be searched directly (JavaScript pages), and web searches found
no qualifying board there.

**Still unverified for any board:** the speaker's 3.3 V rail under Wi-Fi load (peaks of
240-340 mA) and Wi-Fi reception inside the cabinet. The current Atom can test both before
anything is bought.

## EU-wide, same strict criteria (2026-11-09)
The project's `wrover`/`squeezeamp` builds set no minimum chip revision, and its supported
boards include the SqueezeAMP (an original-ESP32 WROVER). So older WROVER-B boards (chip
revision 1, with the automatic PSRAM workaround) qualify as well as WROVER-E.

| Board | Shop | Clocks | AirPlay 2 | Headers | Note |
|---|---|---|---|---|---|
| **LOLIN D32 Pro V2**: original ESP32 (revision 1), 16 MB flash, 8 MB PSRAM | TinyTronics (NL), EUR 13.50, 20+ in stock | yes | yes | "a number of pin headers are included", loose | 65 x 25.4 mm; LiPo charger, SD and TFT sockets unused |
| LilyGO T7 Mini32 V1.4 (WROVER, 4 MB flash, 8 MB PSRAM) | TinyTronics, EUR 11.50, 6 in stock | yes | yes | not stated on the page | 40 x 31 mm, double pin rows |
| LilyGO T7 Mini32 V1.5 16MB (WROVER, 8 MB PSRAM) | OpenELAB (EU, duties paid), EUR 11.50; stock of the 16 MB variant unclear, 4 MB sold out | yes | yes | "6 x pin" included | LilyGO's own store: sold out |
| TinyPICO D | Lectronz (Unexpected Maker), EUR 17.89 | yes | yes | loose | the seller cannot ship to Sweden |
| Waveshare WROVER-E/IE, no headers | not found at Botland or Welectron; Berrybase and Kamami not checked | yes | yes | loose | Waveshare direct only |

**Pick: LOLIN D32 Pro V2 from TinyTronics**, the only option that is certain on all three and
in stock.
