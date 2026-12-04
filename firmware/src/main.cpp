// Buddy -- Schreibtisch-Begleiter fuer das Sunton ESP32-2432S024R.
// Gesicht, Uhr, Timer, Pomodoro. Portierung von buddy.py.
//
// WLAN laesst sich auf zwei Wegen einrichten, beide ohne Neubauen:
//   - eigener Accesspoint "Buddy-XXXX" mit Weboberflaeche (siehe portal.h).
//     Zugangsdaten und Adresse stehen in der Ansicht NETZ auf dem Display.
//   - Improv Wi-Fi Serial, direkt aus dem Installer im Browser.
// Beide legen dieselben Werte in den Preferences ab.
//
// Bedienung: Tap oben = vorige Ansicht, Tap unten = naechste,
//            Tap in die Mitte = Aktion der Ansicht.
//            BOOT-Taster = Anzeige um eine Stufe weiterdrehen.
//
// Die richtige Rotation haengt an der verbauten Panel-Variante und laesst
// sich nicht aus der Ferne bestimmen. Deshalb schaltet der BOOT-Taster sie
// durch alle acht Varianten; die gewaehlte steht in den Preferences und
// ueberlebt jeden Neustart. Einmal durchtippen, bis das Gesicht ueber den
// USB-Anschluss schaut -- fertig.
// Beim ersten Start wird der resistive Touch kalibriert; das Ergebnis
// landet in den Preferences. Kalibrierung wiederholen: beim Einschalten
// den Stift aufs Display druecken.

#include <Arduino.h>
#include <ImprovWiFiLibrary.h>
#include <Preferences.h>
#include <WiFi.h>
#include <time.h>

#include "board.h"
#include "face.h"
#include "icons.h"
#include "portal.h"

// WLAN-Daten sind optional. Ohne secrets.h wird das Gerät ueber Improv
// eingerichtet: esp-web-tools fragt SSID und Passwort direkt nach dem
// Flashen im Browser ab und schickt sie ueber dieselbe serielle Verbindung.
// Der WLAN-Stack legt sie im NVS ab, ein spaeteres WiFi.begin() ohne
// Argumente holt sie von dort.
#if __has_include("secrets.h")
#include "secrets.h"
#else
#define WIFI_SSID ""
#define WIFI_PASS ""
#endif

#define FW_VERSION "0.7.0"

// Zeitzone Deutschland inkl. Sommerzeitregel.
// LovyanGFX: 0-3 nur gedreht, 4-7 gedreht und gespiegelt. Dieses Panel
// braucht die gespiegelte Variante -- mit 0 bleibt rechts ein Streifen
// ungezeichnet, weil sich das adressierte Fenster um 80 Pixel verschiebt.
// Welche Nummer stimmt, zeigt die Test-Firmware (env rotationtest).
#ifndef DISPLAY_ROTATION
#define DISPLAY_ROTATION 5
#endif

static const char* kTZ = "CET-1CEST,M3.5.0,M10.5.0/3";
static const char* kNTP = "pool.ntp.org";

static LGFX tft;
static ImprovWiFi improv(&Serial);
static Preferences prefs;
static Face face;
static uint8_t gRot = DISPLAY_ROTATION;

// --- Theme ------------------------------------------------------------------
static Theme th;
static bool darkMode = true;

static void applyTheme() {
  if (darkMode) {
    th = {tft.color565(14, 15, 18),    tft.color565(27, 29, 34),
          tft.color565(238, 240, 244), tft.color565(124, 131, 143),
          tft.color565(86, 196, 255),  tft.color565(255, 176, 80),
          tft.color565(110, 220, 150)};
  } else {
    th = {tft.color565(245, 246, 248), tft.color565(225, 228, 232),
          tft.color565(22, 24, 28),    tft.color565(120, 127, 138),
          tft.color565(0, 120, 212),   tft.color565(200, 110, 0),
          tft.color565(20, 150, 90)};
  }
}

// --- Zeichenflaeche ---------------------------------------------------------
// Der bewegte Teil des Bildes laeuft ueber ein Sprite, sonst flackert es.
// Ein Vollbild-Sprite (240*320*2 = 150 kB) passt neben dem WLAN-Stack nicht
// ins RAM, ein Band von 170 Zeilen (~82 kB) schon.
static constexpr int kBandY = 70, kBandH = 170;
static LGFX_Sprite band(&tft);
static bool useBand = false;

// Erst 16 Bit versuchen, sonst 8 Bit (halber Speicher). Ohne Sprite flackert
// das Bild sichtbar, weil das Band in jedem Bild geloescht und neu gezeichnet
// wird -- 8 Bit mit leicht groberen Farben ist allemal besser als das.
static bool makeBand(int w, int h) {
  band.deleteSprite();          // falls doch einmal zweimal aufgerufen
  for (uint8_t depth : {16, 8}) {
    band.setColorDepth(depth);
    if (band.createSprite(w, h) != nullptr) {
      Serial.printf("Sprite %dx%d @ %u bit\n", w, h, depth);
      return true;
    }
  }
  Serial.println("Sprite passt nicht ins RAM -> direktes Zeichnen");
  return false;
}

static LovyanGFX* beginBand() {
  if (useBand) {
    band.fillSprite(th.bg);
    return &band;
  }
  tft.fillRect(0, kBandY, tft.width(), kBandH, th.bg);
  return &tft;
}
static void endBand() {
  if (useBand) band.pushSprite(0, kBandY);
}
static int bandOffset() { return useBand ? kBandY : 0; }

// Rotation setzen und alles Abhaengige nachziehen. Bei einem Wechsel
// zwischen Hoch- und Querformat aendert sich die Spritebreite, deshalb
// wird es neu angelegt; klappt das nicht, wird direkt gezeichnet.
static void applyRotation(uint8_t r);

// --- Zustand ----------------------------------------------------------------
enum ViewId : uint8_t { V_FACE, V_CLOCK, V_TIMER, V_POMODORO, V_NET, V_COUNT };
static uint8_t view = V_FACE;
static bool chromeDirty = true;
static bool fullClear = true;   // ganze Flaeche loeschen -- nur nach Rotations-
                                // oder Themewechsel noetig, sonst blitzt es

struct Countdown {
  float total = 0, left = 0;
  bool running = false;
  void start(float s) { total = left = s; running = true; }
  void toggle() { if (total > 0) running = !running; }
  bool tick(float dt) {           // true genau einmal beim Ablaufen
    if (!running) return false;
    left -= dt;
    if (left > 0) return false;
    left = 0;
    running = false;
    return true;
  }
};

static Countdown timerC;
static int timerPreset = 5 * 60;
static Countdown pomo;
static uint8_t pomoRound = 0;
static uint8_t pomoPhase = 0;  // 0 Fokus, 1 kurze Pause, 2 lange Pause

// --- Meldung von aussen (Tuerklingel und aehnliches) -----------------------
// Mehrere gleichzeitig: "Garage offen" und "Eingangstuer offen" koennen
// nebeneinander stehen. Jede hat ein Kuerzel; ein zweiter Aufruf mit
// demselben Kuerzel ersetzt sie, statt eine weitere anzulegen.
//
// until == 0 heisst: bleibt stehen, bis Home Assistant sie zurueckzieht.
// Genau das braucht ein Tuerzustand -- eine Meldung, die nach 20 Sekunden
// verschwindet, waehrend die Tuer noch offen steht, waere irrefuehrend.
struct Alert {
  char     id[14];
  String   title;
  uint8_t  kind;
  uint32_t until;      // 0 = bleibt stehen
  float    t;          // Laufzeit fuer die Bewegung
  bool     used;
};
static constexpr uint8_t kMaxAlerts = 4;
static Alert    alerts[kMaxAlerts];
static uint8_t  shownAlert  = 0;
static uint32_t rotateAt    = 0;
static uint32_t snoozeUntil = 0;

static bool notifyActive();     // weiter unten definiert, hier schon gebraucht

static String toast;
static uint32_t toastUntil = 0;

static void alert(const char* msg, Mood m) {
  toast = msg;
  toastUntil = millis() + 2500;
  face.setMood(m);
  // kurzer Doppelton auf dem Lautsprecher
  for (int i = 0; i < 2; ++i) {
    ledcWriteTone(0, 1760);
    delay(90);
    ledcWriteTone(0, 0);
    delay(60);
  }
}

// --- Hilfen -----------------------------------------------------------------
static float sc(float v) {  // Entwurf 320x480 -> echtes Display
  return fmaxf(1.0f, v * fminf(tft.width() / 320.0f, tft.height() / 480.0f));
}
static int fy(float frac) { return (int)(tft.height() * frac); }

static void centerText(LovyanGFX* g, const char* s, int y, uint16_t color,
                       const lgfx::IFont* font, float size = 1.0f) {
  g->setFont(font);
  g->setTextSize(size);
  g->setTextColor(color, th.bg);
  g->setTextDatum(middle_center);
  g->drawString(s, g->width() / 2, y);
}

static void mmss(float secs, char* out) {
  const int s = (int)ceilf(secs);
  snprintf(out, 8, "%02d:%02d", s / 60, s % 60);
}

// --- Ansichten --------------------------------------------------------------
static void drawDial(LovyanGFX* g, float frac, const char* big, const char* label,
                     uint16_t color) {
  const int cx = g->width() / 2, cy = fy(0.4625f) - bandOffset();
  const int r = (int)sc(104), w = (int)sc(12);
  for (int i = 0; i < w; ++i) g->drawCircle(cx, cy, r - i, th.card);
  if (frac > 0) {
    arcDots(g, color, cx, cy, r - w / 2.0f, r - w / 2.0f, 90,
            90 - 360 * fminf(frac, 1.0f), w);
  }
  centerText(g, big, cy - (int)sc(6), th.fg, &fonts::FreeSansBold18pt7b, 1.2f);
  centerText(g, label, cy + (int)sc(40), th.dim, &fonts::FreeSans9pt7b);
}

static void drawClock(LovyanGFX* g) {
  static const char* kWd[] = {"Sonntag", "Montag",     "Dienstag", "Mittwoch",
                              "Donnerstag", "Freitag", "Samstag"};
  static const char* kMon[] = {"Jan", "Feb", "Mär", "Apr", "Mai", "Jun",
                               "Jul", "Aug", "Sep", "Okt", "Nov", "Dez"};
  time_t now = time(nullptr);
  struct tm tm;
  localtime_r(&now, &tm);

  char buf[32];
  if (now < 1700000000) {  // noch keine Zeit vom NTP-Server
    centerText(g, "--:--", fy(0.408f) - bandOffset(), th.dim,
               &fonts::FreeSansBold24pt7b, 1.4f);
    centerText(g, "warte auf WLAN", fy(0.546f) - bandOffset(), th.dim,
               &fonts::FreeSans9pt7b);
    return;
  }
  strftime(buf, sizeof(buf), "%H:%M", &tm);
  centerText(g, buf, fy(0.408f) - bandOffset(), th.fg, &fonts::FreeSansBold24pt7b, 1.4f);
  centerText(g, kWd[tm.tm_wday], fy(0.546f) - bandOffset(), th.accent,
             &fonts::FreeSans12pt7b);
  snprintf(buf, sizeof(buf), "%d. %s %d", tm.tm_mday, kMon[tm.tm_mon],
           1900 + tm.tm_year);
  centerText(g, buf, fy(0.608f) - bandOffset(), th.dim, &fonts::FreeSans9pt7b);

  const int step = (int)sc(12), y = fy(0.692f) - bandOffset();
  for (int i = 0; i < 12; ++i) {
    const bool on = i <= (tm.tm_sec / 60.0f) * 12;
    g->fillSmoothCircle(g->width() / 2 - (int)(5.5f * step) + i * step, y,
                        (int)sc(3), on ? th.accent : th.card);
  }
}

static void drawTimer(LovyanGFX* g) {
  char buf[16];
  if (timerC.total <= 0) {
    snprintf(buf, sizeof(buf), "%d min", timerPreset / 60);
    centerText(g, buf, fy(0.4375f) - bandOffset(), th.fg, &fonts::FreeSansBold24pt7b);
    centerText(g, "Tap: starten", fy(0.596f) - bandOffset(), th.dim,
               &fonts::FreeSans9pt7b);
    return;
  }
  mmss(timerC.left, buf);
  drawDial(g, timerC.total ? timerC.left / timerC.total : 0, buf,
           timerC.running ? "läuft" : (timerC.left <= 0 ? "fertig" : "pause"),
           timerC.running ? th.good : th.warn);
}

static void drawPomodoro(LovyanGFX* g) {
  if (pomo.total <= 0) {
    centerText(g, "Pomodoro", fy(0.408f) - bandOffset(), th.fg,
               &fonts::FreeSansBold18pt7b);
    centerText(g, "25 min Fokus · 5 min Pause", fy(0.496f) - bandOffset(), th.dim,
               &fonts::FreeSans9pt7b);
    centerText(g, "Tap: starten", fy(0.604f) - bandOffset(), th.accent,
               &fonts::FreeSans9pt7b);
  } else {
    static const char* kPhase[] = {"Fokus", "kurze Pause", "lange Pause"};
    char buf[16];
    mmss(pomo.left, buf);
    drawDial(g, pomo.total ? pomo.left / pomo.total : 0, buf, kPhase[pomoPhase],
             pomoPhase == 0 ? th.accent : th.good);
  }
  const int step = (int)sc(18), y = fy(0.7625f) - bandOffset();
  for (int i = 0; i < 4; ++i) {
    g->fillSmoothCircle(g->width() / 2 - (int)(1.5f * step) + i * step, y,
                        (int)sc(6), i < pomoRound ? th.accent : th.card);
  }
}

// Netz: im Einrichtungsmodus die Zugangsdaten des eigenen Accesspoints,
// sonst das verbundene Netz mit seiner Adresse.
static uint32_t netResetArmed = 0;

static void drawNet(LovyanGFX* g) {
  const int y0 = fy(0.33f) - bandOffset();
  if (portal::apActive()) {
    centerText(g, "Einrichtung", y0, th.accent, &fonts::FreeSansBold12pt7b);
    centerText(g, "WLAN am Handy:", y0 + 34, th.dim, &fonts::FreeSans9pt7b);
    centerText(g, portal::apSsid(), y0 + 58, th.fg, &fonts::FreeSansBold12pt7b);
    centerText(g, "Passwort:", y0 + 88, th.dim, &fonts::FreeSans9pt7b);
    centerText(g, portal::apPass(), y0 + 110, th.fg, &fonts::FreeSansBold12pt7b);
    centerText(g, portal::address().c_str(), y0 + 142, th.accent, &fonts::FreeSans9pt7b);
  } else if (portal::connected()) {
    centerText(g, "Verbunden", y0, th.good, &fonts::FreeSansBold12pt7b);
    centerText(g, portal::staSsid().c_str(), y0 + 34, th.fg, &fonts::FreeSans12pt7b);
    centerText(g, portal::address().c_str(), y0 + 70, th.accent, &fonts::FreeSansBold12pt7b);
    centerText(g, "im Browser erreichbar", y0 + 100, th.dim, &fonts::FreeSans9pt7b);
  } else {
    centerText(g, portal::connecting() ? "Verbinde ..." : "Kein WLAN", y0,
               th.warn, &fonts::FreeSansBold12pt7b);
    centerText(g, portal::staSsid().c_str(), y0 + 34, th.dim, &fonts::FreeSans9pt7b);
  }
  if (netResetArmed)
    centerText(g, "nochmal tippen = zuruecksetzen", fy(0.80f) - bandOffset(),
               th.warn, &fonts::FreeSans9pt7b);
}

// Statischer Rahmen: Titel, Seitenpunkte, Toast. Nur bei Bedarf neu zeichnen.
static void drawChrome() {
  static const char* kTitles[V_COUNT] = {"", "UHR", "TIMER", "POMODORO", "NETZ"};
  if (fullClear) {
    tft.fillScreen(th.bg);
    fullClear = false;
  } else {   // nur die Raender um das Band, das Band malt sich selbst
    tft.fillRect(0, 0, tft.width(), kBandY, th.bg);
    tft.fillRect(0, kBandY + kBandH, tft.width(), tft.height() - kBandY - kBandH, th.bg);
  }

  tft.setFont(&fonts::FreeSans9pt7b);
  tft.setTextSize(1.0f);
  tft.setTextColor(th.dim, th.bg);
  tft.setTextDatum(middle_center);
  if (notifyActive())
    tft.drawString("MELDUNG", tft.width() / 2, fy(0.096f));
  else if (view != V_FACE)
    tft.drawString(kTitles[view], tft.width() / 2, fy(0.096f));

  const int step = (int)sc(14);
  for (int i = 0; i < V_COUNT; ++i) {
    const int y = tft.height() / 2 - (V_COUNT - 1) * step / 2 + i * step;
    tft.fillSmoothCircle(tft.width() - (int)sc(12), y, (int)sc(3),
                         i == view ? th.accent : th.card);
  }
  if (view == V_FACE) {
    tft.setTextColor(th.dim, th.bg);
    tft.drawString(kMoodNames[face.mood()], tft.width() / 2, fy(0.888f));
  }
}

static void applyRotation(uint8_t r) {
  gRot = r & 7;
  tft.setRotation(gRot);
  face.setSize(tft.width(), tft.height());
  useBand = makeBand(tft.width(), kBandH);
  fullClear = chromeDirty = true;
  Serial.printf("Rotation %u -> %d x %d\n", gRot, tft.width(), tft.height());
}

// --- Eingabe ----------------------------------------------------------------
static void onTap(int y) {
  if (notifyActive()) {
    // Zurueckstellen, nicht loeschen: eine Tuer, die offen steht, soll
    // nach einer halben Minute wieder auffallen.
    snoozeUntil = millis() + 30000;
    fullClear = chromeDirty = true;
    return;
  }
  const int edge = tft.height() * 0.14f;
  if (y < edge) {
    view = (view + V_COUNT - 1) % V_COUNT;
    chromeDirty = true;
    return;
  }
  if (y > tft.height() - edge) {
    view = (view + 1) % V_COUNT;
    chromeDirty = true;
    return;
  }
  switch (view) {
    case V_FACE:
      face.cycleMood();
      chromeDirty = true;
      break;
    case V_CLOCK:
      darkMode = !darkMode;
      applyTheme();
      fullClear = chromeDirty = true;
      break;
    case V_TIMER:
      if (timerC.total <= 0) timerC.start(timerPreset);
      else if (timerC.left <= 0) timerC.total = 0;
      else timerC.toggle();
      break;
    case V_POMODORO:
      if (pomo.total <= 0) { pomoPhase = 0; pomo.start(25 * 60); }
      else pomo.toggle();
      break;
    case V_NET:
      // Zuruecksetzen braucht zwei Tipper -- ein verirrter Tipper soll nicht
      // die Zugangsdaten loeschen.
      if (netResetArmed && millis() - netResetArmed < 5000) {
        netResetArmed = 0;
        portal::forgetAndOpenAp();
        toast = "WLAN zurueckgesetzt";
        toastUntil = millis() + 3000;
      } else {
        netResetArmed = millis();
      }
      break;
  }
}

static void pollTouch() {
  static bool was = false;
  static uint32_t lastTap = 0;
  static int32_t lastY = 0;
  int32_t x, y;
  const bool now = tft.getTouch(&x, &y);
  if (now) lastY = y;
  if (was && !now && millis() - lastTap > 220) {  // Aktion erst beim Loslassen
    lastTap = millis();
    onTap(lastY);
  }
  was = now;
}

// BOOT-Taster: Rotation weiterschalten.
//
// Die Rotation wird NICHT im laufenden Betrieb umgestellt. Beim Wechsel
// zwischen Hoch- und Querformat muesste das Sprite neu angelegt werden, und
// nach dem Verbinden mit dem WLAN ist der Heap so fragmentiert, dass das
// meist scheitert -- Ergebnis waere ein flackerndes Bild. Stattdessen wird
// die Wahl gespeichert und das Geraet startet neu; dann liegt das Sprite
// wieder sauber im Speicher, bevor das WLAN hochkommt.
static int8_t pendingRot = -1;
static uint32_t pendingAt = 0;

static void pollBootButton() {
  static bool armed = false, was = false;
  static uint32_t last = 0;
  const bool now = digitalRead(PIN_BOOT) == LOW;   // Pullup, LOW = gedrueckt

  if (!armed) {          // beim Start gehaltener Taster zaehlt nicht als Druck
    armed = true;
    was = now;
  }
  if (now && !was && millis() - last > 200) {
    last = millis();
    pendingRot = ((pendingRot < 0 ? gRot : pendingRot) + 1) & 7;
    pendingAt = millis();

    // Hinweis direkt zeichnen, ohne den Bildschirm zu loeschen
    const int h = tft.height();
    tft.fillRect(0, h - 56, tft.width(), 34, th.card);
    tft.setFont(&fonts::FreeSansBold12pt7b);
    tft.setTextSize(1.0f);
    tft.setTextColor(th.accent, th.card);
    tft.setTextDatum(middle_center);
    tft.drawString(String("Rotation ") + pendingRot, tft.width() / 2, h - 39);
  }
  was = now;

  if (pendingRot >= 0 && millis() - pendingAt > 1200) {
    prefs.putUChar("rot", (uint8_t)pendingRot);
    prefs.remove("calrot");     // Kalibrierung gilt nur fuer die alte Lage
    prefs.end();
    delay(80);
    ESP.restart();
  }
}

// --- Helligkeit nach Umgebungslicht ----------------------------------------
static void autoBacklight() {
  static float smooth = 180;
  const int raw = analogRead(PIN_LDR);          // hell = kleiner Wert
  const float target = constrain(map(raw, 200, 3000, 255, 30), 25, 255);
  smooth += (target - smooth) * 0.02f;
  tft.setBrightness((uint8_t)smooth);
}

// --- Meldung anzeigen -------------------------------------------------------
static bool alertLive(const Alert& a) {
  return a.used && (a.until == 0 || millis() < a.until);
}

static uint8_t alertCount() {
  uint8_t n = 0;
  for (auto& a : alerts) if (alertLive(a)) ++n;
  return n;
}

bool notifyActive() { return millis() >= snoozeUntil && alertCount() > 0; }

// Farbe nach Art: Zustaende und Warnungen orange, Klingel und Schloss ruhig.
static uint16_t iconColor(uint8_t kind) {
  switch (kind) {
    case IC_WARN: case IC_DOOR: case IC_GATE: case IC_GARAGE: case IC_WINDOW:
      return th.warn;
    case IC_BELL: case IC_LOCK:
      return th.good;
    default:
      return th.accent;
  }
}

static void onNotify(const char* id, const char* title, uint32_t secs,
                     uint8_t kind, bool clear) {
  int slot = -1, freeSlot = -1, oldest = 0;
  for (uint8_t i = 0; i < kMaxAlerts; ++i) {
    if (alerts[i].used && !strcmp(alerts[i].id, id)) slot = i;
    if (!alertLive(alerts[i]) && freeSlot < 0) freeSlot = i;
    if (alerts[i].t > alerts[oldest].t) oldest = i;
  }
  if (clear) {
    if (slot >= 0) {
      alerts[slot].used = false;
      fullClear = chromeDirty = true;
      Serial.printf("Meldung '%s' zurueckgezogen\\n", id);
    }
    return;
  }
  if (slot < 0) slot = (freeSlot >= 0) ? freeSlot : oldest;

  Alert& a = alerts[slot];
  strncpy(a.id, id, sizeof(a.id) - 1);
  a.id[sizeof(a.id) - 1] = 0;
  a.title = title;
  a.kind  = kind;
  a.until = secs ? millis() + secs * 1000UL : 0;
  a.t     = 0;
  a.used  = true;

  shownAlert  = slot;
  rotateAt    = millis() + 4000;
  snoozeUntil = 0;
  fullClear = chromeDirty = true;
  face.setMood(kind == IC_WARN ? MOOD_SKEPTICAL : MOOD_AMAZED);

  for (int i = 0; i < 2; ++i) {         // Zweiklang wie eine Tuerklingel
    ledcWriteTone(0, i == 0 ? 988 : 784);
    delay(140);
  }
  ledcWriteTone(0, 0);
}

// Abgelaufene wegraeumen und zwischen mehreren weiterschalten.
static void alertsTick(float dt) {
  bool changed = false;
  for (auto& a : alerts) {
    if (a.used && a.until && millis() >= a.until) { a.used = false; changed = true; }
    if (alertLive(a)) a.t += dt;
  }
  const uint8_t n = alertCount();
  if (n > 1 && millis() >= rotateAt) {
    for (uint8_t i = 1; i <= kMaxAlerts; ++i) {
      const uint8_t j = (shownAlert + i) % kMaxAlerts;
      if (alertLive(alerts[j])) { shownAlert = j; break; }
    }
    rotateAt = millis() + 4000;
    changed = true;
  }
  if (n && !alertLive(alerts[shownAlert])) {
    for (uint8_t i = 0; i < kMaxAlerts; ++i)
      if (alertLive(alerts[i])) { shownAlert = i; break; }
    changed = true;
  }
  if (changed) fullClear = chromeDirty = true;
}

static void drawNotify(LovyanGFX* g, float dt) {
  const Alert& a = alerts[shownAlert];
  const uint16_t col = iconColor(a.kind);

  drawIcon(g, a.kind, col, th.bg, g->width() / 2, fy(0.40f) - bandOffset(),
           sc(50), a.t);
  centerText(g, a.title.c_str(), fy(0.63f) - bandOffset(), th.fg,
             &fonts::FreeSansBold12pt7b);

  const int w = (int)(g->width() * 0.5f);
  const int x = (g->width() - w) / 2, y = fy(0.72f) - bandOffset();
  if (a.until) {                      // Restzeit nur bei befristeten Meldungen
    const uint32_t left = a.until - millis();
    g->fillRoundRect(x, y, w, sc(6), sc(3), th.card);
    g->fillRoundRect(x, y, (int)(w * fminf(1.0f, left / 20000.0f)), sc(6),
                     sc(3), col);
  }
  const uint8_t n = alertCount();
  if (n > 1) {                        // Punkte: wie viele stehen an
    uint8_t idx = 0, seen = 0;
    for (uint8_t i = 0; i < kMaxAlerts; ++i) {
      if (!alertLive(alerts[i])) continue;
      if (i == shownAlert) idx = seen;
      ++seen;
    }
    const int step = sc(12);
    for (uint8_t i = 0; i < n; ++i)
      g->fillSmoothCircle(g->width() / 2 - (n - 1) * step / 2 + i * step,
                          fy(0.80f) - bandOffset(), sc(3),
                          i == idx ? col : th.card);
  }
}

// --- Improv: WLAN-Einrichtung ueber die serielle Verbindung ----------------
static void improvConnected(const char* ssid, const char* pass) {
  Serial.printf("Improv: verbunden mit %s\n", ssid);
  prefs.putString("wssid", ssid);     // damit das Portal dasselbe Netz kennt
  prefs.putString("wpass", pass);
  configTzTime(kTZ, kNTP);          // Zeit gleich nachholen
  toast = String("WLAN: ") + ssid;
  toastUntil = millis() + 4000;
  face.setMood(MOOD_HAPPY);
  chromeDirty = true;
}

static void improvError(ImprovTypes::Error err) {
  Serial.printf("Improv: Fehler %u\n", (unsigned)err);
  toast = (err == ImprovTypes::ERROR_UNABLE_TO_CONNECT) ? "WLAN fehlgeschlagen"
                                                        : "Improv-Fehler";
  toastUntil = millis() + 4000;
  face.setMood(MOOD_SKEPTICAL);
  chromeDirty = true;
}

// --- Setup / Loop -----------------------------------------------------------
void setup() {
  Serial.begin(115200);

  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_LED_R, OUTPUT); digitalWrite(PIN_LED_R, HIGH);  // RGB-LED aus
  pinMode(PIN_LED_G, OUTPUT); digitalWrite(PIN_LED_G, HIGH);
  pinMode(PIN_LED_B, OUTPUT); digitalWrite(PIN_LED_B, HIGH);
  ledcSetup(0, 2000, 8);
  ledcAttachPin(PIN_SPEAK, 0);
  ledcWriteTone(0, 0);

  prefs.begin("buddy", false);

  tft.init();
  tft.setBrightness(200);
  applyTheme();

  // Sprite VOR dem WLAN anlegen, solange der Heap noch unfragmentiert ist.
  // applyRotation legt es an und setzt zugleich die gespeicherte Rotation.
  applyRotation(prefs.getUChar("rot", DISPLAY_ROTATION));
  if (!useBand) Serial.println("Sprite passt nicht ins RAM -> direktes Zeichnen");
  // Touch-Kalibrierung. Sie gilt immer nur fuer EINE Rotation: dreht sich die
  // Anzeige, zeigen die alten Werte ins Leere und einzelne Ecken reagieren gar
  // nicht mehr. Darum wird die Rotation mitgespeichert und bei einer Abweichung
  // automatisch neu kalibriert.
  uint16_t cal[8];
  int32_t tx, ty;
  const bool forced = tft.getTouch(&tx, &ty);        // Stift beim Start gedrueckt
  const uint8_t calRot = prefs.getUChar("calrot", 255);
  const bool haveCal = prefs.getBytesLength("cal") == sizeof(cal);

  if (!forced && haveCal && calRot == gRot) {
    prefs.getBytes("cal", cal, sizeof(cal));
    tft.setTouchCalibrate(cal);
    Serial.printf("Kalibrierung geladen (Rotation %u)\n", calRot);
  } else {
    if (haveCal && calRot != gRot)
      Serial.printf("Kalibrierung war fuer Rotation %u, jetzt %u -> neu\n",
                    calRot, gRot);
    tft.fillScreen(th.bg);
    centerText(&tft, "Touch einrichten", tft.height() / 2 - 44, th.fg,
               &fonts::FreeSansBold12pt7b);
    centerText(&tft, "Die vier Ecken", tft.height() / 2 - 12, th.dim,
               &fonts::FreeSans9pt7b);
    centerText(&tft, "mit dem Stift antippen", tft.height() / 2 + 8, th.dim,
               &fonts::FreeSans9pt7b);
    delay(1200);
    tft.calibrateTouch(cal, th.accent, th.bg, 20);
    prefs.putBytes("cal", cal, sizeof(cal));
    prefs.putUChar("calrot", gRot);
    tft.fillScreen(th.bg);
  }

  portal::setNotifyHandler(onNotify);

  improv.setDeviceInfo(ImprovTypes::ChipFamily::CF_ESP32, "buddy", FW_VERSION,
                       "Buddy");
  improv.onImprovConnected(improvConnected);
  improv.onImprovError(improvError);

  // Fest einkompilierte Zugangsdaten einmalig uebernehmen, danach gilt,
  // was ueber das Portal oder Improv gespeichert wurde.
  if (strlen(WIFI_SSID) && !prefs.getString("wssid", "").length()) {
    prefs.putString("wssid", WIFI_SSID);
    prefs.putString("wpass", WIFI_PASS);
  }
  portal::begin(&prefs);
  configTzTime(kTZ, kNTP);

  Serial.printf("freier Heap: %u Bytes\n", ESP.getFreeHeap());
}

void loop() {
  static uint32_t last = millis();
  const uint32_t now = millis();
  const float dt = (now - last) / 1000.0f;
  last = now;

  improv.handleSerial();
  portal::loop();
  pollTouch();
  pollBootButton();
  face.update(dt);
  autoBacklight();

  if (timerC.tick(dt)) alert("Timer fertig", MOOD_AMAZED);
  if (pomo.tick(dt)) {
    if (pomoPhase == 0) {
      if (++pomoRound >= 4) { pomoRound = 0; pomoPhase = 2; pomo.start(15 * 60); }
      else { pomoPhase = 1; pomo.start(5 * 60); }
      alert("Pause!", MOOD_HAPPY);
    } else {
      pomoPhase = 0;
      pomo.start(25 * 60);
      alert("Weiter geht's", MOOD_FOCUSED);
    }
  }

  if (chromeDirty) {
    drawChrome();
    chromeDirty = false;
  }

  alertsTick(dt);

  LovyanGFX* g = beginBand();
  if (notifyActive()) {
    drawNotify(g, dt);
    endBand();
    delay(25);
    return;
  }
  switch (view) {
    case V_FACE:     face.draw(g, th, bandOffset()); break;
    case V_CLOCK:    drawClock(g); break;
    case V_TIMER:    drawTimer(g); break;
    case V_POMODORO: drawPomodoro(g); break;
    case V_NET:      drawNet(g); break;
  }
  endBand();

  if (netResetArmed && millis() - netResetArmed > 5000) {
    netResetArmed = 0;
    chromeDirty = true;
  }
  if (toast.length() && millis() > toastUntil) {
    toast = "";
    chromeDirty = true;
  }

  delay(view == V_FACE ? 25 : 60);   // Gesicht animiert, der Rest reicht traeger
}
