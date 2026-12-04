"""Die Ansichten: Gesicht, Uhr, Timer, Pomodoro, Widgets.

Jede View hat update/draw und reagiert optional auf Tap und Taste. Alle
Koordinaten stammen aus einem 320x480-Entwurf und laufen durch T.s()/T.fy(),
damit dasselbe Layout auf dem 240x320-Display sitzt.
"""
import datetime as dt
import math

import pygame

import theme as T

WD = ["Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag", "Sonntag"]
MON = ["Jan", "Feb", "Mär", "Apr", "Mai", "Jun", "Jul", "Aug", "Sep", "Okt", "Nov", "Dez"]


class View:
    title = ""

    def update(self, dt_s, app):
        pass

    def draw(self, surf, th, app):
        pass

    def tap(self, pos, app):
        pass

    def key(self, k, app):
        pass


class FaceView(View):
    title = "Gesicht"

    def update(self, dt_s, app):
        app.face.update(dt_s)

    def draw(self, surf, th, app):
        app.face.draw(surf, th)
        T.text(surf, app.face.mood, T.s(15), th["dim"], center=(T.W // 2, T.fy(0.888)))

    def tap(self, pos, app):
        app.cycle_mood()

    def key(self, k, app):
        if k == pygame.K_m:
            app.cycle_mood()


class ClockView(View):
    title = "Uhr"

    def draw(self, surf, th, app):
        now = dt.datetime.now()
        T.text(surf, now.strftime("%H:%M"), T.s(96), th["fg"],
               center=(T.W // 2, T.fy(0.408)), weight="bold")
        T.text(surf, WD[now.weekday()], T.s(24), th["accent"],
               center=(T.W // 2, T.fy(0.546)), weight="medium")
        T.text(surf, f"{now.day}. {MON[now.month - 1]} {now.year}", T.s(19), th["dim"],
               center=(T.W // 2, T.fy(0.608)))
        # Sekunden als Punktreihe -- lesbar, ohne zu zappeln.
        step, y = T.s(12), T.fy(0.692)
        for i in range(12):
            c = th["accent"] if i <= (now.second / 60) * 12 else th["card"]
            pygame.draw.circle(surf, c, (T.W // 2 - int(5.5 * step) + i * step, y), T.s(3))


class _Countdown(View):
    """Gemeinsame Basis fuer Timer und Pomodoro."""

    def __init__(self):
        self.total = 0.0
        self.left = 0.0
        self.running = False

    def start(self, seconds):
        self.total = float(seconds)
        self.left = float(seconds)
        self.running = True

    def toggle(self):
        if self.total > 0:
            self.running = not self.running

    def update(self, dt_s, app):
        if self.running:
            self.left -= dt_s * app.speed
            if self.left <= 0:
                self.left = 0.0
                self.running = False
                self.on_done(app)

    def on_done(self, app):
        pass

    def _mmss(self):
        s = int(math.ceil(self.left))
        return f"{s // 60:02d}:{s % 60:02d}"

    def _dial(self, surf, th, color, label):
        frac = (self.left / self.total) if self.total else 0.0
        c = (T.W // 2, T.fy(0.4625))
        r, w = T.s(104), T.s(12)
        pygame.draw.circle(surf, th["card"], c, r, w)
        T.ring(surf, color, c, r, w, frac)
        T.text(surf, self._mmss(), T.s(54), th["fg"],
               center=(c[0], c[1] - T.s(6)), weight="bold")
        T.text(surf, label, T.s(16), th["dim"], center=(c[0], c[1] + T.s(36)))


class TimerView(_Countdown):
    title = "Timer"

    def __init__(self):
        super().__init__()
        self.preset = 5 * 60

    def draw(self, surf, th, app):
        if self.total <= 0:
            T.text(surf, f"{self.preset // 60} min", T.s(72), th["fg"],
                   center=(T.W // 2, T.fy(0.4375)), weight="bold")
            T.text(surf, "Tap: starten  ·  +/−: Dauer", T.s(15), th["dim"],
                   center=(T.W // 2, T.fy(0.596)))
            return
        state = "läuft" if self.running else ("fertig" if self.left <= 0 else "pause")
        self._dial(surf, th, th["good"] if self.running else th["warn"], state)
        T.text(surf, "Tap: Start/Pause", T.s(14), th["dim"],
               center=(T.W // 2, T.fy(0.875)))

    def tap(self, pos, app):
        if self.total <= 0:
            self.start(self.preset)
        elif self.left <= 0:
            self.total = 0.0
        else:
            self.toggle()

    def key(self, k, app):
        if k in (pygame.K_PLUS, pygame.K_EQUALS, pygame.K_KP_PLUS):
            self.preset = min(90 * 60, self.preset + 60)
        elif k in (pygame.K_MINUS, pygame.K_KP_MINUS):
            self.preset = max(60, self.preset - 60)
        elif k == pygame.K_r:
            self.total, self.running = 0.0, False
        elif k == pygame.K_SPACE:
            self.tap(None, app)

    def on_done(self, app):
        app.alert("Timer fertig", mood="amazed")


class PomodoroView(_Countdown):
    title = "Pomodoro"
    FOCUS, SHORT, LONG = 25 * 60, 5 * 60, 15 * 60

    def __init__(self):
        super().__init__()
        self.round = 0           # abgeschlossene Fokus-Runden
        self.phase = "focus"

    def draw(self, surf, th, app):
        if self.total <= 0:
            T.text(surf, "Pomodoro", T.s(34), th["fg"],
                   center=(T.W // 2, T.fy(0.408)), weight="bold")
            T.text(surf, "25 min Fokus · 5 min Pause", T.s(16), th["dim"],
                   center=(T.W // 2, T.fy(0.496)))
            T.text(surf, "Tap: starten", T.s(15), th["accent"],
                   center=(T.W // 2, T.fy(0.604)))
        else:
            label = {"focus": "Fokus", "short": "kurze Pause", "long": "lange Pause"}[self.phase]
            col = th["accent"] if self.phase == "focus" else th["good"]
            self._dial(surf, th, col, label if self.running else label + " · pause")
        step, y = T.s(18), T.fy(0.7625)
        for i in range(4):
            c = th["accent"] if i < self.round else th["card"]
            pygame.draw.circle(surf, c, (T.W // 2 - int(1.5 * step) + i * step, y), T.s(6))

    def tap(self, pos, app):
        if self.total <= 0:
            self.phase = "focus"
            self.start(self.FOCUS)
        else:
            self.toggle()

    def key(self, k, app):
        if k == pygame.K_SPACE:
            self.tap(None, app)
        elif k == pygame.K_r:
            self.total, self.round, self.running = 0.0, 0, False

    def on_done(self, app):
        if self.phase == "focus":
            self.round += 1
            if self.round >= 4:
                self.round, self.phase = 0, "long"
                self.start(self.LONG)
            else:
                self.phase = "short"
                self.start(self.SHORT)
            app.alert("Pause!", mood="happy")
        else:
            self.phase = "focus"
            self.start(self.FOCUS)
            app.alert("Weiter geht's", mood="focused")


class WidgetView(View):
    def __init__(self, widget):
        self.w = widget
        self.title = widget.name

    def update(self, dt_s, app):
        self.w.tick()

    def draw(self, surf, th, app):
        y = T.fy(0.3125)
        pad = T.s(32)
        for row in self.w.rows:
            kind = row.get("type", "value")
            if kind == "big":
                v = f"{self.w.value(row)}{row.get('unit', '')}"
                T.text(surf, v, T.s(76), th["fg"], center=(T.W // 2, y + T.s(34)),
                       weight="bold")
                y += T.s(92)
            elif kind == "label":
                T.text(surf, self.w.value(row), T.s(24), th["fg"],
                       center=(T.W // 2, y + T.s(14)), weight="medium")
                y += T.s(44)
            elif kind == "note":
                T.text(surf, row.get("text", ""), T.s(14), th["dim"],
                       center=(T.W // 2, y + T.s(10)))
                y += T.s(32)
            elif kind == "bar":
                val = self.w.value(row)
                mx = float(row.get("max", 100) or 100)
                try:
                    frac = max(0.0, min(1.0, float(val) / mx))
                except (TypeError, ValueError):
                    frac = 0.0
                T.text(surf, row.get("label", ""), T.s(15), th["dim"], topleft=(pad, y))
                img = T.font(T.s(15)).render(f"{val}/{int(mx)}", True, th["fg"])
                surf.blit(img, img.get_rect(topright=(T.W - pad, y)))
                T.rrect(surf, th["card"], (pad, y + T.s(24), T.W - 2 * pad, T.s(10)), T.s(5))
                T.rrect(surf, th["accent"],
                        (pad, y + T.s(24), int((T.W - 2 * pad) * frac), T.s(10)), T.s(5))
                y += T.s(54)
            else:
                T.text(surf, row.get("label", ""), T.s(16), th["dim"], topleft=(pad, y + T.s(4)))
                txt = f"{self.w.value(row)}{row.get('unit', '')}"
                img = T.font(T.s(20)).render(txt, True, th["fg"])
                surf.blit(img, img.get_rect(topright=(T.W - pad, y)))
                y += T.s(40)
        if self.w.error and self.w.data is None:
            T.text(surf, "offline", T.s(13), th["warn"], center=(T.W // 2, T.fy(0.879)))
