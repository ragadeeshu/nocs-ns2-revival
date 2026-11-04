#!/usr/bin/env python3
"""Print audit cards for an address range, minus local-variable declarations."""
import re, sys
lo, hi = int(sys.argv[1], 16), int(sys.argv[2], 16)
maxl = int(sys.argv[3]) if len(sys.argv) > 3 else 10**9
txt = open("/Users/tassemark/git/nocs/firmware/ghidra/audit-cards.txt").read()
decl = re.compile(r'^\s+(undefined[0-9]*|uint|int|char|byte|bool|ushort|short|code|dword|longlong|ulonglong|float|double)\s*\**\s*[A-Za-z_0-9]+(\s*\[[0-9]+\])?;\s*$')
for c in re.split(r'(?m)^(?=#### CARD )', txt):
    m = re.match(r'#### CARD (\S+) @0x([0-9a-f]+)', c)
    if not m or not (lo <= int(m.group(2), 16) < hi): continue
    ls = [l for l in c.splitlines() if l.strip() and not decl.match(l) and 'WARNING: Globals' not in l]
    print("\n".join(l[:160] for l in ls[:maxl]))
    if len(ls) > maxl: print(f"   ... ({len(ls)-maxl} more lines)")
    print()
