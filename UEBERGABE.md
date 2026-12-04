# Buddy — Übergabe an eine neue Sitzung

Stand 4. Dezember 2026. Alles, was eine neue Sitzung wissen muss, um
weiterzubauen, ohne die bereits gelösten Probleme noch einmal zu lösen.

Projektordner: `/home/user/buddy`

---

## 1. Was das ist

Ein Tischgerät nach dem Vorbild von [kumiki.xyz](https://kumiki.xyz/):
animiertes Gesicht mit Augen und Mund, Uhr, Timer, Pomodoro — dazu
Meldungen aus Home Assistant (Klingel, Türen, Waschmaschine). Hochkant,
USB-C unten, die Augen schauen über den Stecker.

Zwei Umsetzungen derselben Oberfläche:

- **Simulator** in Python/pygame (`buddy.py`) — zum Entwerfen am Rechner
- **Firmware** in C++/LovyanGFX (`firmware/`) — auf dem Gerät

Beide teilen Formtabellen und Maße, damit der Simulator aussagekräftig
bleibt. Wer die eine ändert, muss die andere nachziehen.

---

## 2. Die Hardware

**Sunton ESP32-2432S024R**, von AliExpress (Händler DIYUSER), ca. 2,4".

| | |
| --- | --- |
| MCU | ESP32-WROOM-32, 240 MHz, 4 MB Flash, **kein PSRAM** |
| Display | 240 × 320, **ST7789** |
| Touch | XPT2046, **resistiv**, teilt sich den SPI mit dem Display |
| Weiteres | microSD, RGB-LED, LDR, Lautsprecher (SC8002B), Akku-JST |
| USB | USB-C über CH340 |

### Der wichtigste Einzelbefund

**Der Treiber ist ST7789, nicht ILI9341.** Die Unterlagen des Herstellers,
die Community-Datenbanken und der Produkttitel sagen alle ILI9341. Das
Board ist aber treiberagnostisch — der Schaltplan zeigt nur einen 18-poligen
FPC-Steckverbinder, bestückt wird, was gerade da ist. Zwei Tage gingen für
gespiegelte, verschobene und doppelte Bilder drauf, bis ein Treibertest auf
dem Gerät selbst die Frage beantwortet hat.

Richtig ist: **ST7789 + `DISPLAY_ROTATION=0`**. In `firmware/src/board.h`
steht dafür eine Weiche: ohne Angabe ST7789, mit `-D PANEL_ILI9341` die
andere Bestückung. Wer ein zweites Board kauft, kann also wieder beides
antreffen — der Treibertest im Webflasher klärt das in einer Minute.

LovyanGFX-Rotation: **0–3 drehen, 4–7 drehen und spiegeln**. Wer mit
Rotation gegen ein Spiegelbild kämpft, kämpft gegen den falschen Treiber.

---

## 3. Ordner

```
buddy/
├── buddy.py, face.py, views.py, theme.py,   ← Simulator (pygame)
│   icons.py, bell.py, notify_server.py,
│   widget_runtime.py, widgets/
├── firmware/                                ← PlatformIO
│   ├── platformio.ini
│   ├── src/  main.cpp, board.h, face.h, icons.h, bell.h,
│   │         portal.cpp/.h, font_*.h, *_test.cpp
│   └── tools/mkfont.py
├── webflasher/                              ← ESP Web Tools
│   ├── index.html, manifest*.json, serve.py/.sh/.cmd,
│   │   flash.sh/.cmd, release.sh
│   └── firmware/*.bin
├── gehaeuse/                                ← OpenSCAD + STL
│   ├── case.scad, check.py, *.stl, referenz/
├── README.md, HOMEASSISTANT.md, UEBERGABE.md
```

---

## 4. Firmware

PlatformIO, `espressif32@6.9.0` (Arduino-Core 2.0.17), LovyanGFX 1.1.16,
ImprovWiFiLibrary 0.0.4. Standard-Env `esp32-2432S024R`; daneben
`rotationtest`, `drivertest`, `fittest` für die Diagnose.

**Ansichten:** Gesicht · Uhr · Timer · Pomodoro · Netz. Tippen oben oder
unten (je 14 % der Höhe) blättert.

**Gesicht:** sieben Stimmungen, Blinzeln, Blickwandern, Atmen. Der Mund
folgt dem Blick mit Faktor 0,6.

**Meldungen:** bis zu vier gleichzeitig, Wechsel alle 4 Sekunden, Punkte
unten zeigen die Anzahl. Ein Tipper stellt alle für 30 Sekunden zurück —
er löscht sie bewusst **nicht**, denn eine offene Tür soll wieder
auffallen. 15 Symbole in `icons.h`.

**Netz:** Improv über USB, dazu ein eigener Accesspoint „Buddy-XXXX" mit
Captive Portal. Unter `/meldungen` lassen sich bis zu sechs Vorlagen
anlegen (Kürzel, Text, Symbol, Dauer), gespeichert in NVS unter dem
Schlüssel `presets` als `id|title|kind|secs`.

### Bauen und flashen

```bash
cd firmware && pio run -e esp32-2432S024R
```

```bash
cd webflasher && ./release.sh
```

`release.sh` baut alle Envs, führt die Images zusammen, erzeugt das
Update-Image und schreibt die Version an drei Stellen in `index.html`.

### Zwei Fallen beim Flashen

**„Failed to initialize"** — die BOOT-Taste muss **durchgehend** gedrückt
bleiben: BOOT halten, RST kurz antippen, BOOT weiter halten, *dann* erst
im Browser auf INSTALL klicken. Erst nach dem Verbindungsaufbau loslassen.

**`esptool merge_bin` füllt Lücken mit 0xFF.** Das Vollimage überschreibt
damit auch NVS bei 0x9000 — WLAN-Zugangsdaten und Vorlagen sind weg.
Deshalb gibt es im Webflasher den Knopf **„Nur aktualisieren"**: ein
zweites Manifest, das allein die App bei 0x10000 schreibt. Der normale Weg
für jedes Update an einem eingerichteten Gerät.

### Schriften

Die Adafruit-FreeSans-Schriften decken nur 0x20–0x7E ab — **keine
Umlaute**. „Eingangstür" wurde zu „Eingangst r". `firmware/tools/mkfont.py`
erzeugt deshalb Latin-1-Schriften (0x20–0xFF, 0x7F–0x9F übersprungen) aus
TTF über PIL. Wichtig: `ImageFont.Layout.BASIC`, sonst scheitert raqm an
den C1-Steuerzeichen. Ergebnis: `font_bold17.h`, `font_sans16.h`,
`font_sans12.h`.

---

## 5. Webflasher

```bash
cd webflasher && ./serve.py        # oder serve.cmd unter Windows
```

Standardport **8123**, nicht 8000 — auf dem Rechner des Nutzers belegt ein
WCF-Dienst die 8000. Web Serial braucht einen sicheren Kontext, also
`localhost` oder HTTPS; in einem Claude-Artifact funktioniert es nicht.

Knöpfe: Buddy installieren · Nur aktualisieren · Feintest · Treibertest ·
Display-Test.

**Alte Firmware trotz neuem Build?** Der Browser hatte das Manifest
zwischengespeichert. Gelöst mit `no-store`-Kopfzeilen in `serve.py`,
`?v=<version>` an der Manifest-URL, der Anzeige der echten Version aus dem
Manifest und einer Warnung bei Abweichung.

---

## 6. Gehäuse

OpenSCAD, `gehaeuse/case.scad`, vier Teile: `front`, `back`, `stand`,
`passtest`. Außenmaß **48,0 × 79,1 × 15,0 mm**.

Alle Maße sind am echten Board mit dem Messschieber genommen:
Platine 43,3 × 74,4 × 1,6 · Glas 43,3 × 59,6 × 3,5 (Streifen oben und
unten je 7,4, Glas sitzt mittig) · Rückseite 6,1 · USB-Mitte 17,6 ab Kante.

### Die Koordinatenregel — bitte lesen, bevor etwas verschoben wird

```
+Z zeigt nach HINTEN ins Gehäuse, +Y nach OBEN. Das System ist damit
rechtshändig, und +X liegt für jemanden, der von VORNE auf das Display
schaut, LINKS. Positionen von dort also direkt übernehmen und NICHT
spiegeln.
```

Diese Regel steht so auch im `case.scad`. Ein erster Druck kam mit exakt
spiegelverkehrten Ausschnitten heraus — USB verdeckt, SD halb zu.

### check.py vor jedem Druck

```bash
cd gehaeuse && python3 check.py
```

Prüft Mannigfaltigkeit, **Füllgrad** (über 60 % = Fehler) und vergleicht
die STL-Bounding-Boxen gegen die `MASSE`-Ausgabe aus OpenSCAD.

Jeder dieser Tests kam aus einem echten Fehldruck:

- **Füllgrad** — ein `union() {` direkt hinter `difference() {` hat alle
  Ausschnitte verschluckt; das front.stl war ein massiver Block.
- **MASSE-Abgleich** — Vorder- und Rückteil passten nicht zusammen, weil
  sie aus verschiedenen Ständen stammten.
- Der Deckelfalz saß 3,5 mm im Bauraum, die Querrippen durchdrangen die
  Platine um 1,1 mm. Jetzt: bündiger Falz plus vier Ø4,0-Auflagepunkte an
  den Montagelöchern, weit weg vom ESP32-Modul und den Steckern.
  `assert`s im SCAD halten das fest.

`screws = false` ist die klemmende Vorgabe. Der Händlerordner
`referenz/` enthält Maßzeichnung, zwei Schaltpläne und `User_Setup.h`.

---

## 7. Home Assistant — fertig verdrahtet

HA 2026.11.3. Der Buddy hat die feste IP **192.168.11.18** (in der Firewall
hinterlegt). Vollständige Beschreibung in `HOMEASSISTANT.md`.

In `configuration.yaml` stehen `rest_command.buddy_meldung` und
`rest_command.buddy_zurueck` — beide unter **einem** `rest_command:`-
Schlüssel, sonst nimmt HA nur den letzten.

An fünf **bestehende** Automationen wurde je eine Aktion **hinten**
angehängt, alle mit `continue_on_error: true`; Auslöser und vorhandene
Aktionen sind unberührt:

| Meldung | Automation | Kürzel | Symbol | Dauer |
| --- | --- | --- | --- | --- |
| Es klingelt | Klingel – gedrückt | `klingel` | `bell` | 20 s |
| Eingangstür offen | Eingangstür – geöffnet | `haustuer` | `door` | steht |
| Gartentür offen | Alarmanlage – Zentrale, Zweig `gartentuer_ansage` | `gartentor` | `gate` | steht |
| Garage offen | Garagentor – geöffnet | `garage` | `garage` | steht |
| Waschmaschine fertig | Waschmaschine – gestartet / fertig | `wasch` | `washer` | steht |

Dazu **eine neue** Automation `automation.buddy_zustande_zuruckziehen`:
drei `door.closed`-Auslöser, die Trigger-Kennung *ist* das Kürzel, eine
einzige Aktion `rest_command.buddy_zurueck` mit `{{ trigger.id }}`.
Die Waschmaschine räumt sich selbst auf — `wasch` wird beim nächsten
*gestartet* zurückgezogen.

Geprüft mit einer echten Testmeldung: beide Befehle antworten `200 ok`.

### Die Entitäten

```
binary_sensor.0x00158d0009f3d12a_contact   Eingangstür
binary_sensor.gartentur_contact            Gartentür
binary_sensor.garage_contact               Garage
sensor.steckdose_waschmaschine_unten_power Waschmaschine
```

Die Gartentür hat **keine** eigene Automation — ihr Kontakt löst in der
Alarm-Zentrale den Zweig `gartentuer_ansage` aus, der ohne Alarm-Bedingung
immer läuft.

### Beim Arbeiten an HA

Vor jedem Schreibzugriff `ha_get_skill_guide()` lesen und den
Bestätigungsschlüssel als `BestPracticeKey` mitgeben; danach
`MandatoryBPS=false`. Für Änderungen an bestehenden Automationen
`python_transform` statt `config` — das ändert chirurgisch, statt zu
ersetzen.

---

## 8. Offene Punkte

**`FW_VERSION` — erledigt in 0.7.2.** Die als 0.7.1 ausgelieferte Firmware
meldete intern noch `"0.7.0"`. Jetzt steht in `main.cpp` Zeile 49 `"0.7.2"`,
neu gebaut mit `release.sh 0.7.2`; Gerät und Webflasher zeigen dieselbe
Nummer. Bei jedem Release: zuerst `FW_VERSION`, dann `release.sh <version>`
mit derselben Nummer.

**Bei scharfer Alarmanlage schweigt die Eingangstür.** Die Alarm-Zentrale
schaltet `automation.eingangstur_offen` beim Scharfschalten ab
(`stop_actions: true`). Der Buddy zeigt die Eingangstür dann nicht; Telegram
meldet sie als Alarm. So gewollt — falls nicht, muss die Buddy-Aktion in
den Alarm-Zweig umziehen.

**Drei Automationen lösen über `device_id` aus** (Klingel, Eingangstür,
Garage). Eine Geräte-ID ändert sich, wenn ein Zigbee-Gerät neu angelernt
wird, und dann läuft die Automation still ins Leere. Betrifft auch die
vorhandenen Telegram-Meldungen. Die Entitäten sind bekannt, der Umbau auf
`entity_id` wäre eine kleine Sache — der Nutzer hat ihn noch nicht
beauftragt.

**Gartentür-Vorlage.** Auf dem Gerät unter `/meldungen` sollte die Zeile
`gartentor` eingetragen sein, falls noch nicht geschehen.

### Angedacht, nicht gebaut

- microSD nutzen, falls der Flash eng wird (Belegung zuletzt 76,7 %)
- Widgets aus `widgets/*.json` auf der Firmware (im Simulator vorhanden)
- Zugriffsschlüssel für `/notify` scharfschalten

---

## 9. Arbeitsweise, die sich bewährt hat

- **Fragen am Gerät beantworten, nicht aus Unterlagen.** Der Treibertest
  hat in einer Minute geklärt, worüber Produktseiten und Datenbanken
  falsch lagen.
- **Jeder Fehldruck wurde ein Test.** `check.py` ist aus drei verpatzten
  Gehäusen entstanden und fängt sie jetzt vor dem Drucker ab.
- **Deutsche Oberfläche, deutsche Dateinamen** — der Nutzer arbeitet auf
  Deutsch, Umlaute inklusive. Deshalb der Aufwand mit den Schriften.
- **An fremden Automationen nur anhängen**, nie umbauen. Da hängen
  Durchsagen, Telegram und Kamerabilder dran, die funktionieren müssen.
