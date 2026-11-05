#!/usr/bin/env python3
"""Read the Atom Lite's serial output for N seconds, optionally sending command characters.
usage: monitor.py [seconds] [commands...]   (each command is sent after 1 s, then 4 s apart)"""
import serial, sys, time
port = "/dev/cu.usbserial-7D5EC26453"
secs = float(sys.argv[1]) if len(sys.argv) > 1 else 8
cmds = sys.argv[2:]
s = serial.Serial()
s.port, s.baudrate, s.timeout = port, 115200, 0.2
s.dtr = False; s.rts = False          # do not hold the ESP32 in reset / boot mode
s.open()
t0 = time.time(); nxt = 1.0
while time.time() - t0 < secs:
    if cmds and time.time() - t0 > nxt:
        c = cmds.pop(0); s.write(c.encode()); print(f">>> sent {c!r}"); nxt += 4
    line = s.readline()
    if line: print(line.decode(errors="replace").rstrip())
