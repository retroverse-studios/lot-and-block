"""The colour look test's pictures and its sample town, in one place.

    python3 tools/colour.py build/gen     writes tiles.inc, sample.inc and hud.inc
    python3 tools/colour.py --show        prints every picture
    python3 tools/colour.py --board       prints the sample town

Also the model the test compares the cartridge with.

A block of the town is 10 lots by 8. A lot is 16 colour clocks wide, so ten
fill the screen, and 16 TV lines tall. It is drawn with the playfield, whose
blocks are 4 colour clocks wide: a lot is 4 blocks. A building's picture is
3 blocks wide and the fourth is left dark; a road and water use all 4.

The playfield has one colour on a TV line. So the lines take turns: one
line for what is built, the next for the land. A picture is 7 rows of
blocks, and each row is those two lines. Each row has its own two colours:
the built line runs from orange at the top to yellow at the bottom, and the
land's line is green for the top four rows and blue for the bottom three.
So woods and parks are drawn in the top rows and water in the bottom ones.
A road is lit on both lines, so it alone is solid. (Three turns of lines,
one each for built, green and water, were tried first: a picture lit one
line in three was too thin to read.)

A lot's 16 lines: 2 dark, then 14 of picture.

A lot's byte is the grow test's: the kind in the low four bits and, for a
house, shop or works, its size 0 to 3 in the next two.
"""
import os
import sys

W, H = 10, 8
LOTS = W * H
GRASS, TREES, WATER, ROAD, HOUSE, SHOP, WORKS, POWER, PARK, SAFETY, LEVEE, SCHOOL, HEALTH = range(13)
BUILT, LAND = 1, 2                      # the two turns of lines
ALL = BUILT | LAND
ROWS = 7
N, E, S, WEST = 1, 2, 4, 8              # a road's neighbours that are road

# The tools, in the grow test's order, and the lot each makes.
TOOLS = ["ROAD", "HOUSE", "SHOP", "WORKS", "POWER", "PARK", "SAFETY", "SCHOOL", "HEALTH", "LEVEE", "CLEAR", "OFFICE"]
TOOL_KIND = [ROAD, HOUSE, SHOP, WORKS, POWER, PARK, SAFETY, SCHOOL, HEALTH, LEVEE, GRASS, None]

# Pictures: 7 rows of blocks, top first, the left block first.
ZONES = {
    HOUSE: ["... ... ... ... ... .#. ...", "... ... ... ... .#. ### ###", "... ... .#. ### ### #.# #.#",
            ".#. ### ### #.# ### #.# #.#"],
    SHOP:  ["... ... ... ... ... .#. ...", "... ... ... ... ### ### #.#", "... ... ### ### #.# ### #.#",
            "### ### #.# ### #.# ### #.#"],
    WORKS: ["... ... ... ... ... .#. ...", "... ... ... #.. #.. ### ###", "... #.. #.. #.. ### ### ###",
            "#.. #.. #.# #.# ### #.# ###"],
}
ONE = {
    GRASS:  ("... ... ... ... ... ... ...", 0),
    TREES:  (".#. ### .#. ### ... ... ...", LAND),
    WATER:  (".... .... .... .... ##.. ..## ##..", LAND),
    POWER:  ("..# .## .#. ### .#. ##. #..", BUILT),     # a bolt of lightning
    PARK:   ("### ### .#. ### ... ... ...", LAND),      # a round tree on a lawn
    SAFETY: ("#.# ### ### ### ### .#. ...", BUILT),     # a badge
    LEVEE:  ("... ... ... ... #.# ### ###", BUILT),     # a wall
    SCHOOL: ("##. ##. #.. #.. #.. #.. ###", BUILT),     # a flag on a pole
    HEALTH: ("... .#. .#. ### .#. .#. ...", BUILT),     # a cross
}
CLEAR_PIC = "... #.# #.# .#. #.# #.# ..."
OFFICE_PIC = "### #.# ### #.# ### #.# ###"
KIND_BASE = [0, 1, 2, 3, 19, 23, 27, 31, 32, 33, 34, 35, 36]
NTILES = 37
T_CLEAR, T_OFFICE = 37, 38              # two more, for the row of tools only


def nib(row):
    """A row of blocks as a number: bit 0 is the left block."""
    return sum(1 << i for i, ch in enumerate(row) if ch == "#")


def road(mask):
    """A road's seven rows, 4 blocks wide: a bar across the middle row and a
    bar down the second block, each as far as there is road to join."""
    if not mask:
        return [0, 0, 0, 15, 15, 0, 0]      # a road by itself: a piece across
    rows = [0] * ROWS
    for k in range(3):
        if mask & N:
            rows[k] |= 2
    for k in range(5, 7):
        if mask & S:
            rows[k] |= 2
    mid = 2
    if mask & WEST or mask == E:
        mid |= 1
    if mask & E or mask == WEST:
        mid |= 12
    rows[3] = rows[4] = mid     # two rows thick, to match the bar down
    return rows


def tile(t):
    """Eight numbers: seven rows of blocks, and which turns of lines light it."""
    if 3 <= t < 19:
        return road(t - 3) + [ALL]
    for kind in (HOUSE, SHOP, WORKS):
        if KIND_BASE[kind] <= t < KIND_BASE[kind] + 4:
            return [nib(r) for r in ZONES[kind][t - KIND_BASE[kind]].split()] + [BUILT]
    if t == T_CLEAR:
        return [nib(r) for r in CLEAR_PIC.split()] + [BUILT]
    if t == T_OFFICE:
        return [nib(r) for r in OFFICE_PIC.split()] + [BUILT]
    kind = KIND_BASE.index(t)
    return [nib(r) for r in ONE[kind][0].split()] + [ONE[kind][1]]


def tile_of(board, i):
    kind = board[i] & 15
    if kind == ROAD:
        x, y = i % W, i // W
        mask = 0
        if y > 0 and board[i - W] & 15 == ROAD:
            mask |= N
        if x < W - 1 and board[i + 1] & 15 == ROAD:
            mask |= E
        if y < H - 1 and board[i + W] & 15 == ROAD:
            mask |= S
        if x > 0 and board[i - 1] & 15 == ROAD:
            mask |= WEST
        return 3 + mask
    if HOUSE <= kind <= WORKS:
        return KIND_BASE[kind] + (board[i] >> 4 & 3)
    return KIND_BASE[kind]


# Where a lot's 4 blocks are in the six playfield bytes of a line.
# PF0 shows bits 4 to 7, left to right. PF1 shows 7 down to 0. PF2 shows 0 to 7.
COL_REG = [0, 1, 1, 2, 2, 3, 4, 4, 5, 5]
COL_REV = [0, 1, 1, 0, 0, 0, 1, 1, 0, 0]
COL_HIGH = [1, 1, 0, 0, 1, 1, 1, 0, 0, 1]
REV4 = [int("{:04b}".format(n)[::-1], 2) for n in range(16)]


def place(n, col):
    if COL_REV[col]:
        n = REV4[n]
    return n << 4 if COL_HIGH[col] else n


# The lines the display routine reads: 12 strips of 56 bytes, one for each
# turn of lines (2) and playfield byte (6). A strip holds 7 bytes a row of
# lots. Four strips fit a page of 256 with none
# crossing into the next, which the routine's timing needs.
def strip_at(n):
    return (n // 4) * 256 + (n % 4) * 56


def display_list(board):
    """{address in the bank: byte} for every byte of the 18 strips."""
    dl = {strip_at(n) + i: 0 for n in range(12) for i in range(56)}
    for i in range(LOTS):
        col, row = i % W, i // W
        t = tile(tile_of(board, i))
        for f in range(2):
            if t[ROWS] & (1 << f):
                for k in range(ROWS):
                    dl[strip_at(f * 6 + COL_REG[col]) + row * ROWS + k] |= place(t[k], col)
    return dl


def screen(board):
    """128 lines of 40 blocks: ' ', or B (the built line), G (the land's
    line, green rows) or W (the land's line, water rows)."""
    out = []
    for row in range(H):
        out += [" " * 40] * 2
        for k in range(ROWS):
            for f in range(2):
                line = ""
                for col in range(W):
                    t = tile(tile_of(board, row * W + col))
                    lit = t[k] if t[ROWS] & (1 << f) else 0
                    ch = "B" if f == 0 else "G" if k < 4 else "W"
                    line += "".join(ch if lit & (1 << b) else " " for b in range(4))
                out.append(line)
    return out


# ---- the sample town

SAMPLE = """
~  ~  T  h3 h2 K  h3 h1 T  T
~  ~  =  =  =  =  =  =  =  T
~  L  h2 s3 =  h3 S  h2 =  .
~  ~  h1 s1 =  H  h3 h0 =  w3
T  ~  =  =  =  =  =  =  =  w2
.  ~  ~  F  =  s2 s3 w0 =  P
.  T  ~  h2 =  h1 K  h3 =  .
T  T  ~  ~  =  .  .  .  =  .
"""
LETTER = {".": GRASS, "T": TREES, "~": WATER, "=": ROAD, "P": POWER, "K": PARK, "F": SAFETY, "L": LEVEE,
          "S": SCHOOL, "H": HEALTH, "h": HOUSE, "s": SHOP, "w": WORKS}


def sample():
    lots = []
    for word in SAMPLE.split():
        lots.append(LETTER[word[0]] | (int(word[1]) << 4 if len(word) > 1 else 0))
    assert len(lots) == LOTS
    return lots


# ---- the row of tools under the board

SLOTS = 9               # tools shown at once: the chosen one in the middle
FIRST = 2               # the first slot's first block


def tool_tile(tool):
    kind = TOOL_KIND[tool]
    if TOOLS[tool] == "CLEAR":
        return T_CLEAR
    if kind is None:
        return T_OFFICE
    if kind == ROAD:
        return 3 + (E | WEST)
    return KIND_BASE[kind] + (3 if HOUSE <= kind <= WORKS else 0)


def hud_rows(tool):
    """Eight rows of 40 blocks, as strings of # and .: a mark over the
    middle slot, then the seven rows of the tools' pictures."""
    rows = [["."] * 40 for _ in range(1 + ROWS)]
    mid = FIRST + 4 * (SLOTS // 2)
    for b in range(3):
        rows[0][mid + b] = "#"
    for slot in range(SLOTS):
        t = tile(tool_tile((tool + slot - SLOTS // 2) % len(TOOLS)))
        for k in range(ROWS):
            for b in range(4):
                if t[k] & (1 << b):
                    rows[1 + k][FIRST + 4 * slot + b] = "#"
    return ["".join(r) for r in rows]


def pf_bytes(blocks):
    """40 blocks to the six bytes: PF0, PF1, PF2 for the left, then the right."""
    out = []
    for half in (blocks[:20], blocks[20:]):
        out.append(sum(1 << (4 + j) for j in range(4) if half[j] == "#"))
        out.append(sum(1 << (7 - j) for j in range(8) if half[4 + j] == "#"))
        out.append(sum(1 << j for j in range(8) if half[12 + j] == "#"))
    return out


def dotbytes(values):
    return ", ".join("$%02X" % v for v in values)


def write(gen):
    os.makedirs(gen, exist_ok=True)
    with open(os.path.join(gen, "tiles.inc"), "w") as f:
        f.write("; Made by tools/colour.py. Eight bytes a picture: seven rows of blocks, bit 0 the left\n")
        f.write("; block, then which turns of lines light it (1 built, 2 the land's).\nTiles\n")
        for t in range(NTILES):
            f.write("        .byte %s\n" % dotbytes(tile(t)))
        f.write("KindBase .byte %s\n" % ", ".join(str(v) for v in KIND_BASE))
        f.write("ToolKind .byte %s\n" % ", ".join(str(255 if k is None else k) for k in TOOL_KIND))
        f.write("NTOOLS = %d\n" % len(TOOLS))
        f.write("Rev4    .byte %s\n" % dotbytes(REV4))
        f.write("ColReg  .byte %s\n" % ", ".join(str(v) for v in COL_REG))
        f.write("ColRev  .byte %s\n" % dotbytes([0x80 * v for v in COL_REV]))
        f.write("ColHigh .byte %s\n" % dotbytes([0x80 * v for v in COL_HIGH]))
        f.write("ColKeep .byte %s\n" % dotbytes([0x0F if v else 0xF0 for v in COL_HIGH]))
        f.write("FamBit  .byte 1,1,1,1,1,1,1, 2,2,2,2,2,2,2\n")
        f.write("Mod7    .byte 0,1,2,3,4,5,6, 0,1,2,3,4,5,6\n")
    with open(os.path.join(gen, "sample.inc"), "w") as f:
        f.write("; Made by tools/colour.py: the sample town.\nSample\n")
        lots = sample()
        for y in range(H):
            f.write("        .byte %s\n" % dotbytes(lots[y * W:(y + 1) * W]))
    with open(os.path.join(gen, "hud.inc"), "w") as f:
        f.write("; Made by tools/colour.py: the row of tools, for each chosen tool. Eight rows each:\n")
        f.write("; the mark, then the pictures. Six bytes a row, one in each table.\n")
        data = [pf_bytes(r) for tool in range(len(TOOLS)) for r in hud_rows(tool)]
        for i, name in enumerate("ABCDEF"):
            f.write("Hud%s\n" % name)
            for tool in range(len(TOOLS)):
                f.write("        .byte %s\n" % dotbytes([d[i] for d in data[tool * 8:tool * 8 + 8]]))


def show_board():
    for line in screen(sample()):
        print(line.rstrip())
    for r in hud_rows(0):
        print(r.replace(".", " "))


def show():
    for t in range(NTILES + 2):
        g = tile(t)
        print("picture %d, lines %d" % (t, g[ROWS]))
        for r in range(ROWS):
            print("   " + "".join("#" if g[r] & (1 << b) else "." for b in range(4)))


if __name__ == "__main__":
    if "--show" in sys.argv:
        show()
    elif "--board" in sys.argv:
        show_board()
    else:
        write(sys.argv[1])
