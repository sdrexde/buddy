"""Farben, Fonts und kleine Zeichen-Helfer fuer den Buddy.

Alles hier ist absichtlich primitiv gehalten: runde Rechtecke, Kreise, Boegen,
Text. Genau das kann ein ESP32 mit LovyanGFX/TFT_eSPI auch -- der Simulator
soll nichts benutzen, was sich spaeter nicht 1:1 portieren laesst.
"""
import glob
import math
import os

import pygame

# Aktive Aufloesung. Default ist das ESP32-2432S024 (2.4", ILI9341, 240x320).
# Das Layout ist auf 320x480 entworfen und wird ueber S heruntergerechnet,
# damit die gleiche Datei auch groessere Displays bedienen kann.
W, H = 240, 320
S = min(W / 320, H / 480)


def set_size(w, h):
    """Aufloesung wechseln (z.B. 320x480 fuer ein 3.5\"-Display)."""
    global W, H, S
    W, H, S = w, h, min(w / 320, h / 480)
    _cache.clear()


def s(v):
    """Groesse/Abstand vom 320x480-Entwurf auf die aktive Aufloesung."""
    return max(1, int(round(v * S)))


def fy(frac):
    """Vertikale Position als Anteil der Hoehe."""
    return int(H * frac)

DARK = {
    "bg":     (14, 15, 18),
    "card":   (27, 29, 34),
    "fg":     (238, 240, 244),
    "dim":    (124, 131, 143),
    "accent": (86, 196, 255),
    "warn":   (255, 176, 80),
    "good":   (110, 220, 150),
}
LIGHT = {
    "bg":     (245, 246, 248),
    "card":   (255, 255, 255),
    "fg":     (22, 24, 28),
    "dim":    (120, 127, 138),
    "accent": (0, 120, 212),
    "warn":   (200, 110, 0),
    "good":   (20, 150, 90),
}

_FONT_DIRS = [
    "/usr/share/fonts/opentype/inter",
    "/usr/share/fonts/truetype/inter",
    "/usr/share/fonts/truetype/dejavu",
    "/usr/share/fonts/truetype/liberation",
    "/usr/local/share/fonts",
    os.path.expanduser("~/.fonts"),
]
_WEIGHTS = {
    "regular": ("Inter-Regular", "DejaVuSans", "LiberationSans-Regular"),
    "medium":  ("Inter-Medium", "Inter-Regular", "DejaVuSans", "LiberationSans-Regular"),
    "bold":    ("Inter-Bold", "DejaVuSans-Bold", "LiberationSans-Bold"),
}
_cache = {}


def _find(weight):
    for stem in _WEIGHTS[weight]:
        for d in _FONT_DIRS:
            for ext in (".otf", ".ttf"):
                hits = glob.glob(os.path.join(d, stem + ext))
                if hits:
                    return hits[0]
    return None


def font(size, weight="regular"):
    key = (size, weight)
    if key not in _cache:
        path = _find(weight)
        _cache[key] = pygame.font.Font(path, size) if path else pygame.font.SysFont(None, size)
    return _cache[key]


def text(surf, s, size, color, center=None, topleft=None, midtop=None, weight="regular"):
    img = font(size, weight).render(str(s), True, color)
    r = img.get_rect()
    if center:
        r.center = center
    elif midtop:
        r.midtop = midtop
    else:
        r.topleft = topleft or (0, 0)
    surf.blit(img, r)
    return r


def rrect(surf, color, rect, radius=12, width=0):
    pygame.draw.rect(surf, color, pygame.Rect(rect), width, border_radius=radius)


def arc(surf, color, center, rx, ry, a0, a1, thickness):
    """Dicker Bogen als Punktkette.

    pygame.draw.arc franst bei grosser Strichstaerke aus, und auf dem ESP32
    gibt es ohnehin kein fillArc -- dort zeichnet man genauso: Winkel
    abschreiten und Kreise setzen. Winkel in Grad, 0 = rechts, gegen den
    Uhrzeigersinn, Bildschirm-y invertiert.
    """
    span = math.radians(a1 - a0)
    steps = max(6, int(abs(span) * max(rx, ry) / 2.2))
    r = max(1, int(thickness / 2))
    for i in range(steps + 1):
        a = math.radians(a0) + span * (i / steps)
        x = center[0] + math.cos(a) * rx
        y = center[1] - math.sin(a) * ry
        pygame.draw.circle(surf, color, (int(round(x)), int(round(y))), r)


def ring(surf, color, center, radius, thickness, frac):
    """Fortschrittsring, frac 0..1, startet oben und laeuft im Uhrzeigersinn."""
    if frac <= 0:
        return
    arc(surf, color, center, radius, radius, 90, 90 - 360 * min(frac, 1.0), thickness)


def thick_line(surf, color, p0, p1, thickness):
    """Dicke Linie als Punktkette -- gleiche Technik wie arc()."""
    import math as _m
    dx, dy = p1[0] - p0[0], p1[1] - p0[1]
    # dicht genug abschreiten, sonst wird die Linie bei Schraeglage gepunktet
    steps = max(2, int(_m.hypot(dx, dy)))
    r = max(2, int(round(thickness / 2)))
    for i in range(steps + 1):
        t = i / steps
        pygame.draw.circle(surf, color,
                           (int(round(p0[0] + dx * t)), int(round(p0[1] + dy * t))), r)


def ease_out_cubic(t):
    return 1 - (1 - t) ** 3


def lerp(a, b, t):
    return a + (b - a) * t
