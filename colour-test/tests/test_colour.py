"""Check the colour look test in the kit's cycle-exact 6507, beside the
model in tools/colour.py.

    python3 tests/test_colour.py      (from colour-test/, after make)

The kit's 6507 draws no picture. So this compares what the display routine
reads, 12 strips of cartridge RAM, with the model's, and counts the lines of
every frame. `make shot` saves a real picture from a second emulator.
"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
KIT = os.path.join(os.path.dirname(ROOT), "kit")
sys.path.insert(0, os.path.join(KIT, "tools"))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from labtest import Lab, report     # noqa: E402
import colour                       # noqa: E402

BANK = 1
W, H, N = colour.W, colour.H, colour.LOTS
PF0 = {colour.strip_at(n) + i for n in (0, 3, 6, 9) for i in range(56)}     # PF0 shows 4 bits


def main():
    lab = Lab(os.path.join(ROOT, "build", "colourblock.bin"), os.path.join(ROOT, "build", "colourblock.sym"))
    r = []
    b = colour.sample()

    def ram_board():
        return list(lab.m.e3ram[BANK][0x300:0x300 + N])

    def lines_ok():
        want = colour.display_list(b)
        return all(lab.m.e3ram[BANK][a] & (0xF0 if a in PF0 else 0xFF) == v for a, v in want.items())

    def cur():
        return lab.z("CY") * W + lab.z("CX")

    def move(stick, n=1):
        for _ in range(n):
            lab.press(stick)

    def tool(name):
        while colour.TOOLS[lab.z("TOOL")] != name:
            lab.press(select=True)
        lab.frames(4)

    def use(kind_after):
        c = cur()
        lab.press(fire=True)
        lab.frames(12)
        b[c] = kind_after
        return ram_board() == b and lines_ok()

    lab.frames(200)
    r.append((ram_board() == b, "the sample town is in RAM, all 80 lots"))
    r.append((lines_ok(), "at the start: the 12 strips of lines are the model's, 672 bytes"))
    r.append((cur() == 34, f"the cursor starts in the middle: lot {cur()}"))

    seen = set()
    for _ in range(40):
        lab.frame()
        seen.add(lab.z("curprev"))
    r.append((seen == {0x80, 3 * 7 - 7}, "the cursor is lit on its row of lots, and blinks"))

    move("R", 11)
    move("D", 9)
    r.append((cur() == N - 1, f"the right and bottom edges stop the cursor: lot {cur()}"))
    move("U", 9)
    move("L", 11)
    r.append((cur() == 0, f"and the left and top edges: lot {cur()}"))
    r.append((ram_board() == b and lines_ok(), "moving the cursor changes nothing"))

    tool("HOUSE")
    r.append((use(b[0]), "nothing is built on water"))
    move("R", 5)
    move("D", 7)                                # lot 75: grass, with a road to the west
    c = cur()
    r.append((b[c] == colour.GRASS, f"lot {c} of the sample is grass"))
    r.append((use(colour.HOUSE), "fire with HOUSE: a lot marked out"))
    ok = all(use(colour.HOUSE | size << 4) for size in (1, 2, 3, 0))
    r.append((ok, "and again: sizes 1, 2 and 3, then marked out again, each drawn as the model draws it"))
    tool("ROAD")
    r.append((use(colour.ROAD), "fire with ROAD: a road, and the road beside it is drawn joined to it"))
    move("R")
    r.append((use(colour.ROAD), "another: the two join"))
    tool("CLEAR")
    r.append((use(colour.GRASS), "CLEAR: grass, and the road beside it has an end again"))
    tool("OFFICE")
    r.append((use(b[cur()]), "OFFICE builds nothing"))

    # every picture, in every column
    wrong = 0
    kinds = [k | s << 4 for k in (colour.HOUSE, colour.SHOP, colour.WORKS) for s in range(4)]
    kinds += [colour.GRASS, colour.TREES, colour.WATER, colour.ROAD, colour.POWER, colour.PARK, colour.SAFETY,
              colour.LEVEE, colour.SCHOOL, colour.HEALTH]
    for spot in range(3 * W, 4 * W):
        for v in kinds:
            lab.m.e3ram[BANK][0x300 + spot] = v
            b[spot] = v
            for q, near in enumerate((spot, spot - 1, spot + 1, spot - W, spot + W)):
                if 0 <= near < N and not (q == 1 and spot % W == 0) and not (q == 2 and spot % W == W - 1):
                    n = lab.m.ram[lab.sym["QN"] & 0x7F]
                    lab.m.ram[(lab.sym["Q"] & 0x7F) + n] = near
                    lab.m.ram[lab.sym["QN"] & 0x7F] = n + 1
            lab.frames(4)
            if not lines_ok():
                wrong += 1
    r.append((wrong == 0, f"all {len(kinds)} pictures, in each of the ten columns, are the model's"
              + (f"; {wrong} are not" if wrong else "")))

    lab.press(reset=True)
    lab.frames(200)
    b = colour.sample()
    r.append((ram_board() == b and lines_ok() and cur() == 34, "RESET lays the sample town out again"))

    lab.finish(r)
    report(r)


if __name__ == "__main__":
    main()
