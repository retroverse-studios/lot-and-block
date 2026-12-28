"""Pictures of the report card and the charts for the manual and the README, in shots/.

    python3 tools/chart_shots.py       (from grow-test/, after make)

The planner of tools/tune.py plays 25 years by the Python rules. Its years
are put in the memory of the running cartridge, which then draws them.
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
tune.game(("planner", 1, 0, 3, ()))
lab = T.Lab(T.ROM, T.SYM)
T.start(lab)
lab.frames(60)


def save(name):
    im = Image.new("RGB", (640, 424))                             # as the other screenshots: a dot is 4 by 4, from 128, 32
    for x, y in lab.picture():
        low = y >= 64                                             # the two lines of text are blue, a TV line further down
        im.paste((117, 181, 239) if low else (252, 224, 112), (128 + 4 * x, 32 + 4 * y + 2 * low, 132 + 4 * x, 36 + 4 * y + 2 * low))
    im.save(os.path.join(ROOT, "shots", name + ".png"))


lab.m.ram[lab.sym["CARD"] & 0x7F] = 1                             # the report card of a town not yet founded
while lab.z("CARD") <= lab.sym["CARD_PIECES"]:
    lab.frame()
lab.frames(4)
assert lab.text(0, T.G) == "REPORT CARD  >   YEAR 00"
save("card")
T.poke_years(lab, played[-1].hist)
lab.m.ram[lab.sym["CARD"] & 0x7F] = lab.sym["CH_OPEN"] + 1        # as right on the report card does
for page, name in enumerate(("people", "money", "grades")):
    if page:
        lab.press("R")
    T.chart_wait(lab)
    assert T.chart_ok(lab, page, played[-1].hist)
    save(f"chart-{name}")
