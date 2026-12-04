#!/usr/bin/env bash
# Flashen ohne Browser, direkt mit esptool.  Aufruf: ./flash.sh [/dev/ttyUSB0]
set -euo pipefail
cd "$(dirname "$0")"
python3 -m esptool version >/dev/null 2>&1 || pip install --quiet esptool
PORTARG=()
[ $# -gt 0 ] && PORTARG=(--port "$1")
echo "Startet das Schreiben nicht: BOOT halten, RST tippen, BOOT weiter halten."
exec python3 -m esptool --chip esp32 "${PORTARG[@]}" --baud 460800 \
  --before default_reset --after hard_reset \
  write_flash -z --flash_mode dio --flash_freq 40m --flash_size 4MB \
  0x0 firmware/buddy-0.1.0-esp32-2432S024R.bin
