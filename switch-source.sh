#!/bin/bash
# Force the firmware down the "Switch to iPod_iPhone" path.
#
# The dispatcher at 0x5508 only takes that branch when the source variable at
# 0x2000005f is 0, so clear it first, then enter at 0x5509.
#
# RAM/register writes only. No flash access. A power cycle undoes everything.
set -uo pipefail
WAIT=${1:-3000}

openocd -f openocd-pi-lm3s800.cfg \
  -c "init" -c "halt" \
  -c "echo {--- before ---}" \
  -c "mdb 0x2000005f" -c "mdb 0x20000061" -c "mdb 0x20000092" \
  -c "echo {--- clearing source var, entering 0x5509 ---}" \
  -c "mwb 0x2000005f 0" \
  -c "reg lr 0xb5" -c "reg pc 0x5509" \
  -c "resume" -c "sleep $WAIT" -c "halt" \
  -c "echo {--- after ---}" \
  -c "reg pc" -c "mdb 0x2000005f" -c "mdb 0x20000092" \
  -c "resume" -c "shutdown" 2>&1
