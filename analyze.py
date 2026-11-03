#!/usr/bin/env python3
"""Find and disassemble the code that references a given string in the LM3S800 dump.

Thumb code reaches constants through PC-relative literal pools, so to find who prints
"Switch to MP3" we look for a 32-bit word equal to that string's address, then find the
LDR instruction that loads it.

Usage:
  ./analyze.py --list
  ./analyze.py "Switch to"
  ./analyze.py "GetBCHost_NIRQPin" --context 60
"""
import argparse, struct, sys
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_MODE_LITTLE_ENDIAN

FW = "firmware/lm3s800-flash.bin"
BASE = 0x00000000


def load():
    return open(FW, "rb").read()


def find_strings(d, minlen=4):
    out, cur, start = [], b"", 0
    for i, b in enumerate(d):
        if 32 <= b < 127:
            if not cur:
                start = i
            cur += bytes([b])
        else:
            if len(cur) >= minlen:
                out.append((start, cur.decode()))
            cur = b""
    if len(cur) >= minlen:
        out.append((start, cur.decode()))
    return out


def literal_refs(d, addr):
    """Addresses of 4-byte words equal to `addr` (candidate literal pool entries)."""
    needle = struct.pack("<I", addr)
    hits = []
    for off in range(0, len(d) - 3, 4):
        if d[off:off+4] == needle:
            hits.append(off)
    return hits


def adr_sites(d, target, back=1100):
    """Thumb ADR instructions (ADD Rd, PC, #imm) whose result is `target`.

    This firmware takes string addresses with ADR, not via literal pools, so the
    address never appears as a 32-bit word anywhere -- hence nothing to grep for.
    ADR can only reach 4-byte-aligned targets, forward, within ~1KB.
    """
    sites = []
    if target & 3:
        return sites
    start = max(0, target - back)
    for pc in range(start, target, 2):
        half = struct.unpack_from("<H", d, pc)[0]
        # T1: ADD Rd, PC, #imm8*4   -> 1010 0ddd iiiiiiii
        if (half & 0xF800) == 0xA000:
            if ((pc + 4) & ~3) + (half & 0xFF) * 4 == target:
                sites.append((pc, "ADR"))
        # T3: ADDW Rd, PC, #imm12 / SUBW
        if pc + 4 <= len(d) and (half & 0xFBFF) in (0xF20F, 0xF2AF):
            hw2 = struct.unpack_from("<H", d, pc + 2)[0]
            i = (half >> 10) & 1
            imm12 = (i << 11) | (((hw2 >> 12) & 7) << 8) | (hw2 & 0xFF)
            base = (pc + 4) & ~3
            tgt = base + imm12 if (half & 0xFBFF) == 0xF20F else base - imm12
            if tgt == target:
                sites.append((pc, "ADR.W"))
    return sites


def ldr_sites(d, pool_addr, back=1200):
    """Thumb LDR-literal instructions whose target is pool_addr."""
    sites = []
    start = max(0, pool_addr - back)
    for pc in range(start, pool_addr, 2):
        half = struct.unpack_from("<H", d, pc)[0]
        # T1: LDR Rt, [PC, #imm8*4]  -> 0100 1ttt iiiiiiii
        if (half & 0xF800) == 0x4800:
            imm8 = half & 0xFF
            tgt = ((pc + 4) & ~3) + imm8 * 4
            if tgt == pool_addr:
                sites.append((pc, "LDR.N"))
        # T2: LDR.W Rt, [PC, #+/-imm12]
        if (half & 0xFF7F) == 0xF85F and pc + 4 <= len(d):
            hw2 = struct.unpack_from("<H", d, pc + 2)[0]
            imm12 = hw2 & 0xFFF
            add = (half >> 7) & 1
            tgt = ((pc + 4) & ~3) + (imm12 if add else -imm12)
            if tgt == pool_addr:
                sites.append((pc, "LDR.W"))
    return sites


# Stellaris peripheral bases worth naming when they turn up in literal pools.
PERIPH = {
    0x40004000: "GPIO_PORTA", 0x40005000: "GPIO_PORTB", 0x40006000: "GPIO_PORTC",
    0x40007000: "GPIO_PORTD", 0x40024000: "GPIO_PORTE", 0x40025000: "GPIO_PORTF",
    0x40026000: "GPIO_PORTG", 0x40008000: "SSI0", 0x40020000: "I2C0",
    0x40021000: "I2C1", 0x4000C000: "UART0", 0x4000D000: "UART1",
    0x40030000: "TIMER0", 0x40031000: "TIMER1", 0x400FE000: "SYSCTL",
    0xE000ED08: "SCB_VTOR",
}


def annotate(d, ins):
    """Resolve PC-relative loads and ADRs so the listing reads directly."""
    import re as _re
    m = _re.search(r"\[pc, #(?:0x)?([0-9a-fA-F]+)\]", ins.op_str)
    if m and ins.mnemonic.startswith("ldr"):
        off = int(m.group(1), 16) if m.group(1).lower().startswith(("0x",)) or \
              any(c in "abcdefABCDEF" for c in m.group(1)) else int(m.group(1))
        try:
            off = int(m.group(1), 16)
        except ValueError:
            pass
        pool = ((ins.address + 4) & ~3) + off
        if pool + 4 <= len(d):
            val = struct.unpack_from("<I", d, pool)[0]
            name = PERIPH.get(val)
            extra = f"  ; [0x{pool:05x}] = 0x{val:08x}"
            if name:
                extra += f" ({name})"
            return extra
    if ins.mnemonic == "adr":
        m2 = _re.search(r"#(?:0x)?([0-9a-fA-F]+)", ins.op_str)
        if m2:
            tgt = ((ins.address + 4) & ~3) + int(m2.group(1), 16)
            raw = d[tgt:tgt+60]
            txt = b""
            for b in raw:
                if 32 <= b < 127:
                    txt += bytes([b])
                else:
                    break
            if len(txt) >= 3:
                return f'  ; -> 0x{tgt:05x} "{txt.decode()}"'
    return ""


def disasm(d, addr, count, highlight=()):
    md = Cs(CS_ARCH_ARM, CS_MODE_THUMB | CS_MODE_LITTLE_ENDIAN)
    md.detail = False
    end = min(len(d), addr + count * 4)
    for ins in md.disasm(d[addr:end], BASE + addr):
        mark = ">>" if ins.address in highlight else "  "
        print(f"  {mark} {ins.address:08x}  {ins.mnemonic:<8} {ins.op_str}"
              f"{annotate(d, ins)}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("needle", nargs="?", help="substring to locate")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--context", type=int, default=40, help="instructions to show")
    ap.add_argument("--before", type=int, default=24, help="instructions before the LDR")
    a = ap.parse_args()
    d = load()
    strs = find_strings(d)

    if a.list or not a.needle:
        for off, s in strs:
            if len(s) >= 6:
                print(f"0x{off:05x}  {s}")
        return

    matches = [(off, s) for off, s in strs if a.needle in s]
    if not matches:
        print(f"no string containing {a.needle!r}")
        return

    for off, s in matches:
        # the run may include leading padding; point at the needle itself
        addr = off + s.index(a.needle) if a.needle in s else off
        print(f"\n{'='*72}\nstring @ 0x{off:05x}: {s!r}")
        found = False
        for probe in sorted({off, addr}):
            for site, kind in adr_sites(d, probe):
                found = True
                print(f"\n    -- {kind} at 0x{site:05x} takes its address; code around it:")
                start = max(0, site - a.before * 2)
                disasm(d, start, a.context, highlight={BASE + site})
            for p in literal_refs(d, probe):
                for site, kind in ldr_sites(d, p):
                    found = True
                    print(f"\n    -- {kind} at 0x{site:05x} via pool 0x{p:05x}:")
                    start = max(0, site - a.before * 2)
                    disasm(d, start, a.context, highlight={BASE + site})
        if not found:
            print("    (no ADR or LDR reference found)")


if __name__ == "__main__":
    main()
