#!/usr/bin/env python3
"""Read the speaker's whole flash (64 KB) over JTAG into backup/lm3s800-flash.bin.

This is your backup and the input for build.py. Do it once, before any patching. A file
that is already there is never overwritten: a later dump goes to a timestamped file
next to it and is compared with the first.

Read-only by construction: halt, dump_image, resume. No erase, no write, no unlock.
"""
import datetime, os, re, sys
import pi

def main():
    out = pi.openocd("init\nhalt\nflash probe 0\ndump_image dump.bin 0x0 0x10000\nresume\nshutdown\n")
    if "dumped 65536 bytes" not in out:
        print(out[-1500:])
        sys.exit("dump failed: check the JTAG wiring and that the speaker is powered")
    os.makedirs(os.path.dirname(pi.BACKUP), exist_ok=True)
    target = pi.BACKUP
    if os.path.exists(target):
        stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
        target = pi.BACKUP.replace(".bin", f"-{stamp}.bin")
    pi.fetch("dump.bin", target)
    image = open(target, "rb").read()
    assert len(image) == 0x10000, f"unexpected size {len(image)}"
    if len(set(image)) <= 2:
        sys.exit("the dump is blank (all 0x00/0xFF): read failed or the part is protected. Stop here.")
    sha = pi.code_sha256(image)
    print(f"saved {target}")
    print(f"code region sha256 {sha}")
    if sha == pi.KNOWN_CODE_SHA256:
        print("= the stock firmware this patch is written for (vM1.0, 2011-11-10)")
    elif target != pi.BACKUP and image[:pi.CODE_END] != open(pi.BACKUP, "rb").read()[:pi.CODE_END]:
        print("differs from the first backup (expected if the patch is installed)")
    else:
        print("NOT the known firmware version: do not flash the patch, its addresses would be wrong")

if __name__ == "__main__":
    main()
