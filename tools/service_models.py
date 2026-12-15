#!/usr/bin/env python3
"""Make 3D-printable tiles of the game's service buildings.

    python3 tools/service_models.py OUT_DIR

Writes, in OUT_DIR, an STL for each of the twelve service pictures
(arena.stl, headquarters.stl, university.stl, hospital.stl and the two
ranks below each), top-four.stl with the four top ranks side by side, and
models.png, a picture of what each tile looks like from above.

A tile is the game's own picture of the building, from PICS in
grow-test/tools/town.py: 8 dots by 8, each dot a raised square on a flat
base. Nothing is redrawn, so a tile is the shape the cartridge shows.

Sizes, in millimetres: a tile is 40 square, a dot 5 square, the base 2
thick and the picture 2.4 higher. No overhangs, so it prints flat with no
supports. To print the picture in a second colour, change filament at 2 mm.
"""
import os
import struct
import sys

from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "grow-test", "tools"))
import town  # noqa: E402

DOT, BASE, UP = 5.0, 2.0, 2.4
# the picture's name in town.py, the file's name, and the name the game shows
SETS = [("PARK", [("park", "park"), ("sports", "sports-ground"), ("arena", "arena")]),
        ("SAFETY", [("fire", "watch-house"), ("station", "station"), ("hq", "headquarters")]),
        ("SCHOOL", [("school", "school"), ("college", "college"), ("university", "university")]),
        ("HEALTH", [("doctor", "doctor"), ("clinic", "clinic"), ("hospital", "hospital")])]


def grid(pic):
    return [[ch == "#" for ch in row] for row in town.PICS[pic].strip().split("\n")]


def mesh(cells, ox=0.0, dot=DOT):
    """Triangles of a block of columns: cells[row][col] is each one's height.
    Row 0 is the top of the picture, which is the far side of the tile."""
    rows, cols = len(cells), len(cells[0])
    cuts = sorted({v for row in cells for v in row})       # every height there is: walls are cut at each,
    tris = []                                               # so that they meet their neighbours edge to edge

    def quad(a, b, c, d):                       # corners anticlockwise seen from outside
        tris.extend(((a, b, c), (a, c, d)))

    def h(r, c):
        return cells[r][c] if 0 <= r < rows and 0 <= c < cols else 0.0

    for r in range(rows):
        for c in range(cols):
            z = cells[r][c]
            x0, x1 = ox + c * dot, ox + (c + 1) * dot
            y1, y0 = (rows - r) * dot, (rows - r - 1) * dot
            quad((x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z))            # top
            quad((x0, y0, 0), (x0, y1, 0), (x1, y1, 0), (x1, y0, 0))            # bottom
            for nz, p, q in ((h(r, c + 1), (x1, y0), (x1, y1)), (h(r, c - 1), (x0, y1), (x0, y0)),
                             (h(r - 1, c), (x1, y1), (x0, y1)), (h(r + 1, c), (x0, y0), (x1, y0))):
                levels = [nz] + [v for v in cuts if nz < v < z] + [z]
                for lo, hi in zip(levels, levels[1:]):      # a wall down to the lower neighbour
                    if lo < hi:
                        quad((p[0], p[1], lo), (q[0], q[1], lo), (q[0], q[1], hi), (p[0], p[1], hi))
    return tris


def tile(pic, ox=0.0):
    return mesh([[BASE + UP if on else BASE for on in row] for row in grid(pic)], ox)


def write_stl(path, tris):
    with open(path, "wb") as f:
        f.write(b"Lot & Block service tile".ljust(80, b" "))
        f.write(struct.pack("<I", len(tris)))
        for a, b, c in tris:
            u = [b[i] - a[i] for i in range(3)]
            v = [c[i] - a[i] for i in range(3)]
            n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
            m = sum(k * k for k in n) ** 0.5 or 1.0
            f.write(struct.pack("<12fH", *(k / m for k in n), *a, *b, *c, 0))


def picture(path):
    """The twelve tiles from above, with a shadow to show what is raised."""
    s, gap = 18, 40
    w, hgt = 3 * (8 * s + gap) + gap, 4 * (8 * s + gap) + gap
    img = Image.new("RGB", (w, hgt), (251, 245, 227))
    d = ImageDraw.Draw(img)
    for j, (_, ranks) in enumerate(SETS):
        for i, (pic, _) in enumerate(ranks):
            x0, y0 = gap + i * (8 * s + gap), gap + j * (8 * s + gap)
            d.rectangle([x0 + 5, y0 + 5, x0 + 8 * s + 4, y0 + 8 * s + 4], fill=(201, 189, 154))
            d.rectangle([x0, y0, x0 + 8 * s - 1, y0 + 8 * s - 1], fill=(86, 98, 122))
            g = grid(pic)
            for r in range(8):
                for c in range(8):
                    if g[r][c]:
                        d.rectangle([x0 + c * s + 4, y0 + r * s + 4, x0 + (c + 1) * s + 3, y0 + (r + 1) * s + 3], fill=(35, 50, 74))
            for r in range(8):
                for c in range(8):
                    if g[r][c]:
                        d.rectangle([x0 + c * s, y0 + r * s, x0 + (c + 1) * s - 1, y0 + (r + 1) * s - 1], fill=(240, 185, 63))
    img.save(path)


def main(out):
    os.makedirs(out, exist_ok=True)
    for _, ranks in SETS:
        for pic, name in ranks:
            write_stl(os.path.join(out, name + ".stl"), tile(pic))
    tris = []
    for k, (_, ranks) in enumerate(SETS):       # the four top ranks, 4 mm apart, joined by nothing
        tris += tile(ranks[2][0], k * (8 * DOT + 4))
    write_stl(os.path.join(out, "top-four.stl"), tris)
    picture(os.path.join(out, "models.png"))
    print(f"13 STL files and models.png in {os.path.relpath(out, ROOT)}")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
