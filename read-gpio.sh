#!/bin/bash
# Read GPIO Port C live over JTAG without halting the MCU. Prints raw mdw output.
# PC5 (bit 5, 0x20) is the BridgeCo NIRQ line that BCO_Init waits on, active low.
# Read-only: memory reads only, no writes, no halt, no flash access.
set -uo pipefail
N=${1:-15}

args=( -f openocd-pi-lm3s800.cfg -c "init"
       -c "echo {CFG DIR}"   -c "mdw 0x40006400"
       -c "echo {CFG AFSEL}" -c "mdw 0x40006420"
       -c "echo {CFG DEN}"   -c "mdw 0x4000651C"
       -c "echo {CFG PUR}"   -c "mdw 0x40006510"
       -c "echo {DATA}" )
for ((i=0; i<N; i++)); do
  args+=( -c "mdw 0x400063FC" -c "sleep 150" )
done
args+=( -c "shutdown" )

exec openocd "${args[@]}" 2>&1
