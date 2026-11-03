#!/bin/bash
# Bring the audio path up and leave it up, without the module.
#
# Sets the system-ready flag, clears the DSP error/skip flags, then calls the
# firmware's own DSP boot routine (0x36a8), which uploads the factory DSP program
# from MCU flash. The MCU is left parked in the bootloader's spin loop at 0x000000b4,
# so the BCO_Init state machine never runs and never clears the flag again.
#
# The DSP and amp stay configured in hardware, so audio persists.
# RAM/register writes only. No flash access. A power cycle undoes everything.
set -uo pipefail
WAIT=${1:-6000}

openocd -f openocd-pi-lm3s800.cfg \
  -c "init" -c "halt" \
  -c "mwb 0x2000005d 1" -c "mwb 0x20000060 0" -c "mwb 0x2000008e 0" \
  -c "echo {calling DSP boot 0x36a8}" \
  -c "reg lr 0xb5" -c "reg pc 0x36a9" \
  -c "resume" -c "sleep $WAIT" -c "halt" \
  -c "echo {--- result ---}" \
  -c "reg pc" -c "reg r0" \
  -c "mdw 0x400073FC" -c "mdb 0x2000008e" \
  -c "echo {leaving MCU parked in the spin loop; DSP stays configured}" \
  -c "resume" -c "shutdown" 2>&1
