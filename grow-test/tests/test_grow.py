"""Check the grow test in the kit's cycle-exact 6507, beside the rules in
tools/town.py (class Town).

    python3 tests/test_grow.py        (from grow-test/, after make)

After every frame the model is stepped to the lot the cartridge has reached,
and the two worlds must be the same, all 864 lots, with the same counts.
The player's building is given to the model at the moment the cartridge does
it. The picture must be the model's, dot for dot. Every frame must be 262
lines. It also says how long a month takes.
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


def main():
    lab = Lab(os.path.join(ROOT, "build", "growtown.bin"), os.path.join(ROOT, "build", "growtown.sym"))
    r = []
    t = town.Town(town.world())
    bad = []                                # frames where the two differed

    def ram_world():
        ram = lab.m.e3ram[RAM_WORLD]
        return [list(ram[y * town.WW:(y + 1) * town.WW]) for y in range(town.WH)]

    def word(name):
        return lab.z(name) + 256 * lab.z(name, 1)

    def sync():
        """Step the model to where the cartridge is, and compare."""
        want = (lab.z("MONTH"), lab.z("SWX"), lab.z("SWY"))
        for _ in range(town.WW * town.WH * 3):
            if (t.month, t.x, t.y) == want:
                break
            t.step()
        else:
            bad.append((lab.n, "the model never reached", want))
            return
        if ram_world() != t.w:
            bad.append((lab.n, "worlds differ"))
        if (word("POP"), word("SHOPS"), word("WORKS"), lab.z("STN")) != (t.pop, t.shops, t.works, t.stn):
            bad.append((lab.n, "counts differ"))
        if [lab.z("WANT", i) for i in range(3)] + [lab.z("POWOK")] != t.want + [t.powok]:
            bad.append((lab.n, "wants differ"))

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

    def build():
        """Fire, and give the model the same lot as the cartridge builds it:
        at the start of the first frame with fire let go."""
        for _ in range(3):
            frame(fire=True)
        x, y = cursor_lot()
        kind = town.TOOLS[lab.z("TOOL")][1]
        if t.w[y][x] & 15 != town.WATER:
            t.w[y][x] = kind
        frames(3)
        return x, y

    def months(n):
        """Frames until n more months have passed."""
        for _ in range(n):
            was = lab.z("MONTH")
            while lab.z("MONTH") == was:
                frame()

    def settle():
        """Frames until nothing waits to be drawn."""
        for _ in range(200):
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
        r.append((top[12:20] == f"POP {t.pop:04d}" and low[12:] == need,
                  f"{what}: the text says {top[12:20]!r} and {low[12:]!r}"))

    lab.frames(60)
    sync()
    r.append((lab.z("room") == 1 and not bad, "the starting world is in RAM, and the rules have begun"))
    picture_ok("at the start")
    r.append((lab.text(64, G)[:12] == "> ROAD      " and lab.text(64, G)[22:] == "B2", f"the status line: {lab.text(64, G)!r}"))

    first = lab.n
    while lab.z("MONTH") < 12 and lab.n < first + 3000:
        frame()
    per_month = (lab.n - first) / 12
    r.append((lab.z("MONTH") == 12 and 105 <= per_month <= 110, f"a month, one pass over 864 lots, takes {per_month:.0f} frames: {per_month / 60:.1f} seconds"))
    r.append((lab.z("SPEED") == 8, f"at {lab.z('SPEED')} lots a frame, the game's pace"))
    lab.m.ram[lab.sym["SPEED"] & 0x7F] = 255     # from here as fast as the 6507 can, to keep the test short
    first = lab.n
    months(12)
    r.append((True, f"flat out, a month takes {(lab.n - first) / 12:.0f} frames"))
    months(40)
    r.append((not bad, f"{lab.n} frames in, the cartridge and the model agree after every one"
              + ("" if not bad else f"; NOT: {bad[:3]}")))
    r.append((t.pop == 18 and t.shops == 6 and t.works == 6,
              f"the ten marked lots are all built to size 3: people {t.pop}, shops {t.shops}, works {t.works}"))
    picture_ok("with the town grown")
    text_ok("then")

    # the player: a road west of the town's, and two house lots on it
    r.append((cursor_lot() == (17, 11), f"the cursor is just west of the road's end: {cursor_lot()}"))
    spot = build()
    r.append((t.w[11][17] == town.ROAD and not bad, f"a road at {spot}"))
    lab.press(select=True)                  # the next tool: HOUSE
    sync()
    push("U")
    a = build()
    push("D"); push("D")
    b = build()
    r.append((lab.z("TOOL") == 1 and a == (17, 10) and b == (17, 12) and t.w[10][17] == town.HOUSE,
              f"house lots marked at {a} and {b}"))
    months(30)
    r.append((not bad and t.w[10][17] >> 4 >= 1 and t.w[12][17] >> 4 >= 1,
              f"and both are built on: sizes {t.w[10][17] >> 4} and {t.w[12][17] >> 4}, people {t.pop}"))
    picture_ok("after building")
    text_ok("then")
    r.append((lab.text(72, G)[:12] == f"ON HOUSE   {t.w[12][17] >> 4}", f"the lot under the cursor: {lab.text(72, G)[:12]!r}"))

    # take the road away: the two houses have no road, and shrink to nothing
    push("U")
    for _ in range(5):
        lab.press(select=True)
        sync()
    r.append((town.TOOLS[lab.z("TOOL")][0] == "CLEAR", "SELECT five times: CLEAR"))
    build()
    r.append((t.w[11][17] == town.GRASS, "the road is cleared"))
    months(48)
    r.append((not bad and t.w[10][17] == town.HOUSE and t.w[12][17] == town.HOUSE,
              f"with no road the two houses shrink back to marked lots: {t.w[10][17]:#x}, {t.w[12][17]:#x}"))
    picture_ok("at the end")
    text_ok("then")
    r.append((not bad, f"{lab.n} frames: the cartridge and the model agreed after every one"
              + ("" if not bad else f"; NOT: {bad[:3]}")))

    lab.finish(r)
    report(r)


if __name__ == "__main__":
    main()
