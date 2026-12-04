#!/usr/bin/env python3
"""Buddy -- Desk-Companion-Simulator (320x480 Portrait).

Laeuft auf dem Raspberry Pi (oder jedem Desktop) und ist die Spielwiese fuer
Gesicht, Ansichten und Widgets, bevor etwas auf den ESP32 wandert.

  python3 buddy.py                 # 240x320 (ESP32-2432S024), 2x skaliert
  python3 buddy.py --size 320x480  # groesseres 3.5"-Display
  python3 buddy.py --scale 1 --fullscreen
  python3 buddy.py --fast 60       # Timer/Pomodoro 60x schneller (zum Testen)
  python3 buddy.py --shot gesicht:happy,uhr --out /tmp/shots

Steuerung: Pfeil hoch/runter oder Tap auf den oberen/unteren Rand = Ansicht
wechseln, Tap in die Mitte = Aktion der Ansicht, SPACE = Start/Pause,
R = Reset, M = Stimmung, T = Theme, A = Akzentfarbe,
B = Symbole der Reihe nach vorfuehren, Q/ESC = Ende.

Die Randzonen gibt es, weil der resistive Touch (XPT2046) nur einen Punkt
kennt und Druck braucht -- Wischgesten sind damit unzuverlaessig.
"""
import argparse
import math
import os
import sys

import pygame

import notify_server
import theme as T
import views as V
import widget_runtime as wr
import icons
from face import MOODS, Face

ACCENTS = [(86, 196, 255), (255, 138, 120), (150, 220, 130), (200, 160, 255), (255, 200, 90)]
HERE = os.path.dirname(os.path.abspath(__file__))


class App:
    def __init__(self, args):
        self.args = args
        self.speed = max(1.0, args.fast)
        self.dark = not args.light
        self.accent_i = 0
        self.face = Face("neutral")

        self.widgets = wr.load(os.path.join(HERE, "widgets"))
        self.views = [V.FaceView(), V.ClockView(), V.TimerView(), V.PomodoroView()]
        self.views += [V.WidgetView(w) for w in self.widgets]
        self.vi = 0

        self.slide = 0.0          # Uebergangs-Animation 0..1
        self.slide_from = 0
        self.toast = None
        self.toast_t = 0.0

        # Meldung von aussen (Tuerklingel und aehnliches)
        self.notify = None          # (Titel, Art) oder None
        self.notify_left = 0.0
        self.notify_total = 0.0
        self.notify_t = 0.0
        if args.notify_port:
            notify_server.start(args.notify_port, self.on_notify)
            print(f"  /notify auf Port {args.notify_port}")

        self.canvas = pygame.Surface((T.W, T.H))

    # ---------------------------------------------------------------- Zustand
    @property
    def th(self):
        base = dict(T.DARK if self.dark else T.LIGHT)
        base["accent"] = ACCENTS[self.accent_i]
        return base

    def cycle_mood(self):
        i = (MOODS.index(self.face.mood) + 1) % len(MOODS)
        self.face.set_mood(MOODS[i])

    def alert(self, msg, mood=None):
        self.toast, self.toast_t = msg, 2.5
        if mood:
            self.face.set_mood(mood)

    def on_notify(self, nid, title, secs, kind="bell", clear=False):
        """Wird aus dem Webserver-Thread gerufen -- nur Werte setzen."""
        if clear:
            self.notify = None
            return
        if kind not in icons.KINDS:
            kind = "info"
        self.notify = (title, kind)
        # secs = 0 heisst: bleibt stehen, bis es zurueckgezogen wird
        self.notify_left = self.notify_total = float(secs) if secs else 0.0
        self.notify_t = 0.0
        self.face.set_mood("skeptical" if kind == "warn" else "amazed")

    def draw_notify(self, th):
        title, kind = self.notify
        if kind in ("warn", "door", "gate", "garage", "window"):
            col = th["warn"]
        elif kind in ("bell", "lock"):
            col = th["good"]
        else:
            col = th["accent"]
        icons.draw(self.canvas, kind, col, th["bg"], T.W // 2, T.fy(0.40),
                   T.s(50), self.notify_t)

        T.text(self.canvas, title, T.s(18), th["fg"],
               center=(T.W // 2, T.fy(0.63)), weight="bold")

        if self.notify_total:        # Restzeit nur bei befristeten Meldungen
            w = int(T.W * 0.5)
            x, y = (T.W - w) // 2, T.fy(0.72)
            frac = self.notify_left / self.notify_total
            T.rrect(self.canvas, th["card"], (x, y, w, T.s(6)), T.s(3))
            T.rrect(self.canvas, col, (x, y, int(w * frac), T.s(6)), T.s(3))

    def goto(self, i):
        i %= len(self.views)
        if i != self.vi:
            self.slide_from = self.vi
            self.vi = i
            self.slide = 1.0

    # ------------------------------------------------------------------- Loop
    def update(self, dt_s):
        if self.notify:
            self.notify_t += dt_s
            if self.notify_total:
                self.notify_left -= dt_s
                if self.notify_left <= 0:
                    self.notify = None
        self.face.update(dt_s)
        for v in self.views:            # Timer laufen auch im Hintergrund
            v.update(dt_s, self)
        if self.slide > 0:
            self.slide = max(0.0, self.slide - dt_s * 4.5)
        if self.toast:
            self.toast_t -= dt_s
            if self.toast_t <= 0:
                self.toast = None

    def draw(self):
        th = self.th
        self.canvas.fill(th["bg"])
        if self.notify:                 # Meldung geht allem anderen vor
            self.draw_notify(th)
            T.text(self.canvas, "MELDUNG", T.s(13), th["dim"],
                   midtop=(T.W // 2, T.fy(0.096)), weight="medium")
            return self.canvas
        if self.slide > 0:
            p = T.ease_out_cubic(1 - self.slide)
            direction = -1 if self.vi > self.slide_from or (
                self.slide_from == len(self.views) - 1 and self.vi == 0) else 1
            self._draw_view(self.slide_from, th, offset=int(direction * T.H * p))
            self._draw_view(self.vi, th, offset=int(direction * T.H * (p - 1)))
        else:
            self._draw_view(self.vi, th)
        self._chrome(th)
        return self.canvas

    def _draw_view(self, i, th, offset=0):
        if offset == 0:
            self.views[i].draw(self.canvas, th, self)
            return
        layer = pygame.Surface((T.W, T.H))
        layer.fill(th["bg"])
        self.views[i].draw(layer, th, self)
        self.canvas.blit(layer, (0, offset))

    def _chrome(self, th):
        v = self.views[self.vi]
        if v.title and not isinstance(v, V.FaceView):
            T.text(self.canvas, v.title.upper(), T.s(13), th["dim"],
                   midtop=(T.W // 2, T.fy(0.096)), weight="medium")
        step = T.s(14)
        for i in range(len(self.views)):
            c = th["accent"] if i == self.vi else th["card"]
            y = T.H // 2 - (len(self.views) - 1) * step // 2 + i * step
            pygame.draw.circle(self.canvas, c, (T.W - T.s(12), y), T.s(3))
        if self.toast:
            box = pygame.Rect(T.s(26), T.fy(0.754), T.W - T.s(52), T.s(48))
            T.rrect(self.canvas, th["card"], box, T.s(14))
            T.text(self.canvas, self.toast, T.s(18), th["fg"], center=box.center,
                   weight="medium")

    # ------------------------------------------------------------------ Input
    def handle(self, e):
        if e.type == pygame.KEYDOWN:
            if e.key in (pygame.K_q, pygame.K_ESCAPE):
                return False
            if self.notify:             # jede Taste schliesst die Meldung
                self.notify = None
                return True
            if e.key == pygame.K_b:     # Symbole der Reihe nach durchsehen
                self._demo = (getattr(self, "_demo", -1) + 1) % len(icons.KINDS)
                k = icons.KINDS[self._demo]
                self.on_notify("demo", icons.LABELS[k], 20, k)
                return True
            if e.key == pygame.K_DOWN:
                self.goto(self.vi + 1)
            elif e.key == pygame.K_UP:
                self.goto(self.vi - 1)
            elif e.key == pygame.K_t:
                self.dark = not self.dark
            elif e.key == pygame.K_a:
                self.accent_i = (self.accent_i + 1) % len(ACCENTS)
            else:
                self.views[self.vi].key(e.key, self)
        elif e.type == pygame.MOUSEBUTTONDOWN:
            self._drag = e.pos
        elif e.type == pygame.MOUSEBUTTONUP:
            start = getattr(self, "_drag", e.pos)
            dy = e.pos[1] - start[1]
            if abs(dy) > 40 * self.args.scale:          # Wischen (Maus/kapazitiv)
                self.goto(self.vi + (1 if dy < 0 else -1))
            else:
                self.on_tap(e.pos)
        return True

    def on_tap(self, pos):
        if self.notify:                 # Meldung wegtippen
            self.notify = None
            return
        """Oberer/unterer Rand blaettert, der Rest geht an die Ansicht."""
        y = pos[1] / self.args.scale
        edge = T.H * 0.14
        if y < edge:
            self.goto(self.vi - 1)
        elif y > T.H - edge:
            self.goto(self.vi + 1)
        else:
            self.views[self.vi].tap(pos, self)


def run(args):
    pygame.display.init()
    pygame.font.init()
    flags = pygame.FULLSCREEN if args.fullscreen else 0
    win = pygame.display.set_mode((T.W * args.scale, T.H * args.scale), flags)
    pygame.display.set_caption("Buddy")
    pygame.mouse.set_visible(not args.fullscreen)
    app = App(args)
    clock = pygame.time.Clock()
    alive = True
    while alive:
        dt_s = clock.tick(args.fps) / 1000.0
        for e in pygame.event.get():
            if e.type == pygame.QUIT:
                alive = False
            elif not app.handle(e):
                alive = False
        app.update(dt_s)
        frame = app.draw()
        if args.scale != 1:
            frame = pygame.transform.smoothscale(frame, win.get_size())
        win.blit(frame, (0, 0))
        pygame.display.flip()
    pygame.quit()


def shoot(args):
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    pygame.display.init()
    pygame.font.init()
    pygame.display.set_mode((T.W, T.H))
    os.makedirs(args.out, exist_ok=True)
    app = App(args)
    names = [n.strip().lower() for n in args.shot.split(",") if n.strip()]
    for name in names:
        mood = None
        if ":" in name:
            name, mood = name.split(":", 1)
        hit = next((i for i, v in enumerate(app.views) if v.title.lower().startswith(name)), None)
        if hit is None:
            print(f"  ? unbekannte Ansicht: {name}", file=sys.stderr)
            continue
        app.vi, app.slide = hit, 0.0
        v = app.views[hit]
        if mood:
            app.face.snap_mood(mood)
        if isinstance(v, V.PomodoroView):
            v.phase = "focus"
            v.start(v.FOCUS)
            v.left, v.round = 18 * 60 + 42, 2
        if isinstance(v, V.TimerView):
            v.start(5 * 60)
            v.left = 3 * 60 + 12
        for _ in range(3):                  # ein paar Frames fuer stabile Werte
            app.update(1 / 60)
        if isinstance(v, V.WidgetView):
            for _ in range(40):
                v.update(0.05, app)
                pygame.time.wait(50)
                if v.w.data is not None or v.w.error:
                    break
        path = os.path.join(args.out, f"{name}{'-' + mood if mood else ''}.png")
        pygame.image.save(app.draw(), path)
        print("  ->", path)
    pygame.quit()


def main():
    p = argparse.ArgumentParser(description="Buddy Desk-Companion Simulator")
    p.add_argument("--size", default="240x320", help="Displaygroesse, z.B. 320x480")
    p.add_argument("--scale", type=int, default=2)
    p.add_argument("--fps", type=int, default=45)
    p.add_argument("--fast", type=float, default=1.0, help="Timer-Beschleunigung")
    p.add_argument("--light", action="store_true", help="helles Theme starten")
    p.add_argument("--fullscreen", action="store_true")
    p.add_argument("--notify-port", type=int, default=0,
                   help="Port fuer /notify, z.B. 8080 -- dann kann Home "
                        "Assistant den Simulator ansteuern")
    p.add_argument("--shot", help="Ansichten als PNG speichern, z.B. gesicht:happy,uhr")
    p.add_argument("--out", default="shots")
    args = p.parse_args()
    try:
        w, h = (int(n) for n in args.size.lower().split("x"))
    except ValueError:
        p.error("--size erwartet BREITExHOEHE, z.B. 240x320")
    T.set_size(w, h)
    (shoot if args.shot else run)(args)


if __name__ == "__main__":
    main()
