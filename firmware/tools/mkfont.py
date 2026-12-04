#!/usr/bin/env python3
"""Erzeugt eine GFXfont-Headerdatei mit vollem Latin-1-Bereich.

Die mitgelieferten FreeSans-Schriften von LovyanGFX decken nur 0x20..0x7E ab.
Damit fehlen ä, ö, ü und ß -- "Eingangstür offen" käme verstümmelt auf dem
Display an. Dieses Werkzeug rendert eine TrueType-Schrift zu 1-Bit-Bitmaps
und schreibt sie im selben Format, das LovyanGFX ohnehin liest.

    python3 mkfont.py DejaVuSans-Bold.ttf 16 BuddySansBold16 > ../src/font_x.h
"""
import sys

from PIL import Image, ImageDraw, ImageFont

FIRST, LAST = 0x20, 0xFF


def build(path, px, name):
    # BASIC statt Raqm: der Komplex-Layouter scheitert an den
    # Steuerzeichen 0x7F..0x9F, die in Latin-1 mitten im Bereich liegen.
    font = ImageFont.truetype(path, px, layout_engine=ImageFont.Layout.BASIC)
    ascent, descent = font.getmetrics()
    bitmap, glyphs = bytearray(), []

    for cp in range(FIRST, LAST + 1):
        ch = chr(cp)
        if 0x7F <= cp <= 0x9F:          # Steuerzeichen: leeres Zeichen
            glyphs.append((len(bitmap), 0, 0, 0, 0, 0))
            continue
        try:
            x0, y0, x1, y1 = font.getbbox(ch)
        except Exception:
            x0 = y0 = x1 = y1 = 0
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        adv = int(round(font.getlength(ch)))
        off = len(bitmap)

        if w and h:
            img = Image.new("1", (w, h), 0)
            ImageDraw.Draw(img).text((-x0, -y0), ch, font=font, fill=1)
            px_ = img.load()
            bits, acc, n = bytearray(), 0, 0
            for yy in range(h):
                for xx in range(w):
                    acc = (acc << 1) | (1 if px_[xx, yy] else 0)
                    n += 1
                    if n == 8:
                        bits.append(acc); acc, n = 0, 0
            if n:
                bits.append(acc << (8 - n))
            bitmap += bits

        glyphs.append((off, w, h, adv, x0, y0 - ascent))

    out = [f"// Erzeugt von tools/mkfont.py aus {path.split('/')[-1]} @ {px}px.",
           f"// Zeichenbereich 0x{FIRST:02X}..0x{LAST:02X} -- mit Umlauten.",
           "#pragma once", "", "#include <LovyanGFX.hpp>", "",
           f"static const uint8_t {name}Bitmaps[] PROGMEM = {{"]
    for i in range(0, len(bitmap), 16):
        out.append("  " + ", ".join(f"0x{b:02X}" for b in bitmap[i:i + 16]) + ",")
    out += ["};", "",
            f"static const lgfx::v1::GFXglyph {name}Glyphs[] PROGMEM = {{"]
    for off, w, h, adv, xo, yo in glyphs:
        out.append(f"  {{ {off}, {w}, {h}, {adv}, {xo}, {yo} }},")
    out += ["};", "",
            f"static const lgfx::v1::GFXfont {name} PROGMEM = {{",
            f"  (uint8_t*){name}Bitmaps, (lgfx::v1::GFXglyph*){name}Glyphs,",
            f"  0x{FIRST:02X}, 0x{LAST:02X}, {ascent + descent} }};"]
    return "\n".join(out) + "\n", len(bitmap), len(glyphs)


if __name__ == "__main__":
    src, px, name = sys.argv[1], int(sys.argv[2]), sys.argv[3]
    text, nb, ng = build(src, px, name)
    sys.stdout.write(text)
    print(f"// {ng} Zeichen, {nb} Bytes Bitmapdaten", file=sys.stderr)
