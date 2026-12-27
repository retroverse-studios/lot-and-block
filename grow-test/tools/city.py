"""The town itself, every road and building, packed for a phone: what the
codes after the report's hold. tools/report.py is the report. The web page's
site/lot-and-block/city.js, in the reports repo, unpacks it.

    python3 tools/city.py TOWNS.pkl       works out START again from towns [(world), ...]

The page draws the bare land itself from the land's name or number, so only
what stands on it is sent. That is a string of yes or no questions, asked in
an order both sides know: does this block have anything on it? Is this lot
built on? Is it a road? How big is the house? Each question has a chance of
being a yes, kept in a byte, which moves an eighth of the way towards every
answer. An answer that was likely takes much less than a bit (an arithmetic
coder, as in the VP8 film format, with sums an 8-bit processor can do). A
whole town is 50 to 150 bytes.

Which question is asked depends on the lots to the left and above, because
streets go on and houses stand together. Water is never built on, so nothing
is asked there. Woods that were cleared and left bare come back on the page.

A code's letters are A, a full stop, and then bytes as in report.py:

  0      the number picked by chance, and
  1      the year, both as in the report: they say whose town it is
  2      which code this is, from 0 (4 bits), and how many there are (4 bits)
  3      a check on the lots
  4-     the next PART bytes of the packed town, or what is left of them

A link on the page can have the report and the town in one: the report's
letters, a full stop, and the year, the check and the whole packed town.
"""
import sys

from report import GAME, SAFE
from town import (BH, BW, GRASS, HEALTH, HOUSE, LEVEE, NBX, NBY, POWER, ROAD, SERVICES, SHOP, WATER, WH, WORKS, WW)

PART = 90                       # with the four before them, 94 bytes: 126 letters, all the code has room for
PARTS = 14
SERVICE = {k: i for i, k in enumerate(SERVICES)}

# The questions, each with its number: a place in START.
Q_LOT = 0                       # is the lot built on? + 6 x what is to the left + what is above
Q_ROAD = 36                     # is it a road? + 1 with one to the left, + 2 with one above
Q_BLOCK = 40                    # has the block anything on it? + 1 if the block to the left has, + 1 if the one above has
Q_ZONE = 43                     # a house, shop or works?
Q_HOUSE = 44                    # a house? + 0, or 1 to 3 for a house, shop or works beside it
Q_SHOP = 48                     # a shop? and the same
Q_BIG = 52                      # size 2 or 3? + 0 to 2 for the kind
Q_ODD = 55                      # size 1 or 3? + 2 x the kind, + 1 if the answer before was yes
Q_POWER = 61                    # a power station?
Q_LEVEE = 62
Q_PAIR = 63                     # a school or health, not a park or safety?
Q_WHICH = 64                    # the second of the pair? + 1 for the second pair
Q_RANK = 66                     # rank 1 or 2?
Q_TOP = 67                      # rank 2?
NQ = 68
# The chance of a yes at the start, in 256ths. The page has the same numbers,
# and every cartridge that packs a town: they must not change. learn() worked
# them out from 78 played towns; levees and top ranks, which those towns had few
# or none of, were then made likelier.
START = [8, 157, 100, 103, 96, 88, 234, 248, 248, 248, 248, 248, 185, 248, 153, 187, 155, 237,
         186, 248, 159, 160, 135, 248, 181, 248, 152, 143, 135, 248, 87, 248, 45, 133, 151, 186,
         17, 188, 73, 155, 8, 88, 218, 227, 181, 193, 88, 94, 123, 160, 118, 101, 201, 211,
         210, 240, 159, 201, 201, 202, 201, 105, 64, 127, 132, 131, 171, 48]


def side(lot):
    """What a lot is to the lots beside it: 0 bare, 1 a road, 2 to 4 a house, shop or works, 5 anything else."""
    k = lot & 15
    return 0 if k <= WATER else 1 if k == ROAD else k - 2 if k <= WORKS else 5


def plain(lot):
    """The lot without what comes and goes: a flood, or a view."""
    k = lot & 15
    return k if k in (ROAD, POWER, LEVEE) else lot & 0x3F


def questions(w):
    """Every question about a world, in order, and its answer: (number, 0 or 1)."""
    full = [[any(w[by * BH + y][bx * BW + x] & 15 > WATER for y in range(BH) for x in range(BW)) for bx in range(NBX)] for by in range(NBY)]
    for by in range(NBY):
        for bx in range(NBX):
            yield Q_BLOCK + (bx > 0 and full[by][bx - 1]) + (by > 0 and full[by - 1][bx]), int(full[by][bx])
            if not full[by][bx]:
                continue
            for y in range(by * BH, by * BH + BH):
                for x in range(bx * BW, bx * BW + BW):
                    if w[y][x] == WATER:
                        continue
                    left, up = side(w[y][x - 1]) if x else 0, side(w[y - 1][x]) if y else 0
                    k, size = w[y][x] & 15, w[y][x] >> 4 & 3
                    yield Q_LOT + 6 * left + up, int(k > WATER)
                    if k <= WATER:
                        continue
                    yield Q_ROAD + (left == 1) + 2 * (up == 1), int(k == ROAD)
                    if k == ROAD:
                        continue
                    zone = HOUSE <= k <= WORKS
                    yield Q_ZONE, int(zone)
                    if zone:
                        near = left - 1 if 2 <= left <= 4 else up - 1 if 2 <= up <= 4 else 0
                        yield Q_HOUSE + near, int(k == HOUSE)
                        if k != HOUSE:
                            yield Q_SHOP + near, int(k == SHOP)
                        yield Q_BIG + k - HOUSE, size >> 1
                        yield Q_ODD + 2 * (k - HOUSE) + (size >> 1), size & 1
                        continue
                    yield Q_POWER, int(k == POWER)
                    if k == POWER:
                        continue
                    yield Q_LEVEE, int(k == LEVEE)
                    if k == LEVEE:
                        continue
                    s = SERVICE[k]
                    yield Q_PAIR, s >> 1
                    yield Q_WHICH + (s >> 1), s & 1
                    yield Q_RANK, int(size > 0)
                    if size:
                        yield Q_TOP, int(size > 1)


class Coder:
    """Low and the range are a byte each. What has been shifted out of low is
    in `bits`, and a carry out of low goes back through it."""

    def __init__(self):
        self.low, self.range, self.bits = 0, 255, []

    def carry(self):
        if self.low > 255:
            self.low -= 256
            i = len(self.bits) - 1
            while self.bits[i]:
                self.bits[i] = 0
                i -= 1
            self.bits[i] = 1

    def put(self, yes, chance):
        split = 1 + ((self.range - 1) * chance >> 8)
        if yes:
            self.range = split
        else:
            self.low += split
            self.range -= split
            self.carry()
        while self.range < 128:
            self.range <<= 1
            self.bits.append(self.low >> 7)
            self.low = self.low << 1 & 255

    def end(self):
        self.low += 127                 # one more bit is enough: the page reads noughts after the end
        self.carry()
        b = self.bits + [self.low >> 7]
        b += [0] * (-len(b) % 8)
        return [int("".join(map(str, b[i:i + 8])), 2) for i in range(0, len(b), 8)]


def pack(w):
    chance, c = list(START), Coder()
    for q, yes in questions(w):
        c.put(yes, chance[q])
        chance[q] += (256 - chance[q]) >> 3 if yes else -(chance[q] >> 3)
    return c.end()


def check(w):
    """A byte made from every lot built on, in the order they are sent."""
    c = 0
    for by in range(NBY):
        for bx in range(NBX):
            for y in range(by * BH, by * BH + BH):
                for x in range(bx * BW, bx * BW + BW):
                    if w[y][x] & 15 > WATER:
                        c = (c << 1 | c >> 7) & 255 ^ plain(w[y][x])
    return c


def letters(data):
    bits = "".join(f"{v:08b}" for v in data)
    bits += "0" * (-len(bits) % 6)
    return "".join(SAFE[int(bits[i:i + 6], 2)] for i in range(0, len(bits), 6))


def codes(w, chance, year):
    """What each code of the town says after the #."""
    data, year = pack(w), min(255, year)
    parts = [data[i:i + PART] for i in range(0, len(data), PART)]
    if len(parts) > PARTS:
        raise ValueError(f"{len(data)} bytes are more than {PARTS} codes hold")
    return [GAME + "." + letters([chance, year, i << 4 | len(parts), check(w)] + p) for i, p in enumerate(parts)]


def whole(report, w, year):
    """The report's letters and the town's, in one link."""
    return report + "." + letters([min(255, year), check(w)] + pack(w))


def learn(worlds):
    """START from towns: how often each question was answered yes."""
    n = [[1, 1] for _ in range(NQ)]
    for w in worlds:
        for q, yes in questions(w):
            n[q][yes] += 1
    return [max(8, min(248, round(256 * b / (a + b)))) for a, b in n]


if __name__ == "__main__":
    import pickle
    with open(sys.argv[1], "rb") as f:
        worlds = pickle.load(f)
    START[:] = learn(worlds)
    print(START)
    n = sorted(len(pack(w)) for w in worlds)
    print(len(n), "towns, bytes: least", n[0], "middle", n[len(n) // 2], "most", n[-1])
