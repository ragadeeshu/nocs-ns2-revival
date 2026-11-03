#!/bin/bash
# Force the audio path up without the module.
#
# 0x2000005d is the "system ready" flag. Both the module SPI helper (0x8ff0) and
# the DSP programming helper (0x3500) return immediately when it is clear, which
# is why every audio write has been silently discarded. The main init sets it to 1
# only on the BCO success path.
#
# Set it, clear the source variable, and enter the iPod_iPhone switch at 0x5509.
# RAM/register writes only. No flash access. A power cycle undoes everything.
set -uo pipefail
WAIT=${1:-4000}

openocd -f openocd-pi-lm3s800.cfg \
  -c "init" -c "halt" \
  -c "echo {--- before ---}" \
  -c "mdb 0x2000005d" -c "mdb 0x2000005f" -c "mdb 0x20000092" \
  -c "echo {--- setting ready flag + entering switch ---}" \
  -c "mwb 0x2000005d 1" \
  -c "mwb 0x2000005f 0" \
  -c "reg lr 0xb5" -c "reg pc 0x5509" \
  -c "resume" -c "sleep $WAIT" -c "halt" \
  -c "echo {--- after ---}" \
  -c "reg pc" -c "mdb 0x2000005d" -c "mdb 0x2000005f" -c "mdb 0x20000092" \
  -c "resume" -c "shutdown" 2>&1
