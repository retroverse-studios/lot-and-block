"""The grow test's pictures, its starting world and its rules, in one place.

    python3 tools/town.py build/gen      writes tiles.inc, world.inc, names.inc

Also the model the test compares the cartridge with: lot_rows() says which
picture a lot shows, render() draws a whole block as a set of lit dots, and
Town works the town out a lot at a time exactly as the cartridge does.

A lot is one byte: its kind in the low four bits and, for a house, shop or
works, its size 0 to 3 in the next two. Size 0 is a lot marked out and not
yet built on. A block is 12 lots across and 8 down; the world is 8 blocks
by 8, so 96 lots by 64: one dot a lot fills the picture, which is the
survey map.
"""
import math, os, random, sys

BW, BH = 12, 8              # lots in a block
NBX, NBY = 8, 8             # blocks in the world
START_BX, START_BY = 4, 3   # the block shown first
WW, WH = BW * NBX, BH * NBY

GRASS, TREES, WATER, ROAD, HOUSE, SHOP, WORKS, POWER, PARK, FIRE, LEVEE, SCHOOL, HEALTH = range(13)
KINDS = ["GRASS", "TREES", "WATER", "ROAD", "HOUSE", "SHOP", "WORKS", "POWER", "PARK", "SAFETY", "LEVEE", "SCHOOL", "HEALTH"]
# The three services. Each serves the block it stands in, and has a rank, 0
# to 2, where a building has its size: the player builds rank 0, and the
# town promotes one in four to rank 1 and one in sixteen to rank 2. Rank 1
# also serves the blocks touching its own, rank 2 two blocks each way.
SERVICES = [PARK, FIRE, SCHOOL, HEALTH]
S_PARK, S_FIRE, S_SCHOOL, S_HEALTH = range(4)
SVC_NAMES = ["PARK", "SPORTS GND", "ARENA", "WATCH HSE", "STATION", "HEADQTRS", "SCHOOL", "COLLEGE", "UNIVERSITY", "DOCTOR", "CLINIC", "HOSPITAL"]
SICK_LUCK = 5               # a house is sick when it is looked at with this luck: one look in eight
SVC_KEEP = [1, 4, 2, 4]        # what each costs to keep a year, in KEEP_PARKs
# What the town does about a service's ranks, decided once a year: nothing,
# or change one building from a rank to another. Chance picks which.
SUBJ_MON = 10               # the month whose pass counts the people each service serves, for the report card
P_FROM = [None, 0, 1, 2, 1]
P_TO = [None, 1, 2, 1, 0]
VIEW = 0x80                 # this bit of a house: water, woods or a park is beside it, and it pays double tax
FLOODED = 0x40              # this bit of a house, shop or works: it is under water
FLOOD_WARN, FLOOD_MON, FLOOD_END = 4, 5, 9      # the months of a flood year: the warning, the flood, the water gone
NEWS_RISING = 65            # the news: 0 the year's, 1 to 64 a fire's block, then these
FLOOD_NEWS = ["WATER RISING", "FLOOD!      ", "BIG FLOOD!  ", "FINAL:      ", "SICKNESS    ", "BOOM YEAR   ", "TOWN FAIR   ", "STATE GRANT ",
              "NO MONEY    ", "NOT ON WATER", "CLEAR FIRST ", "NOTHING HERE", "ALREADY HERE", "HOLD RESET  "]     # why a press did nothing: from NEWS_NO
LUCK_BOOM, LUCK_FAIR, LUCK_GRANT = 1, 2, 3     # the year's windfall, and the news is NEWS_SICK + it
GRANT = 500
NEWS_SICK = NEWS_RISING + 4
NEWS_FINAL = NEWS_RISING + 3
NEWS_NO = NEWS_RISING + 8
NO_MONEY, NO_WATER, NO_FULL, NO_BARE, NO_SAME, NO_RESET = range(NEWS_NO, NEWS_NO + 6)
# The focus, chosen on the title screen: what the final grade, given a
# month into the goal's year, is for.
FOCUS = ["MONEY", "LEARNING", "LEISURE", "ALL ROUND"]
F_MONEY, F_LEARNING, F_LEISURE, F_ALL = range(4)
FINAL_FUNDS = [8000, 6000, 4000, 2000]      # MONEY: the funds for an A, B, C and D
# In a game of 10 years a player who built nothing would still hold most of the
# money they started with. There the grade is for what the last year made: its
# tax less its upkeep.
FINAL_MADE = [400, 300, 200, 100]
# A tool: its name, the kind of lot it makes, and what it costs. The last two
# four make nothing: two change the rate of tax, one shows the report card
# and one the survey map.
TOOLS = [("ROAD", ROAD, 10), ("HOUSE", HOUSE, 10), ("SHOP", SHOP, 40), ("WORKS", WORKS, 50),
         ("POWER", POWER, 500), ("PARK", PARK, 50), ("SAFETY", FIRE, 200), ("SCHOOL", SCHOOL, 100), ("HEALTH", HEALTH, 150), ("LEVEE", LEVEE, 30), ("CLEAR", GRASS, 5),
         ("OFFICE", None, 0)]
T_OFFICE = 11                # opens the town office: the tax, the report card and the survey map
OFFICE = ["TOWN OFFICE             ", "    TAX RATE       %    ", "    REPORT CARD         ",
          "    SURVEY MAP          ", "    PACE                ", "    NEW TOWN    NO      ", "    BACK TO TOWN        "]
OFFICE_ROWS = (0, 8, 16, 24, 32, 40, 48, 56)       # where its lines are on the screen, the focus's last
O_MAP, O_PACE, O_NEW = 3, 4, 5                            # the lines with a word that left and right change
SHOWS = ["PLAIN", "PARKS", "SAFETY", "SCHOOL", "HEALTH"]    # what the survey map shows: plain, or the blocks a service serves
PACES = [("SLOW", 240), ("NORMAL", 120), ("FAST", 60)]      # the pace: the fewest frames a month takes
MAX_SUM = 9999              # a year's tax, and its upkeep, are counted no higher
START_FUNDS = 2000
# The levels: a name, the money the town starts with, and whether the
# starter town is laid out. The title screen chooses one; NORMAL is first.
LEVELS = [("EASY", 3000, True), ("NORMAL", START_FUNDS, False), ("HARD", 1500, False)]
MAX_FUNDS = 9999
START_RATE = 5              # the rate of tax, 0 to 9
TAX_PER = 1                 # a year's tax: this x the rate, for every size of every building
LEAVE_RATE = 8              # at this rate of tax or more, people sometimes leave
DENSE_RATE = 6              # at this rate of tax or more, nothing grows to the largest size,
HIGH_SLOW = 2               # and growing takes this much more luck: what a high rate costs a young town
KEEP_ROAD, KEEP_STATION, KEEP_PARK = 4, 64, 5       # what each costs to keep, a year
KEEP_FIRE = 20              # a fire house, and a school: counted in parks (SVC_KEEP)
KEEP_SCHOOL = 10
CRIME_R = 0xA3              # a shop is robbed when chance gives this, in a town of CRIME_POP people or more
CRIME_POP = 80
FIRE_R2 = 0x2B              # and a works on this too: twice as often
FIRE_R = 0x5D               # a building catches fire when chance gives this: one visit in 255
# How long the game is, chosen on the title screen: the goal's year, the
# people to have by the end of it, the years to a bar of the charts, and the
# years whose start a picture of the town is kept of, with a third at the end.
TERMS = [(10, 80, 1, (3, 6)), (25, 200, 1, (5, 15)), (50, 500, 2, (10, 30)), (99, 1000, 4, (20, 60))]
TERM_25 = 1                 # the one it starts with
GOAL_YEAR = TERMS[TERM_25][0]
BARS = 25                   # the most bars a chart has
RANKS = [(200, "CITY"), (40, "TOWN"), (10, "VILLAGE"), (0, "CAMP")]     # a town's rank, by its people
RANK_COLOURS = {"CAMP": 0x28, "VILLAGE": 0xFE, "TOWN": 0xCA, "CITY": 0x6C}      # and the colour its picture has:
DEBT_COLOUR = 0x48                                                              # brown, yellow, green, violet, and red in debt


def town_colour(pop, debt=0):
    return DEBT_COLOUR if debt else RANK_COLOURS[next(name for least, name in RANKS if pop >= least)]


GRADES = "ABCDF"            # a year's grade: A, and one lower for each thing wrong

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
    "fire": """
...##...
..####..
.######.
.#.##.#.
.######.
.##..##.
.##..##.
########""",
    "sports": """
........
.######.
#......#
#..##..#
#..##..#
#......#
.######.
........""",
    "arena": """
.######.
##....##
#.####.#
#.#..#.#
#.#..#.#
#.####.#
##....##
.######.""",
    "station": """
###.....
#.#.....
########
#.#..#.#
########
#.##.##.
#.##.##.
########""",
    "hospital": """
.######.
##.##.##
##.##.##
#......#
#......#
##.##.##
##.##.##
.######.""",
    "hq": """
#.#..#.#
########
#.#..#.#
########
#.#..#.#
########
#.####.#
#.####.#""",
    "doctor": """
........
...##...
...##...
.######.
.######.
...##...
...##...
........""",
    "clinic": """
..####..
.#.##.#.
.#....#.
.##..##.
########
#.#..#.#
#.#..#.#
########""",
    "school": """
...#....
..###...
.#####..
#######.
.#.#.#..
.#####..
.#.#.#..
.#####..""",
    "college": """
....#...
...###..
########
#.#..#.#
########
#.#..#.#
#.#..#.#
########""",
    "university": """
...##...
..####..
########
.#.##.#.
.#.##.#.
.#.##.#.
########
########""",
    "levee": """
........
........
..####..
.######.
########
########
#.#.#.#.
.#.#.#.#""",
    "flood": """
...##...
..####..
.######.
........
.##..##.
#..##..#
.##..##.
#..##..#""",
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
ORDER = ["grass0", "grass1", "trees0", "trees1", "water0", "water1", "power", "levee", "flood"]
KIND_TILE = {POWER: 6, LEVEE: 7}
FLOOD_TILE = 8
ZONES = ["house0", "house1", "house", "house3", "shop0", "shop1", "shop", "shop3", "works0", "works1", "works", "works3",
         "park", "sports", "arena", "fire", "station", "hq", "school", "college", "university", "doctor", "clinic", "hospital"]
SVC_TILE = 12               # the services' pictures follow the zones': service x 3 + rank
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
    """House, shop, works, each at sizes 0 to 3, then the four services, each at ranks 0 to 2."""
    return [rows_of(PICS[n]) for n in ZONES]


# The lands. The cartridge keeps no map: it draws each land from a number,
# woods first, then lakes, then rivers, and this is the same sum. A land is
# its name, the number, how many clumps of woods and how many lakes, what
# to add to a lake's size (0 to 2), and its rivers: bit 0 one down the west,
# 1 down the east, 2 across the north, 3 across the south, and bit 4 makes
# them three lots wide, not two. The last land is RANDOM: the number comes
# from how long the title screen was up, and the rest from the number.
# Nothing is ever drawn on the block the game starts in.
LANDS = [("RIVER BEND", 0x2600, 50, 1, 2, 0b00001),
         ("LAKELAND", 0x1977, 40, 5, 2, 0b00000),
         ("FOREST", 0x6507, 150, 1, 0, 0b01000),
         ("CROSSING", 0x0C0D, 45, 0, 0, 0b10110),
         ("PLAINS", 0x4B1D, 12, 0, 0, 0b00000),
         ("RANDOM", 0, 0, 0, 0, 0)]
L_RANDOM = len(LANDS) - 1
CLUMP = 12                  # trees in a clump of woods
BANDS = [(24, 42), (64, 86), (4, 19), (38, 56)]     # where each river may run: its first lot's least and most
HOME = (46, 61, 22, 33)     # no lake comes within this: columns, then rows
CIRC = {r: [int(math.sqrt(r * r - d * d) + 0.5) for d in range(r + 1)] for r in range(3, 9)}   # half a lake's width, by row from its middle


class Rng:
    """The cartridge's chance for lands: a 16-bit shift register."""

    def __init__(self, seed):
        self.s = seed or 1

    def step(self):
        c = self.s & 1
        self.s >>= 1
        if c:
            self.s ^= 0xB400

    def byte(self):
        for _ in range(8):
            self.step()
        return self.s & 255

    def two(self):
        self.step()
        self.step()
        return self.s & 3


SNAP_YEARS = TERMS[TERM_25][3]
FIN_FIRE = "   FIRE: BACK TO TOWN   "
# The final grade's screens: the rows and lines of each. The years go in after.
FIN_SLIDES = [[(8, "        YEAR            "), (24, f"{'YOUR FINAL GRADE':^24}"), (48, "    FOCUS:              "),
               (64, " " * 24), (72, FIN_FIRE)]] + [
              [(64, "  THE TOWN IN YEAR      "), (72, FIN_FIRE)]] * 3


# What a bankrupt town comes to: rows and lines. The year goes in after its word.
END_LINES = [(16, "        YEAR            "), (32, f"{'BANKRUPT':^24}"), (64, " TWO YEAR ENDS IN DEBT  "), (72, "< MORE >  FIRE: NEW TOWN")]


def end_text(year):
    out = dict(END_LINES)
    out[16] = f"{'YEAR ' + str(year):>{13 + len(str(year))}}".ljust(24)
    return out


def final_text(slide, grade, focus, term=TERM_25):
    """The text of the final grade's screen `slide`, row -> 24 characters."""
    out = dict(FIN_SLIDES[slide])
    goal, _, _, snaps = TERMS[term]
    if slide:
        out[64] = out[64][:19] + f"{(snaps + (goal,))[slide - 1]:<5}"
    if slide == 0:
        out[8] = out[8][:13] + f"{goal:<11}"
        out[32] = f"{'':11}{GRADES[grade]}{'':12}"
        out[48] = out[48][:12] + f"{FOCUS[focus]:<12}"
    return out


# The charts of the years: three pages, a column of 2 dots a year, 3 dots
# apart, from the first year's end to the goal's. In a game of 50 or 99 years
# a column is two years or four, and in one of 10 it is 6 dots, 7 apart. Text
# is a row and 24 characters. Every bar stands on a row, its base, and is so
# many rows high.
CHART_X = 20
PLOT_BASE, PLOT_ROWS = 46, 40
YEAR_LINES = ["     1      5        10 ", "     1  5  10  15  20 25", "     2  10 20  30  40 50", "     4  20 40  60  80 99"]
GOAL_LINES = [f"PEOPLE     GOAL AT {n:4d} " for _, n, _, _ in TERMS]
YEAR_LINE, GOAL_LINE = YEAR_LINES[TERM_25], GOAL_LINES[TERM_25]
CHART_HINT = "< MORE >      FIRE: BACK"
CHART_TEXT = [
    [(0, GOAL_LINE), (49, YEAR_LINE), (56, f"{'FIRES':24}"), (64, f"{'FLOOD':24}"), (72, CHART_HINT)],
    [(0, "MONEY AT EACH YEAR END  "), (49, YEAR_LINE), (56, f"{'LOSS':24}"), (64, f"{'LUCK':24}"), (72, CHART_HINT)],
    [(0, "GRADES   TALL: A  LOW: F")] + [(13 + 11 * i, f"{name:24}") for i, name in enumerate(("MONEY", "SAFE", "HLTH", "LEARN", "FUN"))]
    + [(64, YEAR_LINE), (72, CHART_HINT)],
    [(64, "POINT YOUR PHONE AT THIS"), (72, CHART_HINT)]]       # and the town as a QR code (send.py)
# What a plot counts to at its top, and what is written there. The plot takes
# the smallest that holds every year, and the people's the goal as well.
PEOPLE_TOPS = [(200, "  200 "), (400, "  400 "), (1000, " 1000 "), (2000, " 2000 "), (4000, " 4000 "), (10000, "10000 ")]
MONEY_TOPS = [(1000, "$1000 "), (2000, "$2000 "), (4000, "$4000 "), (10000, " $10K ")]
GRADE_BASES = [17, 28, 39, 50, 61]
GRADE_ROWS = [8, 6, 4, 2, 1]        # a bar's height for an A, B, C, D and F


def chart_text(page, term=TERM_25):
    """A page's lines of text: (row, 24 characters)."""
    return [(row, {YEAR_LINE: YEAR_LINES[term], GOAL_LINE: GOAL_LINES[term]}.get(line, line)) for row, line in CHART_TEXT[page]]


def bar_year(i, term, last=None):
    """The year bar i stands for. last: the year a town went bankrupt in, which its last bar is."""
    goal, _, step, _ = TERMS[term]
    return min(step * (i + 1), goal, last or goal)


def chart_top(page, hist, term=TERM_25):
    """What the plot of a page counts to, and how it is written."""
    tops = MONEY_TOPS if page else PEOPLE_TOPS
    most = max([y["funds" if page else "pop"] for y in hist] + [0 if page else TERMS[term][1]])
    return next((t for t in tops if most <= t[0]), tops[-1])


def chart_dots(page, hist, term=TERM_25):
    """The bars and the lines of a page, without its text. A bar turns over
    the dots of a line it crosses."""
    lit = set()

    def bar(i, base, high):
        x, wide = (CHART_X + 7 * i, 6) if term == 0 else (CHART_X + 3 * i, 2)
        return {(x + dx, base - dy) for dx in range(wide) for dy in range(high)}

    if page == 2:
        for i, y in enumerate(hist):
            for base, g in zip(GRADE_BASES, [y["grade"]] + [y["subj"][s] for s in (S_FIRE, S_HEALTH, S_SCHOOL, S_PARK)]):
                lit |= bar(i, base, 0 if g is None else GRADE_ROWS[g])
        return lit
    top = chart_top(page, hist, term)[0]
    dot = top // PLOT_ROWS
    lit |= {(x, PLOT_BASE + 1) for x in range(CHART_X, WW)}
    if page == 0:
        lit |= {(x, PLOT_BASE + 1 - max(1, TERMS[term][1] // dot)) for x in range(CHART_X + 1, WW, 2)}
    for i, y in enumerate(hist):
        lit ^= bar(i, PLOT_BASE, min(PLOT_ROWS, -(-y["funds" if page else "pop"] // dot)))
        if page:
            lit |= bar(i, 60, 5 * y["loss"]) | bar(i, 68, 5 * (y["luck"] > 0))
        else:
            lit |= bar(i, 60, min(5, y["fires"])) | bar(i, 68, (0, 2, 5)[y["flood"]])
    return lit


def snap_dots(bank):
    """The dots of a kept picture of the town: a RAM bank's first 768 bytes, 64 x the column strip + the row."""
    return {(s * 8 + b, y) for s in range(12) for y in range(WH) for b in range(8) if bank[s * 64 + y] & (0x80 >> b)}


def number_seed(n):
    """The number a land numbered n, 0 to 255, is drawn from: n, and n turned over above it."""
    return (n ^ 0xFF) << 8 | n


def land_name(land, n=0):
    """A land's name in the town office."""
    return LANDS[land][0] if land < L_RANDOM else f"LAND NO. {n:03d}"


def land_params(land, seed=None):
    """-> the chance, clumps, lakes, size, rivers of a land."""
    name, number, clumps, lakes, size, rivers = LANDS[land]
    rng = Rng(number if seed is None else seed)
    if land == L_RANDOM:
        clumps = rng.byte() & 127
        lakes = (rng.byte() & 3) + (rng.byte() & 1)
        size = rng.byte() & 1
        rivers = rng.byte() & 31
    return rng, clumps, lakes, size, rivers


def world(land=0, seed=None):
    """A land: woods, lakes and rivers, and nothing built."""
    rng, clumps, lakes, size, rivers = land_params(land, seed)
    w = [[GRASS] * WW for _ in range(WH)]

    def put(x, y, kind):
        if 0 <= x < WW and 0 <= y < WH:
            w[y][x] = kind

    for _ in range(clumps):                                 # woods: each clump a short walk
        while True:
            x = rng.byte() & 127
            if x < WW:
                break
        y = rng.byte() & 63
        for _ in range(CLUMP):
            put(x, y, TREES)
            d = rng.two()
            x, y = ((x, y - 1), (x + 1, y), (x, y + 1), (x - 1, y))[d]
            x, y = x & 255, y & 255
    while lakes:                                            # lakes: a row at a time
        cx = 8 + (rng.byte() & 63) + (rng.byte() & 15)
        cy = 8 + (rng.byte() & 31) + (rng.byte() & 15)
        r = 3 + (rng.byte() & 3) + size
        if cx + r + 1 >= HOME[0] and cx - r - 1 <= HOME[1] and cy + r >= HOME[2] and cy - r <= HOME[3]:
            continue                                        # too near the start: another
        for dy in range(-r, r + 1):
            hw = CIRC[r][abs(dy)] + (rng.two() & 1)
            for x in range(cx - hw, cx + hw + 1):
                put(x, cy + dy, WATER)
        lakes -= 1
    wide = 2 + (rivers >> 4 & 1)
    for bit in range(4):                                    # rivers: each wanders in its band
        if not rivers >> bit & 1:
            continue
        lo, hi = BANDS[bit]
        p = lo + (rng.byte() & 15)
        for t in range(WH if bit < 2 else WW):
            for k in range(wide):
                put(*((p + k, t) if bit < 2 else (t, p + k)), WATER)
            d = rng.two()
            p = max(lo, min(hi, p + (-1 if d == 0 else 1 if d == 1 else 0)))
    return w


def starter():
    """The lots of the starter town, laid over the world on the easy
    level: [(wx, wy, lot)]. A road across the block
    shown first, a power station, and ten lots marked out."""
    lots = [(x, 27, ROAD) for x in range(48, 60)] + [(52, y, ROAD) for y in range(25, 31) if y != 27]
    lots += [(x, y, HOUSE) for x, y in ((51, 25), (53, 25), (51, 26), (53, 26), (51, 28), (53, 28))]
    lots += [(x, y, SHOP) for x, y in ((51, 29), (53, 29))]
    lots += [(x, y, WORKS) for x, y in ((56, 26), (57, 26))]
    lots.append((58, 28, POWER))
    assert all(world()[y][x] != WATER for x, y, _ in lots), "the starter town is in the water"
    return lots


def starter_world():
    w = world()
    for x, y, lot in starter():
        w[y][x] = lot
    return w


def lot_rows(w, wx, wy):
    """The 8 rows of the picture the lot at wx, wy shows."""
    lot = w[wy][wx]
    k, size = lot & 15, lot >> 4 & 3
    if lot & FLOODED:
        return tiles()[FLOOD_TILE]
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
    if k in SERVICES:
        return zone_tiles()[SVC_TILE + SERVICES.index(k) * 3 + size]
    return zone_tiles()[(k - HOUSE) * 4 + size]


MAP_LIT = (ROAD, HOUSE, SHOP, WORKS, POWER, PARK, FIRE, LEVEE, SCHOOL, HEALTH)


def map_dots(w):
    """The survey map: a dot a lot. Roads and everything built are lit,
    water is every other dot, land is dark."""
    return {(x, y) for y in range(WH) for x in range(WW)
            if w[y][x] & 15 in MAP_LIT or (w[y][x] == WATER and (x ^ y) & 1)}


def reach_dots(cover):
    """The dots of the blocks a service serves: the survey map turns them
    over, so a served block is lit and what is built in it is dark. `cover`
    is the service's row of Town.cover."""
    return {d for by in range(NBY) for bx in range(NBX) if cover[by] >> bx & 1 for d in block_dots(bx, by)}


def block_dots(bx, by):
    """The dots of block bx, by on the survey map."""
    return {(bx * BW + x, by * BH + y) for y in range(BH) for x in range(BW)}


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
      - a house beside a built works stays at size 1;
      - a house grows past size 2 only in a block a school serves;
      - a house in a block a park serves grows whatever the tax, and its
        people never leave because of tax;
      - one visit in 255, a building catches fire and burns down to a bare
        marked lot, unless a fire house serves its block. A service counts
        from the month after the rules next pass its row of blocks;
      - a service's ranks: of every 4 of a kind one is rank 1 or more, and
        of every 16 one is rank 2. In months 2, 3 and 4 of each year the
        town looks at one kind's counts and decides on one change, and
        chance (one visit in four) picks the building;
      - at each year's end chance says whether the next year has a flood:
        one year in four, and one flood in four is a big one. In its sixth
        month a building with water beside it (or, in a big flood, two lots
        off in a straight line) goes under water, unless a levee is beside
        it. Under water it counts for nothing. Four months on the water is
        gone and the building is one size smaller;
      - the higher the tax, the less often: always at a rate of 3 or less,
        three times in four at 5.
    At a rate of 8 or 9 a building sometimes shrinks instead: people leave.
    At a rate of 6 or more nothing grows to the largest size, and growing is
    rarer still: three times in eight at 6, once in four at 7.
    The town wants houses while people < 2 x (shops + works) + 4, shops while
    3 x shops < people, and works while 3 x works < people. Each is counted
    in sizes. One power station serves CAP sizes.

    Every twelfth month is the year's end. Tax comes in: the rate for
    every size of every building. Upkeep goes out: each road lot, station and
    park. If the town cannot pay, its funds are 0 and it is in debt. In debt
    at two year ends running, it is bankrupt, and the rules stop.

    Each year's end gives a grade. It starts at A and is one lower for each
    of: the year lost money, the town could not pay, the power stations
    cannot serve the town, and the people are no more than a year before
    while some house lot is below the largest size.
    A bankrupt town gets F.
    """

    def __init__(self, w, funds=START_FUNDS, focus=F_MONEY, term=TERM_25):
        self.focus = focus
        self.term = term                    # how long the game is, of TERMS: the goal's year, its people, and the years to a bar
        self.goal_year, self.goal, self.span, self.snaps = TERMS[term]
        self.final = None                   # the final grade, 0 (A) to 4 (F), once given
        self.w = [row[:] for row in w]
        self.x = self.y = 0
        self.rnd = 0xA5
        self.cnt = [0, 0, 0]
        self.cstn = self.croad = self.cpark = self.croom = self.cval = 0
        self.pop = self.shops = self.works = self.stn = 0
        self.want = [0, 0, 0]
        self.powok = 0
        self.mon = self.year = 0
        self.funds = funds
        self.rate = START_RATE
        self.debt = 0
        self.net = 0                        # the last year's tax less upkeep
        self.tax = self.keep = 0            # and each of the two
        self.grade = None                   # and its grade, 0 (A) to 4 (F)
        self.then = (0, 0, 0)               # people, shops and works at the last year's end
        self.won = 0                        # the year the town met its goal, or 0
        self.land = 0               # the land, of LANDS, and its number if it is the last: the office names it
        self.lnum = 0
        self.sure = 0               # the office's NEW TOWN line: 1 is YES
        self.show = 0               # what the survey map shows, of SHOWS
        self.pace = 1               # the pace, of PACES. It changes no rule: only how long the cartridge waits between months
        self.cover = [[0] * NBY for _ in SERVICES]  # blocks each service serves: a byte a row of blocks, bit bx
        self.cnext = [[0] * NBY for _ in SERVICES]  # and those seen this pass
        self.scnt = [[0, 0, 0] for _ in SERVICES]   # this pass's count of each service at each rank
        self.pend = [0, 0, 0, 0]                       # the change waiting for each service: an index of P_FROM
        self.srv = [0, 0, 0, 0]                     # people in blocks each service serves, counted in month SUBJ_MON
        self.subj = [None, None, None, None]             # and the grade that gives each: leisure, safety, learning
        self.lucks = []
        self.luck = 0                       # this year's windfall
        self.sick = []                      # (wx, wy, months) of every house made smaller by sickness
        self.rob, self.robs = 0, []         # the sizes of shops robbed this year, and (wx, wy, months) of every robbery
        self.fires = []                     # (wx, wy, months) of every fire, in order
        self.fld = 0                        # this year's flood: 0 none, 1 a flood, 2 a big one
        self.floods = []                    # (wx, wy, months, fld) of every building flooded
        self.changed = []                   # (wx, wy) of lots the last step changed
        self.hist = []                      # a bar a line, to the goal's year: what the charts show
        self.fires0 = 0                     # the fires before this year
        self.this = (0, 0)                  # the flood and the windfall since the last bar,
        self.owed = [0, 0]                  # and whether a year since lost money, or was in debt

    @property
    def bankrupt(self):
        return self.debt >= 2

    @property
    def months(self):
        return self.year * 12 + self.mon

    def card(self):
        """The ten lines of the report card."""
        rank = next(name for least, name in RANKS if self.pop >= least)
        now = (self.pop, self.shops, self.works)
        word = ["UP" if a > b else "DOWN" if a < b else "SAME" for a, b in zip(now, self.then)]
        warn = "BANKRUPT" if self.bankrupt else "IN DEBT" if self.debt else "" if self.powok else "NEEDS POWER"
        grade = "-" if self.grade is None else GRADES[self.grade]
        what = "CITY" if self.term == TERM_25 else f"{self.goal:4d}"
        goal = (f"{what} IN YR{self.won:02d}" if self.won else
                f"{what} BY YR{self.goal_year:02d}" if self.year < self.goal_year else f"MISSED  YR{self.goal_year:02d}")
        return [f"REPORT CARD  >   YEAR {self.year:02d}",
                f"{rank:<12}{goal}",
                f"PEOPLE        {self.pop:04d}{word[0]:>6}",
                f"SHOPS         {self.shops:04d}{word[1]:>6}",
                f"WORKS         {self.works:04d}{word[2]:>6}",
                f"LAST YEAR TAX      +{self.tax:04d}",
                f"LAST YEAR UPKEEP   -{self.keep:04d}",
                "SAF {} HLT {} LRN {} FUN {} ".format(*("-" if g is None else GRADES[g] for g in (self.subj[S_FIRE], self.subj[S_HEALTH], self.subj[S_SCHOOL], self.subj[S_PARK]))),
                f"FUNDS              ${self.funds:04d}",
                f"MONEY {grade}{warn:>17}"]

    def get(self, x, y):
        return self.w[y][x] if 0 <= x < WW and 0 <= y < WH else 0

    def random(self):
        c = self.rnd & 1
        self.rnd >>= 1
        if c:
            self.rnd ^= 0xB8
        return self.rnd

    def use(self, tool, x, y):
        """The player uses tool number `tool` on the lot at x, y. -> done?"""
        name, kind, cost = TOOLS[tool]
        if kind is None or self.bankrupt or self.refused(tool, x, y):
            return False
        self.funds -= cost
        self.w[y][x] = kind
        return True

    def refused(self, tool, x, y):
        """Why that tool does nothing on that lot, as the news' number, or 0. A
        lot is built on when it is grass, woods or a marked lot nothing stands
        on yet. Anything else has to be cleared first, so that one push of the
        button never takes a building away unless the tool is CLEAR."""
        name, kind, cost = TOOLS[tool]
        lot = self.w[y][x]
        k = lot & 15
        if k == WATER:
            return NO_WATER
        if kind == GRASS:
            if k == GRASS:
                return NO_BARE
        elif k == kind:
            return NO_SAME
        elif not (k in (GRASS, TREES) or HOUSE <= k <= WORKS and not lot & 0x70):
            return NO_FULL
        return NO_MONEY if self.funds < cost else 0

    def retax(self, by):
        """The town office moves the rate of tax by +1 or -1. -> done?"""
        if self.bankrupt or not 0 <= self.rate + by <= 9:
            return False
        self.rate += by
        return True

    def office(self, line):
        """The town office's lines, with the mark on item `line`. The last
        is the focus, and the final grade once it is given."""
        out = OFFICE[:]
        out[0] = out[0][:12] + f"{land_name(self.land, self.lnum):<12}"
        out[1] = out[1][:18] + f"{self.rate}%" + out[1][20:]
        out[O_MAP] = out[O_MAP][:16] + f"{SHOWS[self.show]:<6}  "
        out[O_PACE] = out[O_PACE][:16] + f"{PACES[self.pace][0]:<6}  "
        out[O_NEW] = out[O_NEW][:16] + ("YES     " if self.sure else "NO      ")
        out[1 + line] = "  > " + out[1 + line][4:]
        out.append(f"{FOCUS[self.focus]:<12}" + (f"    BY YR {self.goal_year:02d}" if self.final is None else f"     FINAL {GRADES[self.final]}"))
        return out

    def final_grade(self):
        """The final grade, by the focus. A subject with no grade counts as F."""
        subj = [4 if g is None else g for g in self.subj]
        if self.focus == F_MONEY and self.term == 0:
            made = -1 if self.debt else self.tax - self.keep
            return next((i for i, least in enumerate(FINAL_MADE) if made >= least), 4)
        if self.focus == F_MONEY:
            return next((i for i, least in enumerate(FINAL_FUNDS) if self.funds >= least), 4)
        if self.focus == F_ALL:
            return max(subj + [4 if self.grade is None else self.grade])
        if self.debt:
            return 4
        return subj[S_SCHOOL if self.focus == F_LEARNING else S_PARK]

    def step(self):
        self.changed = []
        x, y = self.x, self.y
        if y == WH:                     # past the last lot: the month's sums are a step of their own
            self.y = 0
            self.end_month()
            return
        lot = self.w[y][x]
        k, size = lot & 15, lot >> 4 & 3
        view = lot & VIEW
        if lot & FLOODED:
            if not (self.fld and FLOOD_MON <= self.mon < FLOOD_END):    # the water has gone
                self.w[y][x] = k | max(0, size - 1) << 4 | view
                self.changed.append((x, y))
        elif k == POWER:
            self.cstn = min(255, self.cstn + 1)
        elif k in SERVICES:
            s, rank = SERVICES.index(k), size
            self.cpark = min(255, self.cpark + SVC_KEEP[s])
            self.scnt[s][rank] = min(255, self.scnt[s][rank] + 1)
            p = self.pend[s]
            if p and P_FROM[p] == rank and self.placed(p, self.beside(s, x, y), self.random()):
                rank = P_TO[p]
                self.pend[s] = 0
                self.w[y][x] = k | rank << 4
                self.changed.append((x, y))
            bx, by = x // BW, y // BH
            reach = rank + (s == S_HEALTH)      # health reaches a block further, and a hospital the whole world
            if reach == 3:
                reach = NBX
            span = sum(1 << b for b in range(max(0, bx - reach), min(NBX - 1, bx + reach) + 1))
            for row in range(max(0, by - reach), min(NBY - 1, by + reach) + 1):
                self.cnext[s][row] |= span
        elif k == ROAD:
            self.croad += 1
        elif HOUSE <= k <= WORKS:
            z = k - HOUSE
            self.cnt[z] += size
            if view:
                self.cval += size
            if z == 0 and size < 3:
                self.croom = 1              # a house lot with room to grow
            if z == 0 and self.mon == SUBJ_MON:
                for s in range(len(SERVICES)):
                    if self.served(s, x, y):
                        self.srv[s] += size
            r = self.random()
            if r == FIRE_R or r == FIRE_R2 and z == 2:
                if size and not self.served(S_FIRE, x, y):      # a fire takes a size off it
                    self.w[y][x] = k | size - 1 << 4 | view
                    self.changed.append((x, y))
                    self.fires.append((x, y, self.months))
            elif r == CRIME_R:
                if z == 1 and size and self.pop >= CRIME_POP and not self.served(S_FIRE, x, y):
                    if self.rob + size < 256:           # a robbed shop pays no tax this year
                        self.rob += size
                    self.robs.append((x, y, self.months))
            elif (self.fld and self.mon == FLOOD_MON and size and self.wet(x, y)):
                self.w[y][x] = k | size << 4 | FLOODED | self.view(z, x, y)
                self.changed.append((x, y))
                self.floods.append((x, y, self.months, self.fld))
            elif r & 3 == 0:
                luck = (r >> 2) & 7
                near = [self.get(x, y - 1), self.get(x + 1, y), self.get(x, y + 1), self.get(x - 1, y)]
                road = any(n == ROAD for n in near)
                dirty = any(n == POWER or n >= 0x16 and n & 15 == WORKS for n in near)
                busy = any(n in (PARK | 0x20, HEALTH | 0x20) for n in near)     # an arena or a hospital
                parked = z == 0 and self.served(S_PARK, x, y)
                taught = z != 0 or size < 2 or self.served(S_SCHOOL, x, y)
                new = size
                if not road:
                    if size:
                        new = size - 1
                elif self.rate >= LEAVE_RATE and luck == 7 and size and not parked and self.luck != LUCK_FAIR:
                    new = size - 1
                elif (z == 0 and size and luck == SICK_LUCK and not self.served(S_HEALTH, x, y)
                      and (size == 3 or dirty and not parked)):  # sickness: no health, and crowded, or a works beside it and no park
                    new = size - 1
                    self.sick.append((x, y, self.months))
                elif self.want[z] and size < 3 and not (size == 2 and self.rate >= DENSE_RATE) and (parked or z == 0 and self.luck == LUCK_BOOM or luck + 3 >= self.rate + HIGH_SLOW * (self.rate >= DENSE_RATE)):
                    if size == 0 or (self.powok and not (z == 0 and dirty) and taught and not (z == 0 and size == 2 and busy)):
                        new = size + 1
                now = self.view(z, x, y)
                if new != size or now != view:
                    self.w[y][x] = k | new << 4 | now
                    self.changed.append((x, y))
        self.x += 1
        if self.x == WW:
            self.x = 0
            self.y += 1
            if self.y % BH == 0:            # a row of blocks done: its fire houses count
                by = self.y // BH - 1
                for s in range(len(SERVICES)):
                    self.cover[s][by], self.cnext[s][by] = self.cnext[s][by], 0

    def beside(self, s, x, y):
        """How many of the four lots beside the service at x, y hold what it is for:
        a built shop or works for safety, a built house for the others."""
        near = [self.get(x, y - 1), self.get(x + 1, y), self.get(x, y + 1), self.get(x - 1, y)]
        kinds = (SHOP, WORKS) if s == S_FIRE else (HOUSE,)
        return sum(1 for n in near if n & 0x30 and n & 15 in kinds)

    @staticmethod
    def placed(p, good, r):
        """Does a change of rank take this building? Up: only a well placed one,
        one visit in four. Down: a badly placed one at once, another one visit in 16."""
        if p <= 2:
            return bool(good) and r & 3 == 0
        return not good or r & 15 == 0

    def view(self, z, x, y):
        """VIEW if the lot at x, y is a house with water, woods or a park beside it."""
        near = [self.get(x, y - 1), self.get(x + 1, y), self.get(x, y + 1), self.get(x - 1, y)]
        return VIEW if z == 0 and any(n in (WATER, TREES) or n & 15 == PARK for n in near) else 0

    def served(self, s, x, y):
        return self.cover[s][y // BH] >> (x // BW) & 1

    def subject(self, served):
        """A subject's grade, 0 (A) to 4 (F): by the share of the people that
        its service does not serve. No people, no grade."""
        p = self.pop
        if not p:
            return None
        u, h, q = p - served, p >> 1, p >> 2
        return 4 if u > h + q else 3 if u > h else 2 if u > q else 1 if u > q >> 1 else 0

    def rerank(self, s):
        """What to do about service s's ranks, from this pass's counts."""
        c0, c1, c2 = self.scnt[s]
        up = min(255, c1 + c2)
        p5 = min(255, self.pop >> 5)            # the ranks are earned by the town's people
        p6, p7, p8 = p5 >> 1, p5 >> 2, p5 >> 3
        if c2 < p8 and c1:                      # a top rank for every 256 people,
            return 2
        if c2 > p7:                             # lost under 128 for each
            return 3
        if up < p6 and c0:                      # a middle rank or better for every 64,
            return 1
        if up > p5 and c1:                      # lost under 32 for each
            return 4
        return 0

    def wet(self, x, y):
        """Does this year's flood reach the lot at x, y?"""
        near = [self.get(x, y - 1), self.get(x + 1, y), self.get(x, y + 1), self.get(x - 1, y)]
        if LEVEE in near:
            return False
        if WATER in near:
            return True
        return self.fld == 2 and WATER in [self.get(x, y - 2), self.get(x + 2, y), self.get(x, y + 2), self.get(x - 2, y)]

    def end_month(self):
        self.pop, self.shops, self.works = self.cnt
        self.stn = self.cstn
        self.want = [int(self.pop < 2 * (self.shops + self.works) + 4),
                     int(3 * self.shops < self.pop),
                     int(3 * self.works < self.pop)]
        sizes = self.pop + self.shops + self.works
        self.powok = int(sizes < self.stn * CAP)
        self.mon += 1
        if self.mon == 12:
            self.mon = 0
            self.year = min(99, self.year + 1)
            tax = min(MAX_SUM, TAX_PER * max(0, sizes + self.cval - self.rob) * self.rate)
            self.rob = 0
            keep = min(MAX_SUM, self.croad * KEEP_ROAD + self.stn * KEEP_STATION + self.cpark * KEEP_PARK)
            self.tax, self.keep, self.net = tax, keep, tax - keep
            if self.funds + self.net < 0:
                self.funds = 0
                self.debt += 1
            else:
                self.funds = min(MAX_FUNDS, self.funds + self.net)
                self.debt = 0
            self.grade = (self.net < 0) + (self.debt > 0) + (not self.powok) + (self.pop <= self.then[0] and self.croom > 0)
            if self.bankrupt:
                self.grade = 4
            self.then = (self.pop, self.shops, self.works)
            if not self.won and self.pop >= self.goal:
                self.won = self.year
            r = self.random()                   # next year's flood
            self.fld = 0 if r & 3 else 2 if r & 12 == 0 else 1
            r = self.random()                   # and windfall
            self.luck = 0
            if self.grade == 0 and r & 0x18 == 0:
                self.luck = LUCK_GRANT
                self.funds = min(MAX_FUNDS, self.funds + GRANT)
            elif r & 7 == 0:
                self.luck = LUCK_BOOM if self.want[0] else 0
            elif r & 7 == 1:
                self.luck = LUCK_FAIR if self.subj[S_PARK] is not None and self.subj[S_PARK] <= 1 else 0
            self.lucks.append((self.year, self.luck))
            self.owed = [int(self.owed[0] or self.net < 0), int(self.owed[1] or self.debt > 0)]
            ahead = (self.fld, self.luck)
            if self.year <= self.goal_year and len(self.hist) < BARS and (self.year % self.span == 0 or self.year == self.goal_year or self.bankrupt):
                self.hist.append(dict(pop=self.pop, shops=self.shops, works=self.works, funds=self.funds, grade=self.grade, subj=self.subj[:],
                                      fires=min(255, len(self.fires) - self.fires0), flood=self.this[0], luck=self.this[1],
                                      loss=self.owed[0], debt=self.owed[1]))
                self.fires0, self.this, self.owed = len(self.fires), ahead, [0, 0]
            else:                               # a year with no bar of its own goes into the next
                self.this = (max(self.this[0], self.fld), self.luck or self.this[1])
        if self.mon == 1 and self.year == self.goal_year and self.final is None:
            self.final = self.final_grade()
        if self.mon == SUBJ_MON:
            self.srv = [0, 0, 0, 0]
        if self.mon == SUBJ_MON + 1:
            self.subj = [self.subject(n) for n in self.srv]
        if 2 <= self.mon <= 5:                  # the counts are of the month just ended,
            self.pend[self.mon - 2] = self.rerank(self.mon - 2)
        if 1 <= self.mon <= 4:                  # and start afresh for those months only: the year's end has enough to do
            self.scnt = [[0, 0, 0] for _ in SERVICES]
        self.cnt = [0, 0, 0]
        self.cstn = self.croad = self.cpark = self.croom = self.cval = 0


# The title screen's letters, 6 dots by 8, drawn twice the size.
BIG = {
    "L": """
##....
##....
##....
##....
##....
##....
######
######""",
    "O": """
.####.
######
##..##
##..##
##..##
##..##
######
.####.""",
    "T": """
######
######
..##..
..##..
..##..
..##..
..##..
..##..""",
    "&": """
.###..
##.##.
##.##.
.###..
###.##
##.##.
##.##.
.##.##""",
    "B": """
#####.
##..##
##..##
#####.
##..##
##..##
##..##
#####.""",
    "C": """
.####.
######
##..##
##....
##....
##..##
######
.####.""",
    "K": """
##..##
##.##.
####..
###...
###...
####..
##.##.
##..##""",
    " ": "\n" + "\n".join(["......"] * 8),
}
TITLE_ROWS = 47         # the title's picture, and the dark row under it
STREET = ["trees0", "house3", "house3", "shop3", "park", "house", "works3", "power", "shop", "house3", "house1", "trees1"]


def title_dots():
    """The title screen's picture: the name in big letters over a street of
    the game's own buildings. {(column, row)}."""
    lit = set()
    for line, top in (("LOT &", 0), ("BLOCK", 18)):
        for i, ch in enumerate(line):
            for y, row in enumerate(BIG[ch].strip("\n").split("\n")):
                assert len(row) == 6, (ch, row)
                for x, c in enumerate(row):
                    if c == "#":
                        lit |= {(10 + i * 16 + x * 2 + dx, top + y * 2 + dy) for dx in (0, 1) for dy in (0, 1)}
    for i, name in enumerate(STREET):
        for y, b in enumerate(rows_of(PICS[name])):
            lit |= {(i * 8 + x, 36 + y) for x in range(8) if b & (0x80 >> x)}
    lit |= {(x, 45) for x in range(BW * 8)}                 # the ground
    assert all(0 <= x < 96 and 0 <= y < TITLE_ROWS for x, y in lit)
    return lit


# The colours down the title: (the row each starts at, the TIA's colour).
SUNSET = [(0, 0x1E), (4, 0x1C), (7, 0x2C), (11, 0x2A), (18, 0x3A), (21, 0x38), (25, 0x48), (28, 0x46), (31, 0x56),
          (35, 0xFE), (45, 0xC8)]                       # then the street, and the ground
SUNSET_GREEN = [(0, 0xCE), (7, 0xCC), (15, 0xCA), (24, 0xC8), (32, 0xC6), (35, 0xCA)]


def sunset(steps):
    return [[c for at, c in steps if at <= y][-1] for y in range(TITLE_ROWS - 1)]


def main(out):
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, "title.inc"), "w") as f:
        lit = title_dots()
        f.write("; Written by tools/town.py. The names of the title screen's choices.\n")
        f.write("; A level's line on the title screen, 12 characters.\nLevelNames\n")
        for name, funds, _ in LEVELS:
            f.write(f'        .byte "{name:<7}${funds:<4}"\n')
        f.write("LandNames\n")
        for land in LANDS:
            f.write(f'        .byte "{land[0]:<12}"\n')
        f.write("TermNames\n")
        for years, goal, _, _ in TERMS:
            f.write(f'        .byte "{years} GOAL {goal:4d}"\n')
        f.write("FocusNames\n")
        for name in FOCUS:
            f.write(f'        .byte "{name:<12}"\n')
    with open(os.path.join(out, "titlepic.inc"), "w") as f:
        n = TITLE_ROWS - 1
        assert all(y < n for _, y in lit)
        f.write("; Written by tools/town.py. The title's picture, a column strip at a time, bottom row first, and its colours.\n"
                f"; It is read a cycle at a time: no table may cross a page.\nTITLE_LINES = {n}\n")
        def table(name, data):
            f.write(name + "\n")
            for i in range(0, n, 16):
                f.write("        .byte " + ",".join(f"${b:02X}" for b in data[i:i + 16]) + "\n")
        for tx in range(BW):
            if tx in (5, 10):
                f.write("        ALIGN 256\n")
            table(f"TC{tx}", [sum(0x80 >> x for x in range(8) if (tx * 8 + x, y) in lit) for y in reversed(range(n))])
        table("TitleSun", list(reversed(sunset(SUNSET))))
        table("TitleGrn", list(reversed(sunset(SUNSET_GREEN))))
    with open(os.path.join(out, "tiles.inc"), "w") as f:
        f.write("; Written by tools/town.py. 32 tiles of 8 rows, top row first: one page.\nTiles\n")
        for i, rows in enumerate(tiles()):
            f.write("        .byte " + ",".join(f"${b:02X}" for b in rows) + f"   ; {i}\n")
        f.write("; House, shop, works, each at sizes 0 to 3.\nZTiles\n")
        for i, rows in enumerate(zone_tiles()):
            f.write("        .byte " + ",".join(f"${b:02X}" for b in rows) + f"   ; {ZONES[i]}\n")
    with open(os.path.join(out, "world.inc"), "w") as f:
        f.write("; Written by tools/town.py. The lands (see LANDS there), and the starter town.\n")
        f.write(f"NLANDS = {len(LANDS)}\nL_RANDOM = {L_RANDOM}\nCLUMP = {CLUMP}\n")
        f.write(f"HOME_X0 = {HOME[0]}\nHOME_X1 = {HOME[1]}\nHOME_Y0 = {HOME[2]}\nHOME_Y1 = {HOME[3]}\n")
        for label, i in (("LandLo", None), ("LandHi", None), ("LandClumps", 2), ("LandLakes", 3), ("LandSize", 4), ("LandRivers", 5)):
            vals = [(l[1] & 255 if label == "LandLo" else l[1] >> 8) if i is None else l[i] for l in LANDS]
            f.write(f"{label} .byte " + ",".join(str(v) for v in vals) + "\n")
        f.write("; How long the game is, 8 numbers each: the goal's people, low and high, the years to a bar, the first year to keep,\n"
                "; the first picture's year, both pictures' years, and the goal's year. Then the first top the people's plot has.\nTermTab\n")
        for years, goal, step, (s1, s2) in TERMS:
            f.write(f"        .byte {goal & 255},{goal >> 8},{step},{step},{s1},{s1},{s2},{years}\n")
        f.write("TermTop .byte " + ",".join(str(next(i for i, (t, _) in enumerate(PEOPLE_TOPS) if t >= goal)) for _, goal, _, _ in TERMS) + "\n")
        f.write("BandLo  .byte " + ",".join(str(lo) for lo, _ in BANDS) + "\n")
        f.write("BandHi  .byte " + ",".join(str(hi) for _, hi in BANDS) + "\n")
        f.write("; Half a lake's width by row from its middle, for sizes 3 to 8, and where each size's rows start.\n")
        offs, data = [], []
        for r in range(3, 9):
            offs.append(len(data))
            data += CIRC[r]
        f.write("CircOff .byte " + ",".join(str(o) for o in offs) + "\n")
        f.write("Circ    .byte " + ",".join(str(d) for d in data) + "\n")
        st = starter()
        at = [0xF000 + (y % BH) * WW + x for x, y, _ in st]
        f.write("; The starter town: each lot's RAM bank (less the first), where it is read there, and the lot.\n")
        f.write(f"STARTER_N = {len(st)}\n")
        f.write("StartB  .byte " + ",".join(str(y // BH) for _, y, _ in st) + "\n")
        f.write("StartLo .byte " + ",".join(f"${a & 255:02X}" for a in at) + "\n")
        f.write("StartHi .byte " + ",".join(f"${a >> 8:02X}" for a in at) + "\n")
        f.write("StartLot .byte " + ",".join(str(k) for _, _, k in st) + "\n")
    with open(os.path.join(out, "tools.inc"), "w") as f:
        f.write("; Written by tools/town.py. What each tool makes and costs.\n")
        f.write("ToolKind .byte " + ",".join(str(k or 0) for _, k, _ in TOOLS) + "\n")
        f.write("CostLo  .byte " + ",".join(str(c & 255) for _, _, c in TOOLS) + "\n")
        f.write("CostHi  .byte " + ",".join(str(c >> 8) for _, _, c in TOOLS) + "\n")
        f.write(f"NTOOLS = {len(TOOLS)}\nT_OFFICE = {T_OFFICE}\nPOWER_CAP = {CAP}\n")
        f.write("LevelLo .byte " + ",".join(str(m & 255) for _, m, _ in LEVELS) + "\n")
        f.write("LevelHi .byte " + ",".join(str(m >> 8) for _, m, _ in LEVELS) + "\n")
        f.write(f"MAX_FUNDS = {MAX_FUNDS}\nSTART_RATE = {START_RATE}\nTERM_25 = {TERM_25}\nMAX_SUM = {MAX_SUM}\nTAX_PER = {TAX_PER}\nDENSE_RATE = {DENSE_RATE}\nHIGH_SLOW = {HIGH_SLOW}\nCRIME_POP = {CRIME_POP}\nNEWS_NO = {NEWS_NO}\nNO_MONEY = {NO_MONEY}\nNO_WATER = {NO_WATER}\nNO_FULL = {NO_FULL}\nNO_BARE = {NO_BARE}\nNO_SAME = {NO_SAME}\nNO_RESET = {NO_RESET}\n")
        f.write(f"START_BX = {START_BX}\nSTART_BY = {START_BY}\n")
        f.write("".join(f"RANK_{name} = {least}\n" for least, name in RANKS if least))
        f.write(f"KEEP_ROAD = {KEEP_ROAD}\nKEEP_STATION = {KEEP_STATION}\nKEEP_PARK = {KEEP_PARK}\nKEEP_FIRE = {KEEP_FIRE}\nKEEP_SCHOOL = {KEEP_SCHOOL}\nFIRE_R2 = {FIRE_R2}\nGRANT = {GRANT}\nFIRE_R = {FIRE_R}\nSVC_TILE = {SVC_TILE}\n")
    with open(os.path.join(out, "svc.inc"), "w") as f:
        f.write("; Written by tools/town.py. The services: upkeep in parks, and the changes of rank.\n")
        f.write(f"SUBJ_MON = {SUBJ_MON}\nNEWS_FINAL = {NEWS_FINAL}\n")
        sums = FINAL_MADE + [0] + FINAL_FUNDS + [0]
        assert all(n & 255 or not n for n in sums), "SimFinal takes a low byte of 0 for the end"
        f.write("FinalLo .byte " + ",".join(str(n & 255) for n in sums) + "\n")
        f.write("FinalHi .byte " + ",".join(str(n >> 8) for n in sums) + "\n")
        f.write("FinalAt .byte 0,5,5,5\n")
        f.write(f"SVC_TABLES_OK = {int(SVC_KEEP == [1, 4, 2, 4] and P_FROM[1:] == [0, 1, 2, 1] and P_TO[1:] == [1, 2, 1, 0])}\n")
    with open(os.path.join(out, "tools.inc"), "a") as f:
        f.write(f"FLOOD_WARN = {FLOOD_WARN}\nFLOOD_MON = {FLOOD_MON}\nFLOOD_END = {FLOOD_END}\nNEWS_RISING = {NEWS_RISING}\nNEWS_SICK = {NEWS_SICK}\nSICK_LUCK = {SICK_LUCK}\nFLOOD_TILE = {FLOOD_TILE}\n")
    with open(os.path.join(out, "office.inc"), "w") as f:
        f.write("; Written by tools/town.py. The town office's lines, in halves of 12 characters.\nOfficeLines\n")
        for line in OFFICE:
            f.write(f'        .byte "{line[:12]}", "{line[12:]}"\n')
        f.write("OfficeFocus\n")
        for name in FOCUS:
            f.write(f'        .byte "{name:<12}"\n')
        f.write("OfficeLands\n")
        for land in range(len(LANDS)):
            f.write(f'        .byte "{(land_name(land)[:9] if land == L_RANDOM else land_name(land)):<12}"\n')
        f.write(f'OfficeBy .byte "    BY YR   ", "     FINAL  "\n')
    with open(os.path.join(out, "keep_tables.inc"), "w") as f:
        f.write("; Written by tools/town.py. The tops of the charts' plots, as in charts.inc, for the slice that keeps the years.\n")
        f.write("KpTopLo .byte " + ", ".join(str(t & 255) for t, _ in PEOPLE_TOPS + MONEY_TOPS) + "\n")
        f.write("KpTopHi .byte " + ", ".join(str(t >> 8) for t, _ in PEOPLE_TOPS + MONEY_TOPS) + "\n")
        f.write("KpFocus\n" + "".join(f'        .byte "{name:<12}"\n' for name in FOCUS))
        f.write("; The final grade's screens: where each one's lines start, how many halves it has, their rows and the text.\n")
        firsts = [sum(len(s) for s in FIN_SLIDES[:i]) for i in range(len(FIN_SLIDES))]
        f.write("FinLine0 .byte " + ", ".join(str(n) for n in firsts) + "\n")
        f.write("FinHalves .byte " + ", ".join(str(2 * len(s)) for s in FIN_SLIDES) + "\n")
        f.write("FinRows .byte " + ", ".join(str(row) for s in FIN_SLIDES for row, _ in s) + "\n")
        f.write("FinText\n")
        for s in FIN_SLIDES:
            for row, line in s:
                assert len(line) == 24, line
                f.write(f'        .byte "{line[:12]}", "{line[12:]}"\n')
    with open(os.path.join(out, "charts.inc"), "w") as f:
        f.write("; Written by tools/town.py. The charts' lines of text, in halves of 12 characters, and their plots.\n")
        starts = [sum(len(p) for p in CHART_TEXT[:i]) for i in range(len(CHART_TEXT))]
        lines = [line for p in CHART_TEXT for line in p]
        f.write("ChLine0 .byte " + ", ".join(str(n) for n in starts) + "\n")
        f.write("ChHalves .byte " + ", ".join(str(2 * len(p)) for p in CHART_TEXT) + "\n")
        f.write("ChRows  .byte " + ", ".join(str(row) for row, _ in lines) + "\n")
        # Many halves are the same. A few are not the same for every length of game: those are numbered from 128, 4 apart.
        halves = [[(GOAL_LINES if line == GOAL_LINE else YEAR_LINES if line == YEAR_LINE else [line] * 4)[t][h:h + 12] for t in range(4)] for _, line in lines for h in (0, 12)]
        kinds = list(dict.fromkeys(half for four in halves for half in four))
        differ = list(dict.fromkeys(tuple(four) for four in halves if len(set(four)) > 1))
        f.write("EndText\n" + "".join(f'        .byte "{line}"\n' for _, line in END_LINES))
        for i, (least, name) in enumerate(reversed(RANKS)):
            f.write((f"RANK_{i} = {least}\n" if i else "") + f"RANK_COL{i} = ${RANK_COLOURS[name]:02X}\n")
        f.write(f"DEBT_COL = ${DEBT_COLOUR:02X}\n")
        f.write("ChHalf  .byte " + ", ".join(str(128 + 4 * differ.index(tuple(four)) if tuple(four) in differ else kinds.index(four[0])) for four in halves) + "\n")
        f.write("ChVar   .byte " + ", ".join(str(kinds.index(half)) for four in differ for half in four) + "\nChText\n")
        assert len(kinds) <= 31
        for half in kinds:
            f.write(f'        .byte "{half}"\n')
        f.write("; A plot's top: the people's, then the money's. What a dot is worth, the top and how it is written.\n")
        tops = PEOPLE_TOPS + MONEY_TOPS
        assert all(t // PLOT_ROWS * PLOT_ROWS == t and t // PLOT_ROWS < 256 for t, _ in tops)
        f.write(f"PTOPS = {len(PEOPLE_TOPS)}\nMTOPS = {len(MONEY_TOPS)}\nCHART_X = {CHART_X}\nPLOT_BASE = {PLOT_BASE}\nPLOT_ROWS = {PLOT_ROWS}\n")
        f.write("ChPer   .byte " + ", ".join(str(t // PLOT_ROWS) for t, _ in tops) + "\n")
        f.write("ChTopLo .byte " + ", ".join(str(t & 255) for t, _ in tops) + "\n")
        f.write("ChTopHi .byte " + ", ".join(str(t >> 8) for t, _ in tops) + "\n")
        f.write("; The row of the goal's line, for each length of game and top. (A plot's top is never less than the goal.)\n")
        f.write("ChGoal  .byte " + ", ".join(str(PLOT_BASE + 1 - max(1, goal * PLOT_ROWS // t) if t >= goal else 0) for _, goal, _, _ in TERMS for t, _ in PEOPLE_TOPS) + "\n")
        f.write("ChGoalAt .byte " + ", ".join(str(i * len(PEOPLE_TOPS)) for i in range(4)) + "\n")
        f.write("ChGrBase .byte " + ", ".join(str(n) for n in GRADE_BASES) + "\n")
        f.write("ChGrHigh .byte " + ", ".join(str(n) for n in GRADE_ROWS) + "\n")
        f.write("ChTops\n")
        for _, words in tops:
            f.write(f'        .byte "{words}"\n')
    with open(os.path.join(out, "names.inc"), "w") as f:
        f.write("; Written by tools/town.py. A tool's line is 12 characters, a kind's name 10.\nToolName\n")
        for name, kind, cost in TOOLS:
            line = f"{name:<12}" if kind is None else f"{name:<7}{'$' + str(cost):>5}"
            f.write(f'        .byte "{line}"\n')
        f.write("KindName\n")
        for name in KINDS:
            f.write(f'        .byte "{("ON " + name).ljust(10)}"\n')
        f.write(f'        .byte "FLOODED   "\nK_FLOODED = {len(KINDS)}\nSvcName\n')
        for name in SVC_NAMES:
            f.write(f'        .byte "{name:<10}"\n')
        f.write("FloodNews\n")
        for line in FLOOD_NEWS:
            f.write(f'        .byte "{line}"\n')


if __name__ == "__main__":
    main(sys.argv[1])


def car_places(w, bx, by):
    """The dots of block bx, by where a car may show: on a road lot, the four
    middle dots and the two lanes towards each neighbour that is road."""
    def road(x, y):
        return 0 <= x < WW and 0 <= y < WH and w[y][x] == ROAD
    dots = set()
    for cy in range(BH):
        for cx in range(BW):
            x, y = bx * BW + cx, by * BH + cy
            if not road(x, y):
                continue
            for px in range(8):
                for py in range(8):
                    mid_x, mid_y = px in (3, 4), py in (3, 4)
                    if (mid_x and mid_y or mid_x and py < 3 and road(x, y - 1) or mid_x and py > 4 and road(x, y + 1)
                            or mid_y and px < 3 and road(x - 1, y) or mid_y and px > 4 and road(x + 1, y)):
                        dots.add((cx * 8 + px, cy * 8 + py))
    return dots
