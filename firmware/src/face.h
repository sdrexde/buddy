// Das Gesicht -- direkte Portierung von face.py.
// Zeichnet nur Rechtecke, Kreise und Punktketten, keine Bitmaps.
#pragma once

#include <LovyanGFX.hpp>
#include <math.h>

struct Theme {
  uint16_t bg, card, fg, dim, accent, warn, good;
};

enum Mood : uint8_t {
  MOOD_NEUTRAL, MOOD_HAPPY, MOOD_FOCUSED, MOOD_SLEEPY,
  MOOD_AMAZED, MOOD_SKEPTICAL, MOOD_PLAYFUL, MOOD_COUNT
};

static const char* kMoodNames[MOOD_COUNT] = {
    "neutral", "happy", "focused", "sleepy", "amazed", "skeptical", "playful"};

enum EyeShape : uint8_t { SH_RECT, SH_ARC, SH_SKEPTICAL, SH_WINK };
enum MouthShape : uint8_t { MO_LINE, MO_SMILE, MO_OVAL, MO_TILT };

struct MouthSpec {
  MouthShape shape;
  float w;      // Breite als Anteil der Augenpartie
  float h;      // Hoehe im Verhaeltnis zur Breite
};

// Mund je Stimmung, gleiche Reihenfolge wie Mood
static const MouthSpec kMouths[] = {
    {MO_LINE,  0.46f, 0.00f},   // neutral
    {MO_SMILE, 0.66f, 0.34f},   // happy
    {MO_LINE,  0.32f, 0.00f},   // focused
    {MO_LINE,  0.24f, 0.00f},   // sleepy
    {MO_OVAL,  0.30f, 1.15f},   // amazed
    {MO_TILT,  0.42f, 0.16f},   // skeptical
    {MO_SMILE, 0.74f, 0.40f},   // playful
};

struct MoodShape {
  float w, h, r, gap;
  EyeShape shape;
};

static const MoodShape kShapes[MOOD_COUNT] = {
    {1.00f, 1.00f, 0.34f, 1.00f, SH_RECT},       // neutral
    {1.05f, 0.55f, 0.50f, 1.00f, SH_ARC},        // happy
    {1.00f, 0.46f, 0.30f, 0.94f, SH_RECT},       // focused
    {0.95f, 0.16f, 0.50f, 1.00f, SH_RECT},       // sleepy
    {1.18f, 1.18f, 0.50f, 1.06f, SH_RECT},       // amazed
    {1.00f, 1.00f, 0.34f, 1.00f, SH_SKEPTICAL},  // skeptical
    {1.00f, 1.00f, 0.34f, 1.00f, SH_WINK},       // playful
};

// Dicker Bogen als Punktkette. fillArc gibt es nicht, und bei dieser
// Strichstaerke sieht eine Punktkette ohnehin sauberer aus.
inline void arcDots(LovyanGFX* g, uint16_t color, float cx, float cy, float rx,
                    float ry, float a0deg, float a1deg, float thick) {
  const float span = (a1deg - a0deg) * (float)M_PI / 180.0f;
  const int steps = (int)fmaxf(6.0f, fabsf(span) * fmaxf(rx, ry) / 2.2f);
  const float r = fmaxf(1.0f, thick * 0.5f);
  for (int i = 0; i <= steps; ++i) {
    const float a = a0deg * (float)M_PI / 180.0f + span * ((float)i / steps);
    g->fillSmoothCircle((int)lroundf(cx + cosf(a) * rx),
                        (int)lroundf(cy - sinf(a) * ry), (int)r, color);
  }
}

// Dicke Linie als Punktkette -- gleiche Technik wie arcDots.
inline void thickLine(LovyanGFX* g, uint16_t color, float x0, float y0,
                      float x1, float y1, float thick) {
  const float dx = x1 - x0, dy = y1 - y0;
  const int steps = (int)fmaxf(2.0f, sqrtf(dx * dx + dy * dy) / 2.0f);
  const int r = (int)fmaxf(1.0f, thick * 0.5f);
  for (int i = 0; i <= steps; ++i) {
    const float t = (float)i / steps;
    g->fillSmoothCircle((int)lroundf(x0 + dx * t), (int)lroundf(y0 + dy * t), r,
                        color);
  }
}

class Face {
 public:
  // Entwurfsmasse bei 320x480; scale() rechnet auf das echte Display um.
  static constexpr float kEyeW = 78, kEyeH = 96, kGap = 44;
  static constexpr float kMouthDy = 78;   // Mundmitte unter der Augenmitte

  bool mouth = true;

  void setSize(int w, int h) {
    _w = w;
    _h = h;
    _s = fminf(w / 320.0f, h / 480.0f);
  }

  void setMood(Mood m) { _mood = m; }
  Mood mood() const { return _mood; }

  void cycleMood() { _mood = (Mood)((_mood + 1) % MOOD_COUNT); }

  void update(float dt) {
    _t += dt;

    _nextBlink -= dt;
    if (_nextBlink <= 0 && _blink == 0.0f) _blink = 1e-6f;
    if (_blink > 0) {
      _blink += dt / 0.07f;
      if (_blink >= 2.0f) {
        _blink = 0.0f;
        _nextBlink = randf(2.0f, 6.0f);
      }
    }

    _nextLook -= dt;
    if (_nextLook <= 0) {
      _lookTx = randf(-7, 7);
      _lookTy = randf(-5, 5);
      _nextLook = randf(1.5f, 4.5f);
    }
    _lookX += (_lookTx - _lookX) * fminf(1.0f, dt * 3);
    _lookY += (_lookTy - _lookY) * fminf(1.0f, dt * 3);

    for (int m = 0; m < MOOD_COUNT; ++m) {
      const float goal = (m == _mood) ? 1.0f : 0.0f;
      _mix[m] += (goal - _mix[m]) * fminf(1.0f, dt * 6);
    }
  }

  void snapMood(Mood m) {
    _mood = m;
    for (int i = 0; i < MOOD_COUNT; ++i) _mix[i] = (i == m) ? 1.0f : 0.0f;
  }

  // yoff: Verschiebung, wenn in ein Teil-Sprite gezeichnet wird.
  void draw(LovyanGFX* g, const Theme& th, int yoff = 0) {
    float fw = 0, fh = 0, fr = 0, fg = 0, tot = 0;
    for (int m = 0; m < MOOD_COUNT; ++m) {
      tot += _mix[m];
      fw += kShapes[m].w * _mix[m];
      fh += kShapes[m].h * _mix[m];
      fr += kShapes[m].r * _mix[m];
      fg += kShapes[m].gap * _mix[m];
    }
    if (tot <= 0) tot = 1;
    fw /= tot; fh /= tot; fr /= tot; fg /= tot;

    const float bob = sinf(_t * 1.1f) * s(4);
    const float cy = _h * 0.46f + bob - yoff;
    const float cx = _w * 0.5f;

    const float ew = s(kEyeW) * fw;
    const float eh = s(kEyeH) * fh * blinkFactor();
    const float dx = (ew + s(kGap) * fg) * 0.5f;
    const float lx = cx - dx + _lookX * _s, rx = cx + dx + _lookX * _s;
    const float ey = cy + _lookY * _s;

    const EyeShape shape = kShapes[dominant()].shape;
    const uint16_t col = th.accent;

    if (mouth) {   // Mund folgt der Blickbewegung, sonst zerfaellt das Gesicht
      drawMouth(g, col, cx + _lookX * _s * 0.6f, ey + s(kMouthDy),
                (rx - lx) + ew);
    }

    if (shape == SH_ARC && _blink <= 0) {
      arcEye(g, col, lx, ey, ew * 1.15f, s(kEyeH) * 0.9f);
      arcEye(g, col, rx, ey, ew * 1.15f, s(kEyeH) * 0.9f);
      return;
    }

    float hl = eh, hr = eh;
    if (shape == SH_SKEPTICAL && _blink <= 0) hr = eh * 0.45f;
    if (shape == SH_WINK && _blink <= 0) hr = fmaxf(s(8), eh * 0.12f);

    eye(g, col, th, lx, ey, ew, hl, fr);
    eye(g, col, th, rx, ey, ew, hr, fr);
  }

 private:
  float s(float v) const { return fmaxf(1.0f, v * _s); }

  static float randf(float a, float b) {
    return a + (b - a) * (float)(esp_random() & 0xFFFF) / 65535.0f;
  }

  int dominant() const {
    int best = 0;
    for (int m = 1; m < MOOD_COUNT; ++m)
      if (_mix[m] > _mix[best]) best = m;
    return best;
  }

  float blinkFactor() const {
    if (_blink <= 0) return 1.0f;
    const float p = (_blink <= 1.0f) ? _blink : 2.0f - _blink;
    return fmaxf(0.06f, 1.0f - p);
  }

  void eye(LovyanGFX* g, uint16_t col, const Theme& th, float cx, float cy,
           float w, float h, float fr) {
    h = fmaxf(3.0f, h);
    const int rad = (int)fmaxf(2.0f, fminf(w, h) * fr);
    const int x = (int)lroundf(cx - w * 0.5f), y = (int)lroundf(cy - h * 0.5f);
    g->fillSmoothRoundRect(x, y, (int)lroundf(w), (int)lroundf(h), rad, col);
    if (h > s(24)) {  // Glanzlicht -- billig, wirkt aber sofort lebendig
      g->fillSmoothCircle((int)(x + w * 0.26f), (int)(y + h * 0.24f),
                          (int)fmaxf(2.0f, w * 0.09f), th.bg);
    }
  }

  void drawMouth(LovyanGFX* g, uint16_t col, float cx, float cy, float span) {
    const MouthSpec& m = kMouths[dominant()];
    const float w = span * m.w;
    const float h = w * m.h;
    const float t = fmaxf(s(7), w * 0.16f);
    switch (m.shape) {
      case MO_SMILE:
        arcDots(g, col, cx, cy - h * 0.35f, w * 0.5f, fmaxf(h, w * 0.22f),
                200, 340, t);
        break;
      case MO_OVAL: {
        const int rx = (int)(w * 0.5f), ry = (int)fmaxf(3.0f, w * m.h * 0.5f);
        g->drawEllipse((int)cx, (int)cy, rx, ry, col);
        g->drawEllipse((int)cx, (int)cy, rx - 1, ry - 1, col);
        g->drawEllipse((int)cx, (int)cy, rx - 2, ry - 2, col);
        break;
      }
      case MO_TILT:
        thickLine(g, col, cx - w * 0.5f, cy + h, cx + w * 0.5f, cy - h, t);
        break;
      default:
        thickLine(g, col, cx - w * 0.5f, cy, cx + w * 0.5f, cy, t);
    }
  }

  void arcEye(LovyanGFX* g, uint16_t col, float cx, float cy, float w, float h) {
    const float thick = fmaxf(s(10), h * 0.26f);
    arcDots(g, col, cx, cy + h * 0.25f, w * 0.5f - thick * 0.5f,
            h * 0.5f - thick * 0.5f, 18, 162, thick);
  }

  int _w = 240, _h = 320;
  float _s = 0.666f;
  Mood _mood = MOOD_NEUTRAL;
  float _t = 0, _blink = 0, _nextBlink = 3.0f;
  float _lookX = 0, _lookY = 0, _lookTx = 0, _lookTy = 0, _nextLook = 2.0f;
  float _mix[MOOD_COUNT] = {1, 0, 0, 0, 0, 0, 0};
};
