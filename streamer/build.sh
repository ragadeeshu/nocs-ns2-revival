#!/bin/sh
# Build (and with -t upload, flash) the Nocs firmware with the project-local PlatformIO.
# NOCS_ENV=nocs-nowifi selects the diagnostic build.
cd "$(dirname "$0")"
ROOT=$(cd .. && pwd)
PLATFORMIO_CORE_DIR="$ROOT/tools/pio-core" exec "$ROOT/tools/venv/bin/pio" run -d airplay-esp32 -e "${NOCS_ENV:-nocs}" "$@"
