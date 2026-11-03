#!/bin/bash
# Brute-force the JTAG signal order on the LM3S800's 6-pin header.
#
# Wire once, permute in software. Physical wiring (each via a 220 ohm resistor):
#     Pi GPIO 11 -> header pin 2
#     Pi GPIO 25 -> header pin 3
#     Pi GPIO 10 -> header pin 4
#     Pi GPIO  9 -> header pin 5
#     Pi GND     -> header pin 6
#     Pi 3.3V    -> NOT CONNECTED (the speaker powers itself)
#
# Speaker must be powered on. Run as root on the Pi.
#
# Read-only: this only reads the JTAG IDCODE. No halt, no erase, no write.
set -uo pipefail

GPIOS=(11 25 10 9)
DRIVER=${DRIVER:-linuxgpiod}      # or: bcm2835gpio
PERIPH=${PERIPH:-0x3F000000}      # Pi 2 = 0x3F000000, Pi 1 = 0x20000000
CM3_IDCODE="0x3ba00477"
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT

emit_cfg() {   # $1=tck $2=tms $3=tdi $4=tdo
  if [ "$DRIVER" = "bcm2835gpio" ]; then
    cat <<CFG
adapter driver bcm2835gpio
bcm2835gpio peripheral_base $PERIPH
bcm2835gpio jtag_nums $1 $2 $3 $4
CFG
  else
    cat <<CFG
adapter driver linuxgpiod
adapter gpio tck -chip 0 $1
adapter gpio tms -chip 0 $2
adapter gpio tdi -chip 0 $3
adapter gpio tdo -chip 0 $4
CFG
  fi
  cat <<CFG
adapter speed 100
transport select jtag
jtag newtap target cpu -irlen 4 -expected-id $CM3_IDCODE
init
scan_chain
shutdown
CFG
}

permute() {   # print all orderings of the 4 gpios
  local a=("$@")
  for i in 0 1 2 3; do for j in 0 1 2 3; do [ $j = $i ] && continue
    for k in 0 1 2 3; do { [ $k = $i ] || [ $k = $j ]; } && continue
      for l in 0 1 2 3; do { [ $l = $i ] || [ $l = $j ] || [ $l = $k ]; } && continue
        echo "${a[$i]} ${a[$j]} ${a[$k]} ${a[$l]}"
  done; done; done; done
}

echo "Trying 24 orderings with driver=$DRIVER ..."
echo
n=0
while read -r tck tms tdi tdo; do
  n=$((n+1))
  emit_cfg "$tck" "$tms" "$tdi" "$tdo" > "$TMP/try.cfg"
  out=$(timeout 15 openocd -f "$TMP/try.cfg" 2>&1)
  id=$(grep -oiE 'tap/device found: 0x[0-9a-f]{8}|UNEXPECTED: 0x[0-9a-f]{8}' <<<"$out" \
       | grep -oiE '0x[0-9a-f]{8}' | head -1)
  status="-"
  if [ -n "$id" ] && [ "${id,,}" != "0x00000000" ] && [ "${id,,}" != "0xffffffff" ]; then
    status="*** IDCODE $id ***"
  fi
  printf "%2d/24  tck=%-2s tms=%-2s tdi=%-2s tdo=%-2s  %s\n" "$n" "$tck" "$tms" "$tdi" "$tdo" "$status"
  if [ "$status" != "-" ]; then
    echo
    echo "FOUND IT. Map back to header pins using the wiring above:"
    echo "  GPIO 11 = pin 2, GPIO 25 = pin 3, GPIO 10 = pin 4, GPIO 9 = pin 5"
    echo "  => TCK=GPIO$tck  TMS=GPIO$tms  TDI=GPIO$tdi  TDO=GPIO$tdo"
    echo
    echo "Full OpenOCD output:"; echo "$out"
    exit 0
  fi
done < <(permute "${GPIOS[@]}")

echo
echo "No IDCODE on any ordering. Check: speaker powered on? GND connected to pin 6?"
echo "Try DRIVER=bcm2835gpio (set PERIPH=0x20000000 on a Pi 1), and shorten the wires."
