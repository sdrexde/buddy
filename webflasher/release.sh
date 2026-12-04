#!/usr/bin/env bash
# Baut beide Firmwares und fuehrt sie zu flashbaren Images fuer den Webflasher
# zusammen: die Anwendung und den Display-Test.
set -euo pipefail
cd "$(dirname "$0")/.."
VERSION="${1:-0.1.0}"

BOOT0="$HOME/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
ESPTOOL="$HOME/.platformio/packages/tool-esptoolpy/esptool.py"

merge() {           # merge <env> <ziel>
  local env="$1" out="$2" b="firmware/.pio/build/$1"
  pio run -d firmware -e "$env"
  python3 "$ESPTOOL" --chip esp32 merge_bin -o "$out" \
    --flash_mode dio --flash_freq 40m --flash_size 4MB \
    0x1000 "$b/bootloader.bin" \
    0x8000 "$b/partitions.bin" \
    0xe000 "$BOOT0" \
    0x10000 "$b/firmware.bin"
}

APP="webflasher/firmware/buddy-${VERSION}-esp32-2432S024R.bin"
UPD="webflasher/firmware/update-${VERSION}-esp32-2432S024R.bin"
TEST="webflasher/firmware/displaytest-esp32-2432S024.bin"
DRV="webflasher/firmware/drivertest-esp32-2432S024.bin"
FIT="webflasher/firmware/feintest-esp32-2432S024.bin"
merge esp32-2432S024R "$APP"

# Nur die Anwendung, ohne Bootloader und Partitionstabelle. Das
# zusammengefuehrte Image oben beginnt bei 0x0 und ueberschreibt dabei NVS
# bei 0x9000 mit 0xFF -- WLAN, Touch-Kalibrierung, Rotation und Vorlagen
# waeren weg. Diese Datei wird bei 0x10000 geschrieben und laesst NVS in Ruhe.
cp "firmware/.pio/build/esp32-2432S024R/firmware.bin" "$UPD"
merge rotationtest "$TEST"
merge drivertest "$DRV"
merge fittest "$FIT"

python3 - "$VERSION" "$APP" <<'PY'
import json, sys
version, app = sys.argv[1], sys.argv[2]
m = json.load(open('webflasher/manifest.json'))
m['version'] = version
m['builds'][0]['parts'][0]['path'] = app.split('webflasher/', 1)[1]
json.dump(m, open('webflasher/manifest.json', 'w'), indent=2, ensure_ascii=False)
open('webflasher/manifest.json', 'a').write('\n')
print('manifest.json auf', version, 'gesetzt')
PY
# Versionsnummer in die Seite schreiben, damit Seite und Manifest nicht
# auseinanderlaufen koennen -- genau das hat eine alte Firmware einmal
# unbemerkt durchgelassen.
python3 - "$VERSION" <<'SYNC'
import re, sys
version = sys.argv[1]
p = 'webflasher/index.html'
s = open(p).read()
s = re.sub(r'manifest="manifest\.json\?v=[^"]*"',
           'manifest="manifest.json?v=%s"' % version, s)
s = re.sub(r'var ERWARTET = "[^"]*";', 'var ERWARTET = "%s";' % version, s)
s = re.sub(r'<span id="ver2">[^<]*</span>',
           '<span id="ver2">%s</span>' % version, s)
s = re.sub(r'manifest="manifest-update\.json\?v=[^"]*"',
           'manifest="manifest-update.json?v=%s"' % version, s)
open(p, 'w').write(s)
print('index.html auf', version, 'gesetzt')
SYNC

python3 - "$VERSION" "$UPD" <<'UPDM'
import json, sys
version, upd = sys.argv[1], sys.argv[2]
m = {
    "name": "Buddy Update",
    "version": version,
    "new_install_prompt_erase": False,
    "builds": [{"chipFamily": "ESP32",
                "parts": [{"path": upd.split("webflasher/", 1)[1],
                           "offset": 0x10000}]}],
}
json.dump(m, open("webflasher/manifest-update.json", "w"), indent=2)
open("webflasher/manifest-update.json", "a").write("\n")
print("manifest-update.json auf", version, "gesetzt")
UPDM

echo "fertig: $APP"
echo "fertig: $UPD"
echo "fertig: $TEST"
echo "fertig: $DRV"
echo "fertig: $FIT"
