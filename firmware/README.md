# Buddy-Firmware — Sunton ESP32-2432S024R

Portierung des Simulators auf das Board, das du in der Hand hast.

## Board

| | |
| --- | --- |
| Controller | ESP32-WROOM-32, 240 MHz, 4 MB Flash, **kein PSRAM**, ~320 KB RAM |
| Display | 2,4″ **ST7789**, 240×320, SPI (SPI2) |
| Touch | XPT2046, **resistiv**, am selben SPI-Bus (der Stift gehört dazu) |
| Extras | microSD, RGB-LED, Fotowiderstand, Lautsprecher-Anschluss, Akku-Anschluss, USB-C |

### Pinbelegung

| Funktion | GPIO | | Funktion | GPIO |
| --- | --- | --- | --- | --- |
| TFT SCLK | 14 | | SD CS | 5 |
| TFT MOSI | 13 | | SD SCLK / MISO / MOSI | 18 / 19 / 23 |
| TFT MISO | 12 | | RGB-LED R / G / B | 4 / 16 / 17 (LOW = an) |
| TFT CS | 15 | | Fotowiderstand | 34 (nur Eingang) |
| TFT DC | 2 | | Lautsprecher | 26 |
| Backlight (PWM) | 27 | | Touch CS | 33 |
| | | | Touch IRQ | 36 (nur Eingang) |

Die beiden JST-Buchsen an der rechten Kante (CN1, P3) führen 3V3, GND und ein
paar freie GPIOs heraus — Aufdruck auf der Platine lesen, GPIO 34/35/36 können
nur Eingang. Der Lautsprecher kommt an die JST-Buchse an der Unterkante.

## Bauen und flashen

WLAN wird nicht im Quelltext eingetragen, sondern auf einem von zwei Wegen:

- **Eigener Accesspoint.** Ohne gespeicherte Zugangsdaten — oder wenn die
  Verbindung scheitert — macht das Gerät das Netz `Buddy-XXXX` auf und
  beantwortet jede Adresse mit einem Formular. Netzname, Passwort und Adresse
  stehen in der Ansicht **NETZ** auf dem Display. Danach bleibt der Webserver
  auch im Heimnetz erreichbar.
- **Improv Wi-Fi Serial**, direkt aus dem Installer im Browser.

Beide legen dieselben Werte in den Preferences ab. Wer es doch fest
einkompilieren will:

```bash
cp src/secrets.h.example src/secrets.h
```

```bash
pio run -t upload && pio device monitor
```

Ohne WLAN startet die Firmware trotzdem, die Uhr zeigt dann `--:--`.

## Erster Start

Beim ersten Einschalten läuft die **Touch-Kalibrierung**: nacheinander die vier
Ecken mit dem Stift antippen. Die Werte landen in den Preferences (NVS) und
werden danach geladen. Neu kalibrieren: beim Einschalten den Stift aufs Display
drücken.

Ausrichtung und Controller sind inzwischen am Gerät ermittelt: **ST7789,
Rotation 0**. Beides steht in `platformio.ini`. Dieselbe Platine gibt es auch
mit ILI9341 — dafür `-D PANEL_ILI9341` ergänzen. Die Rotation lässt sich
jederzeit am Gerät mit dem `BOOT`-Taster umstellen, sie wird gespeichert.

## Aufbau

```
src/board.h     Display-, Touch- und Pin-Konfiguration (LovyanGFX)
src/face.h      Gesicht: 7 Stimmungen mit Mund, Blinzeln, Blickdrift
src/portal.h    WLAN-Einrichtung über eigenen Accesspoint mit Weboberfläche
src/main.cpp    Ansichten, Touch-Zonen, WLAN/NTP, Helligkeit, Lautsprecher
```

Zwei Entscheidungen, die aus der Hardware folgen:

**Touch-Zonen statt Wischen.** Resistiver Touch kennt nur einen Punkt und
braucht Druck. Tap oben = vorige Ansicht, Tap unten = nächste, Tap in die Mitte
= Aktion. Ausgelöst wird beim Loslassen, das prellt weniger.

**Sprite nur für ein Band.** Ohne Doppelpufferung flackern die Augen. Ein
Vollbild-Sprite bräuchte 240×320×2 = 150 KB und passt neben dem WLAN-Stack
nicht ins RAM. Die Firmware legt deshalb ein Sprite über die 170 bewegten
Zeilen (~82 KB) an — und zwar vor `WiFi.begin()`, solange der Heap noch nicht
fragmentiert ist. Klappt die Allokation nicht, wird direkt gezeichnet.

## Variante wechseln

In `platformio.ini`:

| Dein Board | Flag |
| --- | --- |
| …024R (resistiv, mit Stift) | `-D TOUCH_XPT2046` ← eingestellt |
| …024C (kapazitiv) | `-D TOUCH_CST816S`, Pins SDA 33 / SCL 32 / RST 25 / INT 21 |
| …024N (ohne Touch) | beide weglassen |
