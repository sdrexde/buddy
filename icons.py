"""Gezeichnete Symbole fuer die Meldungen.

Ohne Bitmap, alles aus Rechtecken, Kreisen, Polygonen und Linien -- damit es
sich eins zu eins nach C++ portieren laesst (icons.h). Jedes Symbol steckt in
einem Quadrat der Kantenlaenge 2k um (cx, cy); alle Koordinaten sind
Vielfache von k, damit die Groesse frei bleibt.

`t` ist die Laufzeit in Sekunden und treibt die Bewegung. Sie klingt nach
etwa drei Sekunden aus -- ein Symbol, das dauerhaft zappelt, nervt auf einem
Geraet, das den ganzen Tag auf dem Schreibtisch steht.
"""
import math

import pygame

import theme as T

KINDS = ["bell", "door", "gate", "garage", "washer", "window", "mail",
         "drop", "lock", "person", "car", "bulb", "trash", "info", "warn"]

# Klartext fuer die Weboberflaeche
LABELS = {
    "bell": "Klingel", "door": "Tür offen", "gate": "Gartentor offen",
    "garage": "Garage offen", "washer": "Waschmaschine", "window": "Fenster offen",
    "mail": "Post", "drop": "Wasser", "lock": "Abgeschlossen",
    "person": "Bewegung", "car": "Auto", "bulb": "Licht", "trash": "Müll",
    "info": "Hinweis", "warn": "Achtung",
}


def damp(t, secs=3.0):
    return max(0.0, 1.0 - t / secs)


def _poly(surf, col, cx, cy, k, pts):
    pygame.draw.polygon(surf, col, [(cx + x * k, cy + y * k) for x, y in pts])


def _line(surf, col, cx, cy, k, a, b, w):
    T.thick_line(surf, col, (cx + a[0] * k, cy + a[1] * k),
                 (cx + b[0] * k, cy + b[1] * k), max(3, w * k))


def _circle(surf, col, cx, cy, k, p, r, width=0):
    pygame.draw.circle(surf, col, (int(cx + p[0] * k), int(cy + p[1] * k)),
                       max(2, int(r * k)), int(width * k) if width else 0)


# --------------------------------------------------------------------- Tuer
def door(surf, col, cx, cy, k, t):
    """Zarge mit offenem Blatt. Die leere linke Haelfte macht das Offene
    lesbar -- ein vollflaechig gefuelltes Blatt wirkt wie eine zue Tuer."""
    sw = 0.10 * damp(t) * math.sin(t * 9)          # Nachschwingen
    # Zarge: zwei Pfosten und Sturz, unten offen
    _line(surf, col, cx, cy, k, (-0.86, -0.95), (-0.86, 0.95), 0.12)
    _line(surf, col, cx, cy, k, (0.86, -0.95), (0.86, 0.95), 0.12)
    _line(surf, col, cx, cy, k, (-0.92, -0.95), (0.92, -0.95), 0.12)
    # Blatt, am rechten Pfosten angeschlagen und zum Betrachter geschwungen
    w = 0.08 - sw
    _poly(surf, col, cx, cy, k, [(0.86, -0.95), (w, -0.70),
                                 (w, 1.02), (0.86, 0.95)])
    _circle(surf, col, cx, cy, k, (w + 0.14, 0.16), 0.07)


# ------------------------------------------------------------------ Gartentor
def gate(surf, col, cx, cy, k, t):
    """Zaun mit zwei Pfosten; der rechte Fluegel steht nach hinten offen.
    Er wird schmaler und kuerzer gezeichnet -- diese Verkuerzung ist das,
    was das Offene erkennbar macht."""
    sw = 0.08 * damp(t) * math.sin(t * 8)
    for sx in (-1, 1):                              # Pfosten
        _line(surf, col, cx, cy, k, (sx * 0.95, -0.62), (sx * 0.95, 0.98), 0.15)

    # linker Fluegel: zu, voller Hoehe
    for y in (-0.28, 0.34):
        _line(surf, col, cx, cy, k, (-0.90, y), (-0.14, y), 0.10)
    for x in (-0.74, -0.46, -0.18):
        _line(surf, col, cx, cy, k, (x, -0.52), (x, 0.82), 0.10)

    # rechter Fluegel: offen, perspektivisch verkuerzt und angehoben
    nx, fx = 0.90, 0.40 + sw                        # nah am Pfosten / innen
    for dy in (-0.22, 0.30):
        _line(surf, col, cx, cy, k, (nx, dy), (fx, dy - 0.16), 0.10)
    for i, (x0, x1) in enumerate(((0.86, 0.70), (0.66, 0.54), (0.46, 0.38))):
        top = -0.48 + i * 0.07
        _line(surf, col, cx, cy, k, (x0, top), (x1, 0.74 - i * 0.14), 0.10)


# -------------------------------------------------------------------- Garage
def garage(surf, col, cx, cy, k, t):
    lift = 0.10 * damp(t) * math.sin(t * 7)
    _poly(surf, col, cx, cy, k, [(0, -0.98), (1.0, -0.42), (-1.0, -0.42)])  # Dach
    for sx in (-1, 1):                               # Seitenwaende
        _line(surf, col, cx, cy, k, (sx * 0.88, -0.42), (sx * 0.88, 0.92), 0.14)
    _line(surf, col, cx, cy, k, (-0.95, 0.92), (0.95, 0.92), 0.14)
    for i in range(3):                               # hochgefahrenes Tor
        y = -0.26 + i * 0.16 - lift
        _line(surf, col, cx, cy, k, (-0.66, y), (0.66, y), 0.10)


# -------------------------------------------------------------- Waschmaschine
def washer(surf, col, cx, cy, k, t):
    pygame.draw.rect(surf, col, pygame.Rect(
        int(cx - 0.82 * k), int(cy - 0.92 * k), int(1.64 * k), int(1.84 * k)),
        max(3, int(0.12 * k)), border_radius=int(0.18 * k))
    for x in (0.30, 0.52):                           # Bedienknoepfe
        _circle(surf, col, cx, cy, k, (x, -0.66), 0.07)
    _line(surf, col, cx, cy, k, (-0.62, -0.42), (0.62, -0.42), 0.09)
    _circle(surf, col, cx, cy, k, (0, 0.24), 0.46, 0.11)   # Trommel
    a = t * 2.2                                      # Waesche dreht sich
    _circle(surf, col, cx, cy, k,
            (math.cos(a) * 0.22, 0.24 + math.sin(a) * 0.22), 0.10)


# ------------------------------------------------------------------ Fenster
def window(surf, col, cx, cy, k, t):
    sw = 0.10 * damp(t) * math.sin(t * 9)
    _line(surf, col, cx, cy, k, (-0.92, -0.80), (-0.92, 0.80), 0.12)
    _line(surf, col, cx, cy, k, (-0.92, -0.80), (0.92, -0.80), 0.12)
    _line(surf, col, cx, cy, k, (0.92, -0.80), (0.92, 0.80), 0.12)
    _line(surf, col, cx, cy, k, (-0.92, 0.80), (0.92, 0.80), 0.12)
    # gekippter Fluegel: unten angeschlagen, oben nach vorn
    o = 0.30 + sw
    _poly(surf, col, cx, cy, k, [(-0.80, 0.68), (0.80, 0.68),
                                 (0.62, -0.30 - o), (-0.62, -0.30 - o)])


# --------------------------------------------------------------------- Post
def mail(surf, col, cx, cy, k, t):
    r = int(0.14 * k)
    pygame.draw.rect(surf, col, pygame.Rect(
        int(cx - 0.92 * k), int(cy - 0.62 * k), int(1.84 * k), int(1.24 * k)),
        max(3, int(0.11 * k)), border_radius=r)
    d = 0.08 * damp(t) * math.sin(t * 10)
    _line(surf, col, cx, cy, k, (-0.86, -0.56), (0, 0.10 + d), 0.11)
    _line(surf, col, cx, cy, k, (0.86, -0.56), (0, 0.10 + d), 0.11)


# ------------------------------------------------------------------- Wasser
def drop(surf, col, cx, cy, k, t):
    _poly(surf, col, cx, cy, k, [(0, -0.92), (0.52, 0.10), (-0.52, 0.10)])
    _circle(surf, col, cx, cy, k, (0, 0.18), 0.52)
    # Welle darunter
    y = 0.74 + 0.05 * math.sin(t * 4)
    for i in range(5):
        _circle(surf, col, cx, cy, k,
                (-0.72 + i * 0.36, y + 0.06 * math.sin(t * 4 + i)), 0.07)


# -------------------------------------------------------------- Abgeschlossen
def lock(surf, col, cx, cy, k, t):
    r = int(0.14 * k)
    pygame.draw.rect(surf, col, pygame.Rect(
        int(cx - 0.68 * k), int(cy - 0.12 * k), int(1.36 * k), int(1.00 * k)),
        0, border_radius=r)
    pygame.draw.circle(surf, col, (int(cx), int(cy - 0.42 * k)),
                       int(0.46 * k), max(3, int(0.13 * k)))
    _circle(surf, col, cx, cy, k, (0, 0.34), 0.11)


# ----------------------------------------------------------------- Bewegung
def person(surf, col, cx, cy, k, t):
    sw = 0.10 * damp(t, 4.0) * math.sin(t * 6)
    _circle(surf, col, cx, cy, k, (0, -0.66), 0.24)
    _line(surf, col, cx, cy, k, (0, -0.38), (0, 0.24), 0.16)
    _line(surf, col, cx, cy, k, (0, -0.22), (-0.46, 0.06 + sw), 0.12)
    _line(surf, col, cx, cy, k, (0, -0.22), (0.46, 0.06 - sw), 0.12)
    _line(surf, col, cx, cy, k, (0, 0.24), (-0.34, 0.90 - sw), 0.12)
    _line(surf, col, cx, cy, k, (0, 0.24), (0.34, 0.90 + sw), 0.12)


# --------------------------------------------------------------------- Auto
def car(surf, col, cx, cy, k, t):
    _poly(surf, col, cx, cy, k, [(-0.62, -0.18), (-0.40, -0.66),
                                 (0.40, -0.66), (0.62, -0.18)])
    pygame.draw.rect(surf, col, pygame.Rect(
        int(cx - 0.92 * k), int(cy - 0.22 * k), int(1.84 * k), int(0.56 * k)),
        0, border_radius=int(0.14 * k))
    for sx in (-0.52, 0.52):
        _circle(surf, col, cx, cy, k, (sx, 0.50), 0.20)


# -------------------------------------------------------------------- Licht
def bulb(surf, col, cx, cy, k, t):
    _circle(surf, col, cx, cy, k, (0, -0.28), 0.52)
    _poly(surf, col, cx, cy, k, [(-0.26, 0.14), (0.26, 0.14),
                                 (0.20, 0.52), (-0.20, 0.52)])
    _line(surf, col, cx, cy, k, (-0.22, 0.66), (0.22, 0.66), 0.12)
    _line(surf, col, cx, cy, k, (-0.16, 0.86), (0.16, 0.86), 0.12)
    # Strahlen blitzen kurz auf
    d = damp(t, 2.0)
    if d > 0:
        for a in range(8):
            ang = a * math.pi / 4
            r0, r1 = 0.68 + 0.08 * d, 0.92 + 0.20 * d
            _line(surf, col, cx, cy, k,
                  (math.cos(ang) * r0, -0.28 + math.sin(ang) * r0),
                  (math.cos(ang) * r1, -0.28 + math.sin(ang) * r1), 0.08)


# --------------------------------------------------------------------- Muell
def trash(surf, col, cx, cy, k, t):
    lift = 0.12 * damp(t) * abs(math.sin(t * 7))
    _line(surf, col, cx, cy, k, (-0.80, -0.56 - lift), (0.80, -0.56 - lift), 0.14)
    _line(surf, col, cx, cy, k, (-0.24, -0.78 - lift), (0.24, -0.78 - lift), 0.12)
    _poly(surf, col, cx, cy, k, [(-0.62, -0.38), (0.62, -0.38),
                                 (0.46, 0.92), (-0.46, 0.92)])


# ---------------------------------------------------------------- Hinweis
def info(surf, col, cx, cy, k, t):
    _circle(surf, col, cx, cy, k, (0, 0), 0.88, 0.12)
    _circle(surf, col, cx, cy, k, (0, -0.42), 0.10)
    _line(surf, col, cx, cy, k, (0, -0.12), (0, 0.50), 0.16)


def warn(surf, col, cx, cy, k, t):
    _poly(surf, col, cx, cy, k, [(0, -0.92), (1.0, 0.82), (-1.0, 0.82)])


def warn_inner(surf, bg, cx, cy, k):
    _line(surf, bg, cx, cy, k, (0, -0.30), (0, 0.26), 0.17)
    _circle(surf, bg, cx, cy, k, (0, 0.52), 0.10)


def draw(surf, kind, col, bg, cx, cy, k, t):
    if kind == "bell":
        from bell import draw_bell
        draw_bell(surf, col, cx, cy, k,
                  math.sin(t * 11.0) * 0.30 * damp(t, 3.5), t * 13.0)
    elif kind == "door":   door(surf, col, cx, cy, k, t)
    elif kind == "gate":   gate(surf, col, cx, cy, k, t)
    elif kind == "garage": garage(surf, col, cx, cy, k, t)
    elif kind == "washer": washer(surf, col, cx, cy, k, t)
    elif kind == "window": window(surf, col, cx, cy, k, t)
    elif kind == "mail":   mail(surf, col, cx, cy, k, t)
    elif kind == "drop":   drop(surf, col, cx, cy, k, t)
    elif kind == "lock":   lock(surf, col, cx, cy, k, t)
    elif kind == "person": person(surf, col, cx, cy, k, t)
    elif kind == "car":    car(surf, col, cx, cy, k, t)
    elif kind == "bulb":   bulb(surf, col, cx, cy, k, t)
    elif kind == "trash":  trash(surf, col, cx, cy, k, t)
    elif kind == "warn":
        warn(surf, col, cx, cy, k, t)
        warn_inner(surf, bg, cx, cy, k)
    else:                  info(surf, col, cx, cy, k, t)
