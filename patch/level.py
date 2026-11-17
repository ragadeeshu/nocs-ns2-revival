#!/usr/bin/env python3
"""Set the speaker's DSP volume step live over JTAG, for choosing a level by ear.

The patched firmware's DSP watchdog rewrites the volume from the current step
(g_volume_index, one byte at 0x2000005c) every 200 ms, so changing that byte changes
the level within 200 ms while everything keeps running. RAM only: the next input
switch, standby or power cycle restores the stored level.

usage: level.py STEP     (0-63; 24 = the stock default, see the table printed below)
       level.py          (print the step-to-dB table and the current step)
"""
import math, os, re, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PI, OCD_CFG = "deeshu@pi.local", "~/openocd-pi-lm3s800.cfg"
VOLUME_INDEX = 0x2000005c   # byte; 0x2000005d next to it is g_sys_ready, so byte writes only

def table():
    b = open(os.path.join(ROOT, "firmware/lm3s800-flash.bin"), "rb").read()
    g = [struct.unpack_from("<I", b, 0xcce0 + 4 * i)[0] for i in range(64)]
    return [None if v == 0 else 20 * math.log10(v / g[24]) for v in g]

def ocd(tcl):
    p = subprocess.run(["ssh", "-o", "BatchMode=yes", PI,
                        f"openocd -f {OCD_CFG} -c init -c '{tcl}' -c shutdown 2>&1"],
                       capture_output=True, text=True, timeout=60)
    return p.stdout

def main():
    db = table()
    if len(sys.argv) < 2:
        print("step: dB relative to the stock 24")
        print("  ".join(f"{i}:{db[i]:+.1f}" for i in range(4, 33)))
        out = ocd(f"echo [format STEP=%d [expr {{[lindex [read_memory {VOLUME_INDEX:#x} 8 1] 0]}}]]")
        m = re.search(r"STEP=(\d+)", out)
        print("current step:", m.group(1) if m else "unknown\n" + out[-400:])
        return
    step = int(sys.argv[1])
    assert 1 <= step <= 63, "step must be 1-63"
    out = ocd(f"write_memory {VOLUME_INDEX:#x} 8 {step}; "
              f"echo [format STEP=%d [expr {{[lindex [read_memory {VOLUME_INDEX:#x} 8 1] 0]}}]]")
    m = re.search(r"STEP=(\d+)", out)
    print(f"step {m.group(1) if m else '?'} ({db[step]:+.1f} dB vs the stock 24)" if m else out[-400:])

if __name__ == "__main__":
    main()
