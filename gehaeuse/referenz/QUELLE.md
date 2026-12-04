# Herstellerunterlagen

Aus `2.4inch_ESP32-2432S024.zip` von Shenzhen Jingcai (晶彩智能), dem Hersteller
der Platine. Nur die vier relevanten Dateien, nicht das ganze 112-MB-Archiv.

| Datei | Woraus entnommen |
| --- | --- |
| `Dimensions.png` | `3-Structure_Diagram/` |
| `ESP32-2432S024-1-V1.0.png` | `5-Schematic/` — Versorgung, USB, Akku, SD, LED, LDR |
| `2432S024-2-V1.0.png` | `5-Schematic/` — ESP32, Display-FPC, Touch, Audio |
| `User_Setup.h` | `1-Demo/.../1_1_Factory_samples_Resistive_touch/` |

## Was daraus gesichert ist

**Befestigungslöcher:** Ø3,2 mm (R1.6), Lochmitte 3,20 mm von jeder Kante,
Raster 68,00 × 36,50 mm. Das ergibt rückgerechnet 74,4 × 42,9 mm Platine.

**Pinbelegung** — deckt sich vollständig mit `src/board.h`:
TFT SCK 14, SDI 13, RS/DC 2, CS 15, RST am Platinen-Reset (daher `pin_rst = -1`),
Backlight 27 über einen AO3402-MOSFET. Touch XPT2046: CS 33, IRQ 36, am selben
SPI-Bus. SD: CS 5, CLK 18, MOSI 23, MISO 19. RGB-LED 4/16/17, LDR 34 (GT36516),
Audio über einen SC8002B an 26. Steckleiste P3: IO21, IO22, IO35.

## Warum der Treiber nicht drinsteht

Der Schaltplan zeigt nur eine **18-polige FPC-Buchse** zum Panel — welcher
Controller dahinter sitzt, legt die Platine nicht fest. Die mitgelieferte
`User_Setup.h` setzt `ILI9341_DRIVER`, dieses Exemplar antwortet aber nur auf
ST7789 sauber. Beides passt zusammen: Der Hersteller bestückt dasselbe Board
mit wechselnden Panels und liefert eine generische Konfiguration dazu. Deshalb
war der Treiber nur am Gerät zu ermitteln.
