#!/usr/bin/env python3
"""Adapter self-test: short the CP2102's own TX pin to its own RX pin, then run this.

Proves the adapter, cable, driver, port name and baud path all work, independent of
the speaker. If this fails, nothing measured on the board means anything yet.
"""
import sys, time, serial

PORT = sys.argv[1] if len(sys.argv) > 1 else "/dev/cu.usbserial-0001"
BAUD = int(sys.argv[2]) if len(sys.argv) > 2 else 115200
PROBE = b"NOCS-LOOPBACK-0123456789\n"

with serial.Serial(PORT, BAUD, timeout=1) as ser:
    ser.reset_input_buffer()
    ser.write(PROBE)
    ser.flush()
    time.sleep(0.3)
    got = ser.read(len(PROBE))

print(f"port {PORT} @ {BAUD}")
print(f"  sent: {PROBE!r}")
print(f"  recv: {got!r}")
if got == PROBE:
    print("  PASS - adapter TX/RX path is good")
elif got:
    print("  PARTIAL - got something back but it does not match (noise or baud issue)")
else:
    print("  FAIL - nothing came back; TX-RX jumper not making contact, or adapter is dead")
