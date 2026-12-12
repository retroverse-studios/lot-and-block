"""The look test's pictures and its sample world, in one place.

    python3 tools/town.py build/gen      writes tiles.inc and world.inc

Also the model the test compares the cartridge with: tile_for() says which
picture a lot shows, and render() draws a whole block as a set of lit dots.

A lot is one byte, its kind. A block is 12 lots across and 8 down; the test
world is 3 blocks by 3, so 36 lots by 24.
"""
import math, os, random, sys

BW, BH = 12, 8              # lots in a block
NBX, NBY = 3, 3             # blocks in the test world
WW, WH = BW * NBX, BH * NBY

GRASS, TREES, WATER, ROAD, HOUSE, SHOP, WORKS, POWER, PARK = range(9)
KINDS = ["GRASS", "TREES", "WATER", "ROAD", "HOUSE", "SHOP", "WORKS", "POWER", "PARK"]
TOOLS = [("ROAD", ROAD), ("HOUSE", HOUSE), ("SHOP", SHOP), ("WORKS", WORKS),
         ("POWER", POWER), ("PARK", PARK), ("CLEAR", GRASS)]

ROAD_BASE = 16              # tiles 16 to 31: a road, by which neighbours are road
N, E, S, W = 1, 2, 4, 8

PICS = {
    "grass0": """
........
........
........
........
........
........
........
........""",
    "grass1": """
........
........
.....#..
........
........
..#.....
........
........""",
    "trees0": """
..#.....
.###..#.
.###.###
..#..###
......#.
.#......
###.....
.#......""",
    "trees1": """
.....#..
.#..###.
###.###.
###..#..
.#......
....#...
...###..
....#...""",
    "water0": """
........
.##...##
#..###..
........
........
##...##.
..###..#
........""",
    "water1": """
........
#...##..
.###..##
........
........
..##...#
##..###.
........""",
    "house": """
........
...##...
..####..
.######.
.#....#.
.#.##.#.
.#.##.#.
.######.""",
    "shop": """
........
.######.
.#.#.##.
.######.
.#....#.
.#....#.
.#.##.#.
.######.""",
    "works": """
......#.
......#.
.#.#..#.
.######.
.#....#.
.#.##.#.
.#....#.
.######.""",
    "power": """
.######.
.#...##.
.#..#.#.
.#.####.
.#..#.#.
.#.#..#.
.#....#.
.######.""",
    "park": """
.#.#.#.#
...##...
#.####..
..####.#
#..##...
...##..#
#.......
.#.#.#.#""",
}
ORDER = ["grass0", "grass1", "trees0", "trees1", "water0", "water1", "house", "shop", "works", "power", "park"]
KIND_TILE = {HOUSE: 6, SHOP: 7, WORKS: 8, POWER: 9, PARK: 10}


def rows_of(text):
    rows = [r for r in text.strip().split("\n")]
    assert len(rows) == 8 and all(len(r) == 8 for r in rows), text
    return [sum(0x80 >> i for i, ch in enumerate(r) if ch == "#") for r in rows]


def road_rows(mask):
    """A road as two kerb lines, open towards each neighbour that is road."""
    inside = set()
    for y in range(8):
        for x in range(8):
            mid_x, mid_y = 2 <= x <= 5, 2 <= y <= 5
            if (mid_x and mid_y) or (mid_x and y < 2 and mask & N) or (mid_x and y > 5 and mask & S) \
                    or (mid_y and x > 5 and mask & E) or (mid_y and x < 2 and mask & W):
                inside.add((x, y))

    def is_in(x, y):
        if 0 <= x < 8 and 0 <= y < 8:
            return (x, y) in inside
        cx, cy = min(max(x, 0), 7), min(max(y, 0), 7)       # off the lot: the road goes on
        return (cx, cy) in inside

    rows = []
    for y in range(8):
        b = 0
        for x in range(8):
            if (x, y) in inside and not all(is_in(x + dx, y + dy) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                b |= 0x80 >> x
        rows.append(b)
    return rows


def tiles():
    """32 tiles of 8 rows, top row first."""
    t = [rows_of(PICS[n]) for n in ORDER]
    while len(t) < ROAD_BASE:
        t.append([0] * 8)
    for mask in range(16):
        t.append(road_rows(mask))
    return t


def world():
    """The sample world: a river, woods, and a small town in the middle block."""
    rnd = random.Random(2600)
    w = [[GRASS] * WW for _ in range(WH)]
    for _ in range(26):                                     # woods, in clumps
        cx, cy = rnd.randrange(WW), rnd.randrange(WH)
        for _ in range(rnd.randrange(3, 9)):
            x, y = cx + rnd.randrange(-2, 3), cy + rnd.randrange(-1, 2)
            if 0 <= x < WW and 0 <= y < WH:
                w[y][x] = TREES
    for y in range(WH):                                     # the river, top to bottom
        x = 14 + round(2.2 * math.sin(y / 3.1))
        for dx in (0, 1):
            w[y][x + dx] = WATER
    def put(x, y, k):
        w[y][x] = k
    for x in range(18, WW):                                 # the road in from the east
        put(x, 11, ROAD)
    for y in range(9, 15):
        put(20, y, ROAD)
    for y in range(4, 12):
        put(23, y, ROAD)
    for x in range(20, 24):
        put(x, 14, ROAD)
    for x, y in ((19, 9), (21, 9), (19, 10), (21, 10), (19, 12), (21, 12), (22, 12), (19, 13), (22, 9), (22, 8), (24, 9)):
        put(x, y, HOUSE)
    for x, y in ((21, 13), (22, 10), (24, 10)):
        put(x, y, SHOP)
    put(22, 13, PARK)
    for x, y in ((27, 10), (28, 10), (27, 12)):
        put(x, y, WORKS)
    put(30, 12, POWER)
    for x, y in ((24, 6), (22, 6), (24, 5)):
        put(x, y, HOUSE)
    return w


def tile_for(w, wx, wy):
    """Which tile the lot at wx, wy shows."""
    k = w[wy][wx]
    if k == ROAD:
        m = 0
        for bit, dx, dy in ((N, 0, -1), (E, 1, 0), (S, 0, 1), (W, -1, 0)):
            x, y = wx + dx, wy + dy
            if 0 <= x < WW and 0 <= y < WH and w[y][x] == ROAD:
                m |= bit
        return ROAD_BASE + m
    if k <= WATER:
        return k * 2 + ((wx ^ wy) & 1)
    return KIND_TILE[k]


def render(w, bx, by, skip=()):
    """The lit dots of block bx, by: {(column, row)}. skip: lots left out."""
    t = tiles()
    lit = set()
    for cy in range(BH):
        for cx in range(BW):
            if (cx, cy) in skip:
                continue
            rows = t[tile_for(w, bx * BW + cx, by * BH + cy)]
            for r, b in enumerate(rows):
                for i in range(8):
                    if b & (0x80 >> i):
                        lit.add((cx * 8 + i, cy * 8 + r))
    return lit


def main(out):
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, "tiles.inc"), "w") as f:
        f.write("; Written by tools/town.py. 32 tiles of 8 rows, top row first: one page.\nTiles\n")
        for i, rows in enumerate(tiles()):
            f.write("        .byte " + ",".join(f"${b:02X}" for b in rows) + f"   ; {i}\n")
    with open(os.path.join(out, "world.inc"), "w") as f:
        f.write(f"; Written by tools/town.py. The sample world, {WW} lots by {WH}, a row a line.\nWorld\n")
        for row in world():
            f.write("        .byte " + ",".join(str(k) for k in row) + "\n")
    with open(os.path.join(out, "names.inc"), "w") as f:
        f.write("; Written by tools/town.py. 12 characters each.\nToolName\n")
        for name, _ in TOOLS:
            f.write(f'        .byte "{("> " + name).ljust(12)}"\n')
        f.write("ToolKind .byte " + ",".join(str(k) for _, k in TOOLS) + "\nKindName\n")
        for name in KINDS:
            f.write(f'        .byte "{("ON " + name).ljust(12)}"\n')
        f.write(f"NTOOLS = {len(TOOLS)}\n")


if __name__ == "__main__":
    main(sys.argv[1])
