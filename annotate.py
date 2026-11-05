#!/usr/bin/env python3
"""Draw bench-reference annotations on the mainboard photos (images/annotated/).

Pin positions were measured on coordinate-grid crops of the full-resolution photos.
Pin numbering follows each package's pin-1 mark; see ARCHITECTURE.md, "Board parts and probe points".
"""
from PIL import Image, ImageDraw, ImageEnhance, ImageFont
FONT = "/System/Library/Fonts/Supplemental/Arial Bold.ttf"
def font(n): return ImageFont.truetype(FONT, n)
YEL, CYA, RED, WHT = (255, 230, 0), (0, 255, 255), (255, 60, 60), (255, 255, 255)

def label(d, xy, text, size, fill, anchor="la"):
    f = font(size); x, y = xy
    bb = d.textbbox((x, y), text, font=f, anchor=anchor)
    d.rectangle((bb[0]-6, bb[1]-4, bb[2]+6, bb[3]+4), fill=(0, 0, 0))
    d.text((x, y), text, font=f, fill=fill, anchor=anchor)

# ---------------- component side: which chip is which ----------------
im = Image.open("images/mainboard-back-01.jpg").convert("RGB")
d = ImageDraw.Draw(im)
chips = [  # box (full-res px), text, text anchor point
    ((864, 562, 1814, 755),  "J200  module connector (BridgeCo Wi-Fi/AirPlay card)", (864, 520), "ld"),
    ((2030, 648, 2146, 763), "U203  unknown QFN", (2160, 700), "lm"),
    ((1780, 1170, 2045, 1445), "U210  CS48520  DSP", (1780, 1480), "la"),
    ((2440, 1245, 2775, 1570), "U201  TAS5710  amplifier", (2440, 1605), "la"),
    ((670, 1025, 940, 1170),  "U209  PCM1808  AUX analog-to-digital converter", (670, 985), "ld"),
    ((699, 1380, 911, 1517),  "U207  TL072  AUX input op-amp", (930, 1450), "lm"),
    ((1282, 1987, 1570, 2275), "U211  LM3S800  MCU", (1600, 2130), "lm"),
]
for box, text, at, anc in chips:
    d.rectangle(box, outline=YEL, width=8)
    label(d, at, text, 64, YEL, anc)
label(d, (3300, 300), "amp output inductors", 56, WHT, "la")
im.thumbnail((2400, 2400)); im.save("images/annotated/top-chips.jpg", quality=88)

# ---------------- back side (rotated 180 deg so the silkscreen reads) ----------------
im = Image.open("images/mainboard-back-02.jpg").convert("RGB").rotate(180)
W, H = im.size
def R(x, y): return (W - x, H - y)
d = ImageDraw.Draw(im)
def rbox(b): (x0, y0), (x1, y1) = R(b[0], b[1]), R(b[2], b[3]); return (min(x0, x1), min(y0, y1), max(x0, x1), max(y0, y1))
d.rectangle(rbox((1613, 1843, 1786, 2102)), outline=YEL, width=8)
label(d, R(1700, 1800), "Y201  24.576 MHz crystal (DSP clock)", 60, YEL, "ld")
d.rectangle(rbox((2419, 1411, 3053, 2419)), outline=YEL, width=8)
hx0, hy0, hx1, hy1 = rbox((2419, 1411, 3053, 2419))
label(d, (hx0, hy1 + 20), "heatsink = underside of U201 amp", 60, YEL, "la")
d.rectangle(rbox((1310, 1238, 1757, 1498)), outline=YEL, width=8)
label(d, R(1530, 1520), "P210  JTAG", 60, YEL, "la")
pads = [((1080, 2415), "BR_SD"), ((1107, 2452), "BR_LRCK"), ((1140, 2502), "BR_BCLK"),
        ((1182, 2425), "AMP_MCLK"), ((1315, 2480), "NIRQ (PC5)")]
for (x, y), name in pads:
    X, Y = R(x, y); d.ellipse((X-26, Y-26, X+26, Y+26), outline=CYA, width=7)
for i, (_, name) in enumerate(pads):
    label(d, (1150, 230 + 70*i), f"pad {i+1}: {name}", 54, CYA, "la")
    (x, y) = pads[i][0]; X, Y = R(x, y)
    label(d, (X, Y - 40), str(i+1), 44, CYA, "md")
label(d, (1150, 230 + 70*len(pads)), "(check each against the silkscreen next to it)", 40, WHT, "la")
d.rectangle(rbox((2100, 1820, 2440, 2360)), outline=WHT, width=6)
X, Y = R(2270, 1800)
label(d, (X, Y + 20), "AMP_MCLK1 / AMP_CLK / AMP_LRCLK / AMP_SDIN", 40, WHT, "ma")
label(d, (X, Y + 75), "labels (DSP-to-amp lines; their pads are small vias)", 40, WHT, "ma")
im.thumbnail((2400, 2400)); im.save("images/annotated/back-pads.jpg", quality=88)

# ---------------- pin close-ups ----------------
def closeup(src, crop, scale, pins, title, out, extra=None):
    im = Image.open(src).convert("RGB")
    x0, y0, x1, y1 = crop
    c = im.crop(crop); c = ImageEnhance.Contrast(c).enhance(1.3)
    c = c.resize((c.width*scale, c.height*scale), Image.LANCZOS)
    d = ImageDraw.Draw(c)
    for pin in pins:
        (px, py), text, (tx, ty), col = pin[:4]
        anc = pin[4] if len(pin) > 4 else None
        X, Y = (px-x0)*scale, (py-y0)*scale
        TX, TY = (tx-x0)*scale, (ty-y0)*scale
        d.line((X, Y, TX, TY), fill=col, width=3)
        d.ellipse((X-9, Y-9, X+9, Y+9), outline=col, width=4)
        label(d, (TX, TY), text, 26, col, anc or ("lm" if TX >= X else "rm"))
    label(d, (12, 12), title, 30, WHT, "la")
    if extra: extra(d, x0, y0, scale)
    c.save(out, quality=90)

# U210 CS48520: pin 1 dot bottom-left, text upright. Bottom 1-12 L->R, right 13-24 B->T,
# top 25-36 R->L, left 37-48 T->B. Pitch ~14.2 px in the full-res photo.
closeup("images/mainboard-back-01.jpg", (1640, 1110, 2230, 1500), 3, [
    ((1827, 1437), "pin 1 (dot corner)", (1648, 1480), WHT, "lm"),
    ((1994, 1180), "25 DAO_MCLK (master clock)", (2060, 1135), RED),
    ((2036, 1249), "23 DAO_SCLK (bit clock out)", (2090, 1215), YEL),
    ((2036, 1277), "21 DAO_LRCLK (word clock out)", (2090, 1255), YEL),
    ((2036, 1320), "18 DAI2_SCLK (bit clock in)", (2090, 1310), CYA),
    ((2036, 1334), "17 DAI2_LRCLK (word clock in)", (2090, 1350), CYA),
    ((1786, 1313), "43 XTAL_OUT (24.576 MHz)", (1648, 1165), RED, "lm"),
], "U210 CS48520 DSP  (counting: dot = pin 1, bottom row left to right, then up the right side)",
   "images/annotated/dsp-u210-pins.jpg")

# U201 TAS5710: pin 1 dot top-right (marking upside down). Top 1-12 R->L, left 13-24 T->B,
# bottom 25-36 L->R, right 37-48 B->T.
closeup("images/mainboard-back-01.jpg", (2300, 1200, 2800, 1600), 3, [
    ((2688, 1270), "pin 1 (dot corner)", (2730, 1225), WHT),
    ((2463, 1363), "15 MCLK", (2305, 1330), RED, "lm"),
    ((2463, 1433), "20 LRCLK", (2305, 1405), YEL, "lm"),
    ((2463, 1447), "21 SCLK", (2305, 1450), YEL, "lm"),
    ((2463, 1462), "22 SDIN", (2305, 1495), YEL, "lm"),
], "U201 TAS5710 amp  (dot = pin 1, top row right to left, then down the left side)",
   "images/annotated/amp-u201-pins.jpg")

# U209 PCM1808: text reads bottom-to-top, pin 1 bottom of right side. Right 1-7 B->T, left 8-14 T->B.
closeup("images/mainboard-back-01.jpg", (560, 980, 1080, 1220), 3, [
    ((915, 1156), "1 VREF (pin 1)", (980, 1190), WHT),
    ((915, 1103), "4 VDD 3.3 V", (980, 1110), WHT),
    ((915, 1085), "5 DGND", (980, 1080), WHT),
    ((915, 1066), "6 SCKI (master clock in)", (980, 1045), RED),
    ((915, 1049), "7 LRCK (word clock)", (980, 1005), CYA),
    ((705, 1046), "8 BCK (bit clock)", (640, 1005), CYA),
    ((705, 1083), "10 MD0 (mode)", (640, 1060), YEL),
    ((705, 1101), "11 MD1 (mode)", (640, 1100), YEL),
    ((705, 1119), "12 FMT (format)", (640, 1140), YEL),
], "U209 PCM1808 AUX converter  (pin 1 = bottom of right side; out of focus in this photo)",
   "images/annotated/adc-u209-pins.jpg")
print("written")
