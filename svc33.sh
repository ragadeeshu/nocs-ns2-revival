#!/bin/bash
# Wait for the CP2102 to be re-plugged, then hunt for a service/bootloader mode
# while the MCU is powered only from the service connector's 3.3V pin.
P=/dev/cu.usbserial-0001
echo "[waiting for $P to appear -- plug the adapter into the Mac]"
for i in $(seq 1 180); do [ -e "$P" ] && break; sleep 1; done
if [ ! -e "$P" ]; then echo "ABORT: adapter never appeared"; exit 1; fi
echo "[adapter detected -- starting capture; now connect the 3.3V wire to the board]"
sleep 2
exec ./stellaris_bl.py -s 420 -t svc33
