#!/usr/bin/env python3
"""Run the firmware patch from RAM, without writing flash.

Resets the LM3S800 so the stock firmware boots normally, waits until it is in its main loop,
halts it in thread mode, loads build/nocs-ram.bin at 0x20000c00 and continues in
nocs_test_main: main's loop with the four replacements. A power cycle restores the stock
behaviour. Run patch/build.py first.

usage: ramtest.py            (then watch the speaker's UART log and its LED)
"""
import os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
PI, PI_DIR, OCD_CFG = "deeshu@pi.local", "nocs-patch", "~/openocd-pi-lm3s800.cfg"

def main():
    syms = dict(re.findall(r"(\w+) ram=(0x[0-9a-f]+)", open(os.path.join(HERE, "build/symbols.txt")).read()))
    entry = int(syms["nocs_test_main"], 16) | 1
    tcl = f"""
init
proc regval {{name}} {{ regexp {{0x[0-9a-fA-F]+}} [reg $name] v; return [expr {{$v}}] }}
proc thread_halt {{}} {{
    for {{set i 0}} {{$i < 50}} {{incr i}} {{
        halt
        if {{([regval xpsr] & 0x1ff) == 0}} {{ return 1 }}
        resume; sleep 15
    }}
    return 0
}}
reset run
sleep 4000
if {{![thread_halt]}} {{ echo "ERR could not halt in thread mode"; resume; shutdown }}
echo [format "STOCK pc=0x%08x" [regval pc]]
load_image nocs-ram.bin 0x20000c00 bin
verify_image nocs-ram.bin 0x20000c00 bin
reg sp 0x200009c8
reg pc {entry:#x}
resume
echo "RAMTEST running nocs_test_main"
shutdown
"""
    with tempfile.TemporaryDirectory() as td:
        open(f"{td}/run.tcl", "w").write(tcl)
        files = [f"{td}/run.tcl", os.path.join(HERE, "build/nocs-ram.bin")]
        subprocess.run(["ssh", "-o", "BatchMode=yes", PI, f"mkdir -p {PI_DIR}"], check=True)
        subprocess.run(["scp", "-q", "-o", "BatchMode=yes", *files, f"{PI}:{PI_DIR}/"], check=True)
    p = subprocess.run(["ssh", "-o", "BatchMode=yes", PI, f"cd {PI_DIR} && openocd -f {OCD_CFG} -f run.tcl 2>&1"],
                       capture_output=True, text=True, timeout=120)
    for l in p.stdout.splitlines():
        if re.search(r"STOCK|RAMTEST|ERR|verified|Error|differ", l): print("   ", l)

if __name__ == "__main__":
    main()
