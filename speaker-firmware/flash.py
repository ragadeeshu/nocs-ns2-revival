#!/usr/bin/env python3
"""Write the firmware patch to the LM3S800's flash over JTAG, or restore the original.

  flash.py write      write the three changed 1 KB pages from build/patched-flash.bin
  flash.py restore    write the same three pages from backup/lm3s800-flash.bin
  flash.py verify     compare the three pages on the chip with both images (no writes, no reset)

Only the pages that differ (0x9400, 0xd400, 0xd800) are erased and written. The bootloader,
the rest of the application, the DSP image and the settings page (0xfc00) are not touched.
Each write is verified by reading back. Run patch/build.py first.
"""
import os, re, sys
import pi

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
ORIG = pi.BACKUP
PATCHED = os.path.join(HERE, "build/patched-flash.bin")
PAGE = 1024

def changed_pages():
    a, b = open(ORIG, "rb").read(), open(PATCHED, "rb").read()
    return sorted({i // PAGE * PAGE for i in range(len(a)) if a[i] != b[i]})

def run_ocd(tcl, files):
    return pi.openocd(tcl, files)

def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else ""
    if mode not in ("write", "restore", "verify"):
        print(__doc__); return
    pages = changed_pages()
    assert pages == [0x9400, 0xd400, 0xd800], f"unexpected page set {pages}"
    src = open(PATCHED if mode == "write" else ORIG, "rb").read()
    orig, patched = open(ORIG, "rb").read(), open(PATCHED, "rb").read()
    files, tcl = {}, ["init"] + (["reset halt"] if mode != "verify" else [])
    for p in pages:
        files[f"orig_{p:04x}.bin"] = orig[p:p + PAGE]
        files[f"patched_{p:04x}.bin"] = patched[p:p + PAGE]
    if mode in ("write", "restore"):
        which = "patched" if mode == "write" else "orig"
        tcl += ['halt',
                'if {[lm3s.cpu curstate] ne "halted"} { echo "RESULT ABORT: CPU not halted, nothing written"; shutdown }']
        # New-code pages first, main's page (the redirected calls) last: if anything fails
        # before the last page, the stock code still runs and never reaches the new pages.
        order = sorted(pages, key=lambda p: p == 0x9400) if mode == "write" else sorted(pages, key=lambda p: p != 0x9400)
        for p in order:
            tcl += [f"flash write_image erase {which}_{p:04x}.bin {p:#x} bin",
                    f'if {{[catch {{verify_image {which}_{p:04x}.bin {p:#x} bin}}]}} {{ echo "RESULT {p:#06x} VERIFY FAILED, stopping"; shutdown }} else {{ echo "RESULT {p:#06x} written and verified ({which})" }}']
    else:
        for p in pages:
            for which in ("orig", "patched"):
                tcl += [f'if {{[catch {{verify_image {which}_{p:04x}.bin {p:#x} bin}}]}} {{}} else {{ echo "RESULT {p:#06x} matches {which}" }}']
    tcl += (["reset run"] if mode != "verify" else []) + ["shutdown"]
    out = run_ocd("\n".join(tcl), files)
    for l in out.splitlines():
        if re.search(r"RESULT|Error|wrote|failed", l): print("   ", l)

if __name__ == "__main__":
    main()
