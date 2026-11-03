#!/bin/bash
# Hold PC5 high via the MCU's internal pull-up, to satisfy BCO_Init's wait.
# Rewrites GPIOPUR repeatedly in case the firmware reconfigures the port.
# Config-register writes only: no flash access, no halt. Undone by a power cycle.
set -uo pipefail
SECS=${1:-45}
PUR=0x40006510
N=$(( SECS * 4 ))

args=( -f openocd-pi-lm3s800.cfg -c "init" -c "echo {holding PC5 pull-up}" )
for ((i=0; i<N; i++)); do
  args+=( -c "mww $PUR 0xEF" -c "sleep 250" )
done
args+=( -c "echo {done, restoring}" -c "mww $PUR 0xCF" -c "shutdown" )

exec openocd "${args[@]}" 2>&1
