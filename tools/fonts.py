"""Writes matrx3/pet/fonts.h: Manrope in three sizes, 4 bits of opacity per pixel.
Needs Pillow, fonttools and brotli:
    uv run -q --with fonttools --with brotli --with pillow python tools/fonts.py"""
import io, os
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
from PIL import Image, ImageDraw, ImageFont

here = os.path.dirname(os.path.abspath(__file__))
CHARS = "".join(map(chr, range(32, 127))) + "àâçèéêôûîùÀÇÉ°"
SIZES = {"SMALL": (12, 600), "TITLE": (17, 700), "BIG": (30, 800)}

out = ["// Written by tools/fonts.py, do not edit. Manrope, OFL: see ../fonts/MANROPE-LICENSE.txt", "#pragma once", "#include <stdint.h>", "",
       "// Rows of whole bytes, 4 bits per pixel, left pixel in the high bits",
       "typedef struct { uint16_t code; uint8_t w, advance; uint32_t offset; } glyph_t;",
       "typedef struct { uint8_t height; uint16_t count; const glyph_t *glyphs; const uint8_t *data; } font_t;", ""]
for name, (size, weight) in SIZES.items():
    font = TTFont(os.path.join(here, "manrope-latin-wght-normal.woff2"))
    font.flavor = None
    instantiateVariableFont(font, {"wght": weight}, inplace=True)
    buffer = io.BytesIO()
    font.save(buffer)
    buffer.seek(0)
    face = ImageFont.truetype(buffer, size)
    top = min(face.getbbox(c)[1] for c in "ÀÉ|l")
    height = max(face.getbbox(c)[3] for c in "gjpqy|ç") - top
    glyphs, data = [], []
    for c in sorted(CHARS):
        x1, _, x2, _ = face.getbbox(c)
        w = max(x2, 1) + 1
        im = Image.new("L", (w, height), 0)
        ImageDraw.Draw(im).text((0, -top), c, font=face, fill=255)
        px = im.load()
        glyphs.append(f"{{{ord(c)},{w},{round(face.getlength(c))},{len(data)}}}")
        for y in range(height):
            row = [px[x, y] // 17 for x in range(w)] + [0] * (w % 2)
            data += [row[i] << 4 | row[i + 1] for i in range(0, len(row), 2)]
    out += [f"static const glyph_t {name}_GLYPHS[] = {{{','.join(glyphs)}}};",
            f"static const uint8_t {name}_PIXELS[] = {{{','.join(map(str, data))}}};",
            f"static const font_t {name} = {{{height}, {len(glyphs)}, {name}_GLYPHS, {name}_PIXELS}};", ""]
    print(name, height, len(data))
open(os.path.join(here, "../matrx3/pet/fonts.h"), "w").write("\n".join(out))
