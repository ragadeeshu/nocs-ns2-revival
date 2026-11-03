#!/bin/bash
# Read GPIO Port C live over JTAG, without halting the MCU.
#
# PC5 is the BridgeCo NIRQ handshake line that BCO_Init waits on (active low).
# Bit 5 of the DATA value is what matters.
#
# Read-only: memory reads only, no writes, no halt, no flash access.
set -uo pipefail
N=${1:-10}

openocd -f openocd-pi-lm3s800.cfg \
  -c "init" \
  -c "echo {--- Port C: DIR AFSEL DEN PUR (config) ---}" \
  -c "mdw 0x40006400" \
  -c "mdw 0x40006420" \
  -c "mdw 0x4000651C" \
  -c "mdw 0x40006510" \
  -c "echo {--- Port C DATA, $N samples ---}" \
  -c "for {set i 0} {\$i < $N} {incr i} { mdw 0x400063FC ; sleep 200 }" \
  -c "shutdown" 2>&1 | grep -vE "^(Info|Warn|Open On-Chip|Licensed|For bug|    http)"

cat <<'NOTE'

Reading DATA (0x400063FC): bit 5 (0x20) is PC5 / BridgeCo NIRQ.
  value & 0x20 == 0x20  -> PC5 HIGH, module idle, BCO_Init's wait satisfied
  value & 0x20 == 0     -> PC5 LOW, module asserting or line stuck low
NOTE
