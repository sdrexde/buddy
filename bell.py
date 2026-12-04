"""Gezeichnete Glocke fuer die Klingel-Meldung.

Ohne Bitmap: ein Umriss aus wenigen Punkten, gefuellt als Polygon, dazu Haube,
Rand und Kloeppel. Die Glocke schwingt um ihren Aufhaengepunkt -- dafuer
werden alle Punkte um diesen Punkt gedreht, statt ein fertiges Bild zu kippen.
Gleiche Konstruktion und gleiche Zahlen wie in bell.h.
"""
import math

import pygame

import theme as T

# Halber Umriss, von oben nach unten, als Vielfache der Groesse k.
# Die Ausbuchtung nach unten macht aus dem Kegel eine Glocke.
HALF = [(0.20, -0.66), (0.30, -0.44), (0.38, -0.18),
        (0.45, 0.06), (0.56, 0.26), (0.70, 0.38)]


def _rot(x, y, px, py, a):
    c, s = math.cos(a), math.sin(a)
    dx, dy = x - px, y - py
    return px + dx * c - dy * s, py + dx * s + dy * c


def draw_bell(surf, col, cx, cy, k, swing=0.0, phase=0.0):
    """cx, cy: Mitte der Glocke. k: Groesse. swing: Ausschlag in Radiant."""
    px, py = cx, cy - k * 0.95
    R = lambda x, y: _rot(cx + x * k, cy + y * k, px, py, swing)

    body = [R(x, y) for x, y in HALF] + [R(-x, y) for x, y in reversed(HALF)]
    pygame.draw.polygon(surf, col, body)

    dome = R(0, -0.62)
    pygame.draw.circle(surf, col, (int(dome[0]), int(dome[1])), int(k * 0.21))

    knob = R(0, -0.88)
    pygame.draw.circle(surf, col, (int(knob[0]), int(knob[1])), int(k * 0.12))

    # Rand: dicker Balken unter dem Koerper
    T.thick_line(surf, col, R(-0.78, 0.40), R(0.78, 0.40), max(4, k * 0.17))

    # Kloeppel schwingt staerker als die Glocke
    cl = R(math.sin(phase) * 0.34, 0.60)
    pygame.draw.circle(surf, col, (int(cl[0]), int(cl[1])), int(k * 0.15))
