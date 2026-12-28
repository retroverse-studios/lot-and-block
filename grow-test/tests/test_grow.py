"""Check the grow test in the kit's cycle-exact 6507, beside the rules in
tools/town.py (class Town).

    python3 tests/test_grow.py        (from grow-test/, after make)

After every frame the model is stepped to the lot the cartridge has reached,
and the two must be the same: all 6,144 lots, the counts, the needs, the funds,
the rate of tax, the debt, and the numbers kept for the report card. What the player does is given to the model at
the moment the cartridge does it. The picture and the text must be the
model's too, and every frame 262 lines.

The script checks the title screen and its two choices, starts on the
normal level, founds a town on bare land, lets it grow for three years, puts
the tax up, then spends everything and stops taxing until the town is
bankrupt. It asks for the report card at the start, after three years and
when bankrupt, and for the survey map once the town has grown.
"""
import os, random, sys
from multiprocessing import Pool
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
KIT = os.path.join(os.path.dirname(ROOT), "kit")
sys.path.insert(0, os.path.join(KIT, "tools"))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from labtest import Lab, report     # noqa: E402
import vcs                          # noqa: E402
from make_font import G             # noqa: E402
import town                         # noqa: E402
import city as city_codes           # noqa: E402
import report as letters            # noqa: E402
import send                         # noqa: E402

RAM_WORLD = 1
ROM = os.path.join(ROOT, "build", "growtown.bin")
SYM = os.path.join(ROOT, "build", "growtown.sym")
STATS = 0x300                               # the kept numbers, in the world's RAM bank
SYMS = Lab(ROM, SYM).sym
SC, SP, SS = SYMS["S_COVER"], SYMS["S_PEND"], SYMS["S_SUBJ"]
S_FOCUS, S_FINAL, S_LAND, S_RSEED = (SYMS[n] for n in ("S_FOCUS", "S_FINAL", "S_LAND", "S_RSEED"))
TOOL = {name: i for i, (name, _, _) in enumerate(town.TOOLS)}


def ram_world(lab):
    """The world: a row of blocks to a RAM bank."""
    return [list(lab.m.e3ram[RAM_WORLD + y // town.BH][(y % town.BH) * town.WW:(y % town.BH + 1) * town.WW])
            for y in range(town.WH)]


def poke_world(lab, w):
    for y in range(town.WH):
        at = (y % town.BH) * town.WW
        lab.m.e3ram[RAM_WORLD + y // town.BH][at:at + town.WW] = bytes(w[y])


W = vcs.TIA_REG


def on_screen(lab):
    """What two frames send to the TV: {(column, row)} of lit dots, and the
    colours of each row. Read from the writes to the sprites and their colours."""
    lab.m.writes = []
    lab.m.logging = True
    lab.frames(3)                                               # two whole ones: the first starts after its VSYNC
    lab.m.logging = False
    starts = sorted({line for line, at, reg, v, pc in lab.m.writes if reg == W["VSYNC"] and v & 2})
    lit, colours, col = set(), {}, {}
    for first in starts[:2]:
        lines, top = {}, None
        for line, at, reg, v, pc in lab.m.writes:
            if first <= line < first + 262:
                lines.setdefault(line - first, []).append((at, reg, v))
        for n in range(262):
            grp = []
            for at, reg, v in lines.get(n, []):
                if reg in (W["COLUP0"], W["COLUP1"]):
                    col[reg] = v
                elif reg in (W["GRP0"], W["GRP1"]):
                    grp.append((at, v))
            if len(grp) != 6:
                continue
            top = n if top is None else top
            y = n - top
            if y >= 128:                                        # the blank line over each line of text
                assert y not in (128, 145), "the line over a line of text is not blank"
                y -= 1 + (y > 145)
            right = {40: 0, 43: 1}[grp[2][0]]                   # the cycle says where the sprites are
            for i, (at, v) in enumerate(grp):
                lit |= {(i * 16 + 8 * right + b, y // 2) for b in range(8) if v & (0x80 >> b)}
            colours.setdefault(y // 2, set()).update(col.values())
    return lit, colours


TITLE_AT = (47, 53, 59, 65, 72)
TITLE = ["> LEVEL     NORMAL $2000", "  YEARS     25 GOAL  200", "  FOCUS     MONEY       ", "  LAND      RIVER BEND  ", "  PICTURE   SOLID       "]


def title_text(lab):
    return [lab.text(row, G) for row in TITLE_AT]


def start(lab, *pushes):
    """From switching on: the title, these pushes of the stick, fire, and the
    world laid out."""
    lab.frames(40)
    for stick in pushes:
        lab.press(stick)
    lab.press(fire=True)
    return laid_out(lab)


def term_of(lab):
    """How long the game is: 0 to 3, 10, 25, 50 or 99 years."""
    return lab.m.e3ram[RAM_WORLD][STATS + lab.sym["S_TERM"]]


def leave_town(lab):
    """RESET, held for as long as it asks."""
    for _ in range(lab.sym["RESET_HOLD"] + 4):
        lab.frame(reset=True)
    lab.frame()


def laid_out(lab):
    """Frames until the land is drawn and the block's room has it. -> how many"""
    first = lab.n
    while lab.z("room") != 2:
        lab.frame()
        if lab.n - first > 900:
            raise SystemExit("the land was never drawn")
    took = lab.n - first
    lab.frames(40)
    return took


def memories(r):
    lab = Lab(ROM, SYM)
    start(lab)
    lab.frames(200)
    z = lambda n: lab.sym[n] & 0x7F
    S = lambda n: lab.m.e3ram[RAM_WORLD][STATS + lab.sym[n]]
    lab.m.ram[z("SPEED")] = 0
    took, same, waited = [], [], []
    for k, year in enumerate(town.SNAP_YEARS):
        lab.m.ram[z("YEAR")] = year - 1
        lab.m.ram[z("MON")] = 11
        while not (lab.z("YEAR") == year and lab.z("MON") == 0):
            lab.frame()
        first = lab.n
        while S("S_SNAPN") == k and lab.n - first < 600:
            lab.frame()
            if S("S_SNAPN") == k:
                waited.append((lab.z("SWX"), lab.z("SWY")))
        took.append(lab.n - first)
        same.append(town.snap_dots(lab.m.e3ram[9 + k]) == town.map_dots(ram_world(lab)))
    r.append((all(same) and set(waited) == {(0, 0)} and S("S_SNAPN") == 2,
              f"as years {town.SNAP_YEARS[0]} and {town.SNAP_YEARS[1]} start a picture of the town is kept, the survey map's dots, "
              f"and the town waits: {took[0]} and {took[1]} frames"))
    lab.m.ram[z("YEAR")] = town.GOAL_YEAR - 1
    lab.m.ram[z("MON")] = 11
    while lab.z("CARD") != lab.sym["FIN_SHOWN"] and lab.n < 40000:
        lab.frame()
    grade = S("S_FINAL") - 1
    focus = S("S_FOCUS")
    def text():
        return {row: lab.text(row, G) for row in (8, 24, 32, 48, 64, 72)}
    want = town.final_text(0, grade, focus)
    got = text()
    r.append((all(got[row] == line for row, line in want.items()) and town.snap_dots(lab.m.e3ram[11]) == town.map_dots(ram_world(lab)),
              "a month into year 25 the final grade has a screen of its own: " + " / ".join(" ".join(got[row].split()) for row in sorted(want))))
    at = (lab.z("YEAR"), lab.z("MON"), lab.z("SWX"), lab.z("SWY"))
    slides, times = [], []
    for s in (1, 2, 3, 0):
        first = lab.n
        while not (S("S_SLIDE") == s and lab.z("CARD") == lab.sym["FIN_SHOWN"]) and lab.n - first < 4000:
            lab.frame()
        times.append(lab.n - first)
        want = town.final_text(s, grade, focus)
        ok = all(lab.text(row, G) == line for row, line in want.items())
        if s:
            ok = ok and {d for d in lab.picture() if d[1] < 64} == town.snap_dots(lab.m.e3ram[8 + s])
        slides.append(ok)
    r.append((all(slides) and at == (lab.z("YEAR"), lab.z("MON"), lab.z("SWX"), lab.z("SWY")),
              f"then the town in years 5, 15 and 25, each drawn from its picture, and, after the charts and the code, the grade again, while the town waits: "
              f"a screen every {min(times)} to {max(times)} frames ({slides})"))
    lab.press(fire=True)
    lab.frames(120)
    r.append((lab.z("CARD") == 0 and lab.text(64, G) != town.FIN_FIRE and lab.text(72, G) != town.FIN_FIRE, "fire puts the block back"))
    lab.finish(r)


def kept_years(lab):
    """The years the cartridge has kept, as the model's Town.hist has them."""
    one, two = (lab.m.e3ram[lab.sym["RAM_SNAP"] + b][STATS:] for b in (0, 1))
    n = lab.m.e3ram[RAM_WORLD][STATS + lab.sym["S_HISTN"]]
    Y = town.BARS
    out = []
    for i in range(n):
        a, b = [one[k * Y + i] for k in range(8)], [two[k * Y + i] for k in range(7)]
        out.append(dict(pop=a[0] + 256 * a[1], shops=a[2] + 256 * a[3], works=a[4] + 256 * a[5], funds=a[6] + 256 * a[7],
                        grade=b[0], subj=[None if g == 5 else g for g in b[1:5]], fires=b[5],
                        flood=b[6] & 3, luck=b[6] >> 2 & 3, loss=b[6] >> 4 & 1, debt=b[6] >> 5 & 1))
    return out


def poke_years(lab, hist):
    """Years for the charts to show, and the tops the cartridge would have chosen for them."""
    Y = town.BARS
    for i, y in enumerate(hist):
        words = [v for name in ("pop", "shops", "works", "funds") for v in (y[name] & 255, y[name] >> 8)]
        for k, v in enumerate(words):
            lab.m.e3ram[lab.sym["RAM_SNAP"]][STATS + k * Y + i] = v
        bits = y["flood"] | y["luck"] << 2 | y["loss"] << 4 | y["debt"] << 5
        for k, v in enumerate([y["grade"]] + [5 if g is None else g for g in y["subj"]] + [y["fires"], bits]):
            lab.m.e3ram[lab.sym["RAM_SNAP"] + 1][STATS + k * Y + i] = v
    kept = lab.m.e3ram[RAM_WORLD]
    kept[STATS + lab.sym["S_HISTN"]] = len(hist)
    kept[STATS + lab.sym["S_PTOP"]] = town.PEOPLE_TOPS.index(town.chart_top(0, hist, term_of(lab)))
    kept[STATS + lab.sym["S_MTOP"]] = town.MONEY_TOPS.index(town.chart_top(1, hist))


def letters_dots(text, row):
    return {(i * 4 + x, row + y) for i, c in enumerate(text) for y, line in enumerate(G[c]) for x, d in enumerate(line) if d == "#"}


def chart_ok(lab, page, hist):
    """Is the page on the screen the model's, dot for dot?"""
    term = term_of(lab)
    want = town.chart_dots(page, hist, term)
    for row, line in town.chart_text(page, term):
        want |= letters_dots(line, row)
    if page < 2:
        want |= letters_dots(town.chart_top(page, hist, term)[1], town.PLOT_BASE - town.PLOT_ROWS + 1)
    return lab.picture() == want


def chart_wait(lab):
    """Frames until a chart is drawn. -> how many"""
    first = lab.n
    lab.frame()
    while lab.z("CARD") != lab.sym["CH_SHOWN"]:
        lab.frame()
        if lab.n - first > 900:
            raise SystemExit("the chart was never drawn")
    return lab.n - first


def years(r, term=town.TERM_25):
    """Every year is kept as it ends, the same as the model keeps it. The
    town skips to its last month each year, or every third year to its tenth,
    when the subjects are counted, and the model with it. So the 25 years take
    about 40 passes over the world and not 300. In the other lengths of game
    the goal is a new number every year, near the town's people, to try both
    halves of the sum."""
    last_year, goal, step, snaps = town.TERMS[term]
    lab = Lab(ROM, SYM)
    start(lab, *([] if term == town.TERM_25 else "DL" if term < town.TERM_25 else "D" + "R" * (term - town.TERM_25)))
    S = lambda n: lab.m.e3ram[RAM_WORLD][STATS + lab.sym[n]]
    r.append(([S(n) for n in ("S_TERM", "S_GOALL", "S_GOALH", "S_STEP", "S_NEXTY", "S_SNAP", "S_SY1", "S_SY2", "S_GOALY")]
              == [term, goal & 255, goal >> 8, step, step, snaps[0], *snaps, last_year], f"{last_year} years, chosen on the title, for {goal} people"))
    w = town.world()
    small = term > town.TERM_25                 # a long game: a smaller town, for the test's time
    rng, wins, shots = random.Random(term), [], []
    for bx in range(3, 5 if small else 6):
        for by in range(2, 4 if small else 5):
            for x in range(bx * 12, bx * 12 + 12):
                for y in range(by * 8, by * 8 + 8):
                    if w[y][x] == town.WATER:
                        continue
                    lot = (town.HOUSE, town.ROAD, town.SHOP if x % 2 else town.HOUSE)[y % 3]
                    if x % 12 == 11:
                        lot = town.WORKS
                    w[y][x] = lot | (0x10 if town.HOUSE <= lot <= town.WORKS else 0)
    for k, kind in enumerate((town.PARK, town.SCHOOL, town.HEALTH, town.POWER, town.POWER, town.POWER, town.POWER, town.POWER, town.POWER)):
        w[27][49 + k] = kind
    poke_world(lab, w)
    t = town.Town(w, term=term)
    t.x, t.y = lab.z("SWX"), lab.z("SWY")
    z = lambda n: lab.sym[n] & 0x7F
    lab.m.ram[z("SPEED")] = 0
    bad, last = [], None
    while lab.z("YEAR") <= last_year and lab.n < 60000:
        lab.frame()
        now = (lab.z("YEAR"), lab.z("MON"), lab.z("SWX"), lab.z("SWY"))
        for _ in range(town.WW * town.WH * 2):
            if (t.year, t.mon, t.x, t.y) == now:
                break
            t.step()
        else:
            raise SystemExit(f"the model never reached {now}")
        if lab.z("DEBT") > 1:
            raise SystemExit(f"bankrupt in year {now[0]}")
        if now[1] == 0 and now[2:] != (0, 0) and now[0] != last:         # a new year has begun: skip most of it
            last = now[0]
            if ram_world(lab) != t.w:
                bad.append((last, "worlds differ"))
            if kept_years(lab) != t.hist:
                bad.append((last, "years differ", kept_years(lab)[-1:], t.hist[-1:]))
            if S("S_WON") != t.won:
                bad.append((last, "goal differs", S("S_WON"), t.won))
            if last in snaps:
                got, want = town.snap_dots(lab.m.e3ram[9 + snaps.index(last)]), town.map_dots(t.w)
                shots.append(len(got ^ want) < 4 and S("S_SNAPN") == snaps.index(last) + 1)     # (a lot may have changed since)
                if not shots[-1]:
                    bad.append((last, "picture differs", len(got ^ want), len(want), S("S_SNAPN")))
            if term != town.TERM_25 and last < last_year:
                wins.append(t.won)
                t.won, t.goal = 0, max(1, t.pop + rng.choice([-300, -2, -1, 0, 0, 1, 2, 300]))
                if last == last_year - 1:
                    t.goal = goal
                lab.m.e3ram[RAM_WORLD][STATS + lab.sym["S_WON"]] = 0
                lab.m.e3ram[RAM_WORLD][STATS + lab.sym["S_GOALL"]], lab.m.e3ram[RAM_WORLD][STATS + lab.sym["S_GOALH"]] = t.goal & 255, t.goal >> 8
            if last == 10:                                              # a few hard years
                lab.m.ram[z("RATE")] = t.rate = 0
            if last == 13:
                lab.m.ram[z("RATE")] = t.rate = 5
            if last < last_year:
                lab.m.ram[z("MON")] = t.mon = 9 if last % (3 if term < 2 else 9) == 1 else 11
        if lab.z("YEAR") == last_year and lab.z("MON") == 1:
            break
    h = t.hist
    r.append((not bad and len(h) == min(last_year, town.BARS) and kept_years(lab) == h and all(shots) and len(shots) == 2, f"{last_year} years, each kept as it ends and the same as the model's: people "
              f"{h[0]['pop']} to {h[-1]['pop']}, funds {min(y['funds'] for y in h)} to {max(y['funds'] for y in h)}, {sum(y['fires'] for y in h)} fires, "
              f"{sum(y['flood'] > 0 for y in h)} floods, {sum(y['luck'] > 0 for y in h)} windfalls, {sum(y['loss'] for y in h)} losses" + (f"; NOT: {bad[:2]}" if bad else "")))

    if term != town.TERM_25:
        r.append((0 in wins and any(wins) and not bad, f"the goal, a new one each year for the test: met in {sum(w > 0 for w in wins)} years of {len(wins)}, the model's every time"))
        same = []
        for s in range(4):                      # the final grade's screens
            while not (lab.z("CARD") == lab.sym["FIN_SHOWN"] and S("S_SLIDE") == s) and lab.n < 90000:
                lab.frame()
            same.append(all(lab.text(row, G) == line for row, line in town.final_text(s, S("S_FINAL") - 1, 0, term).items()))
        grade = t.final_grade()
        r.append((all(same) and S("S_FINAL") - 1 == grade, f"a month into year {last_year} the final grade, {town.GRADES[grade]} for ${t.funds}, and then the town in years {snaps[0]}, {snaps[1]} and {last_year}"))

    # and the charts of them, after the final grade's screens
    ok, took = [], []
    for page in range(3):
        first = lab.n
        while not (lab.z("CARD") == lab.sym["CH_SHOWN"] and S("S_CHART") == page) and lab.n - first < 2500:
            lab.frame()
        took.append(lab.n - first)
        ok.append(chart_ok(lab, page, h))
        if page == 0:
            r.append((S("S_CHFIN") == 1, "the charts come up by themselves after the final grade's screens"))
    r.append((all(ok), f"three charts of them, dot for dot ({ok}); from one to the next {took[1]} and {took[2]} frames"))
    code_wait(lab)
    text = letters.pack(report_of(lab))
    r.append((code_ok(lab, text) and (len(text) == 124 or len(h) < town.BARS), "after them the town as a code, square for square the model's: " + text[:20] + "..."))
    first = lab.n
    while not (lab.z("CARD") == lab.sym["FIN_SHOWN"] and S("S_SLIDE") == 0) and lab.n - first < 2500:
        lab.frame()
    r.append((lab.text(24, G) == town.FIN_SLIDES[0][1][1], "then the final grade comes round again"))
    if term != town.TERM_25:                    # the office and the card, and the title after RESET
        lab.press(fire=True)
        lab.frames(120)
        for _ in range(town.T_OFFICE):
            lab.press(select=True)
        lab.press(fire=True)
        lab.frames(60)
        office = lab.text(56, G)
        lab.press("D"); lab.frames(20)
        lab.press(fire=True)
        lab.frames(80)
        t.won = S("S_WON")
        card, want = [lab.text(row, G) for row in range(0, 80, 8)], t.card()
        got = next((x for x in card if "YR" in x), "")
        wants = [got == next(x for x in want if "YR" in x)]
        for won, year in ((0, last_year - 1), (last_year - 1, last_year - 1), (0, last_year)):      # still to be met, met, and missed
            lab.press(fire=True); lab.frames(120)
            lab.m.e3ram[RAM_WORLD][STATS + lab.sym["S_WON"]], lab.m.ram[z("YEAR")] = won, year
            lab.m.ram[z("MON")] = 1             # and no year end on the way
            lab.m.ram[z("SPEED")] = 200
            t.won, t.year = won, year
            lab.press(fire=True); lab.frames(60)
            lab.press("D"); lab.frames(20)
            lab.press(fire=True); lab.frames(80)
            line = next(x for x in t.card() if "YR" in x)
            wants.append(lab.text(8, G)[12:] == line[12:])           # (the town lives on, so its rank may have changed)
            got += " / " + (line if wants[-1] else f"{line!r} NOT {lab.text(8, G)!r}")
        r.append((office.endswith(f"FINAL {town.GRADES[grade]}") and all(wants), f"the office ({office.strip()!r}) and the report card: {got}" + ("" if all(wants) else f"; NOT {wants}")))
        leave_town(lab)
        lab.frames(60)
        r.append((title_text(lab)[1] == f"  YEARS     {last_year} GOAL {goal:4d}", "after RESET the title still says so"))
    lab.finish(r)


def years_10(r):
    years(r, 0)


def years_50(r):
    years(r, 2)


def years_99(r):
    years(r, 3)


def windfalls(r):
    """25 years on nearly bare land, a pass each: the windfalls and floods chance brings are kept in the right years."""
    lab = Lab(ROM, SYM)
    start(lab)
    w = town.world()
    w[27][54] = town.HOUSE
    poke_world(lab, w)
    t = town.Town(w)
    t.x, t.y = lab.z("SWX"), lab.z("SWY")
    z = lambda n: lab.sym[n] & 0x7F
    lab.m.ram[z("SPEED")] = 0
    last = -1
    while lab.z("YEAR") < town.GOAL_YEAR or not lab.z("SWY"):
        lab.frame()
        now = (lab.z("YEAR"), lab.z("MON"), lab.z("SWX"), lab.z("SWY"))
        for _ in range(town.WW * town.WH * 2):
            if (t.year, t.mon, t.x, t.y) == now:
                break
            t.step()
        else:
            raise SystemExit(f"the model never reached {now}")
        if now[0] != last and now[2:] != (0, 0) and now[0] < town.GOAL_YEAR:
            last = now[0]
            lab.m.ram[z("MON")] = t.mon = 11
        if lab.n > 4000:
            raise SystemExit("too long")
    luck, floods = [y["luck"] for y in t.hist], [y["flood"] for y in t.hist]
    r.append((kept_years(lab) == t.hist and len(t.hist) == town.GOAL_YEAR and any(luck) and 1 in floods and 2 in floods,
              f"on bare land, 25 years of chance are kept as the model has them: windfalls {luck}, floods {floods}"))
    lab.finish(r)


def month_ends(r):
    """Hundreds of month ends in a town that fills the world, with chance
    counts and last lots: the longest sums the rules do must fit a frame."""
    rng = random.Random(2)
    lab = Lab(ROM, SYM)
    start(lab)
    z = lambda n: lab.sym[n] & 0x7F
    built = [town.HOUSE, town.SHOP, town.WORKS] * 3 + [town.PARK, town.SCHOOL, town.HEALTH, town.POWER, town.ROAD]

    def fill():
        w = town.world()
        for y in range(town.WH):
            for x in range(town.WW):
                if w[y][x] == town.WATER:
                    continue
                k = town.ROAD if y % 3 == 1 else town.POWER if y % 3 == 0 and x % 16 == 5 else town.HOUSE if y % 3 == 0 else town.SHOP if x % 2 else town.WORKS
                if y == town.WH - 1 and x >= town.WW - 8:
                    k = rng.choice(built)
                w[y][x] = k if k in (town.POWER, town.ROAD) else k | rng.randrange(3) << 4
        poke_world(lab, w)

    fill()
    lab.m.ram[z("SPEED")] = 0
    ends, last = 0, None
    while ends < 600 and lab.n < 12000:
        now = (lab.z("YEAR"), lab.z("MON"))
        if now != last and lab.z("CARD") == 0:
            last, ends = now, ends + 1
            for k in range(3):
                lab.m.ram[z("CNT") + 2 * k], lab.m.ram[z("CNT") + 2 * k + 1] = rng.randrange(256), rng.randrange(18)
            lab.m.ram[z("CSTN")] = rng.randrange(256)
            lab.m.ram[z("SWX")], lab.m.ram[z("SWY")] = rng.randrange(60, 95), town.WH - 1       # on to the last lots
            lab.m.ram[z("DEBT")] = 0
            lab.m.ram[z("FUNDS") + 1] = rng.randrange(39)
            if rng.randrange(6) == 0:
                fill()
            if now[0] > 23:
                lab.m.ram[z("YEAR")] = rng.randrange(20)
        lab.frame()
    r.append((ends == 600, f"{ends} month ends in a town that fills the world, with chance counts"))
    lab.finish(r)


def charts(r):
    """The charts from the report card, with made-up years of every size."""
    lab = Lab(ROM, SYM)
    start(lab)
    lab.frames(60)
    while lab.z("TOOL") != town.T_OFFICE:
        lab.press(select=True)

    def card():
        lab.press(fire=True)
        for _ in range(120):
            lab.frame()
            if lab.z("CARD") == lab.sym["OFFICE_SHOWN"]:
                break
        lab.press("D")
        lab.frames(20)
        lab.press(fire=True)
        lab.frames(60)

    S = lambda n: lab.m.e3ram[RAM_WORLD][STATS + lab.sym[n]]
    card()
    top = lab.text(0, G)
    lab.press("R")
    chart_wait(lab)
    r.append((top == "REPORT CARD  >   YEAR 00" and chart_ok(lab, 0, []), f"right on the report card ({top!r}) opens the first chart, empty before a year has ended"))

    rng = random.Random(7)
    def year(pop, funds):
        return dict(pop=pop, shops=rng.randrange(300), works=rng.randrange(300), funds=funds, grade=rng.randrange(5),
                    subj=[rng.choice([None, 0, 1, 2, 3, 4]) for _ in range(4)], fires=rng.choice([0, 0, 1, 2, 4, 5, 9, 255]),
                    flood=rng.choice([0, 0, 1, 2]), luck=rng.randrange(4), loss=rng.randrange(2), debt=rng.randrange(2))
    sets = [[year(8 * i, 80 * i) for i in range(12)], [year(16 * i + 1, 160 * i) for i in range(25)], [year(rng.randrange(1000), rng.randrange(4000)) for _ in range(24)],
            [year(2000, 9999), year(0, 0), year(1, 1), year(50, 250), year(51, 251), year(200, 8000)], [year(rng.randrange(10000), rng.randrange(10000)) for _ in range(25)],
            [year(200, 1000)] * 25]
    wrong, took, tops = [], [], set()
    sets = [(town.TERM_25, h) for h in sets] + [(0, sets[2][:10]), (0, [year(8 * i + 7, 90 * i) for i in range(10)]), (2, sets[2]), (2, [year(80 * i, 300 * i) for i in range(25)]),
                                                (3, sets[4]), (3, [year(40 * i, 9999) for i in range(20)]), (3, [year(100 * i, 0) for i in range(25)]), (town.TERM_25, sets[-1])]
    for k, (term, hist) in enumerate(sets):
        lab.m.e3ram[RAM_WORLD][STATS + lab.sym["S_TERM"]] = term
        poke_years(lab, hist)
        for page in (1, 2, 0) if k % 2 else (2, 1, 0):
            n = S("S_CHART")
            while S("S_CHART") != page or lab.z("CARD") != lab.sym["CH_SHOWN"]:         # round by the card
                lab.press("R" if k % 2 else "L")
                lab.frames(4)
                if lab.z("CARD") >= lab.sym["CH_FIRST"]:
                    took.append(chart_wait(lab))
            if not chart_ok(lab, page, hist):
                wrong.append((k, page))
            tops.add(town.chart_top(page, hist, term)[1].strip() if page < 2 else "")
    r.append((not wrong, f"made-up years of every size and every length of game, all dot for dot the model's, with tops of {', '.join(sorted(tops - {''}, key=lambda t: (t[0] == '$', len(t), t)))}"
              + (f"; NOT: {wrong}" if wrong else "")))
    r.append((max(took) < 420, f"a chart is drawn in {min(took)} to {max(took)} frames"))
    lab.press("L")
    lab.frames(40)
    back = lab.text(0, G)
    lab.press("L"); code_wait(lab)
    lab.press("L"); chart_wait(lab)
    r.append((back == top and S("S_CHART") == 2 and chart_ok(lab, 2, sets[-1][1]), "left of the first chart is the report card, then the page for a phone, then the last chart"))
    at = (lab.z("SWX"), lab.z("SWY"))
    lab.frames(300)
    r.append(((lab.z("SWX"), lab.z("SWY")) == at and S("S_CHART") == 2, "it stays until the stick or fire, and the town waits"))
    lab.press(fire=True)
    lab.frames(120)
    r.append((lab.z("CARD") == 0 and lab.text(72, G) != town.CHART_HINT, "fire puts the block back"))
    lab.finish(r)


def report_of(lab):
    """The town in the cartridge's memory, as tools/report.py wants it."""
    S = lambda n, i=0: lab.m.e3ram[RAM_WORLD][STATS + lab.sym[n] + i]
    word = lambda n: lab.z(n) + 256 * lab.z(n, 1)
    land = S("S_LAND")
    return dict(term=S("S_TERM"), chance=S("S_CHANCE"), land=land, number=S("S_LNUM") if land == town.L_RANDOM else 0, level=S("S_LEVEL"), focus=S("S_FOCUS"), bankrupt=int(lab.z("DEBT") > 1),
                year=lab.z("YEAR"), city=S("S_WON"), final=S("S_FINAL") - 1 if S("S_FINAL") else None, people=word("POP"), money=word("FUNDS"), years=kept_years(lab))


def code_wait(lab):
    """Frames until the town's code is whole. -> how many"""
    first = lab.n
    page = lambda: lab.m.e3ram[RAM_WORLD][STATS + lab.sym["S_CPAGE"]]
    while not (lab.z("room") == lab.sym["ROOM_CODE"] and (lab.z("QST") == lab.sym["QS_DONE"] or lab.z("QST") == lab.sym["QS_CITY"] and page() == 0)):
        lab.frame()
        if lab.n - first > 900:
            raise SystemExit(f"the code was never made: room {lab.z('room')}, step {lab.z('QST')}")
    return lab.n - first


def code_ok(lab, text):
    """Is the code in the picture's memory the one tools/send.py makes for this text?"""
    ram = lab.m.e3ram[0]
    want = send.strips(send.squares(text))
    return all(list(ram[(n // 3) * 256 + (n % 3) * 81 + lab.sym["QR_Y0"]:][:send.N]) == want[n] for n in range(6))


def sends(r):
    """The page after the charts: the town as a QR code."""
    lab = Lab(ROM, SYM)
    start(lab)
    lab.frames(60)
    S = lambda n: lab.m.e3ram[RAM_WORLD][STATS + lab.sym[n]]
    z = lambda n: lab.sym[n] & 0x7F
    kept = lambda: [lab.m.ram[a] for a in list(range(z("TOOL"), z("CARD"))) + list(range(z("SLOT"), z("SIMZP_END"))) + [z("SPEED")]]

    def card():
        lab.m.ram[z("CARD")] = 1
        while lab.z("CARD") <= lab.sym["CARD_PIECES"]:
            lab.frame()

    card()
    top = lab.text(0, G)
    was, w = kept(), ram_world(lab)
    lab.press("L")
    took = code_wait(lab)
    text = letters.pack(report_of(lab))
    r.append((code_ok(lab, text) and lab.text(64, G) == "POINT YOUR PHONE AT THIS" and len(text) == 24,
              f"left on the report card is the town as a code, square for square the model's, before a year has ended ({len(text)} letters, {took} frames)"))
    lab.press("R"); lab.frames(600)
    said = lab.text(64, G).strip()
    lab.press("R"); lab.frames(60)
    r.append((said == "THE MAP: CODE 1 OF 1" and lab.z("room") == 2 and lab.text(0, G) == top, "right of it is the town's map as a code (map_codes), and then the report card again"))
    lab.press("L"); code_wait(lab)
    lab.press("L"); chart_wait(lab)
    r.append((S("S_CHART") == 2 and chart_ok(lab, 2, []), "and left of it the last chart, dot for dot"))
    lab.press("R"); lab.frames(30)
    lab.press(fire=True); lab.frames(150)
    fresh = {d for d in lab.picture() if d[1] < 64}
    r.append((lab.z("room") == 2 and lab.z("CARD") == 0 and lab.text(72, G) != town.CHART_HINT and ram_world(lab) == w, "fire half way through the making puts the block back"))

    rng = random.Random(11)
    def year(pop, funds):
        return dict(pop=pop, shops=rng.randrange(300), works=rng.randrange(300), funds=funds, grade=rng.randrange(5),
                    subj=[rng.choice([None, 0, 1, 2, 3, 4]) for _ in range(4)], fires=rng.choice([0, 0, 1, 2, 3, 4, 255]),
                    flood=rng.choice([0, 0, 1, 2]), luck=rng.randrange(4), loss=rng.randrange(2), debt=rng.randrange(2))
    wrong, times, lengths = [], [], []
    for k, n in enumerate((1, 2, 4, 5, 6, 14, 15, 16, 24, 25, 25, 25)):
        most = (255, 256, 511, 1000, 1023, 2047, 9999, 300, 5000, 9999, 255, 4096)[k]
        poke_years(lab, [year(rng.randrange(most + 1), rng.randrange(most + 1)) for _ in range(n - 1)] + [year(most, most)])
        stat = lab.m.e3ram[RAM_WORLD]
        for name, v in (("S_TERM", 0 if n < 11 and k % 2 else 1 + k % 3), ("S_CHANCE", rng.randrange(256)), ("S_LAND", k % 6), ("S_LNUM", rng.randrange(256)), ("S_LEVEL", k % 3), ("S_FOCUS", k % 4),
                        ("S_WON", rng.choice([0, n])), ("S_FINAL", rng.randrange(6) if n == 25 else 0)):
            stat[STATS + lab.sym[name]] = v
        for name, v in (("YEAR", n if k % 2 else 255), ("DEBT", k % 3), ("POP", rng.randrange(256)), ("FUNDS", rng.randrange(256))):
            lab.m.ram[z(name)] = v
        lab.m.ram[z("POP") + 1], lab.m.ram[z("FUNDS") + 1] = rng.randrange(8), rng.randrange(39)
        card()
        was, w = kept(), ram_world(lab)
        lab.press("L")
        times.append(code_wait(lab))
        text = letters.pack(report_of(lab))
        lengths.append(len(text))
        lab.frames(3)
        if not code_ok(lab, text) or kept() != was or ram_world(lab) != w:
            wrong.append((n, most, code_ok(lab, text), kept() == was))
        lab.press("L")
        chart_wait(lab)
    r.append((not wrong and max(lengths) == 124, f"twelve made-up towns of 1 to 25 years, {min(lengths)} to {max(lengths)} letters, each square for square, and the town untouched" + (f"; NOT: {wrong}" if wrong else "")))
    r.append((max(times) < 240, f"a code is whole {min(times)} to {max(times)} frames after the stick is pushed"))

    lab.m.ram[z("DEBT")] = 0
    card()                                                      # by themselves, as after the final grade
    lab.press("L"); code_wait(lab)
    lab.frames(1700)
    stays = lab.z("room") == 3
    lab.m.e3ram[RAM_WORLD][STATS + lab.sym["S_CHFIN"]] = 1
    first = lab.n
    while lab.z("room") == 3 and lab.n - first < 2500:
        lab.frame()
    r.append((stays and 1200 < lab.n - first < 1600 and lab.z("CARD") >= lab.sym["FIN_CLEAR"], f"it stays while a player has it, and after the final grade goes on by itself in {lab.n - first} frames"))
    lab.press(fire=True)
    lab.frames(60)
    card()
    lab.press("L"); code_wait(lab)
    leave_town(lab)
    r.append((lab.z("room") == 0 or lab.z("nextroom") == 0, "RESET, held, is the title screen from here too"))
    lab.frames(60)
    r.append((title_text(lab)[0][:7] == TITLE[0][:7], "and the title is drawn whole"))
    lab.finish(r)


def made_up(rng, base, blocks, share):
    """The land with a share of the lots of some blocks built on, by chance."""
    w = [list(row) for row in base]
    for b in blocks:
        for y in range(b // 8 * 8, b // 8 * 8 + 8):
            for x in range(b % 8 * 12, b % 8 * 12 + 12):
                if w[y][x] != town.WATER and rng.random() < share:
                    k = rng.choice([town.ROAD] * 6 + [town.HOUSE] * 6 + [town.SHOP, town.SHOP, town.WORKS, town.WORKS, town.POWER, town.PARK, town.FIRE, town.LEVEE, town.SCHOOL, town.HEALTH])
                    if k not in (town.ROAD, town.POWER, town.LEVEE):
                        k |= rng.randrange(4 if k <= town.WORKS else 3) << 4
                        k |= (town.VIEW if k & 15 == town.HOUSE and rng.random() < .5 else 0) | (0x40 if rng.random() < .1 else 0)
                    w[y][x] = k
    return w


def map_codes(r, cases):
    """The codes after the report's: the town itself. cases: names of the worlds below."""
    lab = Lab(ROM, SYM)
    start(lab)
    lab.frames(60)
    rng = random.Random(5)
    base = ram_world(lab)
    S = lambda n: lab.m.e3ram[RAM_WORLD][STATS + lab.sym[n]]
    z = lambda n: lab.sym[n] & 0x7F
    kept = lambda: [lab.m.ram[a] for a in list(range(z("TOOL"), z("CARD"))) + list(range(z("SLOT"), z("SIMZP_END"))) + [z("SPEED")]]
    corners = [list(row) for row in base]
    corners[0][0] = corners[63][95] = town.ROAD
    sea = [[town.WATER] * town.WW for _ in range(town.WH)]
    sea[8][12] = town.HOUSE | 0x30
    worlds = {"bare land": lambda: base, "a road in two far corners": lambda: corners, "one house in the sea": lambda: sea,
              "8 whole blocks": lambda: made_up(rng, base, range(20, 28), 1), "a third of 40 blocks": lambda: made_up(rng, base, range(24, 64), .3),
              "every lot of the world": lambda: made_up(rng, base, range(64), 1)}

    def report_code():
        lab.m.ram[z("CARD")] = 1
        while lab.z("CARD") <= lab.sym["CARD_PIECES"]:
            lab.frame()
        lab.press("L")
        code_wait(lab)

    def turn(way):
        """The stick to one side, and frames until that code is whole."""
        first = lab.n
        lab.press(way)
        while lab.z("room") != lab.sym["ROOM_CODE"] or lab.z("QST") != lab.sym["QS_DONE"]:
            lab.frame()
            if lab.n - first > 5000:
                raise SystemExit(f"no code: room {lab.z('room')}, card {lab.z('CARD')}, step {lab.z('QST')}, page {S('S_CPAGE')} of {S('S_CPARTS')}")
        return lab.n - first

    for name in cases:
        w = worlds[name]()
        poke_world(lab, w)
        lab.m.e3ram[RAM_WORLD][STATS + lab.sym["S_CHANCE"]] = rng.randrange(256)
        lab.m.ram[z("YEAR")] = rng.randrange(100)
        was = kept()
        report_code()
        size = len(city_codes.pack(w))
        if size > city_codes.PART * city_codes.PARTS:
            turn("R")
            said = lab.text(64, G).strip()
            lab.press("R"); lab.frames(60)
            r.append((said == "THE TOWN IS TOO BIG" and lab.text(0, G)[:11] == "REPORT CARD" and ram_world(lab) == w and kept() == was, f"{name}: {size} bytes are more than the codes hold, and the page says {said!r}"))
        else:
            want = city_codes.codes(w, S("S_CHANCE"), lab.z("YEAR"))
            took, wrong = [], []
            for i, text in enumerate(want):
                took.append(turn("R"))
                if not code_ok(lab, text) or lab.text(64, G).strip() != f"THE MAP: CODE {i + 1} OF {len(want)}":
                    wrong.append(i + 1)
            lab.press("R"); lab.frames(60)
            r.append((not wrong and lab.text(0, G)[:11] == "REPORT CARD" and ram_world(lab) == w and kept() == was,
                      f"{name}: {size} bytes in {len(want)} code{'s' * (len(want) > 1)}, square for square the model's, the first in {took[0]} frames, then the report card, and the town untouched" + (f"; NOT {wrong}" if wrong else "")))
        lab.press(fire=True); lab.frames(60)

    if "8 whole blocks" in cases:                               # the stick, at any moment
        w = ram_world(lab)
        want = city_codes.codes(w, S("S_CHANCE"), lab.z("YEAR"))
        report_code()
        text = letters.pack(report_of(lab))
        lab.frames(700)                                         # packed under the report
        ok = lab.z("QST") == lab.sym["QS_DONE"] and code_ok(lab, text)
        quick = turn("R")
        r.append((ok and code_ok(lab, want[0]) and quick < 140, f"the town is packed while the report is on show, and its first code then takes {quick} frames"))
        turn("R")
        two = code_ok(lab, want[1])
        turn("L")
        one = code_ok(lab, want[0])
        lab.press("L"); code_wait(lab)
        zero = code_ok(lab, text)
        lab.press("L"); chart_wait(lab)
        r.append((two and one and zero and S("S_CHART") == 2, "left goes back a code at a time, to the report and the last chart"))
        lab.press(fire=True); lab.frames(60)
        report_code()
        text = letters.pack(report_of(lab))                     # (the town has gone on)
        lab.press("R"); lab.frames(20)
        said = lab.text(64, G).strip()
        lab.press("L"); code_wait(lab)
        zero = code_ok(lab, text)
        lab.press("R"); lab.frames(30)
        lab.press(fire=True); lab.frames(150)
        r.append((said == "PACKING THE TOWN'S MAP" and zero and lab.z("room") == lab.sym["ROOM_BLOCK"] and lab.z("CARD") == 0 and lab.text(72, G) != town.CHART_HINT, f"while it is being packed the page says {said!r}, left is the report again ({zero}) and fire the block ({lab.text(72, G)!r})"))
    lab.finish(r)


def maps_small(r):
    map_codes(r, ["bare land", "a road in two far corners", "one house in the sea", "8 whole blocks"])


def maps_large(r):
    map_codes(r, ["a third of 40 blocks", "every lot of the world"])


def colours(r):
    """The picture in the town's colour, the two lines in blue and white."""
    lab = Lab(ROM, SYM)
    blue, white, green, pale = (lab.sym[n] for n in ("TEXT_COL", "INFO_COL", "GREEN", "TEXT_GREEN"))

    def seen():
        """The colours of the picture, the first line and the second."""
        cols = on_screen(lab)[1]
        return [sorted({c for y in range(a, b) for c in cols.get(y, ())}) for a, b in ((0, 64), (64, 72), (72, 80))]

    def poke(**k):
        for n, v in k.items():
            lab.m.ram[lab.sym[n] & 0x7F] = v

    lab.frames(40)
    lab.press(fire=True)
    lab.frames(20)
    r.append((lab.z("room") == 1 and "SURVEYING" in lab.text(32, G) and seen()[0] == [white], "while the land is drawn its line of text is white"))
    laid_out(lab)
    lab.frames(40)
    for picture in (1, 0):
        poke(flicker=picture)
        wrong = []
        for people, debt in ((0, 0), (9, 0), (10, 0), (39, 0), (40, 0), (199, 0), (200, 0), (255, 0), (256, 0), (999, 0), (0, 1), (256, 1)):
            poke(POP=people & 255, DEBT=debt, MCLK=0)
            lab.m.ram[(lab.sym["POP"] & 0x7F) + 1] = people >> 8
            lab.frames(9)
            if seen() != [[town.town_colour(people, debt)], [blue], [white]]:
                wrong.append((people, debt, seen()))
        r.append((not wrong, f"{('scanlines', 'solid')[picture]}: the picture is brown, yellow from 10 people, green from 40, violet from 200 and red in debt; the first line blue and the second white" + (f"; NOT {wrong[:2]}" if wrong else "")))
    poke(DEBT=0, POP=12, MCLK=0)
    lab.m.ram[(lab.sym["POP"] & 0x7F) + 1] = 0
    yellow = town.town_colour(12)
    got = []
    inputs = lab.m.set_inputs
    for mono, want in ((True, [[green], [pale], [white]]), (False, [[yellow], [blue], [white]])):
        lab.m.set_inputs = lambda *a, **k: inputs(*a, **dict(k, bw=mono))
        poke(POP=12, MCLK=0)
        lab.frames(9)
        got.append(seen() == want)
    r.append((all(got), "the TV type switch at black and white: greens and white, and back"))
    pages = []
    for name, card, dx, want in (("office", "OFFICE_FIRST", 0, [blue, white]), ("map", "MAP_FIRST", 0, [white, blue]), ("report card", 1, 0, [white, white]), ("chart", "CH_FIRST", 0, [white, blue])):
        poke(CARD=card if card == 1 else lab.sym[card], DX=0, DY=0)
        lab.frames(110)
        poke(POP=12)                            # the bare land has nobody, and the count says so
        lab.frames(9)
        if seen() != [[yellow]] + [[c] for c in want]:
            pages.append((name, seen()))
        poke(DX=0)
        lab.press(fire=True)
        poke(CARD=0, DX=0, DY=0, TD=0x3F)
        lab.frames(60)
    r.append((not pages, "the office has the town's lines; under the map and the charts it is what there is to know in white, then what to press in blue; the report card's are both white" + (f"; NOT {pages}" if pages else "")))
    lab.finish(r)


def bankrupt(r):
    """A bankrupt town: its news, its end, and every way on from there."""
    lab = Lab(ROM, SYM)
    start(lab)
    lab.frames(40)
    stat = lab.m.e3ram[RAM_WORLD]

    def poke(**k):
        for n, v in k.items():
            lab.m.ram[lab.sym[n] & 0x7F] = v

    def until(card, limit=600):
        n = 0
        while lab.z("CARD") != lab.sym[card] and n < limit:
            lab.frame(); n += 1
        return n

    def lines():
        return [lab.text(row, G) for row in range(0, 80, 8)]

    def end(year):
        want = town.end_text(year)
        return lab.z("room") == lab.sym["ROOM_BLOCK"] and lab.z("CARD") == lab.sym["END_SHOWN"] and lines() == [want.get(row, " " * 24) for row in range(0, 80, 8)]

    def go_bust(year):
        poke(YEAR=year, DEBT=2, MSG=200, NETS=1)
        lab.m.ram[lab.sym["TD"] & 0x7F] |= 0x3F
        stat[STATS + lab.sym["S_HISTN"]] = min(year - 1, town.GOAL_YEAR)
        stat[STATS + lab.sym["S_NEXTY"]] = year if year <= town.GOAL_YEAR else 0

    go_bust(2)
    lab.frames(60)
    news = lab.text(72, G)[:12]
    took = 60 + until("END_SHOWN")
    r.append((news == "BANKRUPT    " and 200 <= took <= 260 and end(2) and stat[STATS + lab.sym["S_HISTN"]] == 2, f"the news, and after {took} frames the end: {' / '.join(' '.join(x.split()) for x in lines() if x.strip())}, the last year kept"))
    lab.press(fire=True)
    r.append((end(2) and lab.z("nextroom") == 255, "fire at once does nothing"))
    lab.frames(400)
    r.append((end(2), "it stays"))
    seen = []
    lab.press("R"); lab.frames(60); seen.append(lab.text(0, G)[:11] == "REPORT CARD")
    lab.press(fire=True); until("END_SHOWN"); lab.frames(2); seen.append(end(2))
    lab.press("L"); lab.frames(60); seen.append(lab.text(0, G)[:11] == "REPORT CARD")
    lab.press("R"); chart_wait(lab); seen.append(lab.text(0, G)[:6] == "PEOPLE")
    lab.press(fire=True); until("END_SHOWN"); lab.frames(2); seen.append(end(2))
    lab.press("R"); lab.frames(60); lab.press("L"); code_wait(lab); seen.append(lab.text(64, G) == "POINT YOUR PHONE AT THIS")
    lab.press(fire=True); until("END_SHOWN"); lab.frames(2); seen.append(end(2))
    r.append((all(seen), f"left or right is the report card, then the charts and the codes, and fire on each of those is the end again: {seen}"))
    lab.frames(lab.sym["END_HOLD"])
    lab.press(fire=True); lab.frames(40)
    title = lab.z("room") == 0 and title_text(lab) == TITLE
    lab.press(fire=True)
    laid_out(lab)
    lab.frames(60)
    r.append((title and lab.z("DEBT") == 0 and lab.z("CARD") == 0 and lab.z("YEAR") == 0 and stat[STATS + lab.sym["S_HISTN"]] == 0, "fire there is the title screen, and fire again a new town"))
    go_bust(31)                                 # after the last year that is kept
    lab.frames(20)
    lab.m.ram[lab.sym["CARD"] & 0x7F] = lab.sym["OFFICE_FIRST"]
    lab.frames(60)
    poke(DX=lab.sym["O_BACK"])
    lab.press(fire=True)
    until("END_SHOWN"); lab.frames(2)
    r.append((end(31), "from the office, too, the way back to a bankrupt town is its end: year 31"))
    lab.finish(r)


def the_town(r):
    lab = Lab(ROM, SYM)

    # the title screen
    lab.frames(40)
    got, cols = on_screen(lab)
    text = {d for d in lab.picture() if d[1] >= town.TITLE_ROWS}
    r.append((lab.z("room") == 0 and got == town.title_dots() | text, "the title: the name over a street, dot for dot as it is sent to the TV"))
    sun = town.sunset(town.SUNSET)
    r.append((all(cols.get(y) == {c} for y, c in enumerate(sun)) and all(cols[y] == {lab.sym["TEXT_COL"]} for y in range(47, 80)),
              f"each row of it in its own colour, {len(set(sun))} of them, and the choices in the text's"))
    for stick in "DDDDR":
        lab.press(stick)
    lab.frames(6)
    got, cols2 = on_screen(lab)
    text = {d for d in lab.picture() if d[1] >= town.TITLE_ROWS}
    r.append((lab.z("flicker") == 0 and got == town.title_dots() | text and cols2 == cols, "and the same in scanlines"))
    for stick in "RUUUU":
        lab.press(stick)
    lab.frames(6)
    r.append((title_text(lab) == TITLE and lab.z("flicker") == 1, f"under it: {' / '.join(' '.join(x.split()) for x in title_text(lab))}"))
    lab.press("R"); lab.frames(6)
    hard = lab.text(47, G)
    lab.press("R"); lab.frames(6)
    still = lab.text(47, G)
    lab.press("L"); lab.press("L"); lab.press("L"); lab.frames(6)
    easy = lab.text(47, G)
    lab.press("R"); lab.frames(6)
    r.append((hard == still == "> LEVEL     HARD   $1500" and easy == "> LEVEL     EASY   $3000" and title_text(lab) == TITLE,
              f"left and right choose the level: {hard[12:]!r}, {easy[12:]!r}, and back to normal"))
    lab.press("D"); lab.press("L"); lab.press("L"); lab.frames(6)
    terms = [title_text(lab)[1]]
    for _ in range(4):
        lab.press("R"); lab.frames(6)
        terms.append(title_text(lab)[1])
    lab.press("L"); lab.press("L"); lab.frames(6)
    want = [f"> YEARS     {y} GOAL {n:4d}" for y, n, _, _ in town.TERMS]
    r.append((terms == want + want[-1:] and title_text(lab)[1] == want[1], "down, the years: " + ", ".join(" ".join(t[12:].split()) for t in want) + ", and back to 25"))
    lab.press("D"); lab.press("R"); lab.frames(6)
    learn = title_text(lab)[1:3]
    for _ in range(4):
        lab.press("R")
    lab.frames(6)
    last = title_text(lab)[2]
    for _ in range(5):
        lab.press("L")
    lab.frames(6)
    r.append((learn == ["  YEARS     25 GOAL  200", "> FOCUS     LEARNING    "] and last == "> FOCUS     ALL ROUND   "
              and title_text(lab)[2] == "> FOCUS     MONEY       ", f"down, then left and right, chooses the focus: {learn[1][12:]!r} to {last[12:]!r}, and back to money"))
    lab.press("D")
    lands = []
    for _ in range(len(town.LANDS)):
        lab.press("R"); lab.frames(6)
        lands.append(title_text(lab)[3])
    for _ in range(len(town.LANDS)):
        lab.press("L")
    lab.frames(6)
    want = [f"> LAND      {l[0]:<12}" for l in town.LANDS[1:]] + ["> LAND      NO. 000     "]
    r.append((lands == want and title_text(lab)[3] == "> LAND      RIVER BEND  ",
              "down again, the land: " + ", ".join(l[12:].strip() for l in lands) + ", and back to the first"))
    lab.press("D"); lab.press("R"); lab.frames(6)
    scan = (title_text(lab)[3:], lab.z("flicker"))
    lab.press("L")
    for _ in range(5):
        lab.press("U")
    lab.frames(6)
    r.append((scan == (["  LAND      RIVER BEND  ", "> PICTURE   SCANLINES   "], 0) and title_text(lab) == TITLE and lab.z("flicker") == 1,
              "and down again, the picture: scanlines, and back to solid"))
    lab.press(fire=True)

    t = town.Town(town.world())
    bad = []                                # frames where the two differed

    def word(name):
        return lab.z(name) + 256 * lab.z(name, 1)

    def sync():
        """Step the model to where the cartridge is, and compare."""
        want = (lab.z("YEAR"), lab.z("MON"), lab.z("SWX"), lab.z("SWY"))
        for _ in range(town.WW * town.WH * 3):
            if (t.year, t.mon, t.x, t.y) == want:
                break
            t.step()
        else:
            bad.append((lab.n, "the model never reached", want))
            return
        if ram_world(lab) != t.w:
            bad.append((lab.n, "worlds differ"))
        if (word("POP"), word("SHOPS"), word("WORKS"), lab.z("STN")) != (t.pop, t.shops, t.works, t.stn):
            bad.append((lab.n, "counts differ"))
        if [lab.z("WANT", i) for i in range(3)] + [lab.z("POWOK")] != t.want + [t.powok]:
            bad.append((lab.n, "needs differ"))
        if (word("FUNDS"), lab.z("RATE"), lab.z("DEBT")) != (t.funds, t.rate, t.debt):
            bad.append((lab.n, "money differs", (word("FUNDS"), lab.z("RATE"), lab.z("DEBT")), (t.funds, t.rate, t.debt)))
        kept = lab.m.e3ram[RAM_WORLD][STATS:STATS + 16]
        got = [kept[i] + 256 * kept[i + 1] for i in range(0, 10, 2)] + [kept[10], kept[15]]
        want = list(t.then) + [t.tax, t.keep, 5 if t.grade is None else t.grade, t.won]
        if got != want:
            bad.append((lab.n, "kept numbers differ", got, want))

    def frame(*a, **k):
        lab.frame(*a, **k)
        sync()

    def frames(n):
        for _ in range(n):
            frame()

    def push(stick):
        for _ in range(3):
            frame(stick)
        frames(3)

    def cursor_lot():
        return lab.z("BX") * 12 + lab.z("CX"), lab.z("BY") * 8 + lab.z("CY")

    def goto(x, y):
        for _ in range(300):
            cx, cy = cursor_lot()
            if (cx, cy) == (x, y):
                return
            push("R" if cx < x else "L" if cx > x else "D" if cy < y else "U")
        raise SystemExit(f"the cursor never reached {x}, {y}")

    def tool(name):
        for _ in range(len(town.TOOLS)):
            if lab.z("TOOL") == TOOL[name]:
                return
            for _ in range(3):
                frame(select=True)
            frames(3)
        raise SystemExit(f"SELECT never reached {name}")

    def use():
        """Fire, and give the model the same at the moment the cartridge acts:
        the start of the first frame with fire let go. -> did the model do it?"""
        for _ in range(3):
            frame(fire=True)
        x, y = cursor_lot()
        done = t.use(lab.z("TOOL"), x, y)
        frames(3)
        return done

    def months(n):
        """Frames until n more months have passed."""
        for _ in range(n):
            was = lab.z("MON")
            while lab.z("MON") == was and not t.bankrupt:
                frame()

    def settle():
        """Frames until nothing waits to be drawn."""
        for _ in range(300):
            frame()
            if lab.z("QN") == 0 and lab.z("DY") == 8 and lab.z("TD") == 0:
                return True
        return False

    def picture_ok(what):
        ok = settle()
        bx, by, cx, cy = lab.z("BX"), lab.z("BY"), lab.z("CX"), lab.z("CY")
        got = {p for p in lab.picture() if p[1] < 64 and not (p[0] // 8 == cx and p[1] // 8 == cy)}
        got -= town.car_places(t.w, bx, by)         # the cars are for show: the cars' own checks look at them
        want = town.render(t.w, bx, by, skip={(cx, cy)})
        r.append((ok and got == want, f"{what}: the picture is the model's, dot for dot"
                  + ("" if got == want else f" ({len(got ^ want)} dots differ)")))

    def text_ok(what):
        settle()
        top, low = lab.text(64, G), lab.text(72, G)
        h, s_, w_ = (c if on else " " for c, on in zip("HSW", t.want))
        need = f"NEED {h}{s_}{w_} " + ("   " if t.powok else "PWR")
        money = f" ${t.funds:04d} P{t.pop:04d}"
        r.append((top[12:] == money and low[12:] == need, f"{what}: the text says {top[12:]!r} and {low[12:]!r}"))

    def office(line):
        """Open the town office and put the mark on a line: 0 tax, 1 report
        card, 2 survey map, 3 pace, 4 a new town, 5 back to the town."""
        tool("OFFICE")
        for _ in range(3):
            frame(fire=True)
        office_wait()
        for _ in range(line):
            push("D")
            office_wait()

    def office_wait():
        for _ in range(100):
            frame()
            if lab.z("CARD") == lab.sym["OFFICE_SHOWN"]:
                frames(2)
                return
        raise SystemExit("the town office was never drawn")

    def office_text():
        return [lab.text(row, G) for row in town.OFFICE_ROWS]

    def tax(by):
        """In the office, on the tax line: push the rate up or down one. -> done?"""
        done = t.retax(by)
        push("R" if by > 0 else "L")
        office_wait()
        return done

    def leave():
        for _ in range(5 - lab.z("DX")):
            push("D")
            office_wait()
        for _ in range(3):
            frame(fire=True)
        frames(3)

    def card_ok(what):
        """Ask for the report card, read it, and put the block back."""
        office(1)
        for _ in range(3):
            frame(fire=True)
        frames(30)
        at = (lab.z("SWX"), lab.z("SWY"), lab.z("MSG"))
        frames(60)
        got = [lab.text(row, G) for row in range(0, 80, 8)]
        want = t.card()
        r.append((got == want, f"{what}, the report card is the model's: " + " / ".join(" ".join(g.split()) for g in got)
                  + ("" if got == want else f"; WANTED {want}")))
        stray = [d for d in lab.picture() if d[1] % 8 >= 5]
        r.append((not stray, f"and nothing of the block shows between its lines ({len(stray)} stray dots)"))
        r.append(((lab.z("SWX"), lab.z("SWY"), lab.z("MSG")) == at and lab.z("CARD") == CARD_DONE, "and the town waits while it is up"))
        for _ in range(3):
            frame(fire=True)
        frames(3)
        r.append((lab.z("CARD") == 0, "fire puts the block back"))
        picture_ok("after the card")
        text_ok("and")

    def map_ok(show=0):
        """Ask for the survey map, move its mark, and go to the block marked.
        With `show`, ask it for the blocks that service serves: the test
        first says which blocks those are, to the cartridge and the model
        alike, since this town has no services of its own."""
        shown = lab.sym["MAP_SHOWN"]

        def wait():
            for _ in range(300):
                frame()
                if lab.z("CARD") == shown:
                    frames(2)
                    return
            raise SystemExit("the survey map was never drawn")

        def dots_ok():
            want = town.map_dots(t.w)
            if t.show:
                want ^= town.reach_dots(t.cover[t.show - 1])
            if not lab.z("BLINK") & 0x10:
                want ^= town.block_dots(lab.z("BX"), lab.z("BY"))
            return {d for d in lab.picture() if d[1] < 64} == want

        def name():
            what = f"{town.KINDS[town.SERVICES[t.show - 1]]} REACH" if t.show else "SURVEY MAP"
            return f"{what:<16}BLOCK {'ABCDEFGH'[lab.z('BX')]}{lab.z('BY') + 1}"

        office(2)
        if show:
            for by, mask in enumerate((0x18, 0x3C, 0x7E, 0x99, 0x01, 0x80, 0x00, 0xFF)):
                lab.m.e3ram[RAM_WORLD][STATS + lab.sym["S_COVER"] + 8 * (show - 1) + by] = t.cover[show - 1][by] = mask
            for _ in range(show):
                push("R"); office_wait()
            t.show = show
            r.append((office_text() == t.office(2) and lab.m.e3ram[RAM_WORLD][STATS + lab.sym["S_SHOW"]] == show,
                      f"right on the map's line chooses what it shows: {office_text()[3].strip()!r}"))
        for _ in range(3):
            frame(fire=True)
        first = lab.n
        wait()
        took = lab.n - first
        at = (lab.z("SWX"), lab.z("SWY"))
        r.append((dots_ok(), (f"the map of {town.SHOWS[show]}: the blocks served are turned over, lit with what is built dark"
                              if show else "the survey map is the model's, a dot a lot, with the block marked") + f"; drawn in {took} frames"))
        r.append((lab.text(64, G) == name() and lab.text(72, G) == "STICK: BLOCK    FIRE: GO",
                  f"under it: {lab.text(64, G)!r} and {lab.text(72, G)!r}"))
        seen = set()
        for _ in range(40):
            frame()
            seen.add(bool(lab.z("BLINK") & 0x10))
            if not dots_ok():
                seen.add("wrong")
        r.append((seen == {True, False}, "the mark blinks, and the map under it stays right"))
        was = (lab.z("BX"), lab.z("BY"))
        side = -1 if was[0] == town.NBX - 1 else 1
        push("R" if side > 0 else "L"); wait()
        push("D"); wait()
        now = (lab.z("BX"), lab.z("BY"))
        r.append((now == (was[0] + side, was[1] + 1) and dots_ok() and lab.text(64, G) == name(),
                  f"{'right' if side > 0 else 'left'} and down move the mark a block: {lab.text(64, G)[16:]!r}"))
        for _ in range(9):
            push("R")
        for _ in range(9):
            push("U")
        wait()
        r.append(((lab.z("BX"), lab.z("BY")) == (7, 0) and dots_ok() and lab.text(64, G) == name(),
                  f"and it stops at the world's edge: {lab.text(64, G)[16:]!r}"))
        r.append(((lab.z("SWX"), lab.z("SWY")) == at, "the town waits while the map is up"))
        for _ in range(3):
            frame(fire=True)
        frames(3)
        r.append((lab.z("CARD") == 0 and (lab.z("BX"), lab.z("BY")) == (7, 0), "fire goes to the block marked"))
        picture_ok("there")
        text_ok("and")
        if show:                        # and back to the plain map
            office(2)
            for _ in range(show + 1):
                push("L"); office_wait()
            t.show = 0
            r.append((office_text() == t.office(2) and lab.m.e3ram[RAM_WORLD][STATS + lab.sym["S_SHOW"]] == 0,
                      "left on the map's line, and once more than needed: PLAIN, and no further"))
            leave()

    CARD_DONE = lab.sym["CARD_PIECES"] + 1
    laid_out(lab)
    sync()
    r.append((lab.z("room") == 2 and not bad and t.w == town.world(), "it starts on bare land, RIVER BEND as the model draws it: a river, a lake and woods, nothing built"))
    r.append((t.funds == town.START_FUNDS and lab.text(64, G) == "ROAD     $10 $2000 P0000", f"with $2000: {lab.text(64, G)!r}"))
    picture_ok("at the start")
    for solid in (1, 0):                                        # and as it is sent to the TV
        lab.m.ram[lab.sym["flicker"] & 0x7F] = solid
        got, cols = on_screen(lab)
        r.append((got == lab.picture() and all(cols.get(y) == {town.town_colour(0)} for y in range(64))
                  and all(cols.get(y) == {lab.sym["TEXT_COL" if y < 72 else "INFO_COL"]} for y in range(64, 80)),
                  f"{'solid' if solid else 'in scanlines'}, the TV gets the block in a camp's brown, the tool's line in blue and the lot's in white"))
    lab.m.ram[lab.sym["flicker"] & 0x7F] = 1
    names = []
    for name, kind, cost in town.TOOLS:
        tool(name)
        settle()
        names.append(lab.text(64, G)[:12])
    want = [f"{n:<10}{town.START_RATE}%" if n.startswith("TAX") else f"{n:<12}" if k is None else f"{n:<7}{'$' + str(c):>5}"
            for n, k, c in town.TOOLS]
    r.append((names == want, "SELECT goes through the tools, each with its name: " + ", ".join(" ".join(n.split()) for n in names)
              + ("" if names == want else f"; WANTED {want}")))
    tool("ROAD")
    card_ok("at the start")

    # found a town: a road, houses above it, shops and works below, a power station
    tool("ROAD")
    for x in range(49, 54):
        goto(x, 27); use()
    tool("HOUSE")
    for x in range(49, 53):
        goto(x, 26); use()
    tool("SHOP")
    for x in (49, 50):
        goto(x, 28); use()
    tool("WORKS")
    for x in (52, 53):
        goto(x, 28); use()
    tool("POWER")
    goto(53, 26); use()
    cost = {name: c for name, _, c in town.TOOLS}
    spent = 5 * cost["ROAD"] + 4 * cost["HOUSE"] + 2 * cost["SHOP"] + 2 * cost["WORKS"] + cost["POWER"]
    r.append((not bad and t.funds == town.START_FUNDS - spent,
              f"five roads, four house lots, two shop lots, two works lots and a power station cost ${spent}: ${t.funds} left"))
    wet = max(x for x in range(49) if t.w[27][x] == town.WATER)
    goto(wet, 27)
    was = t.funds
    tool("ROAD")
    done = use()
    r.append((not done and t.funds == was and t.w[27][wet] == town.WATER, "nothing is built on water, and nothing is charged"))
    picture_ok("with the town laid out")
    text_ok("then")

    months(1)                               # to a month's start
    first, m0 = lab.n, t.year * 12 + t.mon
    months(3)
    per_month = (lab.n - first) / (t.year * 12 + t.mon - m0)
    r.append((lab.z("SPEED") == 120 and 119 <= per_month <= 124,
              f"a month, a pass over all 6,144 lots, is held to {per_month:.1f} frames: {per_month / 60:.1f} seconds"))
    lab.m.ram[lab.sym["SPEED"] & 0x7F] = 0      # from here as fast as the 6507 can, to keep the test short
    t.pace = 2                                  # which the office calls FAST
    first, m0 = lab.n, t.year * 12 + t.mon
    months(3)
    flat = (lab.n - first) / (t.year * 12 + t.mon - m0)
    r.append((flat < 60, f"flat out, with this small town, a pass takes about {flat:.0f} frames: {flat / 60:.2f} seconds"))

    while t.year < 1:
        frame()
    y1 = t.funds
    r.append((not bad and t.net != 0, f"the first year's end: tax less upkeep is {t.net:+d}, and the funds are ${y1}"))
    settle()
    news = f"YR{t.year:02d} {'-' if t.net < 0 else '+'}{abs(t.net):04d} {town.GRADES[t.grade]}"
    r.append((lab.text(72, G)[:12] == news, f"the year's news: {lab.text(72, G)[:12]!r}"))
    frames(260)
    card_ok("part way through year 2")
    while lab.z("MSG"):         # a fire's news may be up
        frame()
    settle()
    r.append((lab.text(72, G)[:10] == "ON WATER  ", f"which gives way to the lot's name: {lab.text(72, G)[:12]!r}"))
    while t.year < 3:
        frame()
    r.append((not bad and t.pop >= 5 and t.net == t.tax - t.keep,   # so small a town does not pay for its power station
              f"after three years: people {t.pop}, shops {t.shops}, works {t.works}, ${t.funds}, {t.net:+d} a year"))
    picture_ok("with the town grown")
    text_ok("then")
    card_ok("after three years")
    map_ok()
    map_ok(2)

    # tax: up to 9, and no further
    office(0)
    at = (lab.z("SWX"), lab.z("SWY"), lab.z("MSG"))
    r.append((office_text() == t.office(0), "the town office: " + " / ".join(" ".join(g.split()) for g in office_text())))
    stray = [d for d in lab.picture() if d[1] < 64 and d[1] % 8 >= 5]
    r.append((not stray, f"and nothing of the block shows between its lines ({len(stray)} stray dots)"))
    push("D"); office_wait(); push("D"); office_wait()
    r.append((office_text() == t.office(2), f"down twice moves the mark: {office_text()[3].strip()!r}"))
    for _ in range(5):
        push("D"); office_wait()
    for _ in range(7):
        push("U"); office_wait()
    r.append((office_text() == t.office(0) and (lab.z("SWX"), lab.z("SWY"), lab.z("MSG")) == at,
              "the mark stops at the last line and the first, and the town waits while the office is up"))
    for _ in range(4):
        tax(+1)
    refused = not tax(+1)
    r.append((t.rate == 9 == lab.z("RATE") and refused and office_text() == t.office(0),
              f"right on the tax line, four times: {office_text()[1].strip()!r}, and no higher"))
    # the pace: a month takes at least 240 frames, 120 or 60
    for _ in range(3):
        push("D"); office_wait()
    lab.m.ram[lab.sym["SPEED"] & 0x7F] = town.PACES[1][1]       # the test has had it at 0, to be quick
    push("U"); office_wait(); push("D"); office_wait()          # so that the word is drawn again
    t.pace = 1
    words = [(office_text() == t.office(3), True, office_text()[4].split()[-1])]
    for stick, pace in (("R", 2), ("R", 2), ("L", 1), ("L", 0), ("L", 0), ("R", 1)):
        push(stick); office_wait()
        t.pace = pace
        words.append((office_text() == t.office(3), lab.z("SPEED") == town.PACES[pace][1], office_text()[4].split()[-1]))
    r.append((all(w[0] and w[1] for w in words), "the pace's line, then right, right, left, left, left, right: " + ", ".join(w[2] for w in words)))
    push("R"); office_wait()
    t.pace = 2
    leave()
    r.append((lab.z("CARD") == 0, "BACK TO TOWN puts the block back"))
    picture_ok("after the office")
    months(1)
    begun, was = [], lab.z("MCLK")          # the frames where a month begins: its clock goes back to 0
    while len(begun) < 5:
        frame()
        if lab.z("MCLK") < was:
            begun.append(lab.n)
        was = lab.z("MCLK")
    each = [b - a for a, b in zip(begun[1:], begun[2:])]     # (the first is short by the time the office was up)
    fast = sum(each) / len(each)
    office(3)
    push("L"); office_wait()
    t.pace = 1
    back = office_text() == t.office(3) and lab.z("SPEED") == town.PACES[1][1]
    leave()
    lab.m.ram[lab.sym["SPEED"] & 0x7F] = 0      # and flat out again, to keep the test short
    t.pace = 2
    # the pace is the least a month may take: a town this size needs more than FAST's 60 frames
    r.append((59 <= min(each) and fast < 100 and back, f"at FAST a month of this town is {fast:.1f} frames, where NORMAL's is 120; then back to NORMAL"))
    pop = t.pop
    while t.pop >= t.then[0] and t.year < 6:
        frame()
    card_ok("with people leaving")
    while t.year < 6:
        frame()
    r.append((not bad and t.pop < pop, f"three years at 9: people leave, {pop} down to {t.pop}; the year brought {t.net:+d}"))
    r.append((t.grade >= 1, f"and the grade is {town.GRADES[t.grade]}, since the people did not go up"))

    # ruin: no tax, and everything spent
    office(0)
    for _ in range(9):
        tax(-1)
    refused = not tax(-1)
    r.append((t.rate == 0 == lab.z("RATE") and refused and office_text() == t.office(0), "left on the tax line: down to 0%, and no lower"))
    leave()
    spots = [(x, y) for y in (29, 30, 31) for x in range(49, 68) if t.w[y][x] == town.GRASS]
    for name in ("POWER", "PARK", "ROAD"):
        tool(name)
        while t.funds >= town.TOOLS[TOOL[name]][2]:
            goto(*spots.pop(0)); use()
    tool("CLEAR")
    if t.funds >= 5:            # the road just laid
        use()
    r.append((not bad and t.funds < 5 and not use(), f"everything spent: ${t.funds} left, and the next thing is refused"))
    year = t.year
    spent_debt = t.debt
    while not t.bankrupt and t.year < year + 4:
        frame()
    # A year may end while the money is being spent, and count as the first in debt.
    r.append((t.bankrupt and t.year == year + 2 - spent_debt and not bad, f"two year ends in debt: bankrupt in year {t.year}"))
    settle()
    r.append((lab.text(72, G)[:12] == "BANKRUPT    ", f"the news: {lab.text(72, G)[:12]!r}"))
    at = (lab.z("SWX"), lab.z("SWY"))
    was = [row[:] for row in t.w]
    use()
    while lab.z("CARD") != lab.sym["END_SHOWN"] and not bad:
        frame()
    r.append((not bad and (lab.z("SWX"), lab.z("SWY")) == at and t.w == was, "the rules have stopped, and nothing more can be built"))
    lines = [lab.text(row, G) for row in range(0, 80, 8)]
    want = town.end_text(t.year)
    r.append((lines == [want.get(row, " " * 24) for row in range(0, 80, 8)], "the end: " + " / ".join(" ".join(x.split()) for x in lines if x.strip())))
    lab.press("R"); lab.frames(60)
    got = [lab.text(row, G) for row in range(0, 80, 8)]
    r.append((got == t.card(), "right is the report card, the model's: " + " / ".join(" ".join(g.split()) for g in got)))
    lab.press(fire=True); lab.frames(lab.sym["END_HOLD"] + 40)
    lab.press(fire=True); lab.frames(40)
    r.append((lab.z("room") == 0 and title_text(lab) == TITLE, "fire is the end again, and there the title screen, with the choices as they were"))
    lab.press("L")
    lab.press(fire=True)
    laid_out(lab)
    r.append((ram_world(lab) == town.starter_world() and word("FUNDS") == 3000 and lab.z("DEBT") == 0 and lab.z("YEAR") == 0,
              "the easy level: the starter town laid out, and $3000"))
    leave_town(lab)
    lab.frames(40)
    r.append((lab.text(47, G) == "> LEVEL     EASY   $3000", "RESET: the title remembers easy"))
    lab.press("R"); lab.press("R")
    lab.press(fire=True)
    laid_out(lab)
    r.append((ram_world(lab) == town.world() and word("FUNDS") == 1500, "the hard level: bare land and $1500"))
    r.append((not bad, f"{lab.n} frames: the cartridge and the model agreed after every one"
              + ("" if not bad else f"; NOT: {bad[:3]}")))
    lab.finish(r)


def finished_town(r):
    # a finished town: its one house lot is as big as it gets, so a year
    # with no more people still earns an A
    lab3 = Lab(ROM, SYM)
    start(lab3)
    w = town.world()
    for x, lot in ((54, town.ROAD), (55, town.POWER)):
        w[27][x] = lot
    w[26][54] = town.HOUSE | 3 << 4
    poke_world(lab3, w)
    t3 = town.Town(w)
    t3.x, t3.y = lab3.z("SWX"), lab3.z("SWY")
    lab3.m.ram[lab3.sym["SPEED"] & 0x7F] = 0
    grades = []
    while lab3.z("YEAR") < 2 and lab3.n < 9000:
        was = lab3.z("YEAR")
        lab3.frame()
        if lab3.z("YEAR") != was:
            grades.append(lab3.m.e3ram[RAM_WORLD][STATS + 10])
    while t3.year < 2:
        t3.step()
    lost = int(t3.net < 0)      # a grade lower for a year's loss, and none for standing still: there is no room to grow
    r.append((grades == [lost, lost] and t3.grade == lost and t3.pop == 3,
              f"a town whose only house lot is full size, two years: grades {[town.GRADES[g] for g in grades]}, people still {t3.pop}"))


def city(r):
    # a city over the whole world: streets of houses, shops and works. The
    # worst case for time, and for the size of the year's sums
    lab4 = Lab(ROM, SYM)
    start(lab4)
    w = town.world()
    for y in range(town.WH):
        for x in range(town.WW):
            if w[y][x] == town.WATER:
                continue
            if y % 3 == 1:
                w[y][x] = town.ROAD
            elif y % 3 == 0:
                w[y][x] = town.POWER if x % 16 == 5 else town.HOUSE | 2 << 4
            else:
                w[y][x] = (town.SHOP if x % 2 else town.WORKS) | 1 << 4
    poke_world(lab4, w)
    t4 = town.Town(w)
    t4.x, t4.y = lab4.z("SWX"), lab4.z("SWY")
    lab4.m.ram[lab4.sym["SPEED"] & 0x7F] = 0
    differ, starts, city_news = [], [], ""
    while lab4.z("YEAR") < 2 and lab4.n < 22000:
        was = lab4.z("MON")
        lab4.frame()
        want = (lab4.z("YEAR"), lab4.z("MON"), lab4.z("SWX"), lab4.z("SWY"))
        while (t4.year, t4.mon, t4.x, t4.y) != want:
            t4.step()
        if lab4.z("MSG") == 150 and lab4.z("YEAR") == 1 and lab4.m.e3ram[RAM_WORLD][STATS + 16] == 0:
            city_news = lab4.text(72, G)[:12]
        if lab4.z("MON") != was:
            starts.append(lab4.n)
            kept = lab4.m.e3ram[RAM_WORLD][STATS:STATS + 11]
            if lab4.m.e3ram[RAM_WORLD][STATS + lab4.sym["S_ROB"]] != t4.rob:
                differ.append(-lab4.n)
            got = (lab4.z("POP") + 256 * lab4.z("POP", 1), lab4.z("FUNDS") + 256 * lab4.z("FUNDS", 1),
                   kept[6] + 256 * kept[7], kept[8] + 256 * kept[9], kept[10])
            if got != (t4.pop, t4.funds, t4.tax, t4.keep, 5 if t4.grade is None else t4.grade) or ram_world(lab4) != t4.w:
                differ.append(lab4.n)
    r.append((len(t4.robs) > 5 and all(t4.w[y][x] & 15 == town.SHOP for x, y, _ in t4.robs),
              f"crime: {len(t4.robs)} robberies in the city's two years, all of shops, and the sizes robbed match the model's every month"))
    pass_frames = (starts[-1] - starts[1]) / (len(starts) - 2)
    built = sum(1 for row in w for lot in row if lot & 15 >= town.ROAD)
    lab4.frames(40)
    r.append((lab4.m.e3ram[RAM_WORLD][STATS + 15] == t4.won == 1 and city_news == "NOW A CITY! ",
              f"it is a city at the first year's end, and the news says {city_news!r}"))
    for _ in range(town.T_OFFICE):
        lab4.press(select=True)
    lab4.press(fire=True)
    lab4.frames(30)
    lab4.press("D")
    lab4.frames(10)
    lab4.press(fire=True)
    lab4.frames(60)
    r.append((lab4.text(8, G) == t4.card()[1] == "CITY        CITY IN YR01", f"and the report card: {lab4.text(8, G)!r}"))
    r.append((not differ and t4.year == 2 and t4.tax == town.MAX_SUM,
              f"a city of {built} built lots, two years: the model's every month; people {t4.pop}, tax counted to ${t4.tax}, upkeep ${t4.keep}"))
    r.append((len(t4.fires) > 20, f"with no fire house, {len(t4.fires)} buildings burnt down in the two years"))
    r.append((pass_frames < 860, f"its month takes about {pass_frames:.0f} frames flat out: {pass_frames / 60:.1f} seconds"))
    lab4.finish(r)


def cars(r):
    # cars: a grid of streets with houses, watched for half a minute; then a road lot is cleared
    lab5 = Lab(ROM, SYM)
    start(lab5)
    bx, by = lab5.z("BX"), lab5.z("BY")
    w = ram_world(lab5)
    for y in range(by * 8, by * 8 + 8):
        for x in range(max(0, bx * 12 - 12), min(town.WW, bx * 12 + 24)):
            if w[y][x] != town.WATER:
                w[y][x] = town.ROAD if y % 8 in (1, 5) or x % 12 in (2, 9) else town.HOUSE | 2 << 4
    poke_world(lab5, w)
    lab5.m.ram[lab5.sym["DX"] & 0x7F] = lab5.m.ram[lab5.sym["DY"] & 0x7F] = 0      # draw the block again
    m5, step5, car_at, car_sl, opened, longest = lab5.m, lab5.m.step, lab5.sym["CarStep"], lab5.sym["SL_SIM2"], [], [0]

    def timed():
        if m5.pc == car_at and m5.e3bank is None and m5.e3slice == car_sl:
            opened.append((m5.clk, m5.sp))
        step5()
        while opened and m5.sp > opened[-1][1]:
            longest[0] = max(longest[0], m5.clk - opened.pop()[0])
    m5.step = timed

    def cars_now():
        """The car dots, or None while the block is being drawn. -> (dots, all in a lane and the rest the model's)"""
        if lab5.z("QN") or lab5.z("DY") != 8:
            return None
        now = ram_world(lab5)
        cx, cy = lab5.z("CX"), lab5.z("CY")
        got = {p for p in lab5.picture() if p[1] < 64 and not (p[0] // 8 == cx and p[1] // 8 == cy)}
        want = town.render(now, bx, by, skip={(cx, cy)})
        return got - want, not (want - got) and got - want <= town.car_places(now, bx, by)

    early, most, wrong, jumps, heads, moves, last = 0, 0, 0, 0, set(), 0, None
    HEAD = {(0, -1): ("N", 0, 3), (1, 0): ("E", 1, 3), (0, 1): ("S", 0, 4), (-1, 0): ("W", 1, 4)}

    def watch(n):
        nonlocal early, most, wrong, jumps, moves, last
        for _ in range(n):
            lab5.frame()
            c = cars_now()
            if c is None:
                last = None
                continue
            dots, ok = c
            wrong += not ok
            most = max(most, len(dots))
            if lab5.z("YEAR") == 0 and lab5.z("MON") == 0:
                early += len(dots)
            if last is not None and dots != last:
                off, on = last - dots, dots - last
                if len(off) == 1 and len(on) == 1:          # a car moved: one dot, and in its lane
                    (ax, ay), (zx, zy) = list(off)[0], list(on)[0]
                    head = HEAD.get((zx - ax, zy - ay))
                    if head is None or (ax, ay)[head[1]] % 8 != head[2]:
                        jumps += 1
                    else:
                        heads.add(head[0])
                        moves += 1
                elif len(off) + len(on) != 1:               # or one came, went, or passed under the cursor
                    jumps += 1
            last = dots

    watch(1800)
    r.append((early == 0, "cars: a town with no people counted yet has none"))
    r.append((most == 4 and wrong == 0, f"then up to {most} dots show, every one in a lane of a road, and the rest of the picture is the model's"))
    r.append((jumps == 0 and moves > 1000, f"a car moves a dot at a time and keeps left: {moves} moves, none out of its lane"))
    r.append((heads == set("NESW"), f"and they drive all four ways: {''.join(sorted(heads))}"))
    r.append((longest[0] <= 64 * lab5.sym["B_CAR_TICKS"] - 96, f"a car's move takes {longest[0] / 64:.1f} timer ticks at most, of the {lab5.sym['B_CAR_TICKS']} allowed"))
    lab5.press("U"); lab5.press("U")
    for _ in range(TOOL["CLEAR"]):
        lab5.press(select=True)
    lab5.press(fire=True)
    cx, cy = bx * 12 + lab5.z("CX"), by * 8 + lab5.z("CY")
    cleared = w[cy][cx] == town.ROAD and ram_world(lab5)[cy][cx] == town.GRASS
    lab5.press("D")
    wrong, jumps, last = 0, 0, None
    watch(900)
    r.append((cleared and wrong == 0 and jumps == 0, "with a lot of a street cleared, no dot is left behind and none crosses the gap"))
    lab5.finish(r)


def fire(r):
    # fire: two blocks of streets side by side, one with a fire house
    lab6 = Lab(ROM, SYM)
    start(lab6)
    w = town.world()
    for y in range(24, 32):
        for x in range(48, 72):
            if w[y][x] == town.WATER:
                continue
            if y % 3 == 1:
                w[y][x] = town.ROAD
            elif y % 3 == 0:
                w[y][x] = town.POWER if x % 16 == 5 else town.HOUSE | 2 << 4
            else:
                w[y][x] = (town.SHOP if x % 2 else town.WORKS) | 1 << 4
    w[24][50] = town.FIRE
    poke_world(lab6, w)
    t6 = town.Town(w)
    t6.x, t6.y = lab6.z("SWX"), lab6.z("SWY")
    lab6.m.ram[lab6.sym["SPEED"] & 0x7F] = 0
    differ, news = [], set()
    tunes, hung = {}, 0
    while lab6.z("YEAR") < 8 and lab6.n < 20000:
        was = lab6.z("MON")
        lab6.frame()
        tia = lab6.m.tia
        if tia[0x1A] & 15:                      # the second voice: a tune's note
            which = lab6.m.e3ram[RAM_WORLD][STATS + 16]
            tunes.setdefault("fire" if 0 < which <= 64 else "year" if which == 0 else "other", []).append((tia[0x16] & 15, tia[0x18] & 31))
            hung += lab6.z("MSG") == 0
        want = (lab6.z("YEAR"), lab6.z("MON"), lab6.z("SWX"), lab6.z("SWY"))
        while (t6.year, t6.mon, t6.x, t6.y) != want:
            t6.step()
        kept = lab6.m.e3ram[RAM_WORLD][STATS:STATS + 128]
        if kept[16] and lab6.z("TD") == 0 and lab6.z("MSG") > 2:
            news.add((kept[16] - 1, lab6.text(72, G)[:12]))
        if lab6.z("MON") != was:
            if ram_world(lab6) != t6.w or list(kept[SC + 8:SC + 16]) != t6.cover[town.S_FIRE] or kept[8] + 256 * kept[9] != t6.keep:
                differ.append(lab6.n)
    covered = [f for f in t6.fires if f[0] // 12 == 4 and f[2] >= 2]
    r.append((not differ and t6.year == 8, f"two blocks of streets, eight years: the model's every month, with {len(t6.fires)} fires"))
    def notes(name):
        return [n for i, n in enumerate(tunes.get(name, [])) if i == 0 or n != tunes[name][i - 1]][:4]
    r.append((notes("year") == [(4, 23), (4, 19), (4, 15), (4, 11)] and notes("fire") == [(4, 11), (4, 15), (4, 11), (4, 15)] and not hung,
              f"sound: a profitable year's news plays four rising notes, a fire's an alarm, and nothing sounds after the news has gone: {notes('year')}, {notes('fire')}"))
    r.append((len(t6.fires) >= 5 and not covered, f"none of them in the block with the watch house once it has been counted, in the first full month ({len(covered)})"))
    fire_news = {n for n in news if n[0] < 64}
    r.append((fire_news == {(3 * 8 + 5, "FIRE IN F4  ")}, f"the news names the block: {sorted(fire_news)}"))
    cx, cy = lab6.z("CX"), lab6.z("CY")
    lab6.m.ram[lab6.sym["DX"] & 0x7F] = 0       # draw the whole block again: the world was put in behind its back
    lab6.m.ram[lab6.sym["DY"] & 0x7F] = 0
    for _ in range(300):
        lab6.frame()
        want = (lab6.z("YEAR"), lab6.z("MON"), lab6.z("SWX"), lab6.z("SWY"))
        while (t6.year, t6.mon, t6.x, t6.y) != want:
            t6.step()
        if lab6.z("DY") == 8 and lab6.z("QN") == 0 and lab6.n % 2 == 0:
            break
    got = {p for p in lab6.picture() if p[1] < 64 and not (p[0] // 8 == cx and p[1] // 8 == cy)} - town.car_places(t6.w, 4, 3)
    r.append((got == town.render(t6.w, 4, 3, skip={(cx, cy)}) and t6.w[24][50] == town.FIRE, "and the block with the fire house is drawn as the model draws it"))
    r.append((t6.keep >= town.KEEP_FIRE, f"the fire house is in the year's upkeep: ${t6.keep}"))
    lab6.finish(r)


def flood(r):
    # flood: streets round the water, with a levee in place of every other
    # building on the bank
    lab7 = Lab(ROM, SYM)
    start(lab7)
    w = town.world()
    base = town.world()

    def beside(x, y, kind, grid):
        return any(0 <= x + dx < town.WW and 0 <= y + dy < town.WH and grid[y + dy][x + dx] == kind
                   for dx, dy in ((0, -1), (1, 0), (0, 1), (-1, 0)))

    for y in range(16, 40):
        for x in range(24, 60):
            if w[y][x] == town.WATER:
                continue
            if y % 3 == 1:
                w[y][x] = town.ROAD
            elif y % 3 == 0:
                w[y][x] = town.POWER if x % 16 == 5 else town.HOUSE | 2 << 4
            else:
                w[y][x] = (town.SHOP if x % 2 else town.WORKS) | 1 << 4
            if w[y][x] > 15 and y % 6 < 3 and beside(x, y, town.WATER, base):
                w[y][x] = town.LEVEE
    for by in range(2, 5):                      # a fire house a block, so that only floods are at work
        for bx in range(2, 5):
            x, y = next((x, y) for y in range(by * 8, by * 8 + 8) for x in range(bx * 12, bx * 12 + 12) if w[y][x] == town.ROAD)
            w[y][x] = town.FIRE
    saved = {(x, y) for y in range(town.WH) for x in range(town.WW)
             if w[y][x] > 15 and beside(x, y, town.WATER, w) and beside(x, y, town.LEVEE, w)}
    poke_world(lab7, w)
    lab7.m.ram[lab7.sym["BX"] & 0x7F] = 3       # the block shown has the river in it
    lab7.m.ram[lab7.sym["DX"] & 0x7F] = 0
    lab7.m.ram[lab7.sym["DY"] & 0x7F] = 0
    t7 = town.Town(w)
    t7.x, t7.y = lab7.z("SWX"), lab7.z("SWY")
    lab7.m.ram[lab7.sym["SPEED"] & 0x7F] = 0

    def sync7():
        lab7.frame()
        want = (lab7.z("YEAR"), lab7.z("MON"), lab7.z("SWX"), lab7.z("SWY"))
        while (t7.year, t7.mon, t7.x, t7.y) != want:
            t7.step()

    differ, news, drawn, under = [], set(), None, 0
    while lab7.n < 20000 and not (t7.year == 1 and t7.mon == 10):
        was = lab7.z("MON")
        sync7()
        if t7.mon < town.FLOOD_WARN:            # chance is not left to say: a flood in the first year, a big one in the second
            lab7.m.ram[lab7.sym["FLD"] & 0x7F] = t7.fld = t7.year + 1
        kept = lab7.m.e3ram[RAM_WORLD][STATS:STATS + 80]
        if kept[16] >= 65 and lab7.z("TD") == 0 and lab7.z("MSG") > 2:
            news.add(lab7.text(72, G)[:12])
        if lab7.z("MON") != was:
            if ram_world(lab7) != t7.w or lab7.z("FLD") != t7.fld:
                differ.append(lab7.n)
            if t7.mon == 7 and t7.fld and drawn is None:
                under = sum(1 for row in t7.w[24:32] for lot in row[36:48] if lot & town.FLOODED)
                lab7.m.ram[lab7.sym["DX"] & 0x7F] = 0
                lab7.m.ram[lab7.sym["DY"] & 0x7F] = 0
                for _ in range(300):
                    sync7()
                    if lab7.z("DY") == 8 and lab7.z("QN") == 0 and lab7.n % 2 == 0:
                        break
                cx, cy = lab7.z("CX"), lab7.z("CY")
                got = {p for p in lab7.picture() if p[1] < 64 and not (p[0] // 8 == cx and p[1] // 8 == cy)} - town.car_places(t7.w, 3, 3)
                drawn = got == town.render(t7.w, 3, 3, skip={(cx, cy)})
    sizes = {f[3] for f in t7.floods}
    r.append((not differ and sizes == {1, 2}, f"streets round the water, a year with a flood and one with a big flood: the model's every month, with {len(t7.floods)} floodings, some in a big flood"))
    r.append((all(beside(x, y, town.WATER, w) for x, y, _, f in t7.floods if f == 1) and any(not beside(x, y, town.WATER, w) for x, y, _, f in t7.floods if f == 2),
              "a flood reaches buildings beside water, and a big one some that are not"))
    r.append((bool(saved) and not saved & {(x, y) for x, y, _, _ in t7.floods}, f"none of the {len(saved)} buildings beside a levee was ever flooded"))
    r.append((drawn is True and under > 0, f"the block is drawn as the model draws it with {under} of its buildings under water"))
    r.append((not any(lot & town.FLOODED for row in t7.w for lot in row), "and the water goes: nothing is under water four months on"))
    houses = [(x, y) for y in range(town.WH) for x in range(town.WW) if t7.w[y][x] & 15 == town.HOUSE]
    views = [(x, y) for x, y in houses if t7.w[y][x] & town.VIEW]
    r.append((0 < len(views) < len(houses) and all(bool(t7.view(0, x, y)) == ((x, y) in views) for x, y in houses),
              f"land value: {len(views)} of {len(houses)} houses have a view, each one beside water or woods and no other, and pay double tax"))
    r.append((news - set(town.FLOOD_NEWS[4:]) == set(town.FLOOD_NEWS[:3]), f"the news: {sorted(news)}"))
    lab7.finish(r)


def services(r):
    # services: sixteen schools, four parks and four fire houses along the
    # bottom of the world, streets with schools in their block, and streets
    # far from any
    lab8 = Lab(ROM, SYM)
    start(lab8)
    w = town.world()

    def streets(x0, y0, y1):
        for y in range(y0, y1):
            for x in range(x0, x0 + 12):
                if y % 3 == 1:
                    w[y][x] = town.ROAD
                elif y % 3 == 0:
                    w[y][x] = town.POWER if x % 16 == 5 else town.HOUSE | 2 << 4
                else:
                    w[y][x] = (town.SHOP if x % 2 else town.WORKS) | 1 << 4

    for x0 in range(0, 96, 12):                 # streets across the bottom of the world,
        streets(x0, 48, 60)
    bare = town.world()
    for y in range(48, 60):                     # but not over the river
        for x in range(96):
            if bare[y][x] == town.WATER:
                w[y][x] = town.WATER
    for i in range(16):                         # well placed: a house beside each
        w[50][2 + 6 * i] = town.SCHOOL
        w[53][2 + 6 * i] = town.HEALTH
    for i in range(8):
        w[56][2 + 12 * i] = town.PARK
        w[56][8 + 12 * i] = town.FIRE           # safety: shops and works beside it
    stray = [(2 + 12 * i, 62) for i in range(4)] + [(8 + 12 * i, 62) for i in range(4)]
    for i in range(4):                          # and badly placed: nothing beside them
        w[62][2 + 12 * i] = town.SCHOOL
        w[62][8 + 12 * i] = town.FIRE
    poke_world(lab8, w)
    t8 = town.Town(w)
    t8.x, t8.y = lab8.z("SWX"), lab8.z("SWY")
    lab8.m.ram[lab8.sym["SPEED"] & 0x7F] = 0
    differ, luck_news = [], set()

    def sync8():
        lab8.frame()
        want = (lab8.z("YEAR"), lab8.z("MON"), lab8.z("SWX"), lab8.z("SWY"))
        while (t8.year, t8.mon, t8.x, t8.y) != want:
            t8.step()

    def run8(years):
        end = t8.year + years
        while t8.year < end and lab8.n < 90000:
            was = lab8.z("MON")
            sync8()
            kept = lab8.m.e3ram[RAM_WORLD][STATS:STATS + 128]
            if kept[16] > town.NEWS_SICK and kept[16] < 128 and lab8.z("TD") == 0 and lab8.z("MSG") > 2:
                luck_news.add(lab8.text(72, G)[:12])
            if lab8.z("MON") != was:
                cover = [list(kept[SC + 8 * i:SC + 8 + 8 * i]) for i in range(4)]
                subj = [5 if g is None else g for g in t8.subj]
                funds = lab8.z("FUNDS") + 256 * lab8.z("FUNDS", 1)
                if (ram_world(lab8) != t8.w or cover != t8.cover or list(kept[SP:SP + 4]) != t8.pend or list(kept[SS:SS + 4]) != subj
                        or funds != t8.funds or kept[lab8.sym["S_LUCK"]] != t8.luck):
                    differ.append(lab8.n)

    def ranks(kind):
        return sorted(lot >> 4 & 3 for row in t8.w for lot in row if lot & 15 == kind)

    run8(10)
    r.append((not differ, "a town of streets with services well and badly placed, ten years: the model's every month, with what each serves, the funds and the windfall"))
    sch, hl = ranks(town.SCHOOL), ranks(town.HEALTH)
    r.append((sch.count(2) == hl.count(2) == t8.pop >> 8 == 2 and 4 <= sch.count(1) + sch.count(2) <= t8.pop >> 6,
              f"ranks are earned by people: with {t8.pop}, {sch.count(2)} universities and {sch.count(1)} colleges of {len(sch)} schools, {hl.count(2)} hospitals and {hl.count(1)} clinics"))
    r.append((all(t8.w[y][x] >> 4 == 0 for x, y in stray), "none of the eight schools and watch houses with nothing beside them has gone up a rank"))
    r.append((max(ranks(town.FIRE)) == 2 and max(ranks(town.PARK)) == 2, f"safety beside shops and works goes up, and parks beside houses: {ranks(town.FIRE)}, {ranks(town.PARK)}"))
    r.append((t8.cover[town.S_HEALTH] == [255] * 8, "a hospital serves the whole world"))
    late = [s_ for s_ in t8.sick if t8.months - s_[2] < 24]
    r.append((len(t8.sick) > 0 and not late, f"sickness: {len(t8.sick)} houses made smaller before the hospital, none in the last two years"))
    lucks = {l for _, l in t8.lucks if l}
    r.append((lucks >= {town.LUCK_BOOM, town.LUCK_FAIR} and luck_news >= {"BOOM YEAR   ", "TOWN FAIR   "},
              f"windfalls: {sorted(luck_news)} in ten years, as the model has them"))
    letters = ["-" if g is None else town.GRADES[g] for g in t8.subj]
    r.append((None not in t8.subj, f"the subjects' grades are the model's every month: leisure {letters[0]}, safety {letters[1]}, learning {letters[2]}, health {letters[3]}, with {t8.pop} people"))
    x, y = next((x, y) for y in range(town.WH) for x in range(town.WW) if t8.w[y][x] == town.SCHOOL | 2 << 4)
    for name, v in (("BX", x // 12), ("BY", y // 8), ("CX", x % 12), ("CY", y % 8), ("DX", 0), ("DY", 0)):
        lab8.m.ram[lab8.sym[name] & 0x7F] = v
    lab8.m.ram[lab8.sym["TD"] & 0x7F] |= 4
    for _ in range(300):
        sync8()
        if lab8.z("DY") == 8 and lab8.z("QN") == 0 and lab8.z("TD") == 0 and lab8.z("MSG") == 0 and lab8.n % 2 == 0:
            break
    got = {p for p in lab8.picture() if p[1] < 64 and not (p[0] // 8 == x % 12 and p[1] // 8 == y % 8)} - town.car_places(t8.w, x // 12, y // 8)
    r.append((got == town.render(t8.w, x // 12, y // 8, skip={(x % 12, y % 8)}), "the university's block is drawn as the model draws it"))
    r.append((lab8.text(72, G)[:10] == "UNIVERSITY", f"and the lot under the cursor is named: {lab8.text(72, G)[:10]!r}"))
    for y in (48, 51, 54):                      # three quarters of the houses cleared
        for x in range(96):
            if t8.w[y][x] & 15 == town.HOUSE:
                t8.w[y][x] = town.GRASS
    poke_world(lab8, t8.w)
    run8(4)
    sch = ranks(town.SCHOOL)
    r.append((not differ and sch.count(2) == 1 and t8.cover[town.S_HEALTH] == [255] * 8,
              f"with three quarters of the houses cleared, four years on: {t8.pop} people, a university lost and {sch.count(1)} colleges kept; a hospital still serves the world"))
    lab8.finish(r)


def final_grades(r):
    # the final grade: a game with LEARNING chosen on the title, run to year
    # 25, then that year again with each of the other three
    lab9 = Lab(ROM, SYM)
    start(lab9, "D", "D", "R")
    w = town.world()

    def streets(x0, y0, y1):
        for y in range(y0, y1):
            for x in range(x0, x0 + 12):
                if y % 3 == 1:
                    w[y][x] = town.ROAD
                elif y % 3 == 0:
                    w[y][x] = town.POWER if x % 16 == 5 else town.HOUSE | 2 << 4
                else:
                    w[y][x] = (town.SHOP if x % 2 else town.WORKS) | 1 << 4

    streets(12, 56, 60)
    streets(48, 0, 8)
    for i in range(4):
        w[60][14 + 2 * i] = town.SCHOOL
        w[62][14 + 2 * i] = town.PARK
    poke_world(lab9, w)
    t9 = town.Town(w, focus=town.F_LEARNING)
    t9.x, t9.y = lab9.z("SWX"), lab9.z("SWY")
    lab9.m.ram[lab9.sym["SPEED"] & 0x7F] = 0
    finals, differ = [], []
    r.append((lab9.m.e3ram[RAM_WORLD][STATS + S_FOCUS] == town.F_LEARNING, "the focus chosen on the title is kept: LEARNING"))
    for focus in (town.F_LEARNING, town.F_MONEY, town.F_ALL, town.F_LEISURE):
        if focus != town.F_LEARNING:            # the same year again, with another focus
            lab9.m.e3ram[RAM_WORLD][STATS + S_FOCUS] = t9.focus = focus
            lab9.m.e3ram[RAM_WORLD][STATS + S_FINAL] = 0
            t9.final = None
            lab9.m.ram[lab9.sym["YEAR"] & 0x7F] = t9.year = town.GOAL_YEAR - 1
        news = ""
        while not (t9.year == town.GOAL_YEAR and t9.mon == 2) and lab9.n < 90000:
            was = lab9.z("MON")
            lab9.frame(fire=lab9.z("CARD") == lab9.sym["FIN_SHOWN"])       # the final grade's screen: fire, and on
            want = (lab9.z("YEAR"), lab9.z("MON"), lab9.z("SWX"), lab9.z("SWY"))
            while (t9.year, t9.mon, t9.x, t9.y) != want:
                t9.step()
            kept = lab9.m.e3ram[RAM_WORLD][STATS:STATS + 128]
            if kept[16] == town.NEWS_FINAL and lab9.z("TD") == 0 and lab9.z("MSG") > 2:
                news = lab9.text(72, G)[:12]
            if lab9.z("MON") != was and (ram_world(lab9) != t9.w or kept[S_FINAL] != (0 if t9.final is None else t9.final + 1)
                                         or lab9.z("FUNDS") + 256 * lab9.z("FUNDS", 1) != t9.funds):
                differ.append(lab9.n)
        finals.append((town.FOCUS[focus], "-" if t9.final is None else town.GRADES[t9.final], news))
    r.append((not differ and all(n == f"FINAL:  {g}   " for _, g, n in finals),
              "a month into year 25 the final grade is the model's, and is the news: " + ", ".join(f"{f} {g}" for f, g, _ in finals)))
    r.append((len({g for _, g, _ in finals}) > 1, "and the focus changes it"))
    for _ in range(town.T_OFFICE):
        lab9.press(select=True)
    lab9.press(fire=True)
    lab9.frames(40)
    r.append((lab9.text(56, G) == t9.office(0)[-1] == f"LEISURE          FINAL {finals[-1][1]}", f"the office's last line: {lab9.text(56, G)!r}"))
    lab9.finish(r)

    # MONEY, at the edges of each grade: what the last year made in a game of 10 years, what is held in the others
    lab = Lab(ROM, SYM)
    start(lab)
    lab.frames(60)
    z = lambda n: lab.sym[n] & 0x7F
    kept, t, wrong, seen = lab.m.e3ram[RAM_WORLD], town.Town(town.world()), [], set()
    lab.m.ram[z("SPEED")] = 0
    for term, sums in ((0, [(most + d + up, up) for most in town.FINAL_MADE for d in (-1, 0) for up in (0, 777)] + [(0, 0), (50, 60), (300, 700), (9999, 0), (9999, 9000)]),
                       (3, [(n, 0) for least in town.FINAL_FUNDS for n in (least - 1, least)]), (1, [(9999, 0), (0, 0)])):
        for tax, keep in sums:
            for debt in ((0, 1) if term == 0 and tax > 9000 else (0,)):
                t.term, t.tax, t.keep, t.funds, t.debt = term, tax, keep, tax if term else 9999, debt
                kept[STATS + lab.sym["S_TERM"]], kept[STATS + lab.sym["S_GOALY"]], kept[STATS + S_FINAL] = term, town.TERMS[term][0], 0
                for name, v in (("S_TAX", tax), ("S_KEEP", keep)):
                    kept[STATS + lab.sym[name]], kept[STATS + lab.sym[name] + 1] = v & 255, v >> 8
                for name, v in (("YEAR", town.TERMS[term][0]), ("MON", 0), ("DEBT", debt), ("CARD", 0), ("SWY", 0), ("SWX", 0), ("FUNDS", t.funds & 255)):
                    lab.m.ram[z(name)] = v
                lab.m.ram[z("FUNDS") + 1] = t.funds >> 8
                kept[STATS + lab.sym["S_SNAP"]] = 0
                first = lab.n
                while kept[STATS + S_FINAL] == 0 and lab.n - first < 400:
                    lab.frame()
                seen.add((term, t.final_grade()))
                if kept[STATS + S_FINAL] != t.final_grade() + 1:
                    wrong.append((term, tax, keep, debt, kept[STATS + S_FINAL], t.final_grade() + 1))
    r.append((not wrong and {g for k, g in seen if k == 0} == set(range(5)), "MONEY in a game of 10 years is what the last year made, and in the others what is held, at the edges of every grade" + (f"; NOT {wrong[:3]}" if wrong else "")))
    lab.finish(r)


def lands(r):
    # the lands: each as the model draws it, and RANDOM from the number the
    # title kept, which is how long it was up
    took, wrong, seeds = [], [], []
    for land, wait in [(n, 0) for n in range(1, len(town.LANDS))] + [(town.L_RANDOM, 37), (town.L_RANDOM, 301)]:
        labl = Lab(ROM, SYM)
        labl.frames(wait)
        took.append(start(labl, "D", "D", "D", *["R"] * land))
        kept = labl.m.e3ram[RAM_WORLD][STATS:STATS + 128]
        seed = kept[S_RSEED] + 256 * kept[S_RSEED + 1] if land == town.L_RANDOM else None
        if ram_world(labl) != town.world(land, seed) or kept[S_LAND] != land or labl.bad_frames:
            wrong.append((town.LANDS[land][0], seed))
        if seed is not None:
            seeds.append(seed)
            water = sum(row.count(town.WATER) for row in ram_world(labl))
            trees = sum(row.count(town.TREES) for row in ram_world(labl))
            seeds.append(f"{water} water, {trees} trees")
    r.append((not wrong, "each land is drawn as the model draws it: " + ", ".join(l[0] for l in town.LANDS) + (f"; NOT {wrong}" if wrong else "")))
    r.append((seeds[0] != seeds[2] and seeds[1] != seeds[3], f"RANDOM is a different land when the title is up for a different time: numbers {seeds[0]} ({seeds[1]}) and {seeds[2]} ({seeds[3]})"))
    # a land by its number: right of RANDOM, and a stick held runs through them
    labn = Lab(ROM, SYM)
    labn.frames(40)
    for stick in "DDD" + "R" * (len(town.LANDS) + 3):
        labn.press(stick)
    labn.frames(6)
    three = title_text(labn)[3]
    for _ in range(90):
        labn.frame("R")
    labn.frames(8)
    ran = labn.z("TNUM")
    for _ in range(700):
        labn.frame("R")
    labn.frames(8)
    top = title_text(labn)[3]
    for _ in range(140):
        labn.frame("L")
    labn.frames(8)
    n = labn.z("TNUM")
    line = title_text(labn)[3]
    labn.press(fire=True)
    laid_out(labn)
    r.append((three == "> LAND      NO. 003     " and 20 < ran < 60 and top == "> LAND      NO. 255     "
              and line == f"> LAND      NO. {n:03d}     " and 150 < n < 255,
              f"right of RANDOM a land is chosen by its number: three pushes {three[12:].strip()!r}, held a second and a half NO. {ran:03d}, "
              f"it stops at {top[12:].strip()!r}, and held left comes to {line[12:].strip()!r}"))
    r.append((ram_world(labn) == town.world(town.L_RANDOM, town.number_seed(n)),
              f"and land NO. {n:03d} is the land the model draws for that number"))
    labn.frames(200)
    for _ in range(town.T_OFFICE):
        for _ in range(3):
            labn.frame(select=True)
        labn.frames(3)
    labn.press(fire=True)
    labn.frames(120)
    first = labn.text(0, G)
    r.append((first == f"TOWN OFFICE LAND NO. {n:03d}", f"the town office names the land: {first!r}"))
    # a RANDOM land's number is kept: the office shows it, and after RESET it is right of RANDOM
    labr = Lab(ROM, SYM)
    labr.frames(211)
    start(labr, "D", "D", "D", *["R"] * town.L_RANDOM)
    kept = labr.m.e3ram[RAM_WORLD][STATS:STATS + 256]
    n = kept[labr.sym["S_LNUM"]]
    same = ram_world(labr) == town.world(town.L_RANDOM, town.number_seed(n))
    labr.frames(200)
    for _ in range(town.T_OFFICE):
        for _ in range(3):
            labr.frame(select=True)
        labr.frames(3)
    labr.press(fire=True)
    labr.frames(120)
    first = labr.text(0, G)
    leave_town(labr)
    labr.frames(60)
    was = title_text(labr)[3]
    for stick in "DDDR":
        labr.press(stick)
    labr.frames(6)
    again = title_text(labr)[3]
    labr.press(fire=True)
    laid_out(labr)
    r.append((same and first == f"TOWN OFFICE LAND NO. {n:03d}" and was == "  LAND      RANDOM      " and again == f"> LAND      NO. {n:03d}     "
              and ram_world(labr) == town.world(town.L_RANDOM, town.number_seed(n)),
              f"a RANDOM land has a number too: the office says {first[12:]!r}; after RESET the title says RANDOM, and one push right "
              f"{again[12:].strip()!r}, which draws the same land again"))
    labn.finish(r)
    labr.finish(r)
    r.append((max(took) < 400, f"a land takes {min(took)} to {max(took)} frames to draw: {max(took) / 60:.1f} seconds at most"))


def switched_on(r):
    with open(ROM, "rb") as f:
        marks = f.read().count(b"CDF")
    r.append((marks < 3, f"the letters CDF are in the ROM {marks} times: at three Stella takes it for a CDF cartridge, and it does not start"))
    # switched on with anything in memory, the console's and the cartridge's
    wrong = []
    for seed in range(1, 9):
        lab5 = Lab(ROM, SYM)
        lab5.run = vcs.Run(lab5.rom, lab5.sym, ram_fill="random", seed=seed)
        lab5.m = lab5.run.m
        rnd = random.Random(seed)
        for bank in lab5.m.e3ram:
            bank[:] = bytes(rnd.randrange(256) for _ in range(1024))
        lab5.frames(60)
        if title_text(lab5) != TITLE or lab5.bad_frames:
            wrong.append(seed)
    r.append((not wrong, "switched on 8 times with memory full of anything: the title is right each time"
              + ("" if not wrong else f"; NOT for {wrong}")))


def second_stick(r):
    """A second stick in the right port: left and right choose the tool, up
    opens the office, fire the survey map; in the office or on the map its
    fire is fire. The rest of this script plays with nothing in that port."""
    lab = Lab(ROM, SYM)
    start(lab)

    def frame(stick="", fire=False, stick1="", fire1=False):
        lines = lab.run.frame(stick=stick, fire=fire, reset=False, select=False, stick1=stick1, fire1=fire1)
        if lines != 262:
            lab.bad_frames.append((lab.n, lines))
        lab.n += 1

    def push(stick="", fire=False, stick1="", fire1=False):
        for _ in range(3):
            frame(stick, fire, stick1, fire1)
        for _ in range(3):
            frame()

    def wait_for(card, what):
        for _ in range(300):
            frame()
            if lab.z("CARD") == card:
                for _ in range(2):
                    frame()
                return True
        r.append((False, f"the second stick: {what} was never drawn"))
        return False

    def money():
        return lab.z("FUNDS") + 256 * lab.z("FUNDS", 1)

    n = len(town.TOOLS)
    seen = []
    for stick1 in ("R", "R", "L", "L", "L", "R"):
        push(stick1=stick1)
        seen.append(lab.z("TOOL"))
    r.append((seen == [1, 2, 1, 0, n - 1, 0], f"the second stick's right and left choose the tool, round the strip: {seen}"))

    lot = lambda: ram_world(lab)[lab.z("BY") * 8 + lab.z("CY")][lab.z("BX") * 12 + lab.z("CX")]
    was_lot, was_money = lot(), money()
    for _ in range(3):
        frame(fire=True)
    push(fire=True, stick="R")
    tool_after = lab.z("TOOL")
    r.append((tool_after == 1 and lot() == was_lot and money() == was_money,
              f"fire held with right, on the first stick, still chooses the tool and builds nothing: tool {tool_after}"))
    push(stick1="L")

    push(stick1="U")
    if wait_for(lab.sym["OFFICE_SHOWN"], "the office"):
        top = lab.text(0, G)
        r.append((top.startswith("TOWN OFFICE"), f"the second stick's up opens the town office: {top!r}"))
        push(fire1=True)
        for _ in range(10):
            frame()
        r.append((lab.z("CARD") == lab.sym["OFFICE_SHOWN"], "its fire on the tax line does nothing, as fire does"))
        for _ in range(5):
            push("D")
            for _ in range(10):
                frame()
        push(fire1=True)
        for _ in range(10):
            frame()
        r.append((lab.z("CARD") == 0, "and on BACK TO TOWN it goes back, as fire does"))
    for _ in range(120):
        frame()

    bx, by = lab.z("BX"), lab.z("BY")
    side = -1 if bx == town.NBX - 1 else 1
    push(fire1=True)
    if wait_for(lab.sym["MAP_SHOWN"], "the survey map"):
        r.append((lab.text(72, G) == "STICK: BLOCK    FIRE: GO", f"the second stick's fire opens the survey map: {lab.text(72, G)!r}"))
        push("R" if side > 0 else "L")
        for _ in range(60):
            frame()
        push(fire1=True)
        for _ in range(10):
            frame()
        r.append((lab.z("CARD") == 0 and (lab.z("BX"), lab.z("BY")) == (bx + side, by),
                  f"a block across on the first stick, and its fire goes there: block {lab.z('BX')}, {lab.z('BY')}"))
    for _ in range(120):
        frame()

    was_lot, was_money = lot(), money()
    for _ in range(3):
        frame(fire=True)
    for _ in range(3):
        frame(fire=True, fire1=True)
    if wait_for(lab.sym["MAP_SHOWN"], "the survey map, with fire held"):
        push(fire1=True)
        for _ in range(30):
            frame()
    r.append((lab.z("CARD") == 0 and lot() == was_lot and money() == was_money,
              "fire held on the first stick while the second opens the map builds nothing when the town comes back"))
    push(fire=True)
    r.append((lot() != was_lot and money() < was_money, "and fire alone, there, does build: the lot above was one a road could go on"))
    lab.finish(r)


def presses(r):
    """What a press may do: build on grass, woods and marked lots only, say
    why not, and leave the town only when it is meant."""
    lab = Lab(ROM, SYM)
    start(lab)
    kept = lambda n: lab.m.e3ram[RAM_WORLD][STATS + lab.sym[n]]

    def at():
        return lab.z("BY") * 8 + lab.z("CY"), lab.z("BX") * 12 + lab.z("CX")

    def funds(n=None):
        i = lab.sym["FUNDS"] & 0x7F
        if n is not None:
            lab.m.ram[i], lab.m.ram[i + 1] = n & 255, n >> 8
        return lab.m.ram[i] + 256 * lab.m.ram[i + 1]

    # every tool on every kind of lot, beside the model
    y, x = at()
    lots = ([town.GRASS, town.TREES, town.WATER, town.ROAD, town.POWER, town.LEVEE]
            + [k | n << 4 for k in (town.HOUSE, town.SHOP, town.WORKS) for n in (0, 1, 3)]
            + [town.HOUSE | town.VIEW, town.HOUSE | 2 << 4 | town.VIEW, town.SHOP | 1 << 4 | town.FLOODED]
            + [k | n << 4 for k in (town.PARK, town.FIRE, town.SCHOOL, town.HEALTH) for n in (0, 2)])
    wrong, said, built = [], set(), 0
    for i in range(town.T_OFFICE):
        while lab.z("TOOL") != i:
            lab.press(select=True)
        for money in (2000, 3):
            for lot in lots:
                w = [row[:] for row in ram_world(lab)]
                w[y][x] = lot
                lab.m.e3ram[RAM_WORLD + y // town.BH][(y % town.BH) * town.WW + x] = lot
                funds(money)
                for name, v in (("MSG", 0), ("SWX", 0), ("SWY", 0), ("MCLK", 0), ("SPEED", 255)):
                    lab.m.ram[lab.sym[name] & 0x7F] = v         # a month about to start, which waits: the rules change nothing
                t = town.Town(w, funds=money)
                why = t.refused(i, x, y)
                t.use(i, x, y)
                for _ in range(2):
                    lab.frame(fire=True)
                lab.frame()
                now = ram_world(lab)[y][x], funds(), kept("S_NEWS") if lab.z("MSG") else 0
                if now != (t.w[y][x], t.funds, why):
                    wrong.append((town.TOOLS[i][0], hex(lot), money, now, (t.w[y][x], t.funds, why)))
                said.add(why)
                built += not why
    r.append((not wrong and said == {0, *range(town.NO_MONEY, town.NO_RESET)},
              f"every tool on {len(lots)} kinds of lot, rich and poor: {built} presses build and the rest change nothing, cost nothing and say why"
              + (f"; NOT {wrong[:4]}" if wrong else "")))

    lab.m.ram[lab.sym["SPEED"] & 0x7F] = town.PACES[1][1]
    funds(2000)
    lab.frames(100)
    lab.press(reset=True)
    lab.frames(12)
    said = lab.text(72, G)[:12]
    r.append((lab.z("room") == 2 and said == "HOLD RESET  ", f"a touch of RESET keeps the town, and says {said!r}"))
    lab.frames(120)
    r.append((lab.z("MSG") == 0 and lab.text(72, G)[:12] != said, f"which goes: {lab.text(72, G)[:12]!r}"))
    for _ in range(100):
        lab.frame(reset=True)
    lab.frames(3)
    for _ in range(100):
        lab.frame(reset=True)
    r.append((lab.z("room") == 2 and lab.z("nextroom") == 0xFF, "RESET held for under two seconds, twice, keeps it too"))
    for _ in range(40):
        lab.frame(reset=True)
    lab.frames(40)
    r.append((lab.z("room") == 0, "held for two seconds it is the title screen"))

    # the office's NEW TOWN line
    lab.press(fire=True)
    laid_out(lab)
    lab.frames(60)
    while lab.z("TOOL") != town.T_OFFICE:
        lab.press(select=True)

    def shown():
        for _ in range(120):
            lab.frame()
            if lab.z("CARD") == lab.sym["OFFICE_SHOWN"]:
                lab.frames(2)
                return
        raise SystemExit("the town office was never drawn")

    def line():
        return lab.text(town.OFFICE_ROWS[town.O_NEW], G).split()

    lab.press(fire=True)
    shown()
    for _ in range(4):
        lab.press("D"); shown()
    seen = [line()]
    lab.press(fire=True)
    lab.frames(20)
    stays = lab.z("room") == 2 and lab.z("CARD") == lab.sym["OFFICE_SHOWN"]
    lab.press("R"); shown()
    seen.append(line())
    lab.press("U"); shown()
    lab.press("D"); shown()
    seen.append(line())
    lab.press("R"); shown()
    lab.press("L"); shown()
    seen.append(line())
    r.append((seen == [[">", "NEW", "TOWN", a] for a in ("NO", "YES", "NO", "NO")] and stays,
              "NEW TOWN says NO, and fire there does nothing; right makes it YES, and moving off it or left makes it NO"))
    lab.press("R"); shown()
    lab.press(fire=True)
    lab.frames(40)
    r.append((lab.z("room") == 0, "from YES, fire goes to the title screen"))

    # the land is drawn under a line of text
    lab.press(fire=True)
    seen = set()
    while lab.z("room") != 2:
        lab.frame()
        if lab.z("room") == 1:
            seen.add(lab.text(32, G))
    r.append(("   SURVEYING THE LAND   " in seen, "while a land is drawn the screen says SURVEYING THE LAND"))
    lab.finish(r)


# The parts, longest first. Each has a cartridge of its own, so they run side by side.
PARTS = [years_99, years_50, the_town, years_10, colours, bankrupt, maps_small, maps_large, services, final_grades, city, years, charts, sends, windfalls, month_ends, fire, flood, lands, cars, memories, presses, finished_town, switched_on, second_stick]


def run(name):
    r = []
    try:
        globals()[name](r)
    except (Exception, SystemExit) as e:
        r.append((False, f"{name} stopped: {type(e).__name__} {e}"))
    return r


def main():
    """All the parts, or the ones named: python3 tests/test_grow.py fire flood"""
    names = sys.argv[1:] or [p.__name__ for p in PARTS]
    with Pool(min(len(names), max(1, os.cpu_count() - 2))) as pool:
        results = pool.map(run, names, chunksize=1)
    report([(ok, f"{name}: {text}") for name, r in zip(names, results) for ok, text in r])


if __name__ == "__main__":
    main()
