// Feintest: zeigt mit einem Pixel-Lineal, wie viel vom Bild fehlt.
//
// Wenn eine Treiber-Rotations-Kombination fast stimmt, aber am Rand etwas
// fehlt, liegt das an einem Versatz im Speicher des Controllers. Um ihn zu
// korrigieren, muss man wissen, WIE VIEL fehlt -- schaetzen reicht nicht.
// Dieser Test legt darum ein beschriftetes Lineal an jede Kante.
//
// Abzulesen:
//   - die groesste noch sichtbare Zahl am UNTEREN Rand
//   - die groesste noch sichtbare Zahl am RECHTEN Rand
//   - ob die Linie "LETZTE ZEILE" ganz unten zu sehen ist
//
// Umschalten zwischen den Treibern: BOOT-Taster. Vorgabe ist ST7789 R7.
#include <Arduino.h>

#include "multi_lgfx.h"

static MultiLGFX tft;
static const char* kNames[2] = {"ILI9341", "ST7789"};
static uint8_t drv = 1;   // 0 = ILI9341, 1 = ST7789
static const uint8_t kRot = 0;      // die gefundene Kombination

static void draw() {
  tft.setRotation(kRot);
  const int w = tft.width(), h = tft.height();
  tft.fillScreen(TFT_BLACK);

  // Rahmen genau auf der Kante
  tft.drawRect(0, 0, w, h, TFT_ORANGE);
  tft.drawRect(1, 1, w - 2, h - 2, TFT_ORANGE);

  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(middle_center);
  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.drawString(String(kNames[drv]) + "  R" + kRot, w / 2, 24);
  tft.setFont(&fonts::FreeSans9pt7b);
  tft.drawString(String(w) + " x " + h + "   BOOT = Treiber", w / 2, 48);

  // Lineal links: alle 20 Pixel ein Strich, alle 40 eine Zahl
  tft.setTextDatum(middle_left);
  tft.setFont(&fonts::Font2);
  tft.setTextSize(1);
  for (int y = 0; y < h; y += 20) {
    const bool big = (y % 40 == 0);
    tft.drawFastHLine(2, y, big ? 22 : 12, big ? TFT_CYAN : TFT_DARKGREY);
    if (big) tft.drawString(String(y), 26, y);   // Zahl = Zeilennummer
  }
  // Lineal oben
  tft.setTextDatum(top_center);
  for (int x = 0; x < w; x += 20) {
    const bool big = (x % 40 == 0);
    tft.drawFastVLine(x, 2, big ? 22 : 12, big ? TFT_CYAN : TFT_DARKGREY);
    if (big && x > 0) tft.drawString(String(x), x, 26);
  }

  // Markierungen an den aeussersten Kanten
  tft.fillRect(0, h - 6, w, 6, TFT_RED);
  tft.setTextDatum(bottom_center);
  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.setTextColor(TFT_RED, TFT_BLACK);
  tft.drawString("LETZTE ZEILE", w / 2, h - 10);

  tft.fillRect(w - 6, 0, 6, h, TFT_GREEN);
  tft.setTextDatum(middle_center);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.setFont(&fonts::FreeSans9pt7b);
  tft.drawString("RAND", w - 34, h / 2);

  Serial.printf("%s R%u -> %d x %d\n", kNames[drv], kRot, w, h);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  tft.useDriver(drv);
  draw();
}

void loop() {
  static bool was = false;
  static uint32_t last = 0;
  const bool now = digitalRead(PIN_BOOT) == LOW;
  if (now && !was && millis() - last > 300) {
    last = millis();
    drv ^= 1;
    tft.useDriver(drv);
    draw();
  }
  was = now;
  delay(20);
}
