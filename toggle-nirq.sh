#!/bin/bash
# Emulate the BridgeCo NIRQ handshake by toggling PC5 via the MCU's internal pull-up.
#   pull-up ON  (PUR=0xEF) -> PC5 reads HIGH
#   pull-up OFF (PUR=0xCF) -> PC5 floats LOW
# The firmware wants HIGH, then LOW, then (we think) more of the same.
# Config-register writes only: no flash, no halt. Undone by a power cycle.
set -uo pipefail
CYCLES=${1:-8}
HIGH_MS=${2:-4000}
LOW_MS=${3:-3000}
PUR=0x40006510

args=( -f openocd-pi-lm3s800.cfg -c "init" )
for ((i=0; i<CYCLES; i++)); do
  args+=( -c "echo {cycle $i HIGH}" -c "mww $PUR 0xEF" -c "sleep $HIGH_MS"
          -c "echo {cycle $i LOW}"  -c "mww $PUR 0xCF" -c "sleep $LOW_MS" )
done
args+=( -c "mww $PUR 0xCF" -c "shutdown" )
exec openocd "${args[@]}" 2>&1
