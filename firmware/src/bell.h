// Gezeichnete Glocke fuer die Klingel-Meldung.
//
// Ohne Bitmap: ein Umriss aus wenigen Punkten, gefuellt als Dreiecksfaecher,
// dazu Haube, Rand und Kloeppel. Die Glocke schwingt um ihren Aufhaengepunkt
// -- dafuer werden alle Punkte um diesen Punkt gedreht, statt ein fertiges
// Bild zu kippen. Gleiche Konstruktion und gleiche Zahlen wie in bell.py.
#pragma once

#include <LovyanGFX.hpp>
#include <math.h>

// Halber Umriss, von oben nach unten, als Vielfache der Groesse k.
// Die Ausbuchtung nach unten macht aus dem Kegel eine Glocke.
static const float kBellHalf[][2] = {
    {0.20f, -0.66f}, {0.30f, -0.44f}, {0.38f, -0.18f},
    {0.45f,  0.06f}, {0.56f,  0.26f}, {0.70f,  0.38f},
};
static const int kBellHalfN = sizeof(kBellHalf) / sizeof(kBellHalf[0]);

struct Pt {
  float x, y;
};

inline Pt bellRot(float x, float y, float px, float py, float a) {
  const float c = cosf(a), s = sinf(a), dx = x - px, dy = y - py;
  return {px + dx * c - dy * s, py + dx * s + dy * c};
}

// cx, cy: Mitte der Glocke.  k: Groesse.  swing: Ausschlag in Radiant,
// phase treibt den Kloeppel.
inline void drawBell(LovyanGFX* g, float cx, float cy, float k, float swing,
                     float phase, uint16_t col) {
  const float px = cx, py = cy - k * 0.95f;      // Aufhaengepunkt
  auto R = [&](float rx, float ry) {
    return bellRot(cx + rx * k, cy + ry * k, px, py, swing);
  };

  // Koerper: Faecher aus Dreiecken um einen Punkt in der Mitte
  const Pt mid = R(0.0f, -0.10f);
  Pt prev = R(kBellHalf[0][0], kBellHalf[0][1]);
  for (int i = 1; i < kBellHalfN; ++i) {         // rechte Haelfte
    const Pt cur = R(kBellHalf[i][0], kBellHalf[i][1]);
    g->fillTriangle(mid.x, mid.y, prev.x, prev.y, cur.x, cur.y, col);
    prev = cur;
  }
  prev = R(-kBellHalf[0][0], kBellHalf[0][1]);
  for (int i = 1; i < kBellHalfN; ++i) {         // linke Haelfte
    const Pt cur = R(-kBellHalf[i][0], kBellHalf[i][1]);
    g->fillTriangle(mid.x, mid.y, prev.x, prev.y, cur.x, cur.y, col);
    prev = cur;
  }
  {   // Oberkante und Unterkante schliessen
    const Pt a = R(kBellHalf[0][0], kBellHalf[0][1]);
    const Pt b = R(-kBellHalf[0][0], kBellHalf[0][1]);
    g->fillTriangle(mid.x, mid.y, a.x, a.y, b.x, b.y, col);
    const int n = kBellHalfN - 1;
    const Pt c = R(kBellHalf[n][0], kBellHalf[n][1]);
    const Pt d = R(-kBellHalf[n][0], kBellHalf[n][1]);
    g->fillTriangle(mid.x, mid.y, c.x, c.y, d.x, d.y, col);
  }

  const Pt dome = R(0.0f, -0.62f);
  g->fillSmoothCircle(dome.x, dome.y, k * 0.21f, col);

  const Pt knob = R(0.0f, -0.88f);
  g->fillSmoothCircle(knob.x, knob.y, k * 0.12f, col);

  // Rand: dicker Balken unter dem Koerper, dicht abgeschritten
  const Pt rl = R(-0.78f, 0.40f), rr = R(0.78f, 0.40f);
  const float dx = rr.x - rl.x, dy = rr.y - rl.y;
  const int steps = (int)fmaxf(4.0f, sqrtf(dx * dx + dy * dy));
  const int th = (int)fmaxf(2.0f, k * 0.085f);
  for (int i = 0; i <= steps; ++i) {
    const float t = (float)i / steps;
    g->fillSmoothCircle(rl.x + dx * t, rl.y + dy * t, th, col);
  }

  // Kloeppel schwingt staerker als die Glocke
  const Pt cl = R(sinf(phase) * 0.34f, 0.60f);
  g->fillSmoothCircle(cl.x, cl.y, k * 0.15f, col);
}
