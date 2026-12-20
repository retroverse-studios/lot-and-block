#!/usr/bin/env python3
"""Make a holder that joins two joysticks into one twin-stick controller.

    python3 tools/holder.py OUT_DIR
    python3 tools/holder.py OUT_DIR --name mystick --base 98 101

Writes, in OUT_DIR, for each stick it knows (or the one named):

    holder-NAME-tray.stl        one tray: print it twice
    holder-key.stl              the H-shaped key that locks two trays together: print two
    holder-NAME-template.pdf    a page at full size to check the fit and to cut a wooden one
    holder.png                  two trays and their keys from above

A tray is a floor with a wall round a square pocket. The pocket is square so
a stick can stand in it turned any way, with its fire button where the
player's thumb is. Two trays stand side by side, and a key dropped into the
slots where they meet holds them together. A tray alone holds one stick.

The sizes of the sticks are the makers' published outer sizes, not
measurements of a base: nobody publishes the base alone. The base is the
widest part of a stick, so the pocket is made a few millimetres larger than
the outer size, and the paper template is there to check it first.

Every shape is a height above each point of a grid, so nothing overhangs and
everything prints as it stands, with no supports.
"""
import argparse
import os
import struct
import sys

from PIL import Image, ImageDraw, ImageFont

# The sticks: published outer width and depth in mm, and where the figures come from.
STICKS = {
    "cx40": ("Atari CX40 (1978)", 102.0, 102.0, "dimensions.com: 4 in by 4 in"),
    "cx40plus": ("Atari CX40+ (2023)", 107.0, 104.0, "atari.com: 4.21 in by 4.09 in"),
}

ROOM = 4.0          # the pocket is this much larger than the stick, in all: 2 mm a side
FLOOR = 3.0         # the floor's thickness
TOP = 15.0          # the wall's height from the table
LOW = 8.0           # the height left at a notch
WALL = 6.0          # the front and back walls
SIDE = 14.0         # the side walls, thick enough for the key's slots
CABLE = 24.0        # the notch in the back wall, for a cable that leaves low
THUMB = 36.0        # the notch in the front wall, to lift a stick out

# The key, across the seam between two trays: a neck with a head at each end.
NECK_W, NECK_L = 6.0, 8.4       # the neck crosses the seam, 4.2 mm into each tray
HEAD_W, HEAD_L = 12.0, 6.0
KEY_H = TOP - FLOOR             # it stands on the slot's floor, flush with the top
CLEAR = 0.3                     # the slot is this much larger on each side


def tray_size(w, d):
    p = max(w, d) + ROOM
    return p, p + 2 * SIDE, p + 2 * WALL


def tray_height(w, d):
    """-> (pocket, outer width, outer depth, h(x, y)) for a stick of outer size w by d."""
    p, ow, od = tray_size(w, d)
    slots = []
    for y in (od / 4, 3 * od / 4):          # two slots on each side wall, open to its outer face
        for edge, sign in ((0.0, 1), (ow, -1)):
            n0, n1 = edge, edge + sign * (NECK_L / 2 - CLEAR / 2)      # the shoulder: a little play for the head
            h0, h1 = n1, edge + sign * (NECK_L / 2 + HEAD_L + CLEAR)
            slots.append((min(n0, n1), max(n0, n1), y - NECK_W / 2 - CLEAR, y + NECK_W / 2 + CLEAR))
            slots.append((min(h0, h1), max(h0, h1), y - HEAD_W / 2 - CLEAR, y + HEAD_W / 2 + CLEAR))

    def h(x, y):
        for x0, x1, y0, y1 in slots:
            if x0 <= x < x1 and y0 <= y < y1:
                return FLOOR
        if SIDE <= x < ow - SIDE and WALL <= y < od - WALL:
            return FLOOR                                    # the pocket
        if abs(x - ow / 2) < CABLE / 2 and y >= od - WALL:
            return LOW                                      # the back wall's notch
        if abs(x - ow / 2) < THUMB / 2 and y < WALL:
            return LOW                                      # the front wall's notch
        return TOP

    cuts_x = {0.0, ow, SIDE, ow - SIDE, ow / 2 - CABLE / 2, ow / 2 + CABLE / 2, ow / 2 - THUMB / 2, ow / 2 + THUMB / 2}
    cuts_y = {0.0, od, WALL, od - WALL}
    for x0, x1, y0, y1 in slots:
        cuts_x |= {x0, x1}
        cuts_y |= {y0, y1}
    return p, ow, od, h, sorted(cuts_x), sorted(cuts_y)


def key_height():
    half = NECK_L / 2
    hw, nw = HEAD_W / 2, NECK_W / 2

    def h(x, y):
        if abs(x) < half and abs(y) < nw:
            return KEY_H
        if half <= abs(x) < half + HEAD_L and abs(y) < hw:
            return KEY_H
        return 0.0

    xs = [-half - HEAD_L, -half, half, half + HEAD_L]
    ys = [-hw, -nw, nw, hw]
    return h, xs, ys


def mesh(h, xs, ys):
    """Triangles of the solid under h, on the grid of cut lines xs by ys. A cell
    of height 0 is a hole. Walls are cut at every height there is, so that each
    meets its neighbours edge to edge (as tools/service_models.py's mesh)."""
    nx, ny = len(xs) - 1, len(ys) - 1
    z = [[h((xs[i] + xs[i + 1]) / 2, (ys[j] + ys[j + 1]) / 2) for j in range(ny)] for i in range(nx)]
    cuts = sorted({v for col in z for v in col} | {0.0})
    tris = []

    def quad(a, b, c, d):                       # corners anticlockwise seen from outside
        tris.extend(((a, b, c), (a, c, d)))

    def at(i, j):
        return z[i][j] if 0 <= i < nx and 0 <= j < ny else 0.0

    for i in range(nx):
        for j in range(ny):
            t = z[i][j]
            if t <= 0:
                continue
            x0, x1, y0, y1 = xs[i], xs[i + 1], ys[j], ys[j + 1]
            quad((x0, y0, t), (x1, y0, t), (x1, y1, t), (x0, y1, t))
            quad((x0, y0, 0), (x0, y1, 0), (x1, y1, 0), (x1, y0, 0))
            for nz, p, q in ((at(i + 1, j), (x1, y0), (x1, y1)), (at(i - 1, j), (x0, y1), (x0, y0)),
                             (at(i, j + 1), (x1, y1), (x0, y1)), (at(i, j - 1), (x0, y0), (x1, y0))):
                levels = [nz] + [v for v in cuts if nz < v < t] + [t]
                for lo, hi in zip(levels, levels[1:]):
                    if lo < hi:
                        quad((p[0], p[1], lo), (q[0], q[1], lo), (q[0], q[1], hi), (p[0], p[1], hi))
    return tris


def closed(tris):
    """Every edge is used once each way: the triangles close a solid."""
    edges = {}
    for a, b, c in tris:
        for e in ((a, b), (b, c), (c, a)):
            edges[e] = edges.get(e, 0) + 1
    return all(n == 1 and edges.get((e[1], e[0])) == 1 for e, n in edges.items())


def write_stl(path, tris, title):
    with open(path, "wb") as f:
        f.write(title.encode()[:80].ljust(80, b" "))
        f.write(struct.pack("<I", len(tris)))
        for a, b, c in tris:
            u = [b[i] - a[i] for i in range(3)]
            v = [c[i] - a[i] for i in range(3)]
            n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
            m = sum(k * k for k in n) ** 0.5 or 1.0
            f.write(struct.pack("<12fH", *(k / m for k in n), *a, *b, *c, 0))


def font(size, bold=False):
    for name in (("Arial Bold.ttf", "DejaVuSans-Bold.ttf") if bold else ("Arial.ttf", "DejaVuSans.ttf")):
        for d in ("/System/Library/Fonts/Supplemental", "/Library/Fonts", "/usr/share/fonts/truetype/dejavu"):
            p = os.path.join(d, name)
            if os.path.exists(p):
                return ImageFont.truetype(p, size)
    return ImageFont.load_default()


INK, PAPER, SHADE, LIGHT = (35, 50, 74), (251, 245, 227), (201, 189, 154), (240, 185, 63)


def picture(path, w, d):
    """Two trays side by side and their keys, from above, at 4 px a mm."""
    p, ow, od, h, xs, ys = tray_height(w, d)
    s, m = 4, 40
    img = Image.new("RGB", (int(2 * ow * s) + 2 * m, int(od * s) + 2 * m), PAPER)
    g = ImageDraw.Draw(img)
    col = {TOP: INK, LOW: (86, 98, 122), FLOOR: SHADE}
    for k in range(2):
        ox = m + k * ow * s
        for i in range(len(xs) - 1):
            for j in range(len(ys) - 1):
                v = h((xs[i] + xs[i + 1]) / 2, (ys[j] + ys[j + 1]) / 2)
                g.rectangle([ox + xs[i] * s, m + (od - ys[j + 1]) * s, ox + xs[i + 1] * s - 1, m + (od - ys[j]) * s - 1], fill=col[v])
    kh, kx, ky = key_height()
    for y in (od / 4, 3 * od / 4):          # the keys in the slots where the trays meet
        cx, cy = m + ow * s, m + (od - y) * s
        for i in range(len(kx) - 1):
            for j in range(len(ky) - 1):
                if kh((kx[i] + kx[i + 1]) / 2, (ky[j] + ky[j + 1]) / 2):
                    g.rectangle([cx + kx[i] * s, cy - ky[j + 1] * s, cx + kx[i + 1] * s - 1, cy - ky[j] * s - 1], fill=LIGHT)
    img.save(path)


def template(path, name, title, w, d, source):
    """A4 at 300 dots an inch: one tray at full size, and on a second page how to build a wooden one."""
    dpi = 300
    mm = dpi / 25.4
    W, H = int(210 * mm), int(297 * mm)
    p, ow, od, h, xs, ys = tray_height(w, d)
    big, mid, small = font(56, True), font(38), font(32)

    page = Image.new("RGB", (W, H), "white")
    g = ImageDraw.Draw(page)
    g.text((int(18 * mm), int(16 * mm)), f"Twin-stick holder: {title}", font=big, fill=INK)
    g.text((int(18 * mm), int(26 * mm)), "Print at actual size (100%). The bar below must measure 100 mm.", font=mid, fill=INK)
    bx, by = int(18 * mm), int(34 * mm)
    g.rectangle([bx, by, bx + int(100 * mm), by + int(4 * mm)], outline=INK, width=4)
    for k in range(0, 101, 10):
        x = bx + int(k * mm)
        g.line([x, by, x, by + int(4 * mm if k % 50 == 0 else 2 * mm)], fill=INK, width=4)
    g.text((bx + int(102 * mm), by - 4), "100 mm", font=small, fill=INK)

    ox, oy = (W - ow * mm) / 2, int(50 * mm)            # the tray, seen from above, at full size
    X = lambda x: ox + x * mm                           # noqa: E731
    Y = lambda y: oy + (od - y) * mm                    # noqa: E731
    g.rectangle([X(0), Y(od), X(ow), Y(0)], outline=INK, width=6)
    g.rectangle([X(SIDE), Y(od - WALL), X(ow - SIDE), Y(WALL)], outline=INK, width=3)
    for x0 in (ow / 2 - CABLE / 2, ow / 2 + CABLE / 2):
        g.line([X(x0), Y(od), X(x0), Y(od - WALL)], fill=INK, width=3)
    for x0 in (ow / 2 - THUMB / 2, ow / 2 + THUMB / 2):
        g.line([X(x0), Y(WALL), X(x0), Y(0)], fill=INK, width=3)
    g.text((X(SIDE) + 20, Y(od - WALL) + 20), f"The pocket: {p:.0f} mm square", font=mid, fill=INK)
    g.text((X(SIDE) + 20, Y(od - WALL) + 70), "Stand your stick here.", font=mid, fill=INK)
    g.text((X(SIDE) + 20, Y(od - WALL) + 115), "It should fit inside the line", font=small, fill=INK)
    g.text((X(SIDE) + 20, Y(od - WALL) + 155), "with about 2 mm to spare each side.", font=small, fill=INK)
    g.text((X(ow / 2 - CABLE / 2), Y(od) - 45), "cable notch", font=small, fill=INK)
    g.text((X(ow / 2 - THUMB / 2), Y(0) + 12), "thumb notch", font=small, fill=INK)
    g.text((X(0), Y(0) + 70), f"The outer line is the tray: {ow:.0f} by {od:.0f} mm. Its walls are {TOP:.0f} mm high.", font=small, fill=INK)

    ty = Y(0) + 140
    for line in (f"The stick's size, {w:.0f} by {d:.0f} mm, is its maker's published outer size",
                 f"({source}), not a measurement of the base.",
                 "If your stick does not fit, measure its base and make a tray of",
                 "that size: python3 tools/holder.py OUT --name mine --base WIDTH DEPTH",
                 "A loose stick can be packed with felt pads on the pocket's walls."):
        g.text((int(18 * mm), ty), line, font=small, fill=INK)
        ty += 46

    page2 = Image.new("RGB", (W, H), "white")
    g = ImageDraw.Draw(page2)
    r = 12                                                    # rails of 12 mm square timber
    bw, bd = 2 * p + 3 * r, p + 2 * r
    lines = [
        ("A wooden holder", big),
        ("", small),
        ("One board holds both sticks. The pockets are made by rails glued to it.", small),
        ("", small),
        ("Cut:", mid),
        (f"  1 board of 6 to 9 mm plywood, {bw:.0f} by {bd:.0f} mm", small),
        (f"  2 long rails, front and back, 12 mm square, {bw:.0f} mm", small),
        (f"  3 short rails, the two ends and the middle, 12 mm square, {p:.0f} mm", small),
        ("", small),
        ("Glue the long rails along the board's front and back edges, and the", small),
        ("short rails between them at each end and in the middle. That leaves two", small),
        (f"pockets {p:.0f} mm square. Check each with page 1 before the glue sets.", small),
        ("", small),
        (f"Cut a notch {CABLE:.0f} mm wide in the back rail behind each pocket, half its", small),
        (f"height, for the cable. A notch {THUMB:.0f} mm wide in the front rail helps a", small),
        ("thumb lift the stick out.", small),
        ("", small),
        ("Stick rubber feet under the corners. Sand the edges round.", small),
        ("", small),
        ("The pockets are square, so each stick can stand turned any way.", small),
        ("Try both before the glue: put each fire button where a thumb rests.", small),
        ("", small),
        ("The 3D-printed holder is two trays, each with one pocket,", small),
        ("joined by two printed keys: holder-*-tray.stl and holder-key.stl.", small),
        ("", small),
        (f"Lot & Block, a RetroVerse Studios game for the Atari 2600. {name}", small),
    ]
    y = int(18 * mm)
    for text, f in lines:
        g.text((int(18 * mm), y), text, font=f, fill=INK)
        y += 50 if f is small else 70
    page.save(path, resolution=dpi, save_all=True, append_images=[page2])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--name", help="a name for a stick of your own")
    ap.add_argument("--base", nargs=2, type=float, metavar=("WIDTH", "DEPTH"), help="its base in mm")
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    sticks = dict(STICKS)
    if a.name:
        if not a.base:
            sys.exit("--name needs --base WIDTH DEPTH")
        sticks = {a.name: (a.name, a.base[0], a.base[1], "measured")}
    bad = []
    for name, (title, w, d, source) in sticks.items():
        p, ow, od, h, xs, ys = tray_height(w, d)
        tris = mesh(h, xs, ys)
        bad += [] if closed(tris) else [name]
        write_stl(os.path.join(a.out, f"holder-{name}-tray.stl"), tris, f"Twin-stick holder tray, {title}")
        template(os.path.join(a.out, f"holder-{name}-template.pdf"), name, title, w, d, source)
        print(f"{name}: pocket {p:.0f} mm, tray {ow:.0f} by {od:.0f} by {TOP:.0f} mm, {len(tris)} triangles")
    kh, kx, ky = key_height()
    key = mesh(kh, kx, ky)
    bad += [] if closed(key) else ["key"]
    write_stl(os.path.join(a.out, "holder-key.stl"), key, "Twin-stick holder key")
    if not a.name:
        title, w, d, _ = STICKS["cx40plus"]
        picture(os.path.join(a.out, "holder.png"), w, d)
    if bad:
        sys.exit(f"NOT a closed solid: {bad}")
    print("every file is a closed solid")


if __name__ == "__main__":
    main()
