#!/bin/bash
# Is PC5 actively driven low, or just floating?
#
# Enable the LM3S800's internal pull-up on PC5 and see whether the line lifts.
#   lifts to HIGH  -> nothing is driving it; it was floating
#   stays LOW      -> something is actively holding it down
#
# Writes one peripheral config register (GPIOPUR) and restores it afterwards.
# No flash access, no halt. A power cycle would undo it anyway.
set -uo pipefail
N=${1:-8}
PUR=0x40006510
DATA=0x400063FC

args=( -f openocd-pi-lm3s800.cfg -c "init"
       -c "echo {PUR before}" -c "mdw $PUR"
       -c "echo {DATA before}" )
for ((i=0; i<3; i++)); do args+=( -c "mdw $DATA" -c "sleep 100" ); done

args+=( -c "echo {enabling pull-up on PC5}" -c "mww $PUR 0xEF"
        -c "mdw $PUR" -c "sleep 200" -c "echo {DATA with pull-up}" )
for ((i=0; i<N; i++)); do args+=( -c "mdw $DATA" -c "sleep 150" ); done

args+=( -c "echo {restoring PUR}" -c "mww $PUR 0xCF" -c "mdw $PUR"
        -c "shutdown" )

exec openocd "${args[@]}" 2>&1
