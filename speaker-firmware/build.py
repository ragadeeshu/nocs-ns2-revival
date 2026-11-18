#!/usr/bin/env python3
"""Build the Nocs firmware patch.

  build.py            (needs backup/lm3s800-flash.bin from dump.py) compile nocs.c twice and write:
    build/nocs-ram.bin        linked at 0x20000c00, for the live JTAG test (no flash writes)
    build/nocs-flash.bin      linked at 0xd400, the free flash after the RW-data init
    build/patched-flash.bin   the full 64 KB image: original + blob + five redirected calls
    build/symbols.txt         entry points of both builds
  and print the patched calls, disassembled, plus the list of 1 KB flash pages that differ.

The toolchain is the local PlatformIO package (tools/pio-core); nothing is installed globally.
"""
import os, struct, subprocess, sys
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
BIN = os.path.join(ROOT, "tools/pio-core/packages/toolchain-gccarmnoneeabi/bin")
GCC, OBJCOPY, NM = (os.path.join(BIN, "arm-none-eabi-" + t) for t in ("gcc", "objcopy", "nm"))
sys.path.insert(0, HERE)
import pi  # noqa: E402  (backup path and firmware fingerprint)
ORIG = pi.BACKUP
OUT = os.path.join(HERE, "build")

FLASH_BASE, FLASH_END = 0xd400, 0xfc00          # free: 0xd3f4-0xfbff; 0xfc00 = settings page
RAM_BASE, RAM_END = 0x20000c00, 0x20001f00      # 0x20001f00: struct nocs

# main's loop: call site -> (original target, replacement)
CALLS = {0x94da: (0x43d4, "nocs_init"),          # settings_write_u8(0x11, 2), once before the loop
         0x94e8: (0x2eb0, "nocs_task"),          # bco_init_state_machine
         0x94f2: (0x8c68, "nocs_poll"),          # module_poll
         0x9520: (0x5d48, "nocs_status"),        # status_led_and_aux_task
         0x9524: (0x5404, "nocs_keys")}          # key_event_handler

def build(base, end, name):
    elf = os.path.join(OUT, name + ".elf")
    ld = os.path.join(OUT, name + ".ld")
    open(ld, "w").write(f"""
MEMORY {{ M (rx) : ORIGIN = {base:#x}, LENGTH = {end - base:#x} }}
SECTIONS {{
  .text : {{ KEEP(*(.text*)) *(.rodata*) }} > M
  .bad  : {{ *(.data*) *(.bss*) *(COMMON) }} > M
  /DISCARD/ : {{ *(.comment) *(.ARM.attributes) }}
}}
""")
    subprocess.run([GCC, "-mcpu=cortex-m3", "-mthumb", "-Os", "-ffreestanding", "-nostdlib",
                    "-fno-builtin", "-ffunction-sections", "-Wall", "-Wextra", "-Werror",
                    "-T", ld, "-Wl,--no-warn-rwx-segments", "-o", elf, os.path.join(HERE, "nocs.c")],
                   check=True)
    syms = {}
    for line in subprocess.run([NM, elf], capture_output=True, text=True, check=True).stdout.splitlines():
        a, t, n = line.split()
        syms[n] = int(a, 16)
    hdr = subprocess.run([os.path.join(BIN, "arm-none-eabi-objdump"), "-h", elf],
                         capture_output=True, text=True).stdout
    assert " .bad " not in hdr or " .bad          00000000" in hdr, "writable data in the patch"
    binf = os.path.join(OUT, name + ".bin")
    subprocess.run([OBJCOPY, "-O", "binary", "-j", ".text", elf, binf], check=True)
    blob = open(binf, "rb").read()
    return blob, syms

def bl(at, target):
    """Thumb-2 BL encoding T1 at address 'at' to 'target'."""
    off = target - (at + 4)
    assert -(1 << 24) <= off < (1 << 24) and off % 2 == 0
    s = (off >> 24) & 1
    i1, i2 = (off >> 23) & 1, (off >> 22) & 1
    j1, j2 = (1 - i1) ^ s, (1 - i2) ^ s
    hi = 0xf000 | (s << 10) | ((off >> 12) & 0x3ff)
    lo = 0xd000 | (j1 << 13) | (j2 << 11) | ((off >> 1) & 0x7ff)
    return struct.pack("<HH", hi, lo)

def main():
    os.makedirs(OUT, exist_ok=True)
    ram, ram_syms = build(RAM_BASE, RAM_END, "nocs-ram")
    fl, fl_syms = build(FLASH_BASE, FLASH_END, "nocs-flash")
    if not os.path.exists(ORIG):
        sys.exit(f"no firmware backup at {ORIG}: run dump.py first")
    img = bytearray(open(ORIG, "rb").read())
    if pi.code_sha256(img) != pi.KNOWN_CODE_SHA256:
        sys.exit("the backup is not the stock vM1.0 (2011-11-10) firmware this patch is written for")
    assert all(b == 0xff for b in img[FLASH_BASE:FLASH_BASE + len(fl)]), "patch area not free"
    img[FLASH_BASE:FLASH_BASE + len(fl)] = fl
    md = Cs(CS_ARCH_ARM, CS_MODE_THUMB)
    print(f"RAM build: {len(ram)} bytes at {RAM_BASE:#x}; flash build: {len(fl)} bytes at {FLASH_BASE:#x}")
    for at, (orig, new) in CALLS.items():
        assert bytes(img[at:at + 4]) == bl(at, orig), f"unexpected code at {at:#x}"
        img[at:at + 4] = bl(at, fl_syms[new])
        ins = next(md.disasm(bytes(img[at:at + 4]), at))
        print(f"  {at:#06x}: {ins.mnemonic} {ins.op_str}   ({new}, was {orig:#x})")
        assert int(ins.op_str.lstrip("#"), 16) == fl_syms[new]
    open(os.path.join(OUT, "patched-flash.bin"), "wb").write(img)
    orig = open(ORIG, "rb").read()
    pages = sorted({a // 1024 * 1024 for a in range(len(img)) if img[a] != orig[a]})
    print("flash pages that differ:", ", ".join(f"{p:#06x}" for p in pages))
    with open(os.path.join(OUT, "symbols.txt"), "w") as f:
        for n in ("nocs_init", "nocs_task", "nocs_poll", "nocs_status", "nocs_keys", "nocs_test_main"):
            f.write(f"{n} ram={ram_syms[n]:#010x} flash={fl_syms[n]:#06x}\n")
    print(open(os.path.join(OUT, "symbols.txt")).read(), end="")

if __name__ == "__main__":
    main()
