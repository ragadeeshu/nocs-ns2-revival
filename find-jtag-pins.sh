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
adapter gpio tck $1 -chip 0
adapter gpio tms $2 -chip 0
adapter gpio tdi $3 -chip 0
adapter gpio tdo $4 -chip 0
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

# Most-likely orderings first, so a correct hit usually lands in the first few
# attempts. This matters when running without series resistors: the risk is driving
# a Pi output into the MCU's TDO, and fewer wrong attempts means less exposure.
#
# Wiring: GPIO11=pin2, GPIO25=pin3, GPIO10=pin4, GPIO9=pin5
# Printed as: tck tms tdi tdo
LIKELY=(
  "25 11 9 10"   # pins 2-5 = TMS TCK TDO TDI  (ARM 10-pin order, GNDs removed)
  "11 25 10 9"   # pins 2-5 = TCK TMS TDI TDO  (straightforward order)
  "25 11 10 9"   # pins 2-5 = TMS TCK TDI TDO
  "11 25 9 10"   # pins 2-5 = TCK TMS TDO TDI
)

permute() {   # print all orderings of the 4 gpios, likely ones first
  local a=("$@")
  local seen=""
  for p in "${LIKELY[@]}"; do echo "$p"; seen="$seen|$p"; done
  for i in 0 1 2 3; do for j in 0 1 2 3; do [ $j = $i ] && continue
    for k in 0 1 2 3; do { [ $k = $i ] || [ $k = $j ]; } && continue
      for l in 0 1 2 3; do { [ $l = $i ] || [ $l = $j ] || [ $l = $k ]; } && continue
        cand="${a[$i]} ${a[$j]} ${a[$k]} ${a[$l]}"
        case "$seen" in *"|$cand"*) continue ;; esac
        echo "$cand"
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
