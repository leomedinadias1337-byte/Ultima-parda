#!/usr/bin/env python3
"""Gera src/font_data.c: fonte bitmap monoespacada 6x12 para Latin-1 (32..255).

Base: Liberation Mono (SIL Open Font License). Cada glifo e rasterizado com PIL
numa celula 6x12 com linha de base fixa e limiarizado para 1 bit.
Formato: uma linha de 6 bits por byte; bit 5 = pixel da esquerda.
"""
import sys
from PIL import Image, ImageDraw, ImageFont

W, H, BASELINE = 6, 12, 10
SS = 4          # supersampling: rasteriza em 4x e reduz com filtro de caixa
SIZE = 9         # tamanho em pixels da fonte base (cabe acentos e descendentes)
THRESHOLD = 90
DEFAULT_FONT = "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf"

def make_font(path=DEFAULT_FONT, size=SIZE):
    return ImageFont.truetype(path, size * SS, layout_engine=ImageFont.Layout.BASIC)

def glyph_rows(font, cp):
    big = Image.new("L", (W * SS, H * SS), 0)
    ImageDraw.Draw(big).text((0, BASELINE * SS), chr(cp), font=font, fill=255, anchor="ls")
    img = big.resize((W, H), Image.BOX)
    px = img.load()
    rows = []
    for y in range(H):
        b = 0
        for x in range(W):
            if px[x, y] >= THRESHOLD:
                b |= 1 << (5 - x)
        rows.append(b)
    return rows

def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "src/font_data.c"
    font = make_font()
    lines = [
        "/* GERADO por tools/gen_font.py a partir de Liberation Mono (SIL OFL). Nao editar. */",
        '#include "font.h"',
        "",
        "const uint8_t FONT_GLYPHS[FONT_COUNT][FONT_H] = {",
    ]
    for cp in range(32, 256):
        rows = glyph_rows(font, cp)
        body = ", ".join("0x%02X" % r for r in rows)
        label = chr(cp) if 32 < cp < 127 and cp not in (92,) else "#%d" % cp
        lines.append("    { %s }, /* %d %s */" % (body, cp, label))
    lines.append("};")
    with open(out, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    print("ok", out, "glifos:", 256 - 32)

if __name__ == "__main__":
    main()
