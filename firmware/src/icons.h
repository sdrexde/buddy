// Gezeichnete Symbole fuer die Meldungen -- Port von icons.py.
//
// Ohne Bitmap, alles aus Linien, Kreisen, Polygonen. Jedes Symbol steckt in
// einem Quadrat der Kantenlaenge 2k um (cx, cy); alle Koordinaten sind
// Vielfache von k. `t` ist die Laufzeit in Sekunden und treibt die Bewegung,
// die nach wenigen Sekunden ausklingt.
#pragma once

#include <LovyanGFX.hpp>
#include <math.h>

#include "bell.h"

enum IconKind : uint8_t {
  IC_BELL, IC_DOOR, IC_GATE, IC_GARAGE, IC_WASHER, IC_WINDOW, IC_MAIL,
  IC_DROP, IC_LOCK, IC_PERSON, IC_CAR, IC_BULB, IC_TRASH, IC_INFO, IC_WARN,
  IC_COUNT
};

// Namen wie im Aufruf /notify?kind=...  und Klartext fuer die Weboberflaeche
static const char* kIconNames[IC_COUNT] = {
    "bell", "door", "gate", "garage", "washer", "window", "mail",
    "drop", "lock", "person", "car", "bulb", "trash", "info", "warn"};
static const char* kIconLabels[IC_COUNT] = {
    "Klingel", "Tuer offen", "Gartentor offen", "Garage offen", "Waschmaschine",
    "Fenster offen", "Post", "Wasser", "Abgeschlossen", "Bewegung", "Auto",
    "Licht", "Muell", "Hinweis", "Achtung"};

inline uint8_t iconByName(const char* n) {
  for (uint8_t i = 0; i < IC_COUNT; ++i)
    if (!strcmp(n, kIconNames[i])) return i;
  return IC_INFO;
}

inline float icDamp(float t, float secs = 3.0f) {
  return fmaxf(0.0f, 1.0f - t / secs);
}

namespace icon_detail {

struct Ctx {
  LovyanGFX* g;
  float cx, cy, k;
  uint16_t col;
  int X(float x) const { return (int)lroundf(cx + x * k); }
  int Y(float y) const { return (int)lroundf(cy + y * k); }
  int S(float v) const { return (int)fmaxf(2.0f, v * k); }

  void line(float ax, float ay, float bx, float by, float w) const {
    const float x0 = cx + ax * k, y0 = cy + ay * k;
    const float x1 = cx + bx * k, y1 = cy + by * k;
    const float dx = x1 - x0, dy = y1 - y0;
    const int n = (int)fmaxf(2.0f, sqrtf(dx * dx + dy * dy));
    const int r = (int)fmaxf(2.0f, w * k * 0.5f);
    for (int i = 0; i <= n; ++i) {
      const float u = (float)i / n;
      g->fillSmoothCircle(x0 + dx * u, y0 + dy * u, r, col);
    }
  }
  void dot(float x, float y, float r) const {
    g->fillSmoothCircle(X(x), Y(y), S(r), col);
  }
  void ring(float x, float y, float r, float w) const {
    const int steps = (int)fmaxf(1.0f, w * k);
    for (int i = 0; i < steps; ++i) g->drawCircle(X(x), Y(y), S(r) - i, col);
  }
  void quad(float ax, float ay, float bx, float by,
            float cx2, float cy2, float dx, float dy) const {
    g->fillTriangle(X(ax), Y(ay), X(bx), Y(by), X(cx2), Y(cy2), col);
    g->fillTriangle(X(ax), Y(ay), X(cx2), Y(cy2), X(dx), Y(dy), col);
  }
  void tri(float ax, float ay, float bx, float by, float cx2, float cy2) const {
    g->fillTriangle(X(ax), Y(ay), X(bx), Y(by), X(cx2), Y(cy2), col);
  }
  void box(float x, float y, float w, float h, float r, float lw) const {
    const int px = X(x), py = Y(y), pw = (int)(w * k), ph = (int)(h * k);
    if (lw <= 0) { g->fillRoundRect(px, py, pw, ph, S(r), col); return; }
    const int n = (int)fmaxf(1.0f, lw * k);
    for (int i = 0; i < n; ++i)
      g->drawRoundRect(px + i, py + i, pw - 2 * i, ph - 2 * i, S(r) - i, col);
  }
};

}  // namespace icon_detail

inline void drawIcon(LovyanGFX* g, uint8_t kind, uint16_t col, uint16_t bg,
                     float cx, float cy, float k, float t) {
  using icon_detail::Ctx;
  const Ctx c{g, cx, cy, k, col};
  const float d = icDamp(t);

  switch (kind) {
    case IC_BELL:
      drawBell(g, cx, cy, k, sinf(t * 11.0f) * 0.30f * icDamp(t, 3.5f),
               t * 13.0f, col);
      break;

    case IC_DOOR: {
      const float w = 0.08f - 0.10f * d * sinf(t * 9);
      c.line(-0.86f, -0.95f, -0.86f, 0.95f, 0.12f);
      c.line(0.86f, -0.95f, 0.86f, 0.95f, 0.12f);
      c.line(-0.92f, -0.95f, 0.92f, -0.95f, 0.12f);
      c.quad(0.86f, -0.95f, w, -0.70f, w, 1.02f, 0.86f, 0.95f);
      c.dot(w + 0.14f, 0.16f, 0.07f);
      break;
    }

    case IC_GATE: {
      const float sw = 0.08f * d * sinf(t * 8);
      c.line(-0.95f, -0.62f, -0.95f, 0.98f, 0.15f);
      c.line(0.95f, -0.62f, 0.95f, 0.98f, 0.15f);
      c.line(-0.90f, -0.28f, -0.14f, -0.28f, 0.10f);
      c.line(-0.90f, 0.34f, -0.14f, 0.34f, 0.10f);
      for (float x : {-0.74f, -0.46f, -0.18f}) c.line(x, -0.52f, x, 0.82f, 0.10f);
      const float fx = 0.40f + sw;
      c.line(0.90f, -0.22f, fx, -0.38f, 0.10f);
      c.line(0.90f, 0.30f, fx, 0.14f, 0.10f);
      const float a[3][2] = {{0.86f, 0.70f}, {0.66f, 0.54f}, {0.46f, 0.38f}};
      for (int i = 0; i < 3; ++i)
        c.line(a[i][0], -0.48f + i * 0.07f, a[i][1], 0.74f - i * 0.14f, 0.10f);
      break;
    }

    case IC_GARAGE: {
      const float lift = 0.10f * d * sinf(t * 7);
      c.tri(0, -0.98f, 1.0f, -0.42f, -1.0f, -0.42f);
      c.line(-0.88f, -0.42f, -0.88f, 0.92f, 0.14f);
      c.line(0.88f, -0.42f, 0.88f, 0.92f, 0.14f);
      c.line(-0.95f, 0.92f, 0.95f, 0.92f, 0.14f);
      for (int i = 0; i < 3; ++i) {
        const float y = -0.26f + i * 0.16f - lift;
        c.line(-0.66f, y, 0.66f, y, 0.10f);
      }
      break;
    }

    case IC_WASHER: {
      c.box(-0.82f, -0.92f, 1.64f, 1.84f, 0.18f, 0.12f);
      c.dot(0.30f, -0.66f, 0.07f);
      c.dot(0.52f, -0.66f, 0.07f);
      c.line(-0.62f, -0.42f, 0.62f, -0.42f, 0.09f);
      c.ring(0, 0.24f, 0.46f, 0.11f);
      const float a = t * 2.2f;
      c.dot(cosf(a) * 0.22f, 0.24f + sinf(a) * 0.22f, 0.10f);
      break;
    }

    case IC_WINDOW: {
      const float o = 0.30f + 0.10f * d * sinf(t * 9);
      c.line(-0.92f, -0.80f, -0.92f, 0.80f, 0.12f);
      c.line(0.92f, -0.80f, 0.92f, 0.80f, 0.12f);
      c.line(-0.92f, -0.80f, 0.92f, -0.80f, 0.12f);
      c.line(-0.92f, 0.80f, 0.92f, 0.80f, 0.12f);
      c.quad(-0.80f, 0.68f, 0.80f, 0.68f, 0.62f, -0.30f - o, -0.62f, -0.30f - o);
      break;
    }

    case IC_MAIL: {
      c.box(-0.92f, -0.62f, 1.84f, 1.24f, 0.14f, 0.11f);
      const float dd = 0.08f * d * sinf(t * 10);
      c.line(-0.86f, -0.56f, 0, 0.10f + dd, 0.11f);
      c.line(0.86f, -0.56f, 0, 0.10f + dd, 0.11f);
      break;
    }

    case IC_DROP: {
      c.tri(0, -0.92f, 0.52f, 0.10f, -0.52f, 0.10f);
      c.dot(0, 0.18f, 0.52f);
      for (int i = 0; i < 5; ++i)
        c.dot(-0.72f + i * 0.36f, 0.78f + 0.06f * sinf(t * 4 + i), 0.07f);
      break;
    }

    case IC_LOCK:
      c.box(-0.68f, -0.12f, 1.36f, 1.00f, 0.14f, 0);
      c.ring(0, -0.42f, 0.46f, 0.13f);
      break;

    case IC_PERSON: {
      const float sw = 0.10f * icDamp(t, 4.0f) * sinf(t * 6);
      c.dot(0, -0.66f, 0.24f);
      c.line(0, -0.38f, 0, 0.24f, 0.16f);
      c.line(0, -0.22f, -0.46f, 0.06f + sw, 0.12f);
      c.line(0, -0.22f, 0.46f, 0.06f - sw, 0.12f);
      c.line(0, 0.24f, -0.34f, 0.90f - sw, 0.12f);
      c.line(0, 0.24f, 0.34f, 0.90f + sw, 0.12f);
      break;
    }

    case IC_CAR:
      c.quad(-0.62f, -0.18f, -0.40f, -0.66f, 0.40f, -0.66f, 0.62f, -0.18f);
      c.box(-0.92f, -0.22f, 1.84f, 0.56f, 0.14f, 0);
      c.dot(-0.52f, 0.50f, 0.20f);
      c.dot(0.52f, 0.50f, 0.20f);
      break;

    case IC_BULB: {
      c.dot(0, -0.28f, 0.52f);
      c.quad(-0.26f, 0.14f, 0.26f, 0.14f, 0.20f, 0.52f, -0.20f, 0.52f);
      c.line(-0.22f, 0.66f, 0.22f, 0.66f, 0.12f);
      c.line(-0.16f, 0.86f, 0.16f, 0.86f, 0.12f);
      const float db = icDamp(t, 2.0f);
      if (db > 0)
        for (int a = 0; a < 8; ++a) {
          const float ang = a * (float)M_PI / 4;
          const float r0 = 0.68f + 0.08f * db, r1 = 0.92f + 0.20f * db;
          c.line(cosf(ang) * r0, -0.28f + sinf(ang) * r0,
                 cosf(ang) * r1, -0.28f + sinf(ang) * r1, 0.08f);
        }
      break;
    }

    case IC_TRASH: {
      const float lift = 0.12f * d * fabsf(sinf(t * 7));
      c.line(-0.80f, -0.56f - lift, 0.80f, -0.56f - lift, 0.14f);
      c.line(-0.24f, -0.78f - lift, 0.24f, -0.78f - lift, 0.12f);
      c.quad(-0.62f, -0.38f, 0.62f, -0.38f, 0.46f, 0.92f, -0.46f, 0.92f);
      break;
    }

    case IC_WARN: {
      c.tri(0, -0.92f, 1.0f, 0.82f, -1.0f, 0.82f);
      const Ctx cb{g, cx, cy, k, bg};
      cb.line(0, -0.30f, 0, 0.26f, 0.17f);
      cb.dot(0, 0.52f, 0.10f);
      break;
    }

    default:                      // IC_INFO
      c.ring(0, 0, 0.88f, 0.12f);
      c.dot(0, -0.42f, 0.10f);
      c.line(0, -0.12f, 0, 0.50f, 0.16f);
      break;
  }
}
