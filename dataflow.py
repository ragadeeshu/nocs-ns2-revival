#!/usr/bin/env python3
"""Mechanical checks over the decompiled cards:
 1. C-runtime isolation: rt_* / vprintf functions touch no peripheral and no app global.
 2. Data flow: per key global, which functions WRITE and which only READ it.
 3. Pin matrix: every GPIOPinWrite/Read/Type* call, plus direct pad-register writes.
"""
import re, collections
txt = open("firmware/ghidra/audit-cards.txt").read()
cards = {}
for c in re.split(r'(?m)^(?=#### CARD )', txt):
    m = re.match(r'#### CARD (\S+) @0x([0-9a-f]+)', c)
    if m: cards[m.group(1)] = c

# 1. runtime isolation ------------------------------------------------------
print("== 1. C-runtime isolation ==")
bad = []
for n, c in cards.items():
    if not (n.startswith("rt_") or n == "vprintf_core"): continue
    consts = re.findall(r'const \[0x[0-9a-f]+\] 0x([0-9a-f]{8})', c)
    for v in consts:
        v = int(v, 16)
        if 0x40000000 <= v < 0x40100000 or 0xe000e000 <= v < 0xe000f000:
            bad.append((n, hex(v), "peripheral"))
        if 0x20000000 <= v < 0x20000560:   # app globals live below the C library's libspace
            bad.append((n, hex(v), "app global"))
print("  violations:", bad if bad else "none -- runtime code touches only its own libspace/locale data")

# 2. data flow --------------------------------------------------------------
print("\n== 2. writers / readers of key globals ==")
keys = ["g_sys_ready","g_bco_state","g_source_index","g_dsp_boot_skip","g_dsp_error_latched",
        "g_powered_on","g_pending_key","g_led_state","g_airplay_playing","g_muted"]
for g in keys:
    w, r = set(), set()
    for n, c in cards.items():
        for line in c.splitlines():
            if f"PTR_{g}_" not in line: continue
            if re.search(rf"\*?\(?[^=]*PTR_{g}_[0-9a-f]+[^=]*\)?\s*(\[[^\]]*\])?\s*=(?!=)", line) and \
               re.match(rf"\s*\*?\(?(undefined[0-9]* \*)?\)?PTR_{g}_", line.strip()) :
                w.add(n)
            else:
                r.add(n)
    print(f"  {g:<21} WRITE: {', '.join(sorted(w)) or '-'}")
    print(f"  {'':<21} read : {', '.join(sorted(r - w)) or '-'}")

# 3. pin matrix -------------------------------------------------------------
print("\n== 3. pin usage matrix ==")
PORT = {"PORTA":"A","PORTB":"B","PORTC":"C","PORTD":"D","PORTE":"E"}
use = collections.defaultdict(lambda: collections.defaultdict(set))
call = re.compile(r'(GPIOPinWrite|GPIOPinRead|GPIOPinTypeGPIOOutput|GPIOPinTypeGPIOInput|GPIOPinTypeSSI|GPIOPinTypeUART|GPIOPinIntEnable|GPIOIntTypeSet)\(\s*&?(?:PTR_)?GPIO_(PORT[A-E])(?:_[0-9a-f]+)?\s*,\s*(0x[0-9a-f]+|\d+)\s*(?:,\s*([^)]+))?\)')
for n, c in cards.items():
    for m in call.finditer(c):
        fn, port, mask, val = m.groups()
        mask = int(mask, 0)
        op = {"GPIOPinWrite": "W" + ("0" if (val and val.strip() in ("0",)) else "1"),
              "GPIOPinRead":"R","GPIOPinTypeGPIOOutput":"out","GPIOPinTypeGPIOInput":"in",
              "GPIOPinTypeSSI":"ssi","GPIOPinTypeUART":"uart","GPIOPinIntEnable":"int",
              "GPIOIntTypeSet":"inttype"}[fn]
        for b in range(8):
            if mask & (1 << b): use[f"P{PORT[port]}{b}"][op].add(n)
for pin in sorted(use, key=lambda p:(p[1], int(p[2]))):
    ops = use[pin]
    summary = "  ".join(f"{op}[{len(fs)}]" for op, fs in sorted(ops.items()))
    print(f"  {pin}: {summary}")
    for op in ("out","in","W0","W1","R"):
        if op in ops and len(ops[op]) <= 6: print(f"        {op:<3} {', '.join(sorted(ops[op]))}")
