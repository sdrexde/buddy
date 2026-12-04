#!/usr/bin/env python3
"""Erzeugt messblatt.png -- wo am Board gemessen werden soll."""
import math, os
from PIL import Image, ImageDraw, ImageFont

W, H = 1500, 860
BG, FG, DIM = (247, 246, 244), (26, 28, 32), (120, 126, 136)
PCB, GLASS, VIEW, LINE = (232, 163, 61), (38, 40, 46), (58, 62, 72), (150, 100, 30)
ACC = (198, 84, 18)

def font(sz, bold=False):
    for p in (("/usr/share/fonts/opentype/inter/Inter-Bold.otf" if bold
               else "/usr/share/fonts/opentype/inter/Inter-Regular.otf"),
              ("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf" if bold
               else "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")):
        if os.path.exists(p):
            return ImageFont.truetype(p, sz)
    return ImageFont.load_default()

im = Image.new("RGB", (W, H), BG)
d = ImageDraw.Draw(im)

def txt(s, xy, sz=16, col=FG, bold=False, anchor="la"):
    d.text(xy, s, font=font(sz, bold), fill=col, anchor=anchor)

def arrow(p0, p1, col=ACC, head=7):
    d.line([p0, p1], fill=col, width=2)
    a = math.atan2(p1[1] - p0[1], p1[0] - p0[0])
    for p, ang in ((p0, a), (p1, a + math.pi)):
        d.polygon([p, (p[0] + head*math.cos(ang+0.42), p[1] + head*math.sin(ang+0.42)),
                      (p[0] + head*math.cos(ang-0.42), p[1] + head*math.sin(ang-0.42))], fill=col)

def lead(p0, p1):
    d.line([p0, p1], fill=DIM, width=1)

def badge(n, xy):
    r = 15
    d.ellipse([xy[0]-r, xy[1]-r, xy[0]+r, xy[1]+r], fill=ACC)
    txt(n, (xy[0], xy[1]+1), 16, (255, 255, 255), True, "mm")

# ============================================================== Vorderseite
S = 5.9
PW, PH = 43.3*S, 74.4*S
ox, oy = 330, 130

txt("Vorderseite", (ox, oy-88), 23, FG, True)

d.rounded_rectangle([ox, oy, ox+PW, oy+PH], 10, fill=PCB, outline=LINE, width=2)
a_mm, gh = 4.5, 61.0
gy = oy + a_mm*S
d.rectangle([ox+2, gy, ox+PW-2, gy+gh*S], fill=GLASS)
vw, vh = 36.72*S, 48.96*S
d.rectangle([ox+(PW-vw)/2, gy+18, ox+(PW-vw)/2+vw, gy+18+vh], fill=VIEW)
d.ellipse([ox+13, oy+7, ox+28, oy+22], fill=(96, 196, 126))
d.rectangle([ox+PW-28, oy+7, ox+PW-13, oy+22], fill=(74, 76, 84))
txt("so, wie das Gerät später steht: USB-C unten,", (ox, oy-54), 15, DIM)
txt("RGB-LED (grün) und Fotowiderstand (grau) oben", (ox, oy-32), 15, DIM)
d.rounded_rectangle([ox+PW/2-28, oy+PH-15, ox+PW/2+28, oy+PH-3], 5, outline=(110,110,118), width=2)

# --- 1 Glasbreite
y1 = gy + gh*S - 26
arrow((ox+5, y1), (ox+PW-5, y1))
txt("Glasbreite", (ox+PW/2, y1-14), 14, (255, 220, 180), True, "md")
badge("1", (ox+PW+78, y1)); lead((ox+PW-5, y1), (ox+PW+60, y1))

# --- 2/3 Streifen oben und unten
xl = ox - 54
for n, ya, yb, lab in (("2", oy, gy, "Streifen oben"),
                       ("3", gy+gh*S, oy+PH, "Streifen unten")):
    lead((ox, ya), (xl-14, ya)); lead((ox, yb), (xl-14, yb))
    arrow((xl, ya+2), (xl, yb-2))
    badge(n, (xl-40, (ya+yb)/2))
    txt(lab, (xl-62, (ya+yb)/2), 14, ACC, True, "rm")

# --- 4 USB-Mitte ab linker Kante
yb4 = oy + PH + 44
lead((ox, oy+PH), (ox, yb4+14)); lead((ox+PW/2, oy+PH-12), (ox+PW/2, yb4+14))
arrow((ox, yb4), (ox+PW/2, yb4))
badge("4", (ox+PW/4, yb4+36))
txt("Mitte USB-C ab linker Kante", (ox+PW/4, yb4-14), 14, ACC, True, "md")

# --- 5 Buchsen an den Seitenkanten
xr = ox + PW + 36
lead((ox+PW, oy), (xr+150, oy))
txt("Oberkante", (xr+156, oy), 12, DIM, False, "lm")
for lab, mm in (("BOOT / RST", 9), ("JST CN1 / P3", 19), ("microSD", 31)):
    yy = oy + mm*S
    lead((ox+PW, yy), (xr+150, yy))
    arrow((xr, oy+3), (xr, yy-3))
    txt(lab, (xr+156, yy), 14, FG, False, "lm")
badge("5", (xr+92, oy+PH*0.62))
txt("jeweils Abstand ab Oberkante", (xr+114, oy+PH*0.62-10), 13, ACC, True)
txt("und auf welcher Seite", (xr+114, oy+PH*0.62+9), 13, ACC, True)

# ============================================================== Von der Seite
sx, sy, L = 1040, 470, 300
txt("Von der Seite", (sx-130, sy-120), 23, FG, True)
txt("mit dem Messschieber über die ganze Lage", (sx-130, sy-90), 15, DIM)

d.rectangle([sx, sy, sx+L, sy+11], fill=PCB, outline=LINE)
d.rectangle([sx+40, sy-26, sx+L-40, sy], fill=GLASS)
d.rectangle([sx+90, sy+11, sx+210, sy+40], fill=(62, 64, 72))
txt("Display + Glas", (sx+L+16, sy-13), 13, DIM, False, "lm")
txt("Platine", (sx+L+16, sy+5), 13, DIM, False, "lm")
txt("ESP32-Modul", (sx+L+16, sy+26), 13, DIM, False, "lm")

for i, (n, ya, yb) in enumerate((("6", sy-26, sy+11), ("7", sy, sy+11), ("8", sy, sy+40))):
    xx = sx - 36 - i*46
    lead((sx, ya), (xx-12, ya)); lead((sx, yb), (xx-12, yb))
    arrow((xx, ya), (xx, yb))
    badge(n, (xx, yb+34 + i*0))

for i, (n, lab) in enumerate((("6", "Glasoberfläche bis Platinenrückseite"),
                              ("7", "nackte Platine, unten am Rand messen"),
                              ("8", "Platine bis höchstes Bauteil hinten"))):
    y = sy + 130 + i*40
    badge(n, (sx-130, y))
    txt(lab, (sx-104, y), 15, FG, False, "lm")

d.line([(60, H-86), (W-60, H-86)], fill=(224, 220, 214), width=1)
txt("Alle Maße in mm. Links und rechts immer von VORNE gesehen — "
    "die Fotos der Rückseite sind spiegelverkehrt dazu.", (60, H-64), 15, DIM)

im.save("messblatt.png")
print("messblatt.png", im.size)
