"""Draws the dog of the AZERTY keyboard's screen, a sable merle Australian Shepherd, and writes matrx3/pet/sprites.h.

Each part is a small pixel drawing with a 16-colour palette (0 = transparent). The firmware stacks them, twice as large.
    python3 tools/sprites.py [preview.png]
"""
import os, sys
from PIL import Image, ImageDraw

PALETTE = ["#000000", "#231b1b", "#cf9156", "#e3c9a0", "#fbf7ef", "#75502f", "#ff8f8f", "#e0564a",
           "#ffffff", "#f5c253", "#4f8f78", "#a39a8b", "#d9a898", "#9aa0a6", "#4a4f57", "#ffd9b8"]
OUT, COAT, LIGHT, CREAM, EAR, TONGUE, RED, WHITE, YELLOW, GREEN, SMOKE, PINK, GREY, DARK, BLUSH = range(1, 16)

parts = {}


def part(name, w, h, outline=True):
    """Drawing surface of w x h, with 1 pixel around it for the outline."""
    def wrap(draw):
        im = Image.new("P", (w + 2, h + 2), 0)
        d = ImageDraw.Draw(im)
        d.fontmode = "1"
        d.im_ = im
        draw(d)
        if outline:
            src = im.copy().load()
            px = im.load()
            for y in range(h + 2):
                for x in range(w + 2):
                    if src[x, y] == 0 and any(0 <= x + a < w + 2 and 0 <= y + b < h + 2 and src[x + a, y + b] not in (0,)
                                              for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                        px[x, y] = OUT
        parts[name] = im
        return draw
    return wrap


def merle(d, spots):
    """Torn patches of the merle coat: brown with a smoky edge. Only over the coat, never over the white."""
    im = d.im_
    px = im.load()
    for x, y, w, h, colour in spots:
        for j in range(-1, h + 1):
            for i in range(-1, w + 1):
                a, b = x + i, y + j
                if not (0 <= a < im.width and 0 <= b < im.height) or px[a, b] not in (COAT, LIGHT):
                    continue
                corner = (i in (-1, w)) + (j in (-1, h))
                if corner == 0 and not (i in (0, w - 1) and j in (0, h - 1)):
                    px[a, b] = colour
                elif corner == 1 and (a * 7 + b * 5) % 3 == 0:
                    px[a, b] = SMOKE if colour == EAR else colour


# --- Bodies: sitting, seen from the front. Three ages.
def body(d, w, h, chest):
    cx = (w + 1) / 2
    px = d.im_.load()
    d.ellipse((1, h * .28, w, h + 3), fill=LIGHT)                      # haunches: pale fawn
    d.rounded_rectangle((cx - chest, 1, cx + chest, h), 5, fill=LIGHT)
    d.ellipse((1, h * .30, cx - chest * .5, h * .72), fill=SMOKE)      # grey merle on one side
    d.ellipse((cx + chest * .55, h * .22, w, h * .74), fill=OUT)       # the big black patch on the other
    d.ellipse((cx + chest * .5, h * .12, cx + chest * 1.05, h * .5), fill=SMOKE)
    d.rectangle((w - 5, h * .84, w - 4, h * .84 + 1), fill=OUT)
    # Chest: long white hair, in locks
    d.ellipse((cx - chest * .98, -3, cx + chest * .9, h * .72), fill=CREAM)
    for i in range(-3, 4):
        x = cx + i * chest * .29
        d.polygon([(x - 2, h * .45), (x + 2, h * .45), (x - 1, h * (.9 if abs(i) < 2 else .72))], fill=CREAM)
    d.rectangle((0, h + 1, w + 1, h + 1), fill=0)
    for s in (-1, 1):
        x = cx + s * chest * .55
        d.rounded_rectangle((x - 2.5, h * .5, x + 2.5, h), 2, fill=CREAM)
        f = cx + s * (w / 2 - 3)
        d.rounded_rectangle((f - 3, h - 2, f + 3, h), 1, fill=CREAM)
    # One tan front leg, speckled, with a white foot
    x = round(cx + chest * .55)
    for y in range(int(h * .52), h - 3):
        for k in range(-1, 3):
            if y == int(h * .52) and k in (-1, 2) or y == h - 4 and k % 2:
                continue                                                # torn edges, no straight block
            px[x + k, y] = EAR if (k * 3 + y * 5) % 7 == 0 else LIGHT if k == -1 and y % 3 else COAT
    d.line((cx, h * .74, cx, h), fill=OUT)
    for k, (i, y) in enumerate(((-4, .34), (-2, .52), (2, .42), (4, .3), (0, .3))):
        d.line((cx + i, h * y, cx + i, h * y + 1), fill=LIGHT)


part("BODY_1", 26, 14)(lambda d: body(d, 26, 14, 7.5))
part("BODY_2", 30, 19)(lambda d: body(d, 30, 19, 8.5))
part("BODY_3", 34, 24)(lambda d: body(d, 34, 24, 9.5))


@part("COLLAR", 18, 7)
def _(d):
    d.rounded_rectangle((1, 1, 18, 2), 1, fill=SMOKE)
    d.ellipse((8, 3, 11, 6), fill=COAT)
    d.point((9, 4), fill=BLUSH)


# --- Tail, three positions of the wag
for i, points in enumerate([[(2, 13), (6, 11), (9, 7), (10, 3)], [(2, 13), (7, 12), (11, 9), (13, 5)], [(2, 13), (8, 13), (13, 12), (15, 9)]]):
    @part(f"TAIL_{i}", 17, 15)
    def _(d, points=points):
        for (a, b), (c, e) in zip(points, points[1:]):
            for k in range(9):
                x, y = a + (c - a) * k / 8, b + (e - b) * k / 8
                r = 2.4 + 1.3 * (points.index((a, b)) + k / 8) / 3
                d.ellipse((x - r, y - r, x + r, y + r), fill=LIGHT)
        (a, b), (c, e) = points[1], points[2]
        d.line((a - 1, b, c - 1, e + 1), fill=SMOKE, width=2)
        d.line((a - 1, b - 1, (a + c) / 2, (b + e) / 2), fill=EAR)
        x, y = points[-1]
        d.polygon([(x - 3, y), (x - 1, y - 3), (x + 1, y - 4), (x + 3, y - 2), (x + 3, y + 1), (x + 2, y + 4), (x + 1, y + 2), (x - 1, y + 4), (x - 2, y + 2)], fill=CREAM)


# --- Head, without ears, eyes and mouth
def mask(d, rows, x0, y0, colours):
    px = d.im_.load()
    for j, row in enumerate(rows):
        for i, k in enumerate(row):
            if k in colours and px[x0 + i, y0 + j]:
                px[x0 + i, y0 + j] = colours[k]


@part("HEAD", 34, 28)
def _(d):
    # White ruff on both sides, in locks
    for side in (0, 1):
        for tip in ([(1, 15), (8, 8), (9, 20)], [(1, 20), (7, 12), (10, 23)], [(4, 24), (8, 16), (13, 25)]):
            d.polygon([(35 - a, b) if side else (a, b) for a, b in tip], fill=CREAM)
    # Skull, then a muzzle that gets thinner
    d.ellipse((4, 1, 31, 21), fill=LIGHT)
    d.polygon([(5, 14), (30, 14), (25, 25), (22, 28), (13, 28), (10, 25)], fill=LIGHT)
    # Copper round the eyes and down the cheeks
    for m in (lambda v: v, lambda v: 35 - v):
        def e(x0, y0, x1, y1, c):
            a, b = sorted((m(x0), m(x1)))
            d.ellipse((a, y0, b, y1), fill=c)
        e(5, 7, 14, 17, COAT)
        d.polygon([(m(7), 14), (m(14), 14), (m(13), 22), (m(11), 23)], fill=COAT)
        e(4, 9, 7, 17, EAR)                                             # dark corner of the eye, towards the ear
        e(8, 3, 13, 7, SMOKE)                                           # grey merle on the forehead
    # White blaze and muzzle
    d.polygon([(16, 1), (19, 1), (19, 8), (21, 15), (14, 15), (16, 8)], fill=CREAM)
    d.polygon([(14, 14), (21, 14), (24, 20), (23, 26), (21, 28), (14, 28), (12, 26), (11, 20)], fill=CREAM)
    d.rectangle((14, 28, 21, 28), fill=CREAM)
    # Copper and brown flecks: not the same on each side
    d.point([(14, 3), (15, 5), (14, 7), (21, 4), (20, 6), (15, 10)], fill=COAT)
    d.point([(13, 2), (12, 5), (22, 2), (23, 6), (21, 8), (25, 4), (10, 6), (20, 11), (20, 3)], fill=EAR)
    d.point([(13, 23), (22, 23), (12, 21), (23, 21)], fill=LIGHT)
    # Nose: large, with its little pink spot above
    d.rounded_rectangle((14, 15, 21, 19), 2, fill=OUT)
    d.line((15, 16, 17, 16), fill=GREY)
    d.point([(17, 14), (18, 14), (18, 13)], fill=TONGUE)


def ear(d, up):
    """Large pointed ears: dark edge, pale hair and pink inside."""
    if up:
        d.polygon([(4, 0), (6, 1), (10, 8), (13, 15), (12, 20), (2, 20), (1, 12), (2, 5)], fill=EAR)
        d.polygon([(4, 3), (6, 5), (9, 11), (10, 20), (3, 20), (3, 11)], fill=LIGHT)
        d.polygon([(5, 8), (7, 11), (8, 19), (5, 19), (4, 12)], fill=PINK)
        d.line([(9, 13), (9, 20)], fill=CREAM)
        d.line([(3, 14), (3, 20)], fill=COAT)
        d.line([(8, 14), (8, 17)], fill=CREAM)
        d.point([(6, 13), (5, 16), (7, 18)], fill=CREAM)
    else:
        d.polygon([(1, 5), (3, 3), (9, 5), (15, 9), (17, 14), (14, 18), (8, 16), (3, 10)], fill=EAR)
        d.polygon([(3, 5), (9, 7), (15, 11), (15, 16), (9, 14), (5, 10)], fill=LIGHT)
        d.polygon([(6, 8), (10, 9), (14, 13), (13, 14), (9, 12)], fill=PINK)
        d.line([(9, 14), (14, 17)], fill=COAT)
        d.point([(10, 11), (12, 12), (12, 14)], fill=CREAM)


part("EAR_DOWN", 17, 18)(lambda d: ear(d, False))
part("EAR_UP", 13, 20)(lambda d: ear(d, True))


# --- Eyes: 22 wide, centred on the head
def eyes(name, draw):
    part(name, 22, 8, outline=False)(draw)


@lambda f: eyes("EYES_OPEN", f)
def _(d):
    for x in (2, 17):
        d.rounded_rectangle((x, 1, x + 4, 6), 2, fill=OUT)
        d.point([(x + 1, 4), (x + 2, 5), (x + 3, 4), (x + 3, 3)], fill=EAR)
        d.rectangle((x + 1, 2, x + 2, 3), fill=WHITE)


@lambda f: eyes("EYES_CLOSED", f)
def _(d):
    for x in (2, 17):
        d.line([(x, 4), (x + 1, 5), (x + 3, 5), (x + 4, 4)], fill=OUT)


@lambda f: eyes("EYES_HAPPY", f)
def _(d):
    for x in (2, 17):
        d.line([(x, 5), (x, 4), (x + 2, 2), (x + 4, 4), (x + 4, 5)], fill=OUT)
        d.line([(x + 1, 4), (x + 2, 3), (x + 3, 4)], fill=OUT)


@lambda f: eyes("EYES_SAD", f)
def _(d):
    for x, s in ((2, 1), (17, -1)):
        d.rounded_rectangle((x, 2, x + 4, 7), 2, fill=OUT)
        d.rectangle((x + 1, 3, x + 2, 4), fill=WHITE)
        d.line((x, 1, x + 4, 0) if s > 0 else (x, 0, x + 4, 1), fill=EAR)


# --- Mouths: 12 wide
@part("MOUTH_CLOSED", 12, 5, outline=False)
def _(d):
    d.line([(2, 2), (3, 3), (5, 3), (6, 2), (7, 2), (8, 3), (10, 3), (11, 2)], fill=OUT)
    d.line((6, 0, 6, 1), fill=OUT)
    d.line((7, 0, 7, 1), fill=OUT)


@part("MOUTH_HAPPY", 12, 9, outline=False)
def _(d):
    d.line([(1, 1), (2, 2), (3, 3), (10, 3), (11, 2), (12, 1)], fill=OUT)   # wide smile
    d.line((6, 0, 6, 2), fill=OUT)
    d.line((7, 0, 7, 2), fill=OUT)
    d.rounded_rectangle((4, 4, 9, 8), 2, fill=TONGUE)
    d.line((5, 3, 8, 3), fill=OUT)
    d.line((6, 4, 6, 6), fill=RED)


@part("MOUTH_BARK", 12, 8, outline=False)
def _(d):
    d.rounded_rectangle((4, 3, 9, 8), 2, fill=OUT)                      # a white line stays under the nose
    d.rectangle((5, 6, 8, 7), fill=TONGUE)


@part("BONE", 20, 9)
def _(d):
    d.rectangle((4, 4, 17, 6), fill=CREAM)
    for x in (1, 16):
        d.ellipse((x, 1, x + 4, 5), fill=CREAM)
        d.ellipse((x, 5, x + 4, 9), fill=CREAM)


@part("BALL", 10, 10)
def _(d):
    d.ellipse((1, 1, 10, 10), fill=RED)
    d.arc((-3, 1, 5, 10), -70, 70, fill=WHITE)
    d.point((7, 3), fill=TONGUE)


# --- What it wears
@part("HEADSET", 42, 24, outline=False)
def _(d):
    d.arc((4, 1, 39, 36), 180, 360, fill=DARK, width=3)
    d.arc((5, 2, 38, 36), 200, 300, fill=GREY, width=1)
    for x in (1, 36):
        d.rounded_rectangle((x, 12, x + 6, 23), 2, fill=DARK)
        d.rounded_rectangle((x + 1, 14, x + 5, 21), 2, fill=GREEN)


@part("MIC", 13, 8, outline=False)
def _(d):
    d.line([(1, 0), (2, 3), (5, 5), (9, 5)], fill=DARK, width=2)
    d.rounded_rectangle((8, 3, 12, 7), 2, fill=DARK)


@part("PARTY_HAT", 16, 18)
def _(d):
    d.polygon([(8, 3), (9, 3), (15, 18), (2, 18)], fill=GREEN)
    d.line((6, 10, 11, 12), fill=YELLOW, width=2)
    d.line((4, 14, 13, 17), fill=YELLOW, width=2)
    d.ellipse((6, 1, 11, 5), fill=RED)


@part("SANTA_HAT", 26, 16)
def _(d):
    d.polygon([(4, 13), (8, 4), (15, 1), (21, 4), (24, 10), (20, 8), (20, 13)], fill=RED)
    d.rounded_rectangle((1, 12, 22, 16), 2, fill=WHITE)
    d.ellipse((21, 8, 26, 13), fill=WHITE)


# --- Asleep, curled up: whole drawing
@part("SLEEP", 54, 27)
def _(d):
    d.ellipse((14, 1, 53, 36), fill=LIGHT)                              # back
    d.ellipse((17, 2, 40, 17), fill=SMOKE)
    d.ellipse((34, 4, 51, 19), fill=OUT)                                # black patch
    d.ellipse((31, 10, 41, 20), fill=LIGHT)
    d.line([(20, 8), (24, 5)], fill=LIGHT)
    d.line([(26, 6), (31, 4)], fill=LIGHT)
    d.line([(38, 8), (43, 7)], fill=SMOKE)
    d.ellipse((22, 12, 35, 30), fill=CREAM)                             # ruff
    d.rounded_rectangle((29, 21, 52, 27), 3, fill=LIGHT)                # plume of the tail, round the front
    d.line((36, 23, 50, 23), fill=OUT)
    d.line((40, 25, 51, 25), fill=SMOKE)
    d.rounded_rectangle((27, 21, 35, 27), 3, fill=CREAM)
    for side in (0, 1):                                                 # ears out to the sides
        m = lambda v: 29 - v if side else v
        d.polygon([(m(0), 11), (m(3), 9), (m(9), 10), (m(9), 17), (m(4), 15)], fill=EAR)
        d.polygon([(m(2), 11), (m(7), 12), (m(7), 14)], fill=PINK)
    d.ellipse((4, 8, 25, 25), fill=LIGHT)                               # head, chin on the ground
    for m in (lambda v: v, lambda v: 29 - v):
        a, b = sorted((m(5), m(12)))
        d.ellipse((a, 12, b, 20), fill=COAT)
        a, b = sorted((m(8), m(11)))
        d.ellipse((a, 9, b, 12), fill=SMOKE)
        d.line([(m(6), 16), (m(7), 17), (m(9), 17), (m(10), 16)], fill=OUT)
    d.polygon([(13, 8), (16, 8), (17, 14), (21, 20), (21, 25), (18, 27), (11, 27), (8, 25), (8, 20), (12, 14)], fill=CREAM)
    d.point([(12, 11), (17, 10), (12, 13), (18, 12)], fill=EAR)
    d.rounded_rectangle((11, 20, 18, 24), 2, fill=OUT)
    d.line((12, 21, 14, 21), fill=GREY)
    d.point([(14, 19), (15, 19)], fill=TONGUE)
    d.rectangle((0, 28, 55, 28), fill=0)


# --- Objects
@part("HEART", 9, 8, outline=False)
def _(d):
    d.ellipse((1, 1, 5, 5), fill=RED)
    d.ellipse((5, 1, 9, 5), fill=RED)
    d.polygon([(1, 4), (9, 4), (5, 8)], fill=RED)
    d.point((3, 2), fill=TONGUE)
    d.point((2, 3), fill=TONGUE)


@part("BOWL", 22, 10)
def _(d):
    d.ellipse((5, 1, 18, 7), fill=EAR)
    for x, y in ((7, 2), (10, 1), (13, 2), (15, 3), (9, 3), (12, 3)):
        d.rectangle((x, y, x + 1, y + 1), fill=COAT)
    d.polygon([(2, 4), (21, 4), (18, 10), (5, 10)], fill=GREEN)
    d.line((4, 7, 19, 7), fill=YELLOW)


@part("BARK", 8, 13, outline=False)
def _(d):
    for line in ((1, 4, 5, 1), (2, 7, 8, 7), (1, 10, 5, 13)):
        d.line(line, fill=WHITE, width=2)


@part("MIC_ICON", 13, 17, outline=False)
def _(d):
    d.rounded_rectangle((5, 1, 9, 10), 2, fill=WHITE)
    d.arc((2, 4, 12, 14), 0, 180, fill=WHITE)
    d.line((7, 14, 7, 16), fill=WHITE)
    d.line((4, 17, 10, 17), fill=WHITE)


@part("HEADSET_ICON", 17, 16, outline=False)
def _(d):
    d.arc((2, 1, 16, 17), 180, 360, fill=WHITE, width=2)
    d.rounded_rectangle((1, 9, 5, 16), 1, fill=WHITE)
    d.rounded_rectangle((13, 9, 17, 16), 1, fill=WHITE)


@part("SPEAKER_ICON", 10, 15, outline=False)
def _(d):
    d.rectangle((1, 5, 4, 11), fill=WHITE)
    d.polygon([(4, 5), (9, 1), (9, 15), (4, 11)], fill=WHITE)


def write(path):
    lines = ["// Written by tools/sprites.py, do not edit.", "#pragma once", "#include <stdint.h>", "",
             "// 4 bits per pixel, left pixel in the high bits, rows of whole bytes; colour 0 is transparent",
             "typedef struct { uint8_t w, h; const uint8_t *data; } sprite_t;", "",
             "static const uint32_t palette[16] = {" + ", ".join("0x" + c[1:] for c in PALETTE) + "};", ""]
    for name, im in parts.items():
        w, h = im.size
        px = im.load()
        data = []
        for y in range(h):
            row = [px[x, y] for x in range(w)] + [0] * (w % 2)
            data += [row[i] << 4 | row[i + 1] for i in range(0, len(row), 2)]
        lines.append(f"static const uint8_t {name}_DATA[] = {{" + ",".join(map(str, data)) + "};")
        lines.append(f"static const sprite_t {name} = {{{w}, {h}, {name}_DATA}};")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, "w").write("\n".join(lines) + "\n")


def preview(path):
    scale = 5
    sheet = Image.new("RGB", (1300, 1000), "#55606a")
    x = y = 10
    row = 0
    flat = sum((list(bytes.fromhex(c[1:])) for c in PALETTE), [])
    for im in parts.values():
        im = im.copy()
        im.putpalette(flat + [0] * (768 - len(flat)))
        big = im.convert("RGB").resize((im.width * scale, im.height * scale), 0)
        mask = im.point(lambda v: 255 if v else 0, "L").resize(big.size, 0)
        if x + big.width > 1290:
            x, y, row = 10, y + row + 10, 0
        sheet.paste(big, (x, y), mask)
        x += big.width + 12
        row = max(row, big.height)
    sheet.save(path)


if __name__ == "__main__":
    here = os.path.dirname(os.path.abspath(__file__))
    write(os.path.join(here, "../matrx3/pet/sprites.h"))
    if len(sys.argv) > 1:
        preview(sys.argv[1])
