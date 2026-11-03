#!/bin/bash
# Read-only LM3S800 flash dump. Run on the Raspberry Pi, as root (GPIO access).
#
# Safe by construction: halt + dump_image only. No erase, no write, no unlock.
# If the part is read-protected this will fail to read -- that is the expected
# failure, and the correct response is to stop, not to escalate.
set -euo pipefail
OUT=${1:-lm3s800-flash.bin}
SIZE=${2:-0x10000}     # LM3S800 has 64 KB flash at 0x00000000

echo "Dumping $SIZE bytes from 0x0 to $OUT ..."
echo "(halts the MCU, then resumes it -- the LED freezes briefly and recovers)"
echo
openocd -f openocd-pi-lm3s800.cfg \
  -c "init" \
  -c "halt" \
  -c "flash probe 0" \
  -c "flash info 0" \
  -c "dump_image $OUT 0x00000000 $SIZE" \
  -c "resume" \
  -c "shutdown"

echo
ls -l "$OUT"
echo "sha256: $(sha256sum "$OUT" | cut -d' ' -f1)"
echo
echo "Sanity check -- a good dump should NOT be all 0xFF or all 0x00."
echo "First 32 bytes (expect a stack pointer ~0x2000xxxx then reset vector):"
od -An -tx1 -N 32 "$OUT"
echo
echo "Distinct byte values (1 or 2 means the read failed / part is protected):"
od -An -tx1 -v "$OUT" | tr -s " " "\n" | sort -u | grep -c .
echo
echo "Strings we already know from the UART log -- these MUST appear:"
for s in "Power On" "Switch to" "BCO_Init" "Fullsound" "MasterVolume" "nocs"; do
  printf "  %-14s : " "$s"
  if strings -n 4 "$OUT" | grep -qF "$s"; then echo "FOUND"; else echo "missing"; fi
done
