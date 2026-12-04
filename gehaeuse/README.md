# Buddy — Gehäuse

Parametrisches Gehäuse für das Sunton ESP32-2432S024, hochkant.
**USB-C unten, LED und Fotowiderstand oben** — das Gesicht schaut über den
Stromanschluss hinweg, die Firmware rendert in derselben Lage.

## Teile

| Datei | Was | Druckzeit |
| --- | --- | --- |
| `passtest.stl` | 3 mm flacher Ring mit allen Öffnungen | ~10 min |
| `front.stl` | Schale mit Rahmen und Fenster | ~2 h |
| `back.stl` | Rückdeckel, sitzt bündig im Falz | ~45 min |
| `stand.stl` | Standfuß, 15° geneigt, mit Kabelkanal | ~1 h |

Außenmaß des Geräts: **48,0 × 79,1 × 15,0 mm**.

Der Deckel stützt sich auf vier Punkte an den Befestigungslöchern. Das ist
die einzige Stelle, an der die Platine auf der Rückseite blank ist — quer
laufende Rippen landen auf dem ESP32-Modul (reicht bis Y +34,8) und auf
USB-C und den JST-Buchsen an der Unterkante.

Der Deckel liegt in einem Falz am hinteren Rand und schließt bündig ab. Er
wird eingeschoben, Spiel 0,20 mm ringsum; eine Griffmulde an der Unterkante
hilft beim Abheben. Für einen festen Verschluss `screws = true` setzen — dann
klemmen die vier Schrauben Platine und Deckel gemeinsam.

## Erst den Passtest drucken

Das Gehäuse steht und fällt mit sechs Maßen, von denen ich bisher nur zwei
sicher habe. Der Passtest kostet zehn Minuten und beantwortet den Rest:
Platine muss sauber hineinfallen, jede Buchse frei liegen.

Gesichert, von dir gemessen:

```
pcb_w = 43.3        pcb_h = 74.4
```

Noch geschätzt — bitte mit dem Messschieber prüfen:

| Parameter | Was messen | mein Wert |
| --- | --- | --- |
| `pcb_t` | Dicke der nackten Platine | 1.6 |
| `glass_w` | Breite des Touchglases | 43.3 |
| `glass_h` | Höhe des Touchglases | 61.0 |
| `glass_z` | wie hoch Display + Glas über der Platine stehen | 3.4 |
| `glass_y` | Versatz der Glasmitte nach oben: `(Streifen unten − Streifen oben) / 2` | 2.2 |
| `back_z` | höchstes Bauteil auf der Rückseite (ESP32-Modul oder USB-C) | 4.4 |

Die Lage der Öffnungen ist inzwischen aus der Rückansicht ausgemessen.

**Zur Achsenrichtung:** +Z zeigt nach hinten ins Gehäuse, +Y nach oben. Damit
ist das System rechtshändig, und +X liegt für jemanden, der von vorne auf das
Display schaut, **links**. Anders gesagt: +X ist die Seite, die man auf einem
Foto der Rückseite rechts sieht — Positionen von dort also direkt übernehmen
und nicht spiegeln. Die erste Fassung war genau deshalb komplett
spiegelverkehrt.

## Verschrauben statt klemmen

Die Lochmasse stehen fest, aus der Masszeichnung des Herstellers
(`referenz/Dimensions.png`): Ø3,2 mm, Lochmitte 3,20 mm von jeder Kante,
Raster 68,00 × 36,50 mm.

In `case.scad` `screws = true` setzen und neu rendern. Dann bekommt das
Vorderteil vier Pfeiler mit Kernloch und der Deckel Abstandshülsen,
Durchgangslöcher und Senkungen. Gebraucht werden vier **M2×12 Blechschrauben**.

Vorgabe ist `false`, weil die Hülsen im Deckel dicht an LED und
Fotowiderstand sitzen — ob das kollisionsfrei ist, lässt sich ohne Probedruck
nicht sagen. Die Klemmung hält auch ohne.

## Druckeinstellungen

Alle Teile drucken ohne Stützen, wenn sie so liegen, wie die STL orientiert ist.

- 0,2 mm Schicht, 3 Wandlinien, 20 % Füllung
- PLA oder PETG; PETG hält die Rastnasen besser aus
- Sitzt die Platine stramm: `gap` von 0.35 auf 0.5 erhöhen
- Sitzt der Deckel zu stramm oder zu lose: `lid_play` anpassen (Vorgabe 0,20)
- Steht der Deckel trotzdem hoch: `sleeve_d` verkleinern (Vorgabe 4,0). Die
  vier Auflagepunkte liegen eng zwischen ESP32-Modul und JST-Buchse

## Nach dem Rendern pruefen

```bash
python3 check.py
```

Vergleicht jedes STL mit seinem Huellquader, sucht die einzelnen Oeffnungen
und prueft, ob **Vorderteil und Deckel zusammenpassen**. Dafuer gibt
`case.scad` beim Rendern seine Passmasse aus, die `check.py` wieder einliest:

```text
Vorderteil Tiefe              15.00  erwartet  15.00  ok
Deckel Breite                 45.40  erwartet  45.40  ok
Deckel Dicke mit Auflagen      7.60  erwartet   7.60  ok
Spiel im Falz                  0.20  erwartet 0.10..0.50  ok
Luft Auflage zur Platine       0.50  erwartet >= 0.20  ok
```

Stammt ein STL aus einem aelteren Stand, faellt das hier auf statt erst beim
Zusammenstecken. Hintergrund: Eine falsch gesetzte Klammer in OpenSCAD kann
Ausschnitte addieren statt abziehen. Das Ergebnis ist ein massiver Block, der
fehlerfrei in jeden Slicer laedt und erst beim Drucken auffaellt — genau das
ist einmal passiert. Ein Fuellgrad ueber 60 Prozent oder eine fehlende
Oeffnung gilt jetzt als Fehler.

## Neu rendern

```bash
openscad -D 'part="front"' -o front.stl case.scad
```

Ohne Argument zeigt `case.scad` alle vier Teile nebeneinander. Die Datei prüft
sich selbst: passen Fensterausschnitt, Glasmaß und Lichtschlitz nicht
zusammen, bricht OpenSCAD mit einer Meldung ab, statt stillschweigend ein
unbrauchbares Teil zu erzeugen.
