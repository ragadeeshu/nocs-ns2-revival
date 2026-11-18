#!/bin/sh
# Project-local toolchain: everything goes under tools/, nothing is installed system-wide.
#   tools/venv      Python with PlatformIO, pyserial and capstone
#   tools/pio-core  PlatformIO's packages: ARM GCC for the speaker patch; the ESP32 toolchains
#                   are fetched on the first streamer/atomclock build.
set -e
cd "$(dirname "$0")"
[ -x tools/venv/bin/python ] || python3 -m venv tools/venv
tools/venv/bin/pip install -q --upgrade pip
tools/venv/bin/pip install -q platformio pyserial capstone
PLATFORMIO_CORE_DIR="$PWD/tools/pio-core" tools/venv/bin/pio pkg install -g \
  -t "platformio/toolchain-gccarmnoneeabi@~1.120301.0"
echo "tools ready: use tools/venv/bin/python for the scripts in speaker-firmware/"
