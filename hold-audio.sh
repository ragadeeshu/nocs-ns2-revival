#!/bin/bash
# Keep the audio path alive by continuously re-asserting the system-ready flag.
#
# The BCO_Init state machine retries forever without a module and its error path
# (0x334c) clears 0x2000005d, which switches the DSP/amp writes back off. Rewriting
# the flag faster than it is cleared keeps audio up.
#
# RAM writes only. No flash access, no halt. A power cycle undoes everything.
set -uo pipefail
SECS=${1:-120}
N=$(( SECS * 5 ))

args=( -f openocd-pi-lm3s800.cfg -c "init" -c "echo {holding audio path up}" )
for ((i=0; i<N; i++)); do
  args+=( -c "mwb 0x2000005d 1" -c "mwb 0x20000060 0" -c "mwb 0x2000008e 0"
          -c "sleep 200" )
done
args+=( -c "echo {done}" -c "shutdown" )
exec openocd "${args[@]}" 2>&1
