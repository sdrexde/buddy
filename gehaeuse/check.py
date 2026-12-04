#!/usr/bin/env python3
"""Prueft die gerenderten STL auf Druckbarkeit und auf vorhandene Ausschnitte.

Hintergrund: Eine falsch gesetzte Klammer in OpenSCAD kann dazu fuehren, dass
Ausschnitte nicht abgezogen, sondern hinzugefuegt werden. Das Ergebnis ist ein
massiver Block -- der laedt fehlerfrei in jeden Slicer und faellt erst beim
Drucken auf. Diese Pruefung vergleicht darum das Volumen mit dem Huellquader
und sucht nach den Kanten der einzelnen Oeffnungen.

    python3 check.py
"""
import collections
import glob
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def load(path):
    data = open(path, "rb").read()
    v = [tuple(map(float, m))
         for m in re.findall(rb"vertex\s+(\S+)\s+(\S+)\s+(\S+)", data)]
    return [v[i:i + 3] for i in range(0, len(v), 3)]


def open_edges(tris):
    e = collections.Counter()
    for t in tris:
        q = [tuple(round(c, 4) for c in p) for p in t]
        for a, b in ((q[0], q[1]), (q[1], q[2]), (q[2], q[0])):
            e[frozenset((a, b))] += 1
    return sum(1 for c in e.values() if c != 2)


def volume(tris):
    total = 0.0
    for a, b, c in tris:
        total += (a[0] * (b[1] * c[2] - b[2] * c[1])
                  - a[1] * (b[0] * c[2] - b[2] * c[0])
                  + a[2] * (b[0] * c[1] - b[1] * c[0])) / 6.0
    return abs(total)


def bbox(tris):
    pts = [p for t in tris for p in t]
    lo = [min(p[i] for p in pts) for i in range(3)]
    hi = [max(p[i] for p in pts) for i in range(3)]
    return lo, hi


def has_vertex(tris, pred):
    return any(pred(p) for t in tris for p in t)


# Erwartete Oeffnungen im Vorderteil: (Name, Pruefung)
FRONT_FEATURES = [
    ("Fenster",      lambda p: abs(p[2]) < 0.02 and 19.0 < abs(p[0]) < 20.5),
    ("USB unten",    lambda p: p[1] < -39.4 and 3.0 < p[2] < 12.5),
    ("Seite rechts", lambda p: p[0] > 23.9 and 4.0 < p[2] < 13.0 and p[1] > 0),
    ("Seite links",  lambda p: p[0] < -23.9 and 4.0 < p[2] < 13.0 and p[1] < 0),
]

MAX_FILL = 0.60       # Anteil des Huellquaders; darueber ist es kein Gehaeuse


def masse():
    """Passmasse aus case.scad holen (die Datei gibt sie per echo aus)."""
    try:
        out = subprocess.run(
            ["openscad", "-D", 'part="passtest"', "-o", "/tmp/_masse.stl",
             os.path.join(HERE, "case.scad")],
            capture_output=True, text=True, timeout=300).stderr
    except Exception as e:
        print(f"  (Passmasse nicht ermittelbar: {e})")
        return None
    m = re.search(r'MASSE ([^"]+)', out)
    if not m:
        return None
    return {k: float(v) for k, v in
            (kv.split("=") for kv in m.group(1).split())}


def fit_check(d, boxes):
    """Passen Vorderteil und Deckel zusammen?

    Die beiden Teile stammen leicht gern aus verschiedenen Staenden -- dann
    stimmen Falz und Deckelplatte nicht mehr ueberein, und das faellt erst
    beim Zusammenstecken auf.
    """
    print("\n  Passung Vorderteil / Deckel:")
    bad = 0
    def cmp(label, ist, soll, tol=0.12):
        nonlocal bad
        ok = abs(ist - soll) <= tol
        print(f"    {label:34s} {ist:7.2f}  erwartet {soll:7.2f}  "
              f"{'ok' if ok else 'ABWEICHUNG'}")
        if not ok:
            bad += 1

    if "front.stl" in boxes:
        lo, hi = boxes["front.stl"]
        cmp("Vorderteil Tiefe", hi[2] - lo[2], d["depth"])
    if "back.stl" in boxes:
        lo, hi = boxes["back.stl"]
        cmp("Deckel Breite", hi[0] - lo[0], d["lid_w"])
        cmp("Deckel Hoehe", hi[1] - lo[1], d["lid_h"])
        cmp("Deckel Dicke mit Auflagen", hi[2] - lo[2], d["lid_t"] + d["pad_h"])

    play = (d["seat_w"] - d["lid_w"]) / 2
    ok = 0.1 <= play <= 0.5
    print(f"    {'Spiel im Falz':34s} {play:7.2f}  erwartet 0.10..0.50  "
          f"{'ok' if ok else 'ABWEICHUNG'}")
    bad += 0 if ok else 1

    luft = d["free_back"] - d["pad_h"]
    ok = luft >= 0.2
    print(f"    {'Luft Auflage zur Platine':34s} {luft:7.2f}  erwartet >= 0.20  "
          f"{'ok' if ok else 'ABWEICHUNG'}")
    bad += 0 if ok else 1
    return bad

def main():
    files = sorted(glob.glob(os.path.join(HERE, "*.stl")))
    if not files:
        sys.exit("Keine STL gefunden -- erst rendern.")
    bad = 0
    boxes = {}
    for path in files:
        name = os.path.basename(path)
        tris = load(path)
        lo, hi = bbox(tris)
        boxes[name] = (lo, hi)
        box = (hi[0] - lo[0]) * (hi[1] - lo[1]) * (hi[2] - lo[2])
        vol = volume(tris)
        fill = vol / box if box else 1.0
        oe = open_edges(tris)

        notes = []
        if oe:
            notes.append(f"{oe} offene Kanten")
        if fill > MAX_FILL:
            notes.append(f"Fuellgrad {fill:.0%} -- wirkt massiv")
        if name == "front.stl":
            for label, pred in FRONT_FEATURES:
                if not has_vertex(tris, pred):
                    notes.append(f"{label} fehlt")

        status = "ok" if not notes else "FEHLER"
        print(f"  {name:14s} {len(tris):5d} Dreiecke  "
              f"{hi[0]-lo[0]:5.1f} x {hi[1]-lo[1]:5.1f} x {hi[2]-lo[2]:5.1f} mm  "
              f"Fuellgrad {fill:4.0%}  {status}")
        for n in notes:
            print(f"                 -> {n}")
            bad += 1

    d = masse()
    if d:
        bad += fit_check(d, boxes)
    else:
        print("\n  (Passmasse aus case.scad nicht lesbar -- Passung ungeprueft)")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
