# Buddy Webflasher

Statische Seite, die die Firmware per **Web Serial** direkt aus dem Browser auf
das Board schreibt — dasselbe Prinzip wie Kumikis Installer.

## Starten

Windows — im Explorer doppelklicken oder in der Eingabeaufforderung:

```bat
serve.cmd
```

Linux, Raspberry Pi, macOS:

```bash
./serve.sh
```

Dann <http://localhost:8123> in **Chrome, Edge oder Opera** öffnen. Firefox und
Safari können kein Web Serial, Handys auch nicht.

Port 8123 statt 8000, weil 8000 auf vielen Rechnern schon belegt ist — dann
landest du auf einem fremden Dienst statt auf dem Flasher. Ein anderer Port
geht als Argument: `serve.cmd 9000` bzw. `./serve.sh 9000`. Das Shell-Skript
sucht sich zusätzlich selbst den nächsten freien Port.

Web Serial verlangt einen sicheren Kontext: `localhost` gilt als sicher, eine
LAN-IP wie `192.168.x.x` nicht. Zum Teilen im Netz oder im Web muss die Seite
über **HTTPS** laufen — GitHub Pages, Netlify oder ein eigener Webspace mit
Zertifikat reichen. Einfach den Ordner hochladen, es ist reines HTML.

## Inhalt

```
index.html                     die Seite
manifest.json                  sagt esp-web-tools, was wohin geflasht wird
manifest-test.json             dasselbe fuer den Display-Test
firmware/buddy-*.bin           zusammengeführtes Image, flasht ab Offset 0
vendor/esp-web-tools/          esp-web-tools 10.5.2, lokal (Apache-2.0)
serve.py                       lokaler Testserver, sperrt den Browser-Cache
serve.sh / serve.cmd           Starthilfen dafuer (Linux/macOS bzw. Windows)
flash.sh / flash.cmd           flashen ohne Browser, direkt mit esptool
release.sh                     baut die Firmware neu und erzeugt das Image
```

esp-web-tools liegt bewusst lokal statt über ein CDN: so funktioniert der
Flasher auch ohne Internet, und die Version kann sich nicht unter dir ändern.

## Neue Firmware einspielen

```bash
./release.sh 0.2.0
```

Das baut `firmware/`, führt Bootloader + Partitionstabelle + boot_app0 +
Anwendung zu einem Image zusammen und trägt Version und Dateinamen in
`manifest.json` ein.

## WLAN

Die Firmware spricht **Improv Wi-Fi Serial**. Nach dem Flashen fragt
esp-web-tools von selbst nach SSID und Passwort und schickt sie über dieselbe
serielle Verbindung ans Gerät; der WLAN-Stack legt sie im NVS ab und holt sie
beim nächsten Start von dort. Kein Accesspoint, kein Neubauen.

`src/secrets.h` gibt es weiterhin — wer die Zugangsdaten fest ins Image
schreiben will, legt sie dort an. Ohne diese Datei übernimmt Improv.

## Wenn der Browser-Flasher nicht durchkommt

`Failed to initialize` heißt: der Port steht, aber der ESP32 ist nicht im
Bootloader. Die automatische Reset-Schaltung über DTR/RTS hakt auf manchen
Boards. Von Hand, und zwar in dieser Reihenfolge:

1. `BOOT` gedrückt halten
2. `RST` kurz tippen, loslassen
3. `BOOT` **weiter halten** und jetzt erst **Installieren** klicken
4. `BOOT` loslassen, sobald der Fortschrittsbalken läuft

Beide Taster sitzen oben links auf der Rückseite, `RST` oben, `BOOT` darunter.

Hilft das nicht, flasht `flash.cmd` (Windows) bzw. `./flash.sh` dasselbe Image
mit esptool direkt — ohne Web Serial, dafür mit einer brauchbaren
Fehlermeldung statt eines Dialogs.

## Falsche Version im Installer-Dialog?

Fragt der Dialog nach einer Version, die laengst ersetzt ist, liest er ein
altes `manifest.json`. Zwei Ursachen kommen in Frage: ein Ordner aus einem
frueheren Download, oder der Browser-Cache.

`serve.py` schreibt die Version beim Start in die Konsole, und jede Antwort
traegt `Cache-Control: no-store`. Damit faellt beides sofort auf. Die Seite
selbst nennt die Version ebenfalls, direkt unter dem Button.
