"""Check the grow test in the kit's cycle-exact 6507, beside the rules in
tools/town.py (class Town).

    python3 tests/test_grow.py        (from grow-test/, after make)

After every frame the model is stepped to the lot the cartridge has reached,
and the two must be the same: all 864 lots, the counts, the needs, the funds,
the rate of tax, the debt, and the numbers kept for the report card. What the player does is given to the model at
the moment the cartridge does it. The picture and the text must be the
model's too, and every frame 262 lines.

The script founds a town on bare land, lets it grow for three years, puts
the tax up, then spends everything and stops taxing until the town is
bankrupt. It asks for the report card at the start, after three years and
when bankrupt.
"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
KIT = os.path.join(os.path.dirname(ROOT), "kit")
sys.path.insert(0, os.path.join(KIT, "tools"))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from labtest import Lab, report     # noqa: E402
from make_font import G             # noqa: E402
import town                         # noqa: E402

RAM_WORLD = 1
ROM = os.path.join(ROOT, "build", "growtown.bin")
SYM = os.path.join(ROOT, "build", "growtown.sym")
STATS = 0x3E0                               # the kept numbers, in the world's RAM bank
TOOL = {name: i for i, (name, _, _) in enumerate(town.TOOLS)}


def ram_world(lab):
    ram = lab.m.e3ram[RAM_WORLD]
    return [list(ram[y * town.WW:(y + 1) * town.WW]) for y in range(town.WH)]


def main():
    lab = Lab(ROM, SYM)
    r = []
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
        kept = lab.m.e3ram[RAM_WORLD][STATS:STATS + 11]
        got = [kept[i] + 256 * kept[i + 1] for i in range(0, 10, 2)] + [kept[10]]
        want = list(t.then) + [t.tax, t.keep, 5 if t.grade is None else t.grade]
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
        for _ in range(80):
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

    def card_ok(what):
        """Ask for the report card, read it, and put the block back."""
        tool("REPORT")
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

    CARD_DONE = lab.sym["CARD_PIECES"] + 1
    lab.frames(60)
    sync()
    r.append((lab.z("room") == 1 and not bad and t.w == town.world(), "it starts on bare land: a river and woods, nothing built"))
    r.append((t.funds == town.START_FUNDS and lab.text(64, G) == "ROAD     $10 $2000 P0000", f"with $2000: {lab.text(64, G)!r}"))
    picture_ok("at the start")
    card_ok("at the start")

    # found a town: a road, houses above it, shops and works below, a power station
    tool("ROAD")
    for x in range(17, 22):
        goto(x, 11); use()
    tool("HOUSE")
    for x in range(17, 21):
        goto(x, 10); use()
    tool("SHOP")
    for x in (17, 18):
        goto(x, 12); use()
    tool("WORKS")
    for x in (20, 21):
        goto(x, 12); use()
    tool("POWER")
    goto(21, 10); use()
    spent = 5 * 10 + 4 * 10 + 2 * 20 + 2 * 30 + 500
    r.append((not bad and t.funds == town.START_FUNDS - spent,
              f"five roads, four house lots, two shop lots, two works lots and a power station cost ${spent}: ${t.funds} left"))
    goto(14, 11)
    was = t.funds
    tool("ROAD")
    done = use()
    r.append((not done and t.funds == was and t.w[11][14] == town.WATER, "nothing is built on water, and nothing is charged"))
    picture_ok("with the town laid out")
    text_ok("then")

    months(1)                               # to a month's start
    first, m0 = lab.n, t.year * 12 + t.mon
    months(3)
    per_month = (lab.n - first) / (t.year * 12 + t.mon - m0)
    r.append((lab.z("SPEED") == 8 and 100 <= per_month <= 112,
              f"at {lab.z('SPEED')} lots a frame a month takes about {per_month:.0f} frames: {per_month / 60:.1f} seconds"))
    lab.m.ram[lab.sym["SPEED"] & 0x7F] = 255     # from here as fast as the 6507 can, to keep the test short

    while t.year < 1:
        frame()
    y1 = t.funds
    r.append((not bad and t.net != 0, f"the first year's end: tax less upkeep is {t.net:+d}, and the funds are ${y1}"))
    settle()
    news = f"YR{t.year:02d} {'-' if t.net < 0 else '+'}{abs(t.net):04d} {town.GRADES[t.grade]}"
    r.append((lab.text(72, G)[:12] == news, f"the year's news: {lab.text(72, G)[:12]!r}"))
    frames(260)
    card_ok("part way through year 2")
    r.append((lab.text(72, G)[:10] == "ON WATER  ", f"which gives way to the lot's name: {lab.text(72, G)[:12]!r}"))
    while t.year < 3:
        frame()
    r.append((not bad and t.pop >= 8 and t.net > 0,
              f"after three years: people {t.pop}, shops {t.shops}, works {t.works}, ${t.funds}, {t.net:+d} a year"))
    picture_ok("with the town grown")
    text_ok("then")
    card_ok("after three years")

    # tax: up to 9, and no further
    tool("TAX UP")
    for _ in range(4):
        use()
    refused = not use()
    settle()
    r.append((t.rate == 9 and refused and lab.text(64, G)[:12] == "TAX UP    9%", f"tax up four times: {lab.text(64, G)[:12]!r}, and no higher"))
    pop = t.pop
    while t.pop >= t.then[0] and t.year < 6:
        frame()
    card_ok("with people leaving")
    while t.year < 6:
        frame()
    r.append((not bad and t.pop < pop, f"three years at 9: people leave, {pop} down to {t.pop}; the year brought {t.net:+d}"))
    r.append((t.grade >= 1, f"and the grade is {town.GRADES[t.grade]}, since the people did not go up"))

    # ruin: no tax, and everything spent
    tool("TAX DOWN")
    for _ in range(9):
        use()
    r.append((t.rate == 0 and not use(), "tax down to 0, and no lower"))
    spots = [(x, y) for y in (13, 14, 15) for x in range(17, 36) if t.w[y][x] == town.GRASS]
    for name in ("POWER", "PARK", "ROAD"):
        tool(name)
        while t.funds >= town.TOOLS[TOOL[name]][2]:
            goto(*spots.pop(0)); use()
    tool("CLEAR")
    while t.funds >= 5:
        use()
    r.append((not bad and t.funds < 5 and not use(), f"everything spent: ${t.funds} left, and the next thing is refused"))
    year = t.year
    while not t.bankrupt and t.year < year + 4:
        frame()
    r.append((t.bankrupt and t.year == year + 2 and not bad, f"two year ends in debt: bankrupt in year {t.year}"))
    settle()
    r.append((lab.text(72, G)[:12] == "BANKRUPT    ", f"the news: {lab.text(72, G)[:12]!r}"))
    at = (lab.z("SWX"), lab.z("SWY"))
    tool("ROAD")
    was = [row[:] for row in t.w]
    use()
    frames(120)
    r.append((not bad and (lab.z("SWX"), lab.z("SWY")) == at and t.w == was, "the rules have stopped, and nothing more can be built"))
    card_ok("bankrupt")
    lab.press(reset=True)
    lab.frames(60)
    r.append((ram_world(lab) == town.world() and word("FUNDS") == town.START_FUNDS and lab.z("DEBT") == 0,
              "RESET: bare land and $2000 again"))
    r.append((not bad, f"{lab.n} frames: the cartridge and the model agreed after every one"
              + ("" if not bad else f"; NOT: {bad[:3]}")))
    lab.finish(r)

    # a finished town: its one house lot is as big as it gets, so a year
    # with no more people still earns an A
    lab3 = Lab(ROM, SYM)
    lab3.frames(60)
    w = town.world()
    for x, lot in ((20, town.ROAD), (21, town.POWER)):
        w[11][x] = lot
    w[10][20] = town.HOUSE | 3 << 4
    for y in range(town.WH):
        lab3.m.e3ram[RAM_WORLD][y * town.WW:(y + 1) * town.WW] = bytes(w[y])
    t3 = town.Town(w)
    t3.x, t3.y = lab3.z("SWX"), lab3.z("SWY")
    lab3.m.ram[lab3.sym["SPEED"] & 0x7F] = 255
    grades = []
    while lab3.z("YEAR") < 2 and lab3.n < 2000:
        was = lab3.z("YEAR")
        lab3.frame()
        if lab3.z("YEAR") != was:
            grades.append(lab3.m.e3ram[RAM_WORLD][STATS + 10])
    while t3.year < 2:
        t3.step()
    r.append((grades == [0, 0] and t3.grade == 0 and t3.pop == 3,
              f"a town whose only house lot is full size, two years: grades {[town.GRADES[g] for g in grades]}, people still {t3.pop}"))

    # the other start: the right difficulty switch at A lays out the starter town
    lab2 = Lab(ROM, SYM)
    for _ in range(60):
        lab2.run.frame(right_a=True)
    r.append((ram_world(lab2) == town.starter_world(), "with the right difficulty switch at A, the starter town is laid out"))
    report(r)


if __name__ == "__main__":
    main()
