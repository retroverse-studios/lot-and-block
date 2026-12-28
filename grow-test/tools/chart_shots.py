"""Pictures of the report card, the charts, the ranks' colours and a bankrupt
town's end, for the manual and the README, in shots/.

    python3 tools/chart_shots.py       (from grow-test/, after make)

The planner of tools/tune.py plays 25 years by the Python rules. Its years,
and its busiest block as it grew, are put in the memory of the running
cartridge, which then draws them. The colours are the ones the cartridge
sends to the TV.
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(ROOT, "tools"), os.path.join(ROOT, "tests")]
from PIL import Image       # noqa: E402
import test_grow as T       # noqa: E402
import town                 # noqa: E402
import tune                 # noqa: E402

played = []


class Kept(town.Town):
    def __init__(self, *a, **k):
        super().__init__(*a, **k)
        played.append(self)


town.Town = Kept
stages, month = {}, tune.month                                    # the town, half way up each rank


def watched(t):
    month(t)
    for name, people in (("CAMP", 8), ("VILLAGE", 30), ("TOWN", 130), ("CITY", 280)):
        if t.pop >= people and name not in stages:
            stages[name] = (t.pop, t.year, [row[:] for row in t.w])


tune.month = watched
tune.game(("planner", 1, 0, 3, ()))
lab = T.Lab(T.ROM, T.SYM)
T.start(lab)
lab.frames(60)


RGB = {0x28: (195, 144, 61), 0xFE: (252, 224, 112), 0xCA: (111, 210, 111), 0x6C: (197, 124, 238), 0x48: (214, 92, 92), 0x9C: (117, 181, 239), 0x0E: (236, 236, 236)}


def poke(**k):
    for n, v in k.items():
        lab.m.ram[lab.sym[n] & 0x7F] = v & 255
        if n == "POP":
            lab.m.ram[(lab.sym[n] & 0x7F) + 1] = v >> 8


def picture(im, left=128, top=32, rows=80):
    """As the other screenshots: a dot is 4 by 4, with a TV line of 2 over each line of text."""
    lit, cols = T.on_screen(lab)
    for x, y in lit:
        if y < rows:
            at = top + 4 * y + 2 * ((y >= 64) + (y >= 72))
            im.paste(RGB[max(cols[y])], (left + 4 * x, at, left + 4 * x + 4, at + 4))


def save(name):
    im = Image.new("RGB", (640, 424))
    picture(im)
    im.save(os.path.join(ROOT, "shots", name + ".png"))


lab.m.ram[lab.sym["CARD"] & 0x7F] = 1                             # the report card of a town not yet founded
while lab.z("CARD") <= lab.sym["CARD_PIECES"]:
    lab.frame()
lab.frames(4)
assert lab.text(0, T.G) == "REPORT CARD  >   YEAR 00"
save("card")
T.poke_years(lab, played[-1].hist)
poke(POP=played[-1].pop)
lab.m.ram[lab.sym["CARD"] & 0x7F] = lab.sym["CH_OPEN"] + 1        # as right on the report card does
for page, name in enumerate(("people", "money", "grades")):
    if page:
        lab.press("R")
    T.chart_wait(lab)
    poke(POP=played[-1].pop)
    lab.frames(9)
    assert T.chart_ok(lab, page, played[-1].hist)
    save(f"chart-{name}")

# The same block at each rank, two by two
lab.press(fire=True)
bx, by = max(((x, y) for x in range(town.NBX) for y in range(town.NBY)),
             key=lambda b: sum(stages["TOWN"][2][b[1] * town.BH + j][b[0] * town.BW + i] > town.WATER for j in range(town.BH) for i in range(town.BW)))
ranks = Image.new("RGB", (2 * 384 + 24, 2 * 256 + 24), (31, 36, 48))
for i, name in enumerate(("CAMP", "VILLAGE", "TOWN", "CITY")):
    people, year, w = stages[name]
    T.poke_world(lab, w)
    poke(BX=bx, BY=by, DX=0, DY=0, CX=11, CY=7, TD=0x3F, YEAR=year, SWX=0, SWY=0, MCLK=0, MON=3, SPEED=255)
    for _ in range(80):
        poke(POP=people)
        lab.frame()
    part = Image.new("RGB", (384, 256))
    picture(part, 0, 0, 64)
    ranks.paste(part, (i % 2 * 408, i // 2 * 280))
    print(name, people, "people, year", year)
ranks.save(os.path.join(ROOT, "shots", "ranks.png"))

# The end of a bankrupt town
poke(YEAR=16, DEBT=2, MSG=1)
lab.m.e3ram[T.RAM_WORLD][T.STATS + lab.sym["S_HISTN"]] = 16
while lab.z("CARD") != lab.sym["END_SHOWN"]:
    lab.frame()
save("bankrupt")

# The people of a game of 99 years, a bar for every four
tune.month = month
lab = T.Lab(T.ROM, T.SYM)
T.start(lab, "D", "R", "R")
lab.frames(60)
tune.game(("planner", 1, 0, 1000, (), [3]))
T.poke_years(lab, played[-1].hist)
poke(POP=played[-1].pop, CARD=lab.sym["CH_OPEN"] + 1)
T.chart_wait(lab)
poke(POP=played[-1].pop)
lab.frames(9)
assert T.chart_ok(lab, 0, played[-1].hist)
save("chart-long")
