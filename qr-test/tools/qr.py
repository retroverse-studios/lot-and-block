"""The QR codes of the test cartridge.

    python3 tools/qr.py OUT_DIR       writes codes.inc and links.txt

Four codes, all of links to the game's own page:

  fine      version 7, 45 squares across, correction level L: the most room
  tougher   the same size at level M: less room, and more of it can be hidden
  coarse    version 4, 33 squares, level M: what NUMERON shows today
  flicker   version 15, 77 squares, level M: half of it in each frame

Grown from NUMERON's tools/qr.py, which holds versions 3 and 4 only. The link
is in two pieces, as there: the site in capitals, which pack small, and then
# and what the game would say.
"""
import os
import random
import sys

SITE = "HTTPS://LOT-AND-BLOCK.RETROVERSE.STUDIO/"
ALNUM = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:"
SAFE = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_"    # 6 bits a letter
LEVEL = {"L": 0b01, "M": 0b00}
# across, the middles of the small eyes, data bytes in each block, correction bytes a block
SIZES = {(4, "M"): (33, (6, 26), (32, 32), 18),
         (7, "L"): (45, (6, 22, 38), (78, 78), 20),
         (7, "M"): (45, (6, 22, 38), (31, 31, 31, 31), 18),
         (15, "M"): (77, (6, 26, 48, 70), (41,) * 5 + (42,) * 5, 24)}

EXP = [1]
for _ in range(254):
    v = EXP[-1] << 1
    EXP.append(v ^ 0x11D if v > 255 else v)
LOG = {v: i for i, v in enumerate(EXP)}


def mul(a, b):
    return EXP[(LOG[a] + LOG[b]) % 255] if a and b else 0


def correction(data, n):
    g = [1]
    for i in range(n):
        g = [a ^ mul(b, EXP[i]) for a, b in zip(g + [0], [0] + g)]
    r = [0] * n
    for d in data:
        f = d ^ r[0]
        r = [a ^ mul(f, c) for a, c in zip(r[1:] + [0], g[1:])]
    return r


def number(n, bits):
    return f"{n:0{bits}b}"


def alnum(s, kind=(7, "L")):
    out = "0010" + number(len(s), 9 if kind[0] < 10 else 11)
    for i in range(0, len(s), 2):
        p = [ALNUM.index(c) for c in s[i:i + 2]]
        out += number(p[0] * 45 + p[1], 11) if len(p) == 2 else number(p[0], 6)
    return out


def octets(s, kind=(7, "L")):
    return "0100" + number(len(s), 8 if kind[0] < 10 else 16) + "".join(number(ord(c), 8) for c in s)


def room(kind):
    """How many letters fit after the #."""
    return (sum(SIZES[kind][2]) * 8 - len(alnum(SITE, kind)) - len(octets("", kind))) // 8 - 1


def bch(value, bits, poly):
    """value with its check bits after it."""
    v = value << bits
    for i in range(v.bit_length() - 1, bits - 1, -1):
        if v >> i & 1:
            v ^= poly << (i - bits)
    return value << bits | v


def code(kind, bits):
    """The code as rows of squares, True for dark. Always the standard's mask 0."""
    version, level = kind
    n, eyes, blocks, ec = SIZES[kind]
    g = {}
    for r0, c0 in ((0, 0), (0, n - 7), (n - 7, 0)):                     # the three big eyes
        for r in range(-1, 8):
            for c in range(-1, 8):
                if 0 <= r0 + r < n and 0 <= c0 + c < n:
                    g[r0 + r, c0 + c] = 0 <= r < 7 and 0 <= c < 7 and max(abs(r - 3), abs(c - 3)) != 2
    for i in range(8, n - 8):                                           # the dotted lines between them
        g[6, i] = g[i, 6] = i % 2 == 0
    for er in eyes:                                                     # the small eyes
        for ec_ in eyes:
            if (er, ec_) in ((6, 6), (6, n - 7), (n - 7, 6)):
                continue
            for r in range(-2, 3):
                for c in range(-2, 3):
                    g[er + r, ec_ + c] = max(abs(r), abs(c)) != 1
    f = bch(LEVEL[level] << 3, 10, 0x537) ^ 0x5412                      # the level and the mask, twice
    a = [(8, c) for c in (0, 1, 2, 3, 4, 5, 7, 8)] + [(r, 8) for r in (7, 5, 4, 3, 2, 1, 0)]
    b = [(r, 8) for r in range(n - 1, n - 8, -1)] + [(8, c) for c in range(n - 8, n)]
    for spots in (a, b):
        for i, at in enumerate(spots):
            g[at] = bool(f >> (14 - i) & 1)
    g[n - 8, 8] = True
    if version >= 7:                                                    # and from 7 up, the version, twice
        f = bch(version, 12, 0x1F25)
        for i in range(18):
            g[i // 3, n - 11 + i % 3] = g[n - 11 + i % 3, i // 3] = bool(f >> i & 1)

    size = sum(blocks)
    bits += "0" * min(4, size * 8 - len(bits))
    assert len(bits) <= size * 8, "too long for this code"
    bits += "0" * (-len(bits) % 8)
    d = [int(bits[i:i + 8], 2) for i in range(0, len(bits), 8)]
    d += [(0xEC, 0x11)[i % 2] for i in range(size - len(d))]
    parts, at = [], 0
    for b_ in blocks:
        parts.append(d[at:at + b_])
        at += b_
    fixes = [correction(p, ec) for p in parts]
    stream = [p[i] for i in range(max(blocks)) for p in parts if i < len(p)] + [p[i] for i in range(ec) for p in fixes]
    flow = iter("".join(number(v, 8) for v in stream))
    up = True
    for right in range(n - 1, 0, -2):
        c = right if right > 6 else right - 1
        for r in range(n - 1, -1, -1) if up else range(n):
            for k in (c, c - 1):
                if (r, k) not in g:
                    g[r, k] = (next(flow, "0") == "1") ^ ((r + k) % 2 == 0)
        up = not up
    return [[g[r, c] for c in range(n)] for r in range(n)]


def message(name, kind):
    """What stands in for a report: a name to know it by, and letters picked by chance up to the full."""
    rng = random.Random(name)
    return name + "".join(rng.choice(SAFE) for _ in range(room(kind) - len(name)))


CODES = [("Fine", (7, "L"), "FINE-"), ("Tough", (7, "M"), "TOUGHER-"), ("Coarse", (4, "M"), "COARSE-"), ("Flick", (15, "M"), "FLICKER-")]
FINE_AT = 1                                     # the code's first square in the 48 dots, or in the flickering code's 80


def link(name, kind):
    return SITE + "#" + message(name, kind)


def squares(name, kind):
    return code(kind, alnum(SITE, kind) + octets("#" + message(name, kind), kind))


def sprites(rows):
    """Six strips of 8 dots, from the bottom row up, each row twice: a square is two TV lines."""
    out = [[] for _ in range(6)]
    for row in reversed(rows):
        line = [False] * FINE_AT + row + [False] * (48 - FINE_AT - len(row))
        for s in range(6):
            out[s] += [sum(0x80 >> i for i in range(8) if line[s * 8 + i])] * 2
    return out


def columns(rows):
    """Ten strips of 8 dots, from the bottom row up, each row once. The even strips are one frame and the odd ones the next."""
    out = [[] for _ in range(10)]
    for row in reversed(rows):
        line = [False] * FINE_AT + row + [False] * (80 - FINE_AT - len(row))
        for s in range(10):
            out[s].append(sum(0x80 >> i for i in range(8) if line[s * 8 + i]))
    return out


def playfield(rows):
    """The background's six bytes, from the bottom row up."""
    out = [[] for _ in range(6)]
    for row in reversed(rows):
        pad = (40 - len(row)) // 2
        line = [False] * pad + row + [False] * (40 - pad - len(row))
        for h in (0, 1):
            p = line[h * 20:h * 20 + 20]
            out[h * 3].append(sum(0x10 << i for i in range(4) if p[i]))
            out[h * 3 + 1].append(sum(0x80 >> i for i in range(8) if p[4 + i]))
            out[h * 3 + 2].append(sum(1 << i for i in range(8) if p[12 + i]))
    return out


def main(out):
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, "codes.inc"), "w") as f, open(os.path.join(out, "links.txt"), "w") as t:
        f.write("; made by tools/qr.py. Do not edit.\n")
        for label, kind, name in CODES:
            rows = squares(name, kind)
            t.write(link(name, kind) + "\n")
            for i, strip in enumerate({4: playfield, 7: sprites, 15: columns}[kind[0]](rows)):
                f.write(f"        IF (* & $FF) + {len(strip)} > $100\n        align 256\n        ENDIF\n{label}{i}\n")
                for j in range(0, len(strip), 16):
                    f.write("        .byte " + ",".join(str(v) for v in strip[j:j + 16]) + "\n")
            print(f"{label}: {len(rows)} squares, {room(kind)} letters after the #, {room(kind) * 6 // 8} bytes")


if __name__ == "__main__":
    main(sys.argv[1])
