// Display-Test: zeigt nacheinander alle acht Rotationen.
// LovyanGFX kennt 0-3 (nur gedreht) und 4-7 (gedreht UND gespiegelt).
// Gesucht ist die Nummer, bei der gleichzeitig gilt:
//   - der Rahmen beruehrt alle vier Kanten, kein weisser Streifen
//   - "OBEN" mit dem Dreieck zeigt zur Kante mit LED und Fotowiderstand
//   - rotes Quadrat links oben, gruenes rechts oben, blaues links unten
//   - die Schrift ist lesbar und nicht spiegelverkehrt
#include <Arduino.h>

#include "board.h"

static LGFX tft;

static void drawScreen(uint8_t rot) {
  tft.setRotation(rot);
  const int w = tft.width(), h = tft.height();

  tft.fillScreen(TFT_BLACK);

  // Rahmen direkt an der Kante -- zeigt, ob die ganze Flaeche angesteuert wird.
  for (int i = 0; i < 3; ++i) tft.drawRect(i, i, w - 2 * i, h - 2 * i, TFT_ORANGE);

  // Ecken-Marken: Rot gehoert nach links oben, Gruen nach rechts oben.
  tft.fillRect(6, 6, 34, 34, TFT_RED);
  tft.fillRect(w - 40, 6, 34, 34, TFT_GREEN);
  tft.fillRect(6, h - 40, 34, 34, TFT_BLUE);        // blau = links unten

  // Pfeil nach oben, mittig.
  const int cx = w / 2;
  tft.fillTriangle(cx, 54, cx - 22, 92, cx + 22, 92, TFT_WHITE);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(middle_center);
  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.drawString("OBEN", cx, 112);

  // Rotation und gemeldete Groesse.
  tft.setFont(&fonts::FreeSansBold24pt7b);
  tft.drawString(String("R") + rot, cx, h / 2);
  tft.setFont(&fonts::FreeSans9pt7b);
  tft.drawString(rot < 4 ? "normal" : "gespiegelt", cx, h / 2 + 70);
  tft.setFont(&fonts::FreeSans9pt7b);
  tft.drawString(String(w) + " x " + h, cx, h / 2 + 46);

  Serial.printf("Rotation %u -> %d x %d\n", rot, w, h);
}

void setup() {
  Serial.begin(115200);
  tft.init();
  tft.setBrightness(220);
  Serial.println("\nDisplay-Test: acht Rotationen, je 5 Sekunden");
}

void loop() {
  for (uint8_t r = 0; r < 8; ++r) {
    drawScreen(r);
    delay(5000);
  }
}
