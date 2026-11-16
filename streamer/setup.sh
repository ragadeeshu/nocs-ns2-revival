#!/bin/sh
# Fetch airplay-esp32 at the pinned revision, link the Nocs board files into it and
# apply the Nocs patches. Safe to re-run.
set -e
cd "$(dirname "$0")"
REV=35be6fcb58f7224a50b9f8500482fa8a2a989307   # v0.3.0, 2026-11-12
[ -d airplay-esp32 ] || git clone -q https://github.com/rbouteiller/airplay-esp32.git airplay-esp32
git -C airplay-esp32 fetch -q origin
git -C airplay-esp32 checkout -q "$REV"
git -C airplay-esp32 submodule update --init --recursive -q
ln -sf ../user_platformio.ini airplay-esp32/user_platformio.ini
ln -sf ../../sdkconfig.user.nocs airplay-esp32/config/sdkconfig.user.nocs
for p in patches/*.patch; do
  [ -e "$p" ] || continue
  if git -C airplay-esp32 apply --reverse --check "../$p" 2>/dev/null; then
    echo "already applied: $p"
  else
    git -C airplay-esp32 apply "../$p" && echo "applied: $p"
  fi
done
