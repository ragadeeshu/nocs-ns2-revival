#!/usr/bin/env python3
"""DSP clock lab: software-only tests of the CS48520 clocking over JTAG (no scope).

Runs a tiny call-table executor in spare MCU RAM (0x20000c00-0x20001fff, above the
firmware's stack top 0x200009c8) that calls the firmware's own DSP functions. Each
run hardware-resets and fully re-boots the DSP. The TAS5710 amp is the clock
detector: its sticky error register 0x02 (MCLK / PLL-lock / SCLK / LRCLK errors)
is cleared and re-read over a JTAG bit-banged I2C on PB2 (SCL) / PB3 (SDA). The amp
takes its master clock from the same line as DSP pin 25 (bench, 2026-11-05).

RAM and register writes only; no flash access. A power cycle undoes everything.
Requires the Wi-Fi module UNPLUGGED (nothing else may drive the clock lines).

Modes:
  ping                 JTAG sanity: halt in thread mode, show PC and a few globals
  baseline             boot DSP (factory config), read back DAO registers, amp status
  stall                boot DSP, then write it every 600 ms for 12 s; log BSY/IRQ
  readmsg              read a pending DSP message (after 'stall' if IRQ was low)
  scan REG [BITS]      for each bit: boot with extra 'OR REG,1<<bit', check amp status
                       (REG hex, e.g. 1c; BITS like 0-31 or 12,14,15; default 0-31)
  try REG VALUE        one boot with extra 'OR REG,VALUE', amp status + stall profile
  play aux|sd [VOL]    first sound: state 7's audio steps (dsp_boot, input route, volume,
                       amp unmute), then the CPU stays parked so the stock firmware never
                       polls the absent module. VOL = firmware volume index, default 20
  route aux|sd         switch the DSP input without re-booting it
  vol N                firmware volume index (0 = silent; the firmware clamps restored values to 19-32)
  mute                 amp master volume to mute (the firmware's own mute)
"""
import struct, subprocess, sys, os, re, tempfile
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB

PI = "deeshu@pi.local"
PI_DIR = "dsplab"
OCD_CFG = "~/openocd-pi-lm3s800.cfg"

# ---- firmware functions (Thumb addresses, see firmware/ghidra/functions.tsv) ----
F = dict(dsp_boot=0x36a8, dsp_reset_pulse=0x3588, dsp_send_cmd5=0x35bc, dsp_read_status_cmp=0x37dc,
         dsp_upload=0x3500, dsp_write_cmd=0x362c, dsp_wait_handshake=0x388c,
         amp_init=0x2cec, delay_ms=0x3964, GPIOPinWrite=0x4dd0, GPIOPinRead=0x4c88,
         ssi_read_byte=0x4e24, ssi_write_byte=0x4e32,
         amp_set_unmuted=0x2c9c, set_master_volume=0x8bc4)
PORTA, PORTB, PORTC, PORTD = 0x40004000, 0x40005000, 0x40006000, 0x40007000
ULD1, ULD1_LEN, ULD2, ULD2_LEN = 0x9730, 0x928, 0xa058, 0x2590
HWCFG, HWCFG_LEN, FWCFG, FWCFG_LEN, KICK, KICK_LEN = 0xcc40, 0x98, 0xc5e8, 0x658, 0xccd8, 8
AUX_ROUTE = 0xce1c
SD_ROUTE = 0xce0c                     # module input: pad BR_SD, DSP pin 10 (dsp_boot uses it when source != 0)
ROUTES = {"aux": AUX_ROUTE, "sd": SD_ROUTE}
VOL_ADDR = 0xcde4                     # DSP address word used by the firmware's volume check

# ---- RAM layout ----
ROUTINE, DATA, RESULTS, TABLE, TABLE_END = 0x20000c00, 0x20000c40, 0x20000d00, 0x20001000, 0x20002000
EXTRA = DATA            # 8 bytes: extra hardware-config message (big-endian words)
VAL0 = DATA + 0x08      # 4 bytes: 0x00000000
REQ = DATA + 0x10       # read-request words, 4 bytes each

def routine():
    """Thumb-1 executor: for each table entry {r0,r1,r2,r3,func|1}: call, store r0."""
    hw = [0xB5F8,          # push {r3-r7, lr}
          0x4C05,          # ldr r4, [pc, #20]  -> TABLE
          0x4D05,          # ldr r5, [pc, #20]  -> RESULTS
          0xCC40,          # ldmia r4!, {r6}    (count)
          0x2E00,          # loop: cmp r6, #0
          0xD004,          # beq done
          0xCC8F,          # ldmia r4!, {r0-r3, r7}
          0x47B8,          # blx r7
          0xC501,          # stmia r5!, {r0}
          0x3E01,          # subs r6, #1
          0xE7F8,          # b loop
          0xBDF8]          # done: pop {r3-r7, pc}
    code = b"".join(struct.pack("<H", h) for h in hw)
    code += struct.pack("<II", TABLE, RESULTS)
    assert len(code) == 0x20
    return code

def check_routine():
    md = Cs(CS_ARCH_ARM, CS_MODE_THUMB)
    return "\n".join(f"  {i.address:08x}: {i.mnemonic} {i.op_str}"
                     for i in md.disasm(routine()[:0x18], ROUTINE))

def call(fn, *args):
    a = list(args) + [0] * (4 - len(args))
    return (a[0], a[1], a[2], a[3], F[fn] | 1)

def table_bin(calls):
    assert TABLE + 4 + 20 * len(calls) <= TABLE_END, f"table too long: {len(calls)} calls"
    return struct.pack("<I", len(calls)) + b"".join(struct.pack("<5I", *c) for c in calls)

def data_bin(extra_reg=0x1c, extra_val=0, regs=()):
    # extra message: OR (0x8140) register with value; value 0 = harmless no-op
    b = struct.pack(">II", 0x81400000 | extra_reg, extra_val) + b"\0" * 8
    for r in regs: b += struct.pack(">I", 0x81C00000 | r)       # OS read request (AN298)
    return b

SAMPLE = (PORTD, 0x0C, 0, 0, F["GPIOPinRead"] | 1)   # bit3 = SCP_BSY, bit2 = SCP_IRQ (both active low)

def lines(v):
    return ("BSY-low " if not v & 8 else "BSY-high") + (" IRQ-low" if not v & 4 else " IRQ-high")

def boot_calls():
    """Full DSP boot as dsp_boot does it, plus one extra hardware-config message."""
    return [call("GPIOPinWrite", PORTB, 1, 0),            # amp held in reset during boot
            call("dsp_reset_pulse"),
            call("dsp_send_cmd5", 0x80), call("dsp_read_status_cmp", 0, 0, 0, 1),
            call("dsp_upload", ULD1, ULD1_LEN), call("dsp_read_status_cmp", 0, 0, 0, 2),
            call("dsp_send_cmd5", 0x80), call("dsp_read_status_cmp", 0, 0, 0, 1),
            call("dsp_upload", ULD2, ULD2_LEN), call("dsp_read_status_cmp", 0, 0, 0, 2),
            call("dsp_send_cmd5", 0x40), call("dsp_read_status_cmp", 0, 0, 0, 4),
            call("dsp_upload", HWCFG, HWCFG_LEN), SAMPLE,
            call("dsp_upload", EXTRA, 8), SAMPLE,         # <- the extra / candidate message
            call("dsp_upload", FWCFG, FWCFG_LEN), SAMPLE,
            call("dsp_upload", KICK, KICK_LEN), SAMPLE,
            call("delay_ms", 300), SAMPLE,
            call("dsp_upload", AUX_ROUTE, 0x10), SAMPLE]
BOOT_SAMPLES = {13: "after hw config", 15: "after extra msg", 17: "after fw config",
                19: "after KICKSTART", 21: "300 ms later", 23: "after AUX route"}
BOOT_CHECKS = {3: "BOOT_START", 5: "BOOT_SUCCESS", 7: "BOOT_START#2", 9: "BOOT_SUCCESS#2", 11: "APP_START"}

def read_msg_calls():
    c = [call("dsp_wait_handshake", 0),                   # wait for SCP_IRQ low (500 ms)
         call("GPIOPinWrite", PORTC, 0x10, 0x10), call("GPIOPinWrite", PORTA, 8, 0),
         call("ssi_write_byte", 0x81)]
    c += [call("ssi_read_byte") for _ in range(8)]
    return c + [call("GPIOPinWrite", PORTA, 8, 8)]

def readback_calls(regs):
    c = []
    for i, _ in enumerate(regs):
        c += [call("dsp_upload", REQ + 4 * i, 4)] + read_msg_calls()
    return c

def stall_calls(n=20, period=600):
    c = []
    for _ in range(n):
        c += [call("GPIOPinRead", PORTD, 0x0C),           # bit3 = SCP_BSY, bit2 = SCP_IRQ
              call("dsp_write_cmd", VOL_ADDR, VAL0),      # 0 = accepted, 1 = handshake timeout
              call("delay_ms", period)]
    return c

TCL_LIB = r'''
proc rd32 {a} {
    if {[catch {set v [lindex [read_memory $a 32 1] 0]}]} { mem2array arr 32 $a 1; set v $arr(0) }
    return [expr {$v & 0xffffffff}]
}
proc regval {name} { regexp {0x[0-9a-fA-F]+} [reg $name] v; return [expr {$v}] }
proc thread_halt {} {
    for {set i 0} {$i < 50} {incr i} {
        halt
        if {([regval xpsr] & 0x1ff) == 0} { return 1 }
        resume; sleep 15
    }
    return 0
}
proc run_routine {timeout_ms} {
    # never start the routine from inside an interrupt handler: SysTick would be blocked
    if {![thread_halt]} { echo "ERR not in thread mode"; return 0 }
    mwb 0x2000005d 1 ;# g_sys_ready: DSP helpers are no-ops without it
    mwb 0x2000008e 0 ;# clear the sticky DSP handshake error
    reg lr 0xb5      ;# return into the bootloader's 'b .' at 0xb4
    reg pc 0x20000c01
    resume
    for {set t 0} {$t < $timeout_ms} {incr t 300} {
        sleep 300; halt
        set pc [regval pc]
        if {$pc == 0xb4 || $pc == 0xb5} { return 1 }
        resume
    }
    return 0
}
proc dump_results {n} {
    for {set i 0} {$i < $n} {incr i} { echo [format "RES %d 0x%08x" $i [rd32 [expr {0x20000d00 + 4*$i}]]] }
}
# ---- JTAG bit-banged I2C on PB2=SCL, PB3=SDA (CPU halted) ----
proc scl {v} { mww 0x40005010 [expr {$v ? 0xff : 0}] }
proc sda {v} { mww 0x40005020 [expr {$v ? 0xff : 0}] }
proc sda_dir {out} { set d [rd32 0x40005400]; mww 0x40005400 [expr {$out ? ($d | 0x08) : ($d & ~0x08)}] }
proc sda_get {} { return [expr {[rd32 0x40005020] ? 1 : 0}] }
proc scl_dir {out} { set d [rd32 0x40005400]; mww 0x40005400 [expr {$out ? ($d | 0x04) : ($d & ~0x04)}] }
proc i2c_start {} { scl_dir 1; sda_dir 1; sda 1; scl 1; sda 0; scl 0 }
proc i2c_stop {} { scl_dir 1; sda_dir 1; sda 0; scl 1; sda 1 }
proc i2c_release {} { scl_dir 0; sda_dir 0 }
proc i2c_wb {b} {
    sda_dir 1
    for {set i 7} {$i >= 0} {incr i -1} { sda [expr {($b >> $i) & 1}]; scl 1; scl 0 }
    sda_dir 0; scl 1; set ack [sda_get]; scl 0; sda_dir 1
    return $ack
}
proc i2c_rb {} {
    sda_dir 0; set v 0
    for {set i 0} {$i < 8} {incr i} { scl 1; set v [expr {($v << 1) | [sda_get]}]; scl 0 }
    sda_dir 1; sda 1; scl 1; scl 0  ;# NACK
    return $v
}
proc amp_rd {r} {
    i2c_stop; i2c_start
    set a1 [i2c_wb 0x36]; set a2 [i2c_wb $r]
    sda 1; scl 1; sda 0; scl 0     ;# repeated start
    set a3 [i2c_wb 0x37]; set v [i2c_rb]; i2c_stop
    echo [format "AMP rd 0x%02x = 0x%02x  (nack bits %d%d%d)" $r $v $a1 $a2 $a3]
    return $v
}
proc amp_wr {r v} {
    i2c_stop; i2c_start
    set a [expr {[i2c_wb 0x36] | [i2c_wb $r] | [i2c_wb $v]}]; i2c_stop
    echo [format "AMP wr 0x%02x <- 0x%02x  (nack %d)" $r $v $a]
}
proc bswap {v} { return [expr {(($v & 0xff) << 24) | ((($v >> 8) & 0xff) << 16) | ((($v >> 16) & 0xff) << 8) | (($v >> 24) & 0xff)}] }
proc try_extra {op reg val} {
    # extra hardware-config message, big-endian: (op | reg) val ; op 0x81400000 = OR, 0x81000000 = write
    mww 0x20000c40 [bswap [expr {$op | $reg}]]
    mww 0x20000c44 [bswap $val]
    if {![run_routine 15000]} { echo "ERR boot did not finish"; return }
    set ok 1
    foreach i {3 5 7 9 11} { if {[rd32 [expr {0x20000d00 + 4*$i}]] != 0} { set ok 0 } }
    i2c_stop
    amp_wr 0x00 0x00; amp_wr 0x02 0x00
    resume; sleep 600; halt
    set c [amp_rd 0x00]; set e [amp_rd 0x02]
    i2c_release
    # writes accepted after boot (queue detector): entries QSTART.. are dsp_write_cmd results
    set acc 0
    for {set i 0} {$i < $::QN} {incr i} { if {[rd32 [expr {0x20000d00 + 4*($::QSTART + $i)}]] == 0} { incr acc } }
    echo [format "CAND op=0x%08x reg=0x%02x val=0x%08x boot=%d clk=0x%02x err=0x%02x acc=%d" $op $reg $val $ok $c $e $acc]
}
proc amp_status {} {
    amp_wr 0x02 0x00        ;# clear the sticky error bits
    resume; sleep 400; halt ;# let clocks (if any) run for a while
    set e [amp_rd 0x02]
    set c [amp_rd 0x00]
    i2c_release
    echo [format "AMPSTATUS err=0x%02x clk=0x%02x" $e $c]
}
'''

def tcl_script(mode, phases, timeout_ms, extra_tcl="", pre_tcl=""):
    """phases: list of (ncalls, tcl_after). Results of phase k are echoed as 'RES k.i val'."""
    s = ["init", TCL_LIB,
         'if {![thread_halt]} { echo "ERR could not halt in thread mode"; shutdown }',
         'echo [format "STATE pc=0x%08x xpsr=0x%08x bco_state=%d sys_ready=%d" [regval pc] [regval xpsr] [expr {[rd32 0x2000015c] & 0xff}] [expr {([rd32 0x2000005c] >> 8) & 0xff}]]']
    if mode not in ("ping",):
        s += ["load_image routine.bin 0x20000c00 bin", "load_image data.bin 0x20000c40 bin", pre_tcl]
        for k, (n, after) in enumerate(phases):
            s += [f"load_image table{k}.bin 0x20001000 bin",
                  f'if {{![run_routine {timeout_ms}]}} {{ echo "ERR phase {k} did not finish" }}',
                  f'echo [format "LATCH {k} %d" [expr {{([rd32 0x2000008c] >> 16) & 0xff}}]]',
                  f"for {{set i 0}} {{$i < {n}}} {{incr i}} {{ echo [format \"RES {k}.%d 0x%08x\" $i [rd32 [expr {{0x20000d00 + 4*$i}}]]] }}",
                  after]
    s += [extra_tcl, "resume", "shutdown"]
    return "\n".join(s)

def run(mode, phases, data, timeout_ms, extra_tcl="", preload=(), pre_tcl=""):
    """phases: list of (calls, tcl_after). preload: tables written as tableP<k>.bin for custom Tcl."""
    with tempfile.TemporaryDirectory() as td:
        files = [f"{td}/routine.bin", f"{td}/data.bin", f"{td}/run.tcl"]
        open(files[0], "wb").write(routine())
        open(files[1], "wb").write(data)
        for k, calls in enumerate(preload):
            open(f"{td}/tableP{k}.bin", "wb").write(table_bin(calls)); files.append(f"{td}/tableP{k}.bin")
        for k, (calls, _) in enumerate(phases):
            open(f"{td}/table{k}.bin", "wb").write(table_bin(calls)); files.append(f"{td}/table{k}.bin")
        open(files[2], "w").write(tcl_script(mode, [(len(c), t) for c, t in phases], timeout_ms, extra_tcl, pre_tcl))
        subprocess.run(["ssh", "-o", "BatchMode=yes", PI, f"mkdir -p {PI_DIR}"], check=True)
        subprocess.run(["scp", "-q", "-o", "BatchMode=yes", *files, f"{PI}:{PI_DIR}/"], check=True)
    p = subprocess.run(["ssh", "-o", "BatchMode=yes", PI,
                        f"cd {PI_DIR} && openocd -f {OCD_CFG} -f run.tcl 2>&1"],
                       capture_output=True, text=True, timeout=600)
    out = p.stdout
    res = {}
    for m in re.finditer(r"RES (\d+)\.(\d+) (0x[0-9a-f]+)", out):
        res.setdefault(int(m.group(1)), {})[int(m.group(2))] = int(m.group(3), 16)
    for l in out.splitlines():
        if re.match(r"(STATE|ERR|AMP|LATCH|Error|VOLSTORED)", l): print("   ", l)
    return res, out

def show_boot(res):
    ok = all(res.get(i) == 0 for i in BOOT_CHECKS)
    print("    boot:", "OK (all five boot checks passed)" if ok else
          "FAILED " + ", ".join(f"{n}={res.get(i)}" for i, n in BOOT_CHECKS.items()))
    return ok

def decode_msgs(res, base, n):
    out = []
    for k in range(n):
        o = base + k * 14
        wait = res.get(o + 1)                       # dsp_wait_handshake result (0 = IRQ was low)
        b = [res.get(o + 5 + j, 0) & 0xff for j in range(8)]
        out.append((wait, b))
    return out

def amp_err(out):
    m = re.search(r"AMPSTATUS err=(0x[0-9a-f]+) clk=(0x[0-9a-f]+)", out)
    return (int(m.group(1), 16), int(m.group(2), 16)) if m else (None, None)

def describe_err(e):
    if e is None: return "no reading"
    names = [(0x80, "MCLK"), (0x40, "PLL-lock"), (0x20, "SCLK"), (0x10, "LRCLK"), (0x08, "frame-slip"), (0x02, "overcurrent")]
    bad = [n for m, n in names if e & m]
    return "clean: valid clocks" if e == 0 else "errors: " + ", ".join(bad)

def show_samples(r):
    print("    DSP lines during boot: " + "; ".join(f"{n}: {lines(r.get(i, 0xff))}" for i, n in BOOT_SAMPLES.items()))

def main():
    a = sys.argv[1:]
    if not a: print(__doc__); return
    mode = a[0]
    if mode == "selftest":
        print(check_routine()); return
    if mode == "ping":
        run("ping", [], b"", 0); return
    regs = [0x1b, 0x1c, 0x1d, 0x2d]
    boot_amp = boot_calls() + [call("amp_init"), call("delay_ms", 200)]
    if mode == "baseline":
        res, out = run(mode, [(boot_amp, "amp_rd 0x07\namp_rd 0x05\namp_status"),
                              (readback_calls(regs), "")], data_bin(regs=regs), 20000)
        show_boot(res.get(0, {})); show_samples(res.get(0, {}))
        for r, (wait, b) in zip(regs, decode_msgs(res.get(1, {}), 0, len(regs))):
            print(f"    DSP reg 0x{r:02x}: irq_wait={'ok' if wait == 0 else 'timeout'} bytes={' '.join(f'{x:02x}' for x in b)}")
        e, c = amp_err(out)
        print(f"    amp clock status: {describe_err(e)} (reg0=0x{c:02x})" if e is not None else "    amp: no reading")
    elif mode in ("stall", "try"):
        reg, val = (int(a[1], 16), int(a[2], 16)) if mode == "try" else (0x1c, 0)
        res, out = run(mode, [(boot_amp + stall_calls(), "amp_status" if mode == "try" else "")],
                       data_bin(reg, val), 30000)
        r = res.get(0, {}); show_boot(r); show_samples(r)
        base = len(boot_amp)
        print("    write test (time after boot, DSP lines, write result):")
        for k in range(20):
            pd, w = r.get(base + 3 * k, 0xff), r.get(base + 3 * k + 1)
            print(f"      {k*0.6:4.1f}s  {lines(pd)}  {'ok' if w == 0 else 'TIMEOUT'}")
        if mode == "try":
            e, c = amp_err(out); print(f"    amp clock status: {describe_err(e)}")
    elif mode == "play":
        src = a[1] if len(a) > 1 else "aux"
        vol = int(a[2]) if len(a) > 2 else 20
        calls = [call("dsp_boot")]                        # source index 0 -> AUX route inside
        if src == "sd": calls += [call("dsp_upload", SD_ROUTE, 0x10)]
        calls += [call("set_master_volume", vol), call("amp_set_unmuted", 1), SAMPLE]
        pre = ("mwb 0x20000060 0\nmwb 0x2000005f 0\nmwb 0x20000061 0\n"   # boot not skipped, source 0, not muted
               'echo [format "VOLSTORED aux=%d" [expr {[rd32 0x200000e4] >> 16 & 0xff}]]')
        tcl = "amp_rd 0x07\namp_rd 0x05\namp_status"
        res, out = run(mode, [(calls, tcl)], data_bin(), 20000, pre_tcl=pre)
        r = res.get(0, {})
        print(f"    dsp_boot returned {r.get(0)} (0 = ok); input {src}; volume {vol}; DSP lines after: {lines(r.get(len(calls) - 1, 0xff))}")
        e, c = amp_err(out); print(f"    amp clock status: {describe_err(e & 0xfe if e is not None else None)}")
    elif mode in ("route", "vol", "mute"):
        if mode == "route": calls = [call("dsp_upload", ROUTES[a[1]], 0x10)]
        elif mode == "vol": calls = [call("set_master_volume", int(a[1]))]
        else: calls = [call("amp_set_unmuted", 0)]
        calls += [SAMPLE]
        res, out = run(mode, [(calls, "")], data_bin(), 10000)
        print(f"    {mode} {' '.join(a[1:])}: DSP lines after: {lines(res.get(0, {}).get(len(calls) - 1, 0xff))}")
    elif mode == "readmsg":
        res, out = run(mode, [(read_msg_calls(), "")], data_bin(), 5000)
        r = res.get(0, {})
        print(f"    irq_wait={'ok' if r.get(0) == 0 else 'timeout'} bytes={' '.join(f'{r.get(4+j,0)&0xff:02x}' for j in range(8))}")
    elif mode in ("scan", "scanclr"):
        reg = int(a[1], 16)
        bits = range(32)
        if len(a) > 2:
            if "-" in a[2]: lo, hi = map(int, a[2].split("-")); bits = range(lo, hi + 1)
            else: bits = [int(x) for x in a[2].split(",")]
        qn = 36
        scan_calls = boot_calls() + [call("amp_init"), call("delay_ms", 200)] + [call("dsp_write_cmd", VOL_ADDR, VAL0)] * qn
        tcl = f"set QSTART {len(boot_calls()) + 2}\nset QN {qn}\nload_image tableP0.bin 0x20001000 bin\n"
        tcl += "try_extra 0x81400000 0x1c 0\n"               # control: harmless OR 0
        if mode == "scan":
            tcl += "".join(f"try_extra 0x81400000 0x{reg:02x} 0x{1<<b:08x}\n" for b in bits)
        else:   # AND-clear one bit at a time
            tcl += "".join(f"try_extra 0x81800000 0x{reg:02x} 0x{(~(1<<b)) & 0xffffffff:08x}\n" for b in bits)
        import time; t0 = time.time()
        res, out = run(mode, [], data_bin(), 15000, tcl, preload=[scan_calls])
        print(f"    ({time.time()-t0:.0f} s)")
        for m in re.finditer(r"CAND op=(\S+) reg=(\S+) val=(\S+) boot=(\d) clk=(\S+) err=(\S+) acc=(\d+)", out):
            flag = "  <<< amp clock register changed" if int(m.group(5), 16) != 0 else ""
            flag += f"  <<< DSP accepted all {qn} writes" if int(m.group(7)) >= qn else ""
            opn = "OR " if m.group(1).endswith("400000") or m.group(1) == "0x81400000" else "AND"
            print(f"    {opn} 0x{int(m.group(2),16):02x} with {m.group(3)}: boot={'ok' if m.group(4)=='1' else 'FAIL'} amp clk=0x{int(m.group(5),16):02x} writes accepted={m.group(7)}/{qn}{flag}")
    elif mode == "readtest":
        # variants of a DSP read request; each in its own phase (latch cleared between)
        variants = [("OS SAMPLE_RATE, 8-byte request", struct.pack(">II", 0x81C00003, 0)),
                    ("Audio Mgr GAIN, 4-byte request", struct.pack(">I", 0x83C00000)),
                    ("Audio Mgr GAIN, 8-byte request", struct.pack(">II", 0x83C00000, 0)),
                    ("OS PLL_STANDARD_CONFIG, 8-byte request", struct.pack(">II", 0x81C00044, 0))]
        data = data_bin(); offs = []
        for _, req in variants:
            offs.append(len(data)); data += req
        phases = [(boot_calls(), "")]
        for (name, req), o in zip(variants, offs):
            phases.append(([call("dsp_upload", DATA + o, len(req))] + read_msg_calls(), ""))
        res, out = run(mode, phases, data, 15000)
        show_boot(res.get(0, {}))
        for k, (name, _) in enumerate(variants, 1):
            r = res.get(k, {})
            print(f"    {name}: irq_wait={'ok' if r.get(1) == 0 else 'timeout'} bytes={' '.join(f'{r.get(5+j,0)&0xff:02x}' for j in range(8))}")
    elif mode == "flood":
        n = int(a[1]) if len(a) > 1 else 60
        calls = boot_calls() + [call("amp_init")]
        for _ in range(n):
            calls += [call("dsp_write_cmd", VOL_ADDR, VAL0), call("GPIOPinRead", PORTD, 0x0C)]
        res, out = run(mode, [(calls, "")], data_bin(), 60000)
        r = res.get(0, {}); show_boot(r)
        base = len(boot_calls()) + 1
        first = None
        for k in range(n):
            w, pd = r.get(base + 2*k), r.get(base + 2*k + 1, 0xff)
            if w != 0 and first is None: first = k
        print(f"    {n} back-to-back writes after boot: first handshake TIMEOUT at write #{first + 1 if first is not None else '-'}"
              f" (+2 routing-block messages during boot)")
        print("    " + " ".join(("." if r.get(base + 2*k) == 0 else "X") for k in range(n)))
    elif mode == "stall2":
        # the firmware's own dsp_boot (incl. FullSound + volume writes), then volume-check writes every 200 ms
        gain = struct.unpack_from("<I", open(os.path.join(os.path.dirname(__file__), "..", "firmware", "lm3s800-flash.bin"), "rb").read(), 0xcce0 + 24*4)[0]
        data = data_bin()[:8] + struct.pack(">I", gain) + data_bin()[12:]
        calls = [call("dsp_boot")]
        for _ in range(28):
            calls += [call("GPIOPinRead", PORTD, 0x0C), call("dsp_write_cmd", VOL_ADDR, VAL0), call("delay_ms", 200)]
        res, out = run(mode, [(calls, "")], data, 30000, pre_tcl="mwb 0x20000060 0")
        r = res.get(0, {})
        print(f"    dsp_boot returned {r.get(0)} (0 = ok)")
        for k in range(28):
            pd, w = r.get(1 + 3*k, 0xff), r.get(2 + 3*k)
            print(f"      {k*0.2:4.1f}s  {lines(pd)}  {'ok' if w == 0 else 'TIMEOUT'}")
    elif mode == "probe":
        osregs = [0x0003, 0x0044, 0x0001]
        tcl = ("amp_rd 0x02\namp_rd 0x00\namp_wr 0x00 0x00\namp_wr 0x02 0x00\n"
               "resume; sleep 600; halt\namp_rd 0x00\namp_rd 0x02\ni2c_release")
        res, out = run(mode, [(boot_amp, tcl), (readback_calls(osregs), "")], data_bin(regs=osregs), 20000)
        show_boot(res.get(0, {}))
        for r, (wait, b) in zip(osregs, decode_msgs(res.get(1, {}), 0, len(osregs))):
            print(f"    DSP OS index 0x{r:04x}: irq_wait={'ok' if wait == 0 else 'timeout'} bytes={' '.join(f'{x:02x}' for x in b)}")
    else:
        print(__doc__)

if __name__ == "__main__":
    main()
