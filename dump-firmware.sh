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
openocd -f openocd-pi-lm3s800.cfg \
  -c "init" \
  -c "halt" \
  -c "dump_image $OUT 0x00000000 $SIZE" \
  -c "shutdown"

echo
ls -l "$OUT"
echo "sha256: $(sha256sum "$OUT" | cut -d' ' -f1)"
echo
echo "Sanity check -- a good dump should NOT be all 0xFF or all 0x00:"
od -An -tx1 -N 32 "$OUT"
