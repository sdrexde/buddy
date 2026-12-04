"""Das Gesicht: zwei Augen, ein paar Stimmungen, Blinzeln und leichtes Atmen.

Bewusst ohne Bitmaps/Sprites. Alles sind Rechtecke, Kreise und Boegen, damit
die gleiche Logik spaeter in C++ auf dem ESP32 laufen kann. Alle Groessen
gehen durch T.s(), damit das Gesicht auf 240x320 genauso sitzt wie auf 320x480.
"""
import math
import random

import pygame

import theme as T

MOODS = ["neutral", "happy", "focused", "sleepy", "amazed", "skeptical", "playful"]

# Pro Stimmung: (Breiten-, Hoehen-, Eckradius-, Abstands-Faktor, Form)
_SHAPE = {
    "neutral":   (1.00, 1.00, 0.34, 1.00, "rect"),
    "happy":     (1.05, 0.55, 0.50, 1.00, "arc"),
    "focused":   (1.00, 0.46, 0.30, 0.94, "rect"),
    "sleepy":    (0.95, 0.16, 0.50, 1.00, "rect"),
    "amazed":    (1.18, 1.18, 0.50, 1.06, "rect"),
    "skeptical": (1.00, 1.00, 0.34, 1.00, "skeptical"),
    "playful":   (1.00, 1.00, 0.34, 1.00, "wink"),
}

# Entwurfsmasse bei 320x480; T.s() rechnet auf das aktive Display um.
EYE_W, EYE_H, GAP = 78, 96, 44

# Mund je Stimmung: (Form, Breite als Anteil des Augenabstands, Hoehe/Breite)
_MOUTH = {
    "neutral":   ("line",  0.46, 0.00),
    "happy":     ("smile", 0.66, 0.34),
    "focused":   ("line",  0.32, 0.00),
    "sleepy":    ("line",  0.24, 0.00),
    "amazed":    ("oval",  0.30, 1.15),
    "skeptical": ("tilt",  0.42, 0.16),
    "playful":   ("smile", 0.74, 0.40),
}
MOUTH_DY = 78          # Abstand der Mundmitte unter der Augenmitte (Entwurf)


class Face:
    def __init__(self, mood="neutral", mouth=True):
        self.mood = mood
        self.mouth = mouth
        self.t = 0.0
        self._blink = 0.0            # 0 = offen, 1 = zu
        self._next_blink = random.uniform(2.0, 5.0)
        self._look = [0.0, 0.0]      # aktueller Blick-Offset
        self._look_target = [0.0, 0.0]
        self._next_look = random.uniform(1.5, 4.0)
        self._mood_mix = {m: (1.0 if m == mood else 0.0) for m in MOODS}

    # ---------------------------------------------------------------- update
    def set_mood(self, mood):
        if mood in MOODS:
            self.mood = mood

    def snap_mood(self, mood):
        """Stimmung ohne Ueberblendung setzen (fuer Screenshots)."""
        self.set_mood(mood)
        self._mood_mix = {m: (1.0 if m == mood else 0.0) for m in MOODS}

    def update(self, dt):
        self.t += dt

        # Blinzeln: kurzer Impuls, danach neue Wartezeit.
        self._next_blink -= dt
        if self._next_blink <= 0 and self._blink == 0.0:
            self._blink = 1e-6
        if self._blink > 0:
            self._blink += dt / 0.07
            if self._blink >= 2.0:
                self._blink = 0.0
                self._next_blink = random.uniform(2.0, 6.0)

        # Blickrichtung driftet gelegentlich -- macht das Gesicht lebendig.
        self._next_look -= dt
        if self._next_look <= 0:
            self._look_target = [random.uniform(-1, 1) * 7, random.uniform(-1, 1) * 5]
            self._next_look = random.uniform(1.5, 4.5)
        for i in (0, 1):
            self._look[i] = T.lerp(self._look[i], self._look_target[i], min(1.0, dt * 3))

        # Stimmungswechsel weich ueberblenden.
        for m in MOODS:
            goal = 1.0 if m == self.mood else 0.0
            self._mood_mix[m] = T.lerp(self._mood_mix[m], goal, min(1.0, dt * 6))

    # ------------------------------------------------------------------ draw
    def _params(self):
        """Gemischte Formparameter aller Stimmungen (weiche Uebergaenge)."""
        tot = sum(self._mood_mix.values()) or 1.0
        w = h = r = g = 0.0
        for m, wt in self._mood_mix.items():
            sw, sh, sr, sg, _ = _SHAPE[m]
            w += sw * wt; h += sh * wt; r += sr * wt; g += sg * wt
        return w / tot, h / tot, r / tot, g / tot

    def _blink_factor(self):
        if self._blink <= 0:
            return 1.0
        p = self._blink if self._blink <= 1.0 else 2.0 - self._blink
        return max(0.06, 1.0 - p)

    def _mouth(self, surf, col, cx, cy, span):
        kind, fw, fh = _MOUTH[self._dominant_name()]
        w = span * fw
        h = w * fh
        t = max(T.s(7), w * 0.16)
        if kind == "smile":
            T.arc(surf, col, (cx, cy - h * 0.35), w / 2, max(h, w * 0.22),
                  200, 340, t)
        elif kind == "oval":
            r = pygame.Rect(0, 0, int(w), int(max(w * fh, 6)))
            r.center = (int(cx), int(cy))
            pygame.draw.ellipse(surf, col, r, max(2, int(t * 0.7)))
        elif kind == "tilt":
            T.thick_line(surf, col, (cx - w / 2, cy + h), (cx + w / 2, cy - h), t)
        else:
            T.thick_line(surf, col, (cx - w / 2, cy), (cx + w / 2, cy), t)

    def _dominant_name(self):
        return MOODS[self._dominant()]

    def _dominant(self):
        best = 0
        for i, m in enumerate(MOODS):
            if self._mood_mix[m] > self._mood_mix[MOODS[best]]:
                best = i
        return best

    def draw(self, surf, th, cy=None):
        fw, fh, fr, fg = self._params()
        bob = math.sin(self.t * 1.1) * T.s(4)
        cy = (cy if cy is not None else T.fy(0.46)) + bob
        cx = T.W / 2

        ew = T.s(EYE_W) * fw
        eh = T.s(EYE_H) * fh * self._blink_factor()
        rad = int(max(2, min(ew, eh) * fr))
        dx = (ew + T.s(GAP) * fg) / 2
        lx, rx = cx - dx + self._look[0] * T.S, cx + dx + self._look[0] * T.S
        ey = cy + self._look[1] * T.S

        shape_kind = _SHAPE[max(self._mood_mix, key=self._mood_mix.get)][4]
        col = th["accent"]

        span = rx - lx + ew        # Gesamtbreite der Augenpartie
        if self.mouth:
            # Mund folgt der Blickbewegung, sonst zerfaellt das Gesicht
            self._mouth(surf, col, cx + self._look[0] * T.S * 0.6,
                        ey + T.s(MOUTH_DY), span)

        if shape_kind == "arc" and self._blink <= 0:
            self._arc_eye(surf, col, lx, ey, ew * 1.15, T.s(EYE_H) * 0.9)
            self._arc_eye(surf, col, rx, ey, ew * 1.15, T.s(EYE_H) * 0.9)
            return

        hl, hr = eh, eh
        if shape_kind == "skeptical" and self._blink <= 0:
            hr = eh * 0.45
        if shape_kind == "wink" and self._blink <= 0:
            hr = max(T.s(8), eh * 0.12)

        self._eye(surf, col, th, lx, ey, ew, hl, rad)
        self._eye(surf, col, th, rx, ey, ew, hr, max(2, int(min(ew, hr) * fr)))

    def _eye(self, surf, col, th, cx, cy, w, h, rad):
        rect = pygame.Rect(0, 0, int(w), int(max(3, h)))
        rect.center = (int(cx), int(cy))
        T.rrect(surf, col, rect, radius=rad)
        # Kleines Glanzlicht oben links -- billig, wirkt aber sofort lebendig.
        if h > T.s(24):
            gx, gy = rect.left + w * 0.26, rect.top + h * 0.24
            pygame.draw.circle(surf, th["bg"], (int(gx), int(gy)), max(2, int(w * 0.09)))

    def _arc_eye(self, surf, col, cx, cy, w, h):
        th = max(T.s(10), h * 0.26)
        T.arc(surf, col, (cx, cy + h * 0.25), w / 2 - th / 2, h / 2 - th / 2, 18, 162, th)
