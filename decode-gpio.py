#!/usr/bin/env python3
"""Decode raw `mdw` output from read-gpio.sh into readable Port C state."""
import re, sys

BITS = {7: "PC7", 6: "PC6", 5: "PC5/NIRQ", 4: "PC4",
        3: "PC3/TDO", 2: "PC2/TDI", 1: "PC1/TMS", 0: "PC0/TCK"}

samples = []
for line in sys.stdin:
    line = line.rstrip()
    if ("setlocale" in line or line.strip().startswith("http")
            or line.startswith(("Info ", "Warn ", "Open On-Chip", "Licensed", "For bug"))):
        continue
    m = re.match(r"0x400063fc:\s*([0-9a-f]+)", line)
    if m:
        v = int(m.group(1), 16)
        state = "HIGH" if v & 0x20 else "LOW"
        samples.append(state)
        print(f"  DATA=0x{v:02x}  0b{v:08b}   PC5={state}")
    else:
        print(line)

if samples:
    hi = samples.count("HIGH")
    print(f"\n  {len(samples)} samples: PC5 HIGH {hi}, LOW {len(samples)-hi}")
    if hi == len(samples):
        print("  -> PC5 constantly HIGH: BCO_Init's wait would be satisfied.")
    elif hi == 0:
        print("  -> PC5 constantly LOW: module asserting or line stuck low.")
    else:
        print("  -> PC5 TOGGLING: the module is alive and talking.")
