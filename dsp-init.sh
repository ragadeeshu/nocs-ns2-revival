#!/bin/bash
# Run the firmware's own DSP boot sequence (0x36a8) without the module.
#
# 0x36a8 pulls PB0 (DSP reset) low, then uploads two blocks from MCU flash
# (0x9730 +0x928, 0xa058 +0x2590) over SPI -- that is the factory DSP program.
# It bails out early if 0x20000060 is non-zero, and 0x3500 no-ops unless
# 0x2000005d is set, so prepare both first.
#
# RAM/register writes only. No flash access. A power cycle undoes everything.
set -uo pipefail
WAIT=${1:-6000}

openocd -f openocd-pi-lm3s800.cfg \
  -c "init" -c "halt" \
  -c "echo {--- before: PD3 / flags ---}" \
  -c "mdw 0x400073FC" -c "mdb 0x2000005d" -c "mdb 0x20000060" -c "mdb 0x2000008e" \
  -c "echo {--- preparing and calling DSP init 0x36a8 ---}" \
  -c "mwb 0x2000005d 1" \
  -c "mwb 0x20000060 0" \
  -c "mwb 0x2000008e 0" \
  -c "reg lr 0xb5" -c "reg pc 0x36a9" \
  -c "resume" -c "sleep $WAIT" -c "halt" \
  -c "echo {--- after ---}" \
  -c "reg pc" -c "reg r0" \
  -c "mdw 0x400073FC" -c "mdb 0x2000008e" -c "mdb 0x2000005d" \
  -c "resume" -c "shutdown" 2>&1
