# Buddy — Desk-Companion (Kumiki-artig), Eigenbau

Ein Simulator für einen kleinen Schreibtisch-Begleiter mit Gesicht, Uhr, Timer,
Pomodoro und Widgets — lauffähig auf dem Raspberry Pi oder jedem Desktop,
gedacht als Vorstufe zur ESP32-Firmware.

## Starten

```bash
pip install pygame
python3 buddy.py
```

| Option | Wirkung |
| --- | --- |
| `--scale 1 --fullscreen` | für das Pi-Display (320×480 nativ) |
| `--fast 60` | Timer/Pomodoro 60× schneller, zum Testen der Phasenwechsel |
| `--light` | helles Theme |
| `--shot gesicht:happy,uhr --out shots` | Ansichten headless als PNG rendern |

Steuerung: ↑/↓ oder wischen = Ansicht wechseln · Tap/Klick = Aktion ·
`SPACE` Start/Pause · `R` Reset · `M` Stimmung · `T` Theme · `A` Akzentfarbe ·
`Q` Ende.

## Aufbau

```
theme.py            Farben, Fonts, Zeichen-Helfer (rrect, arc, ring)
face.py             Gesicht: 7 Stimmungen mit Mund, Blinzeln, Blickdrift, Atmen
bell.py             gezeichnete Glocke fuer die Klingel-Meldung
notify_server.py    nimmt /notify entgegen, wie das Geraet
views.py            Gesicht / Uhr / Timer / Pomodoro / Widget-Renderer
widget_runtime.py   JSON-Widgets laden, HTTPS holen, $.pfad.aufloesen
widgets/*.json      je eine Datei pro Widget
buddy.py            App-Loop, Ansichtswechsel, Eingabe, Screenshot-Modus
```

Zwei Regeln halten den Code portierbar:

1. **Keine Bitmaps.** Alles ist Rechteck, Kreis, Bogen, Text — genau das, was
   LovyanGFX/TFT_eSPI auf dem ESP32 auch kann. Der `arc()`-Helfer zeichnet
   dicke Bögen als Punktkette, weil es auf dem Display kein `fillArc` gibt.
2. **Widgets sind Daten, kein Code.** Eine JSON-Datei beschreibt Zeilen
   (`big`, `value`, `bar`, `label`, `note`) und optional eine HTTPS-Quelle mit
   Pfaden wie `$.current.temperature_2m`. Das kann die Firmware später mit
   ArduinoJson genauso parsen. Erst wenn das nicht mehr reicht, lohnt ein
   Lua-Interpreter auf dem Gerät.

Neues Widget = neue Datei in `widgets/`, kein Code-Änderung nötig.

## Ordner

```
buddy.py, face.py, views.py, …   Simulator (Python, laeuft auf dem Pi)
widgets/                         Widget-Definitionen als JSON
firmware/                        ESP32-Firmware (PlatformIO, C++)
webflasher/                      Flashen per Browser, ohne Toolchain
gehaeuse/                        3D-Druck, parametrisch in OpenSCAD
gehaeuse/referenz/               Massezeichnung und Schaltplaene des Herstellers
```

## Zielhardware

Sunton **ESP32-2432S024R**: ESP32-WROOM-32, 2,4″ ILI9341 240×320, resistiver
Touch (XPT2046, mit Stift), kein PSRAM. Die Firmware dafür liegt in
`firmware/` — siehe `firmware/README.md`.

Deshalb ist die Standardauflösung des Simulators 240×320. `--size 320x480`
schaltet auf ein größeres 3,5″-Display um; das Layout rechnet sich selbst um.

## Home Assistant

Der Buddy zeigt eine schwingende Glocke, wenn es an der Tür klingelt. Home
Assistant ruft dafür nur eine Adresse auf dem Gerät auf — siehe
[HOMEASSISTANT.md](HOMEASSISTANT.md).

## Noch offen

1. Widgets aus `widgets/*.json` in der Firmware rendern — derzeit nur im
   Simulator.
2. OTA-Update. Der Flash ist mit 75 % allerdings schon gut gefüllt; für zwei
   Partitionen müsste die Netzwerksuche abgespeckt werden.
4. Gehäuse steht in `gehaeuse/` — vor dem großen Druck `passtest.stl` drucken
   und die sechs noch geschätzten Maße prüfen.

## Rechtliches

Kumiki (kumiki.xyz) steht unter einer eigenen „Persönlichen Nutzungslizenz":
drucken und benutzen ja, verändern/weitergeben/verkaufen nicht. Dieses Projekt
übernimmt **keine** Dateien, Modelle oder Code von dort — nur die Produktidee,
und die ist nicht geschützt. Wer Teile verkaufen oder veröffentlichen will,
baut von Grund auf neu, so wie hier.
