#!/bin/bash
# Call a function in the running firmware via JTAG, then restore execution.
#
#   $1 = target address (Thumb; the odd bit is added automatically)
#
# Method: halt, save PC/LR/SP, point LR at the bootloader's infinite loop at
# 0x000000b4 so the call has somewhere safe to return to, set PC to the target,
# resume, wait, halt, restore the saved registers and resume.
#
# No flash access. Register and RAM state only -- a power cycle undoes everything.
set -uo pipefail
TARGET=${1:?usage: call-func.sh 0xADDR}
WAIT=${2:-2000}
RETLOOP=0xb5     # 0x000000b4 is 'b .' in the bootloader; +1 for Thumb

openocd -f openocd-pi-lm3s800.cfg \
  -c "init" \
  -c "halt" \
  -c "echo {--- saved state ---}" \
  -c "reg pc" -c "reg lr" -c "reg sp" \
  -c "echo {--- calling $TARGET ---}" \
  -c "reg lr $RETLOOP" \
  -c "reg pc $TARGET" \
  -c "resume" \
  -c "sleep $WAIT" \
  -c "halt" \
  -c "echo {--- after call ---}" \
  -c "reg pc" \
  -c "resume" \
  -c "shutdown" 2>&1
