#!/usr/bin/env python3
"""Reconstruct the application's initial RAM image from the dump.

Replicates the Keil __scatterload decompressor at 0x1500 instruction-for-
instruction, plus the zero-init region, so the start-up value of every RAM
global can be read without running the firmware.
"""
import struct, sys
d = open("firmware/lm3s800-flash.bin", "rb").read()

def decompress(src, dst_size):
    out = bytearray(); s = src
    while len(out) < dst_size:
        tok = d[s]; s += 1
        lit = tok & 7
        if lit == 0: lit = d[s]; s += 1
        run = tok >> 4
        if run == 0: run = d[s]; s += 1
        for _ in range(lit - 1):
            out.append(d[s]); s += 1
        if tok & 8:
            off = d[s]; s += 1
            run += 2
            start = len(out) - off
            for i in range(run):
                out.append(out[start + i])
        else:
            out.extend(b"\x00" * run)
    return bytes(out), s

ram = bytearray(0x2000)
rw, end = decompress(0xd370, 0x160)
ram[0:0x160] = rw[:0x160]
# zero-init region 0x20000160 + 0x868 is already zero in our bytearray
if __name__ == "__main__":
    print(f"decompressed {end-0xd370} bytes -> {len(rw)} (expected 0x160 = 352); next table src was 0xd3f4")
    names = {0x5a:"g_volume_u16",0x5c:"g_volume_index",0x5d:"g_sys_ready",0x5e:"g_powered_on",
             0x5f:"g_source_index",0x60:"g_dsp_boot_skip",0x61:"g_muted",0x62:"g_status25_count",
             0x63:"g_pending_key",0x68:"g_led_period_ms",0x80:"g_vol_key_enable",0x8c:"g_8c",
             0x8e:"g_dsp_error_latched",0x8f:"g_led_state",0x90:"g_led_aux",0x91:"g_wake_flag",
             0x92:"g_airplay_playing",0x98:"g_98",0xca:"g_eq_enabled?",0xcb:"g_cb",0xd0:"g_d0",
             0xd1:"g_d1",0xde:"g_eq_settings[0]",0xe6:"g_volume_per_source[0]",0xe7:"g_volume_per_source[1]",
             0xe8:"g_bco_started",0x15c:"g_bco_state"}
    for off, nm in sorted(names.items()):
        print(f"  0x2000{off:04x}  {nm:<24} = 0x{ram[off]:02x}")
