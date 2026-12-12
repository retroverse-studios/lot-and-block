"""The grow test's pictures, its starting world and its rules, in one place.

    python3 tools/town.py build/gen      writes tiles.inc, world.inc, names.inc

Also the model the test compares the cartridge with: lot_rows() says which
picture a lot shows, render() draws a whole block as a set of lit dots, and
Town works the town out a lot at a time exactly as the cartridge does.

A lot is one byte: its kind in the low four bits and, for a house, shop or
works, its size 0 to 3 in the next two. Size 0 is a lot marked out and not
yet built on. A block is 12 lots across and 8 down; the test world is
3 blocks by 3, so 36 lots by 24.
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
    "house0": """
#......#
........
...##...
..#..#..
........
........
........
#......#""",
    "house1": """
........
........
........
...##...
..####..
..#..#..
..####..
........""",
    "house3": """
.######.
.#.#.##.
.######.
.#.#.##.
.######.
.#.#.##.
.######.
........""",
    "shop0": """
#......#
........
..####..
........
..####..
........
........
#......#""",
    "shop1": """
........
........
........
.######.
.#.#.#..
.#....#.
.######.
........""",
    "shop3": """
########
#.#.#.##
########
#......#
#.##.#.#
#.##.#.#
########
........""",
    "works0": """
#......#
........
....#...
....#...
..###...
........
........
#......#""",
    "works1": """
........
........
........
.....#..
.#####..
.#...#..
.#####..
........""",
    "works3": """
.#...#..
.#...#..
.#.#.#.#
########
#......#
#.##.#.#
#......#
########""",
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
ORDER = ["grass0", "grass1", "trees0", "trees1", "water0", "water1", "power", "park"]
KIND_TILE = {POWER: 6, PARK: 7}
ZONES = ["house0", "house1", "house", "house3", "shop0", "shop1", "shop", "shop3", "works0", "works1", "works", "works3"]
CAP = 48                    # sizes one power station serves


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


def zone_tiles():
    """12 tiles: house, shop, works, each at sizes 0 to 3."""
    return [rows_of(PICS[n]) for n in ZONES]


def world():
    """The starting world: a river, woods, a road in from the east, a power
    station, and a few lots marked out and waiting."""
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
    for x in range(18, WW):                                 # the road in from the east
        w[11][x] = ROAD
    for y in range(9, 15):
        w[y][20] = ROAD
    for x, y in ((19, 9), (21, 9), (19, 10), (21, 10), (19, 12), (21, 12)):
        w[y][x] = HOUSE
    for x, y in ((19, 13), (21, 13)):
        w[y][x] = SHOP
    for x, y in ((27, 10), (28, 10)):
        w[y][x] = WORKS
    w[12][30] = POWER
    return w


def lot_rows(w, wx, wy):
    """The 8 rows of the picture the lot at wx, wy shows."""
    lot = w[wy][wx]
    k, size = lot & 15, lot >> 4
    if k == ROAD:
        m = 0
        for bit, dx, dy in ((N, 0, -1), (E, 1, 0), (S, 0, 1), (W, -1, 0)):
            x, y = wx + dx, wy + dy
            if 0 <= x < WW and 0 <= y < WH and w[y][x] == ROAD:
                m |= bit
        return tiles()[ROAD_BASE + m]
    if k <= WATER:
        return tiles()[k * 2 + ((wx ^ wy) & 1)]
    if k in KIND_TILE:
        return tiles()[KIND_TILE[k]]
    return zone_tiles()[(k - HOUSE) * 4 + size]


def render(w, bx, by, skip=()):
    """The lit dots of block bx, by: {(column, row)}. skip: lots left out."""
    lit = set()
    for cy in range(BH):
        for cx in range(BW):
            if (cx, cy) in skip:
                continue
            for r, b in enumerate(lot_rows(w, bx * BW + cx, by * BH + cy)):
                for i in range(8):
                    if b & (0x80 >> i):
                        lit.add((cx * 8 + i, cy * 8 + r))
    return lit


class Town:
    """The rules, as the cartridge works them: one lot a step, left to right
    and top to bottom, and the sums at the end of each pass, which is a month.

    A house, shop or works lot is looked at one pass in four, by chance.
    With no road beside it, it shrinks a size. With a road, it grows a size if
    the town wants more of its kind, but:
      - past size 1 only if the power stations can serve the town;
      - a house beside a built works stays at size 1.
    The town wants houses while people < 2 x (shops + works) + 4, shops while
    3 x shops < people, and works while 3 x works < people. Each is counted
    in sizes. One power station serves CAP sizes.
    """

    def __init__(self, w):
        self.w = [row[:] for row in w]
        self.x = self.y = 0
        self.rnd = 0xA5
        self.cnt = [0, 0, 0]
        self.cstn = 0
        self.pop = self.shops = self.works = self.stn = 0
        self.want = [0, 0, 0]
        self.powok = 0
        self.month = 0
        self.changed = []                   # (wx, wy) of lots the last step changed

    def get(self, x, y):
        return self.w[y][x] if 0 <= x < WW and 0 <= y < WH else 0

    def random(self):
        c = self.rnd & 1
        self.rnd >>= 1
        if c:
            self.rnd ^= 0xB8
        return self.rnd

    def step(self):
        self.changed = []
        x, y = self.x, self.y
        lot = self.w[y][x]
        k, size = lot & 15, lot >> 4
        if k == POWER:
            self.cstn += 1
        elif HOUSE <= k <= WORKS:
            z = k - HOUSE
            self.cnt[z] += size
            if self.random() & 3 == 0:
                near = [self.get(x, y - 1), self.get(x + 1, y), self.get(x, y + 1), self.get(x - 1, y)]
                road = any(n == ROAD for n in near)
                dirty = any(n >= 0x16 and n & 15 == WORKS for n in near)
                new = size
                if not road:
                    if size:
                        new = size - 1
                elif self.want[z] and size < 3:
                    if size == 0 or (self.powok and not (z == 0 and dirty)):
                        new = size + 1
                if new != size:
                    self.w[y][x] = k | new << 4
                    self.changed.append((x, y))
        self.x += 1
        if self.x == WW:
            self.x = 0
            self.y += 1
            if self.y == WH:
                self.y = 0
                self.end_month()

    def end_month(self):
        self.month = (self.month + 1) & 255
        self.pop, self.shops, self.works = self.cnt
        self.stn = self.cstn
        self.cnt = [0, 0, 0]
        self.cstn = 0
        self.want = [int(self.pop < 2 * (self.shops + self.works) + 4),
                     int(3 * self.shops < self.pop),
                     int(3 * self.works < self.pop)]
        self.powok = int(self.pop + self.shops + self.works < self.stn * CAP)


def main(out):
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, "tiles.inc"), "w") as f:
        f.write("; Written by tools/town.py. 32 tiles of 8 rows, top row first: one page.\nTiles\n")
        for i, rows in enumerate(tiles()):
            f.write("        .byte " + ",".join(f"${b:02X}" for b in rows) + f"   ; {i}\n")
        f.write("; House, shop, works, each at sizes 0 to 3.\nZTiles\n")
        for i, rows in enumerate(zone_tiles()):
            f.write("        .byte " + ",".join(f"${b:02X}" for b in rows) + f"   ; {ZONES[i]}\n")
    with open(os.path.join(out, "world.inc"), "w") as f:
        f.write(f"; Written by tools/town.py. The sample world, {WW} lots by {WH}, a row a line.\nWorld\n")
        for row in world():
            f.write("        .byte " + ",".join(str(k) for k in row) + "\n")
    with open(os.path.join(out, "names.inc"), "w") as f:
        f.write("; Written by tools/town.py. A tool's name is 12 characters, a kind's 10.\nToolName\n")
        for name, _ in TOOLS:
            f.write(f'        .byte "{("> " + name).ljust(12)}"\n')
        f.write("ToolKind .byte " + ",".join(str(k) for _, k in TOOLS) + "\nKindName\n")
        for name in KINDS:
            f.write(f'        .byte "{("ON " + name).ljust(10)}"\n')
        f.write(f"NTOOLS = {len(TOOLS)}\nPOWER_CAP = {CAP}\n")


if __name__ == "__main__":
    main(sys.argv[1])
