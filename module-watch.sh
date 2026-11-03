#!/bin/bash
# Poll PC5 across repeated power cycles to catch the module coming alive.
#
# PC5 has no pull-up, so HIGH means the module is driving it. Each pass is a fresh
# OpenOCD connection, so power cycles (which drop JTAG) are tolerated and simply
# show as "no target".
#
# Read-only: one memory read per pass.
set -uo pipefail
N=${1:-60}
alive=0
for ((i=1; i<=N; i++)); do
  out=$(timeout 12 openocd -f openocd-pi-lm3s800.cfg \
          -c "init" \
          -c "echo PC5=[expr {([read_memory 0x400063FC 32 1] & 32) ? {HIGH} : {low}}]" \
          -c "shutdown" 2>&1 | grep -oE "PC5=(HIGH|low)")
  ts=$(date +%H:%M:%S)
  if [ -z "$out" ]; then
    echo "$ts  (no target - powered off or mid-boot)"
  else
    echo "$ts  $out"
    [ "$out" = "PC5=HIGH" ] && { alive=1; echo "   *** MODULE IS DRIVING PC5 - IT IS ALIVE ***"; }
  fi
  sleep 2
done
echo
[ "$alive" = 1 ] && echo "RESULT: module came alive at least once." \
                 || echo "RESULT: module never drove PC5 in $N passes."
