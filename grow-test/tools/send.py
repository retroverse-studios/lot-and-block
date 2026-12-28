"""The report as a QR code: the tables src/rooms/code.inc and pack.inc use,
and the same code made here, for the tests.

    python3 tools/send.py build/gen       writes send.inc

The code is the QR test's fine one: version 7, level L, 45 squares across.
qr-test/tools/qr.py makes it, and says how. The console starts from BASE, the
code of a message with no 1 in it, and turns over a square for each 1.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "qr-test", "tools"))
import city     # noqa: E402
import qr       # noqa: E402
import report   # noqa: E402

SITE = "HTTPS://REPORTS.RETROVERSE.STUDIO/"      # every cartridge has this in it, so it must not change
KIND = (7, "L")
N = 45
BLOCK, EC = 78, 20                              # two blocks, of so many bytes each and so many more to correct them
DOT = 1                                         # the code's first square in the 48 dots
qr.SITE = SITE


def message(text):
    """The 156 bytes of the message."""
    bits = qr.alnum(SITE) + qr.octets("#" + text)
    assert len(bits) + 4 <= 2 * BLOCK * 8, "too long for the code"
    bits += "0000"
    assert len(bits) % 8 == 0
    d = [int(bits[i:i + 8], 2) for i in range(0, len(bits), 8)]
    return d + [(0xEC, 0x11)[i % 2] for i in range(2 * BLOCK - len(d))]


def squares(text):
    """The code as rows of squares, True for dark."""
    return qr.code(KIND, qr.alnum(SITE) + qr.octets("#" + text))


def fixed():
    """The squares that are not the message's: eyes, lines, level and version."""
    a, b = [], []
    keep = qr.number
    try:                                        # the message all 0 and all 1: what stays the same is fixed
        for out, v in ((a, "0" * 8), (b, "1" * 8)):
            real = qr.correction
            qr.correction = lambda p, n: [0] * n
            qr.number = lambda n, bits, v=v: v if bits == 8 else keep(n, bits)
            out += qr.code(KIND, "")
            qr.correction = real
    finally:
        qr.number, qr.correction = keep, real
    return a, [[p == q for p, q in zip(r, s)] for r, s in zip(a, b)]


def strips(rows):
    """Six strips of 8 dots, from the bottom row up."""
    out = [[] for _ in range(6)]
    for row in reversed(rows):
        line = [False] * DOT + list(row) + [False] * (48 - DOT - N)
        for s in range(6):
            out[s].append(sum(0x80 >> i for i in range(8) if line[s * 8 + i]))
    return out


def rows_of(f, name, values):
    f.write(name + "\n")
    for i in range(0, len(values), 15):
        f.write("        .byte " + ",".join(str(v) for v in values[i:i + 15]) + "\n")


def main(out):
    base, still = fixed()
    assert sum(not v for r in still for v in r) == 8 * 2 * (BLOCK + EC)
    g = [1]
    for i in range(EC):
        g = [a ^ qr.mul(b, qr.EXP[i]) for a, b in zip(g + [0], [0] + g)]
    head = message("")[:25]                     # the address, 25 whole bytes
    assert len(qr.alnum(SITE)) == 200
    with open(os.path.join(out, "send.inc"), "w") as f:
        f.write(f"; Written by tools/send.py.\nQR_N = {N}\nQR_BLOCK = {BLOCK}\nQR_EC = {EC}\nQR_DOT = {DOT}\nPK_HEAD = {len(head)}\n")
        f.write("        MAC QR_BASE_TABLE\n")
        for i, s in enumerate(strips(base)):
            rows_of(f, f"QBase{i}", s)
        f.write("        ENDM\n        MAC QR_FIXED_TABLE\n")
        for i, s in enumerate(strips(still)):
            rows_of(f, f"QFix{i}", s)
        f.write("        ENDM\n        MAC QR_SUMS_TABLE\n")
        rows_of(f, "QExp", [qr.EXP[i % 255] for i in range(256)])
        rows_of(f, "QLog", [qr.LOG.get(i, 0) for i in range(256)])
        rows_of(f, "QGen", [qr.LOG[v] for v in g[1:]])
        f.write("        ENDM\n        MAC PK_TABLE\n")
        rows_of(f, "PkHead", head)
        f.write(f'PkSafe  .byte "{report.SAFE[:32]}"\n        .byte "{report.SAFE[32:]}"\n        ENDM\n')
        lines = [(0, "POINT YOUR PHONE AT THIS"), (1, "PACKING THE TOWN'S MAP"), (2, "THE MAP: CODE"), (3, "THE TOWN IS TOO BIG")]     # the third's end is the console's
        f.write(f"CT_NQ = {city.NQ}\nCT_PART = {city.PART}\nCT_PARTS = {city.PARTS}\n        MAC CT_TABLE\n")
        rows_of(f, "CtChance", city.START)
        f.write("CtLine  .byte " + ", ".join(f"<(CtText+{24 * i})" for i, _ in lines) + "\n        ALIGN 128\nCtText\n")
        for _, line in lines:
            f.write(f'        .byte "{line[:12]:<12}", "{line[12:]:<12}"\n')
        f.write("        ENDM\n")


if __name__ == "__main__":
    main(sys.argv[1])
