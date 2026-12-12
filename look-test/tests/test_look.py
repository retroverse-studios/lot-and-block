"""Check the look test in the kit's cycle-exact 6507, beside the model in
tools/town.py.

    python3 tests/test_look.py        (from look-test/, after make)

The world in RAM must be the sample world. Every block's picture must be the
model's, dot for dot, but for the cursor's lot. The cursor must stop at the
world's edges. Building must change the world and the picture, and not on
water. Every frame must be 262 lines.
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
    lab = Lab(os.path.join(ROOT, "build", "lookblock.bin"), os.path.join(ROOT, "build", "lookblock.sym"))
    r = []
    w = town.world()

    def ram_world():
        ram = lab.m.e3ram[RAM_WORLD]
        return [list(ram[y * town.WW:(y + 1) * town.WW]) for y in range(town.WH)]

    def where():
        return lab.z("BX"), lab.z("BY"), lab.z("CX"), lab.z("CY")

    def lots():
        """The picture's top 64 rows, less the cursor's lot."""
        bx, by, cx, cy = where()
        return {p for p in lab.picture() if p[1] < 64 and not (p[0] // 8 == cx and p[1] // 8 == cy)}

    def block_ok(what):
        bx, by, cx, cy = where()
        want = town.render(w, bx, by, skip={(cx, cy)})
        got = lots()
        r.append((got == want, f"{what}: block {'ABC'[bx]}{by + 1} is the model's, dot for dot"
                  + ("" if got == want else f" ({len(got ^ want)} dots differ)")))

    def move(stick, n=1):
        for _ in range(n):
            lab.press(stick)

    lab.frames(60)
    r.append((lab.z("room") == 1 and ram_world() == w, "the sample world is in RAM, all 864 lots"))
    r.append((where() == (1, 1, 5, 3), f"it opens on the middle block with the cursor at 5, 3: {where()}"))
    block_ok("at the start")
    r.append((lab.text(64, G) == "> ROAD      BLOCK B2    ", f"the status line: {lab.text(64, G)!r}"))
    r.append((lab.text(72, G) == "ON GRASS     FIRE BUILDS", f"the line under it: {lab.text(72, G)!r}"))

    # the cursor's frame: the lot's border lit while it shows
    seen = set()
    for _ in range(40):
        lab.frame()
        cur = {p for p in lab.picture() if p[1] < 64 and p[0] // 8 == 5 and p[1] // 8 == 3}
        seen.add(len(cur))
    r.append((seen == {0, 28}, f"the cursor's frame blinks on an empty lot: {sorted(seen)} dots"))

    move("R", 6)                            # to the block's right edge
    r.append((where() == (1, 1, 11, 3), f"six pushes right: {where()}"))
    move("R")
    lab.frames(40)
    r.append((where() == (2, 1, 0, 3), f"one more: the next block, at its left edge: {where()}"))
    block_ok("after going east")
    r.append((lab.text(64, G)[12:20] == "BLOCK C2", f"and its name: {lab.text(64, G)[12:20]!r}"))
    move("R", 14)
    lab.frames(20)
    r.append((where() == (2, 1, 11, 3), f"the world's east edge stops the cursor: {where()}"))
    move("D", 6)
    lab.frames(40)
    r.append((where() == (2, 2, 11, 1), f"down off the bottom: the block below: {where()}"))
    block_ok("after going south")
    move("D", 10)
    lab.frames(20)
    r.append((where()[1:] == (2, 11, 7), f"the world's south edge stops it: {where()}"))

    for bx, by in ((1, 2), (0, 2), (0, 1), (0, 0), (1, 0), (2, 0)):     # every other block
        cbx, cby, cx, cy = where()
        if bx < cbx:
            move("L", cx + 1)
        elif bx > cbx:
            move("R", 12 - cx)
        elif by < cby:
            move("U", cy + 1)
        else:
            move("D", 8 - cy)
        lab.frames(40)
        r.append((where()[:2] == (bx, by), f"walked to block {'ABC'[bx]}{by + 1}"))
        block_ok("there")
    move("U", 9)
    move("L", 40)
    lab.frames(20)

    # back to the town, and build
    lab.press(reset=True)
    lab.frames(60)
    r.append((where() == (1, 1, 5, 3) and ram_world() == w, "RESET lays the sample world out again"))
    move("L")                               # 4, 3 of block B2 is world 16, 11: grass by the river
    lab.press(fire=True)
    lab.frames(10)
    w[11][16] = town.ROAD
    r.append((ram_world() == w, "fire builds a road under the cursor"))
    move("R")
    lab.press(fire=True)
    lab.frames(10)
    w[11][17] = town.ROAD
    r.append((ram_world() == w, "and another beside it, which joins the town's road"))
    move("R", 2)
    lab.frames(10)
    block_ok("with the cursor moved off")
    r.append((lab.text(72, G)[:12] == "ON ROAD     ", f"the lot's name: {lab.text(72, G)[:12]!r}"))

    lab.frame(fire=True)                    # fire held, right: the next tool, and nothing built
    lab.frame("R", fire=True)
    lab.frame("R", fire=True)
    lab.frame(fire=True)
    lab.frames(10)
    r.append((lab.z("TOOL") == 1 and ram_world() == w and lab.text(64, G)[:12] == "> HOUSE     ",
              f"fire held and right chooses HOUSE and builds nothing: {lab.text(64, G)[:12]!r}"))
    lab.press(select=True)
    lab.frames(10)
    r.append((lab.z("TOOL") == 2 and lab.text(64, G)[:12] == "> SHOP      ", "SELECT is the next tool"))
    move("U")                               # 7, 2 is world 19, 10: a house. Put a shop on it
    bx, by, cx, cy = where()
    lab.press(fire=True)
    lab.frames(10)
    w[by * 8 + cy][bx * 12 + cx] = town.SHOP
    r.append((ram_world() == w, f"a shop at {cx}, {cy}"))
    move("L", 4)                            # 3, 2 is world 15, 10: water
    bx, by, cx, cy = where()
    r.append((w[by * 8 + cy][bx * 12 + cx] == town.WATER, f"the cursor is on water at {cx}, {cy}"))
    lab.press(fire=True)
    lab.frames(10)
    r.append((ram_world() == w, "nothing is built on water"))
    move("D", 2)
    lab.frames(20)
    block_ok("at the end")

    lab.finish(r)
    report(r)


if __name__ == "__main__":
    main()
