#!/usr/bin/env python3
"""Make 3D-printable standing models of the four top-rank service buildings.

    python3 tools/building_models.py OUT_DIR

Writes, in OUT_DIR, arena-building.stl, headquarters-building.stl,
university-building.stl, hospital-building.stl, and buildings.png, a
picture of the four drawn from the same numbers.

These are new shapes, drawn for printing: the game shows each building as
a flat picture of 8 dots by 8, and tools/service_models.py makes tiles of
those. Each model here follows its picture where it can: the arena is a
ring of rising seats, the hospital is the H of its picture, the
headquarters is a tower and the university a hall with columns.

A model stands on a plate 40 mm square, the size of a tile. Its shape is
only ever a height above each point of the plate, so nothing overhangs and
it prints as it stands, with no supports.
"""
import math
import os
import sys

from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from service_models import ROOT, mesh, write_stl  # noqa: E402

N, CELL, PLATE = 80, 0.5, 2.0                   # 80 by 80 points, half a millimetre each: 40 mm square


def half(v):
    return round(v * 2) / 2                     # heights in steps of half a millimetre


def arena(x, y):
    r = math.hypot((x - 20) / 19, (y - 20) / 15)
    if r > 1:
        return 0
    if r > 0.55:                                # four rings of seats, rising outward
        return 5 + 3 * min(3, int((r - 0.55) / 0.1125))
    if abs(r - 0.2) < 0.03 or abs(x - 20) < 0.3:    # the pitch: a centre line and circle
        return 1.5
    return 1


def headquarters(x, y):
    d = max(abs(x - 20), abs(y - 20))
    if d < 1:
        return 38                               # the mast
    if d < 5:
        return 32
    if d < 8:                                   # the tower
        return 26
    if d < 12:
        return 8
    if 13 < x < 27 and y > 32 and y < 36:       # the steps to the door, on the front
        return 2 + (36 - y)
    return 0


def university(x, y):
    if 6 <= x <= 34 and 14 <= y <= 34:          # the hall, under a roof with its ridge along it
        h = 14 + max(0, 7 - abs(y - 24) * 0.7)
        d = math.hypot(x - 20, y - 24)
        if d < 5:                               # the dome
            h = max(h, 21 + math.sqrt(25 - d * d))
        return h
    if 6 <= x <= 34 and 36 <= y:                # on the front: steps
        return max(0, 4 - (y - 36))
    if 6 <= x <= 34 and 34 < y < 36:            # and a row of columns
        return 14 if (x - 6) % 4 < 1.6 else 4
    return 0


def hospital(x, y):
    wing = (4 <= x <= 14 or 26 <= x <= 36) and 4 <= y <= 36
    if wing:
        if math.hypot(x - 9, y - 12) < 3.5 and math.hypot(x - 9, y - 12) > 2.5:
            return 17                           # a landing ring on the roof
        return 16
    if 14 < x < 26 and 14 <= y <= 26:           # the bar of the H, with a cross on its roof
        if (abs(x - 20) < 1.5 and abs(y - 20) < 4.5) or (abs(y - 20) < 1.5 and abs(x - 20) < 4.5):
            return 13.5
        return 12
    return 0


MODELS = [("arena", arena), ("headquarters", headquarters), ("university", university), ("hospital", hospital)]


def cells(f):
    """Row 0 is the back of the plate; the last row is the front."""
    return [[PLATE + half(f((c + 0.5) * CELL, (r + 0.5) * CELL)) for c in range(N)] for r in range(N)]


def draw(d, g, ox, oy, s):
    """One model seen from the front and right, above: each point a small column."""
    def at(c, r, z):
        return ox + (c - r) * s, oy + (c + r) * s / 2 - z * s * 2.2
    for r in range(N):
        for c in range(N):
            z = g[r][c]
            lit = 150 + int(min(105, z * 2.6))
            top = [at(c, r, z), at(c + 1, r, z), at(c + 1, r + 1, z), at(c, r + 1, z)]
            zr = g[r][c + 1] if c + 1 < N else 0
            zf = g[r + 1][c] if r + 1 < N else 0
            if zr < z:
                d.polygon([at(c + 1, r, z), at(c + 1, r + 1, z), at(c + 1, r + 1, zr), at(c + 1, r, zr)], fill=(120, 92, 40))
            if zf < z:
                d.polygon([at(c, r + 1, z), at(c + 1, r + 1, z), at(c + 1, r + 1, zf), at(c, r + 1, zf)], fill=(170, 130, 52))
            d.polygon(top, fill=(lit, int(lit * 0.78), int(lit * 0.32)))


def main(out):
    os.makedirs(out, exist_ok=True)
    s = 3
    img = Image.new("RGB", (4 * 520 + 40, 520), (251, 245, 227))
    d = ImageDraw.Draw(img)
    for k, (name, f) in enumerate(MODELS):
        g = cells(f)
        write_stl(os.path.join(out, name + "-building.stl"), mesh(g, dot=CELL))
        draw(d, g, 280 + k * 520, 230, s)
        print(name, "height", max(max(row) for row in g), "mm")
    img.save(os.path.join(out, "buildings.png"))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
