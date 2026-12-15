#!/usr/bin/env python3
"""Draw the book of survey maps: one sheet for each named land.

    python3 tools/survey_maps.py OUT_DIR

Writes, in OUT_DIR, a PNG for each land (river-bend.png and so on) and
lot-and-block-survey-maps.pdf, one land a page, A4 on its side. Also the
founder's planning pad, lot-and-block-planning-pad.pdf: a blank block and a
blank world to plan on, A4 upright.

The land comes from the game's own rules in grow-test/tools/town.py, which
the cartridge is tested against, so each sheet is the land the cartridge
draws, lot for lot. One square is one lot. The heavy lines are the edges of
the blocks: a block is 12 lots by 8, which is what one screen shows, so a
square of heavy lines is one screen. Blocks are named as the game names
them, columns A to H and rows 1 to 8.

The game's own survey map does not show woods. These sheets do.
RANDOM has no sheet: it is a new land every game.
Uses macOS's HelveticaNeue.ttc through Pillow.
"""
import os
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "grow-test", "tools"))
import town  # noqa: E402

LOT = 30                                        # dots a lot
PW, PH = 3508, 2480                             # A4 on its side at 300 dots an inch
MW, MH = town.WW * LOT, town.WH * LOT           # 2880 by 1920
MX, MY = (PW - MW) // 2 + 20, 330
PAPER, INK, SOFT, LINE = (251, 245, 227), (35, 50, 74), (86, 98, 122), (201, 189, 154)
GRASS, WOODS, TREE, WATER, WAVE, RED = (226, 232, 196), (176, 205, 160), (63, 125, 78), (150, 196, 222), (86, 140, 184), (200, 69, 47)
TTC = "/System/Library/Fonts/HelveticaNeue.ttc"
NOTES = ["A river down the west, one large lake, some woods", "Five lakes, no river",
         "Thick woods, a river across the south, a small lake",
         "Two wide rivers, one down the east and one across the north",
         "A few trees and no water, so no floods"]


def font(size, *want):
    for i in range(24):
        try:
            f = ImageFont.truetype(TTC, size, index=i)
        except OSError:
            break
        if all(w.lower() in f.getname()[1].lower() for w in want):
            return f
    return ImageFont.truetype(TTC, size)


def sheet(land):
    name = town.LANDS[land][0]
    w = town.world(land)
    img = Image.new("RGB", (PW, PH), PAPER)
    d = ImageDraw.Draw(img)
    for y in range(town.WH):
        for x in range(town.WW):
            k = w[y][x] & 15
            x0, y0 = MX + x * LOT, MY + y * LOT
            d.rectangle([x0, y0, x0 + LOT - 1, y0 + LOT - 1], fill={town.TREES: WOODS, town.WATER: WATER}.get(k, GRASS))
            if k == town.TREES:                 # a small tree
                d.polygon([(x0 + 15, y0 + 5), (x0 + 6, y0 + 20), (x0 + 24, y0 + 20)], fill=TREE)
                d.rectangle([x0 + 13, y0 + 20, x0 + 16, y0 + 25], fill=TREE)
            elif k == town.WATER:               # two ripples
                for ry in (10, 20):
                    d.line([(x0 + 5, y0 + ry), (x0 + 12, y0 + ry - 3), (x0 + 18, y0 + ry), (x0 + 25, y0 + ry - 3)], fill=WAVE, width=2)
    for x in range(town.WW + 1):                # the lots, then the blocks over them
        d.line([(MX + x * LOT, MY), (MX + x * LOT, MY + MH)], fill=LINE, width=1)
    for y in range(town.WH + 1):
        d.line([(MX, MY + y * LOT), (MX + MW, MY + y * LOT)], fill=LINE, width=1)
    bw, bh = town.BW * LOT, town.BH * LOT
    lf = font(52, "Condensed", "Bold")
    for bx in range(town.NBX + 1):
        d.line([(MX + bx * bw, MY), (MX + bx * bw, MY + MH)], fill=INK, width=5)
        if bx < town.NBX:
            d.text((MX + bx * bw + bw / 2, MY - 14), "ABCDEFGH"[bx], font=lf, fill=INK, anchor="mb")
    for by in range(town.NBY + 1):
        d.line([(MX, MY + by * bh), (MX + MW, MY + by * bh)], fill=INK, width=5)
        if by < town.NBY:
            d.text((MX - 26, MY + by * bh + bh / 2), str(by + 1), font=lf, fill=INK, anchor="rm")
    sx, sy = MX + town.START_BX * bw, MY + town.START_BY * bh
    d.rectangle([sx + 6, sy + 6, sx + bw - 6, sy + bh - 6], outline=RED, width=7)
    d.text((sx + bw / 2, sy + bh / 2), "START", font=font(46, "Condensed", "Bold"), fill=RED, anchor="mm")

    d.text((MX, 70), "LOT & BLOCK  ·  SURVEY MAP", font=font(40, "Medium"), fill=SOFT)
    d.text((MX, 120), name, font=font(130, "Condensed", "Bold"), fill=INK)
    d.text((MX + MW, 215), NOTES[land], font=font(44, "Medium"), fill=INK, anchor="rs")
    count = [sum(1 for row in w for v in row if v & 15 == k) for k in (town.TREES, town.WATER)]
    d.text((MX + MW, 150), f"Sheet {land + 1} of {len(NOTES)}", font=font(40, "Medium"), fill=SOFT, anchor="rs")

    ky = MY + MH + 50                           # the key
    f = font(40, "Medium")
    x = MX
    for fill, label in ((GRASS, f"Grass, {town.WW * town.WH - sum(count)} lots"), (WOODS, f"Woods, {count[0]} lots"),
                        (WATER, f"Water, {count[1]} lots")):
        d.rectangle([x, ky, x + 44, ky + 44], fill=fill, outline=INK, width=2)
        d.text((x + 60, ky + 22), label, font=f, fill=INK, anchor="lm")
        x += 80 + d.textlength(label, font=f) + 60
    d.text((MX + MW, ky + 22), "One square is one lot. A square of heavy lines is one block: one screen, 12 lots by 8.",
           font=f, fill=INK, anchor="rm")
    d.text((MX, ky + 86), "A house beside water or woods has a view and pays double tax. A building on a lot that touches "
           "water can flood; in a big flood, two lots from water.", font=font(36, "Medium"), fill=SOFT, anchor="lm")
    return name, img


def pad():
    """The founder's planning pad: A4 upright, one blank block to plan a
    screen on, and the world's 64 blocks to keep track of."""
    w, h = PH, PW
    img = Image.new("RGB", (w, h), (255, 255, 255))
    d = ImageDraw.Draw(img)
    x0 = 200
    d.text((x0, 150), "LOT & BLOCK  ·  FOUNDER'S PLANNING PAD", font=font(40, "Medium"), fill=SOFT)
    f = font(44, "Medium")
    for k, label in enumerate(("Town", "Land", "Level", "Focus")):
        fx = x0 + k * 530
        d.text((fx, 250), label, font=f, fill=INK)
        d.line([(fx + d.textlength(label, font=f) + 20, 296), (fx + 480, 296)], fill=INK, width=2)
    lf = font(48, "Condensed", "Bold")
    d.text((x0, 400), "ONE BLOCK: one screen, 12 lots by 8.   Block ______", font=lf, fill=INK)
    lot, gy = 170, 490                          # the block
    gx = (w - 12 * lot) // 2
    for c in range(13):
        d.line([(gx + c * lot, gy), (gx + c * lot, gy + 8 * lot)], fill=INK, width=5 if c in (0, 12) else 2)
    for r in range(9):
        d.line([(gx, gy + r * lot), (gx + 12 * lot, gy + r * lot)], fill=INK, width=5 if r in (0, 8) else 2)
    ky = gy + 8 * lot + 40
    d.text((gx, ky), "R road   H house   S shop   W works   P power   K park   F safety   L school   D health   V levee",
           font=font(36, "Medium"), fill=SOFT)
    wy = ky + 170                               # the world
    d.text((x0, wy), "THE WORLD: 64 blocks. Mark what each has.", font=lf, fill=INK)
    bw, bh = 210, 140
    wx, wy = x0 + 60, wy + 150
    for c in range(9):
        d.line([(wx + c * bw, wy), (wx + c * bw, wy + 8 * bh)], fill=INK, width=4)
        if c < 8:
            d.text((wx + c * bw + bw / 2, wy - 10), "ABCDEFGH"[c], font=lf, fill=INK, anchor="mb")
    for r in range(9):
        d.line([(wx, wy + r * bh), (wx + 8 * bw, wy + r * bh)], fill=INK, width=4)
        if r < 8:
            d.text((wx - 24, wy + r * bh + bh / 2), str(r + 1), font=lf, fill=INK, anchor="rm")
    sx, sy = wx + town.START_BX * bw, wy + town.START_BY * bh
    d.text((sx + bw / 2, sy + bh / 2), "START", font=font(34, "Medium"), fill=LINE, anchor="mm")
    nx = wx + 8 * bw + 70                       # notes beside the world
    f = font(36, "Medium")
    for k, line in enumerate(("In each block, write", "the services that", "reach it:", "", "K  park", "F  safety", "L  school",
                              "D  health", "", "A middle rank also", "serves the eight", "blocks round it.", "A top rank, two", "blocks each way.", "",
                              "Health reaches a", "block each way", "from the start.")):
        d.text((nx, wy + k * 52), line, font=f, fill=SOFT if k > 2 else INK)
    yy = wy + 8 * bh + 80
    d.text((x0, yy), "Year by year:  year / people / money / grade", font=lf, fill=INK)
    for k in range(3):
        d.line([(x0, yy + 150 + k * 110), (w - x0, yy + 150 + k * 110)], fill=INK, width=2)
    return img


def main(out):
    os.makedirs(out, exist_ok=True)
    pages = []
    for land in range(town.L_RANDOM):
        name, img = sheet(land)
        slug = name.lower().replace(" ", "-")
        img.resize((PW // 2, PH // 2), Image.LANCZOS).save(os.path.join(out, slug + ".png"))
        pages.append(img)
        print("drew", slug)
    pages[0].save(os.path.join(out, "lot-and-block-survey-maps.pdf"), resolution=300, save_all=True, append_images=pages[1:])
    p = pad()
    p.save(os.path.join(out, "lot-and-block-planning-pad.pdf"), resolution=300)
    p.resize((p.width // 4, p.height // 4), Image.LANCZOS).save(os.path.join(out, "planning-pad.png"))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
