#!/usr/bin/env python3
"""Draw the book of survey maps: one sheet for each named land.

    python3 tools/survey_maps.py OUT_DIR

Writes, in OUT_DIR, a PNG for each land (river-bend.png and so on) and
lot-and-block-survey-maps.pdf, one land a page, A4 on its side.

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


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
