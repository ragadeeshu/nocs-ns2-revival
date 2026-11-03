#!/bin/bash
# Drive the BCO_Init state machine directly over JTAG.
#
#   $1 = state value to write to 0x2000015c (default 8, the success-path value)
#   $2 = seconds to hold
#
# Also sets the "BCO started" flag at 0x200000e8 and holds the PC5 pull-up on, so
# any state that re-checks the GPIO gate still passes.
#
# RAM and config-register writes only. No flash access, no halt. A power cycle
# restores everything.
set -uo pipefail
STATE=${1:-8}
SECS=${2:-30}
PUR=0x40006510
STATEVAR=0x2000015c
FLAG=0x200000e8
N=$(( SECS * 2 ))

args=( -f openocd-pi-lm3s800.cfg -c "init"
       -c "mww $PUR 0xEF"
       -c "echo {state before}" -c "mdb $STATEVAR" -c "mdb $FLAG"
       -c "echo {writing state=$STATE}"
       -c "mwb $FLAG 1" -c "mwb $STATEVAR $STATE" )
for ((i=0; i<N; i++)); do
  args+=( -c "mww $PUR 0xEF" -c "mdb $STATEVAR" -c "sleep 500" )
done
args+=( -c "echo {restoring}" -c "mww $PUR 0xCF" -c "shutdown" )
exec openocd "${args[@]}" 2>&1
