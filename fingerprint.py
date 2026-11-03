#!/usr/bin/env python3
"""Per-function fingerprints from the Ghidra function table + raw binary.

For every function: the strings it takes the address of (ADR/ADR.W), the
peripheral bases and RAM globals in its literal pools, and its callers/callees.
Lets most of the unnamed FUN_ entries be identified without a decompiler.
Writes firmware/ghidra/fingerprints.tsv and prints a readable summary.
"""
import struct, re, collections
d = open("firmware/lm3s800-flash.bin","rb").read()

PERIPH = {0x40004000:"PA",0x40005000:"PB",0x40006000:"PC",0x40007000:"PD",0x40024000:"PE",
          0x40025000:"PF",0x40026000:"PG",0x40008000:"SSI0",0x40020000:"I2C0",0x40021000:"I2C1",
          0x4000C000:"UART0",0x4000D000:"UART1",0x40030000:"TMR0",0x40031000:"TMR1",
          0x40032000:"TMR2",0x400FE000:"SYSCTL",0xE000E000:"SCS",0xE000ED08:"VTOR",0xE000E010:"SYSTICK"}
KNOWN = {0x2000005a:"vol_u16",0x2000005c:"vol_idx",0x2000005d:"SYS_READY",0x2000005f:"source",
         0x20000060:"dsp_boot_skip",0x2000008e:"DSP_ERR",0x2000015c:"bco_state",0x200000e6:"vol_per_src",
         0x200000e8:"bco_started",0x200000f0:"ms_tick",0x20000324:"spi_rx",0x20000424:"uart_rx",
         0x2000015d:"uart_idx",0x2000015f:"uart_flag",0x20000091:"edge_flag",0x20000092:"var92",
         0x20000061:"var61",0x20000068:"timer68",0x20000108:"bco_ts",0x2000010c:"bco_lowflag",
         0x20000110:"var110",0x200000cc:"mod_regs",0x20000160:"mod_status",0x20000456:"var456"}

funcs = []
for line in open("firmware/ghidra/functions.tsv").read().splitlines()[1:]:
    a, sz, nm, callers, callees = (line.split("\t") + ["",""])[:5]
    funcs.append((int(a,16), int(sz), nm, callers, callees))
funcs.sort()

def cstr(addr, maxlen=48):
    s = b""
    for b in d[addr:addr+maxlen]:
        if 32 <= b < 127: s += bytes([b])
        else: break
    return s.decode()

def fingerprint(start, size):
    strings, periph, globs = [], set(), collections.Counter()
    end = min(len(d), start+size)
    pc = start
    while pc < end - 1:
        h = struct.unpack_from("<H", d, pc)[0]
        # ADR T1
        if (h & 0xF800) == 0xA000:
            t = ((pc+4) & ~3) + (h & 0xFF)*4
            s = cstr(t)
            if len(s) >= 3: strings.append(s.strip())
        # ADR.W / SUBW
        if pc+4 <= end and (h & 0xFBFF) in (0xF20F, 0xF2AF):
            hw2 = struct.unpack_from("<H", d, pc+2)[0]
            imm = (((h>>10)&1)<<11) | (((hw2>>12)&7)<<8) | (hw2 & 0xFF)
            base = (pc+4) & ~3
            t = base+imm if (h & 0xFBFF) == 0xF20F else base-imm
            s = cstr(t)
            if len(s) >= 3: strings.append(s.strip())
        # LDR literal
        if (h & 0xF800) == 0x4800:
            pool = ((pc+4) & ~3) + (h & 0xFF)*4
            if pool+4 <= len(d):
                v = struct.unpack_from("<I", d, pool)[0]
                if v in PERIPH: periph.add(PERIPH[v])
                elif (v & 0xFFFFF000) == 0x400FE000: periph.add("SYSCTL+")
                elif 0x40000000 <= v < 0x40100000: periph.add(f"P{v:08x}")
                elif 0x20000000 <= v < 0x20002000: globs[KNOWN.get(v, f"{v&0xffff:04x}")] += 1
        pc += 2
    return strings, periph, globs

rows = []
with open("firmware/ghidra/fingerprints.tsv","w") as out:
    out.write("address\tsize\tname\tstrings\tperipherals\tglobals\tcallers\tcallees\n")
    for a, sz, nm, callers, callees in funcs:
        strs, per, gl = fingerprint(a, sz)
        strs = list(dict.fromkeys(strs))
        out.write(f"0x{a:05x}\t{sz}\t{nm}\t{' | '.join(strs)}\t{','.join(sorted(per))}\t"
                  f"{','.join(f'{k}' for k,_ in gl.most_common())}\t{callers}\t{callees}\n")
        rows.append((a, sz, nm, strs, per, gl))

# readable summary of UNNAMED functions that have any fingerprint at all
print("unnamed functions with identifying strings or peripheral access:\n")
for a, sz, nm, strs, per, gl in rows:
    if not nm.startswith("FUN_"): continue
    if not strs and not per: continue
    line = f"0x{a:05x} {sz:5d}  "
    if per: line += "[" + ",".join(sorted(per)) + "] "
    if strs: line += " | ".join(s[:34] for s in strs[:4])
    print(line)
