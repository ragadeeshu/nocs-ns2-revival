#!/usr/bin/env python3
"""Measure the Atom Lite's crystal against the Mac's NTP-disciplined clock, then trim the APLL.

The Atom answers 't' with its microsecond timer, which runs from the same crystal as the APLL.
Each exchange gives (mac send, mac receive, atom time). Only the fastest round trips are kept,
and a straight-line fit of atom time against the Mac midpoint gives the crystal's rate error.
usage: calibrate.py MINUTES [--trim]"""
import serial, sys, time, statistics
port = "/dev/cu.usbserial-7D5EC26453"
minutes = float(sys.argv[1]) if len(sys.argv) > 1 else 5
s = serial.Serial(); s.port, s.baudrate, s.timeout = port, 115200, 1
s.dtr = False; s.rts = False; s.open(); time.sleep(0.3); s.reset_input_buffer()
pts = []
t_end = time.time() + minutes * 60
while time.time() < t_end:
    s.reset_input_buffer()
    t0 = time.time(); s.write(b"t"); line = s.readline(); t1 = time.time()
    if line.startswith(b"T "):
        pts.append((t1 - t0, (t0 + t1) / 2, int(line.split()[1]) / 1e6))
    time.sleep(0.2)
rtts = sorted(p[0] for p in pts)
cut = rtts[len(rtts) // 5]                      # keep the fastest 20 %
good = [p for p in pts if p[0] <= cut]
xs = [p[1] - good[0][1] for p in good]; ys = [p[2] - good[0][2] for p in good]
mx, my = statistics.fmean(xs), statistics.fmean(ys)
slope = sum((x - mx) * (y - my) for x, y in zip(xs, ys)) / sum((x - mx) ** 2 for x in xs)
resid = [y - (my + slope * (x - mx)) for x, y in zip(xs, ys)]
se = (statistics.pstdev(resid) / (len(xs) ** 0.5)) / (statistics.pstdev(xs) or 1)
ppm = (slope - 1) * 1e6
print(f"{len(pts)} exchanges, kept {len(good)} with round trip <= {cut*1e3:.2f} ms over {xs[-1]:.0f} s")
print(f"Atom crystal vs Mac clock: {ppm:+.2f} ppm (fit uncertainty +-{se*1e6:.2f} ppm)")
# APLL trim: f = 10 MHz * (9 + sdm1/256 + sdm0/65536) at sdm2=5, o_div=0; target 90.3168 MHz real
target = 90316800.0
need = target / (1 + ppm / 1e6)                 # nominal value that yields the target on this crystal
frac = need / 10e6 - 9
sdm1 = int(frac * 256); sdm0 = round((frac - sdm1 / 256) * 65536)
if sdm0 > 255: sdm1 += 1; sdm0 -= 256
nominal = 10e6 * (9 + sdm1 / 256 + sdm0 / 65536)
real = nominal * (1 + ppm / 1e6)
print(f"trim: sdm1={sdm1} sdm0={sdm0} -> real MCLK {real/8:.3f} Hz ({(real/target-1)*1e6:+.2f} ppm from 11289600 Hz)")
old_real = 10e6 * (9 + 8 / 256 + 28 / 65536) * (1 + ppm / 1e6)
print(f"before trim (sdm1=8 sdm0=28): real MCLK {old_real/8:.3f} Hz ({(old_real/target-1)*1e6:+.2f} ppm)")
if "--trim" in sys.argv:
    s.write(f"S{sdm0},{sdm1}\n".encode()); time.sleep(0.5); print(s.read(400).decode(errors="replace").strip())
