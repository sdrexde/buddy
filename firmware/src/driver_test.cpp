// Treiber- und Rotationstest.
//
// Diese 2.4"-Module gibt es mit ILI9341 und mit ST7789. Mit dem falschen
// Treiber kommen Spiegelschrift, verschobene Streifen oder ein doppeltes
// Bild heraus -- alles Symptome, die sich aus der Ferne nicht auseinander-
// halten lassen. Dieser Test zeigt beide Treiber in allen acht Rotationen.
//
// Gesucht ist das Bild, bei dem gleichzeitig gilt:
//   - der orange Rahmen beruehrt alle vier Kanten, nichts bleibt leer
//   - das Bild erscheint genau EINMAL, nicht doppelt
//   - die Schrift ist lesbar, nicht spiegelverkehrt
//   - "OBEN" zeigt zur Kante mit LED und Fotowiderstand
//   - rotes Quadrat links oben, gruen rechts oben, blau links unten
//
// Notiert wird dann die Zeile oben: Treibername und Rotationsnummer.
#include <Arduino.h>
#include "multi_lgfx.h"

static MultiLGFX tft;
static const char* kNames[2] = {"ILI9341", "ST7789"};

static void drawScreen(uint8_t drv, uint8_t rot) {
  tft.setRotation(rot);
  const int w = tft.width(), h = tft.height();

  tft.fillScreen(TFT_BLACK);
  for (int i = 0; i < 3; ++i) tft.drawRect(i, i, w - 2 * i, h - 2 * i, TFT_ORANGE);

  tft.fillRect(6, 6, 30, 30, TFT_RED);              // links oben
  tft.fillRect(w - 36, 6, 30, 30, TFT_GREEN);       // rechts oben
  tft.fillRect(6, h - 36, 30, 30, TFT_BLUE);        // links unten

  const int cx = w / 2;
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(middle_center);
  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.drawString(String(kNames[drv]) + "  R" + rot, cx, 52);

  tft.fillTriangle(cx, 78, cx - 20, 112, cx + 20, 112, TFT_WHITE);
  tft.setFont(&fonts::FreeSans9pt7b);
  tft.drawString("OBEN", cx, 130);

  tft.setFont(&fonts::FreeSansBold24pt7b);
  tft.drawString(String("R") + rot, cx, h / 2 + 10);
  tft.setFont(&fonts::FreeSans9pt7b);
  tft.drawString(String(w) + " x " + h, cx, h / 2 + 56);
  tft.drawString(rot < 4 ? "normal" : "gespiegelt", cx, h / 2 + 80);

  Serial.printf("%-8s R%u  ->  %d x %d\n", kNames[drv], rot, w, h);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nTreiber- und Rotationstest: 2 Treiber x 8 Rotationen, je 3.5 s");
}

void loop() {
  for (uint8_t d = 0; d < 2; ++d) {
    tft.useDriver(d);
    for (uint8_t r = 0; r < 8; ++r) {
      drawScreen(d, r);
      delay(3500);
    }
  }
}
