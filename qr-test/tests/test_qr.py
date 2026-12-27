"""Check the cartridge's pictures, and read the codes back.

Run by `make test`, which builds the cartridge and saves the frames first.

  1. The codes tools/qr.py makes are, square for square, the ones the segno
     library makes for the same message.
  2. The picture on the screen is the code, dot for dot.
  3. Two QR readers read the picture as a phone might see it: turned a
     little, blurred, speckled, at two sizes.

It is a picture from an emulator. It says nothing about a real television.
"""
import os
import sys

import cv2
import numpy as np
import segno
import zxingcpp
from PIL import Image

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(HERE, "tools"))
import qr  # noqa: E402

bad = 0


def check(ok, what):
    global bad
    bad += not ok
    print("ok  " if ok else "FAIL", what)


def photo(dots, wide, blur, turn, seed):
    """The screen as a photo: 160 dots by the lines, on a 4 by 3 screen."""
    im = cv2.resize(dots, (wide, wide * 3 // 4), interpolation=cv2.INTER_NEAREST)
    h, w = im.shape
    im = cv2.warpAffine(im, cv2.getRotationMatrix2D((w / 2, h / 2), turn, 1), (w, h), borderValue=20)
    im = cv2.GaussianBlur(im, (0, 0), blur)
    return np.clip(im + np.random.default_rng(seed).normal(0, 8, im.shape), 0, 255).astype(np.uint8)


for (label, kind, name), frame in zip(qr.CODES, (30, 60, 90)):
    rows, link = np.array(qr.squares(name, kind)), qr.link(name, kind)
    n = len(rows)

    # segno has no call for a message in two pieces, so compare on one: the same maker, all in bytes.
    text = "x" * (sum(qr.SIZES[kind][2]) - 2)
    theirs = segno.make(text, version=kind[0], error=kind[1], mask=0, mode="byte", boost_error=False)
    check([[bool(v) for v in r] for r in theirs.matrix] == qr.code(kind, qr.octets(text)), f"{label}: the maker agrees with segno")

    shot = np.array(Image.open(os.path.join(HERE, "build", f"qrtest-f{frame}.png")).convert("L"))
    down, across = shot.shape[0] / 212, shot.shape[1] / 160
    shot = shot[int(down / 2)::int(down), int(across / 2)::int(across)][:212, :160]
    dark = shot < 100
    end = int(np.argmax(dark.all(axis=1)))                      # below the picture the screen is black
    dark, shot = dark[:end], shot[:end]
    sw, sh = (4, 5) if kind[0] == 4 else (1, 2)
    want = np.kron(rows, np.ones((sh, sw))).astype(bool)
    x = 12 if kind[0] == 4 else 56 + qr.FINE_AT
    y = int(np.argmax(dark.any(axis=1)))
    seen = dark[y:y + n * sh, x:x + n * sw]
    check(seen.shape == want.shape and (seen == want).all(), f"{label}: the picture is the code, dot for dot (line {y})")
    border = dark.copy()
    border[y:y + n * sh, x:x + n * sw] = False
    if kind[0] == 4:
        check(not border.any(), f"{label}: nothing else on the screen")
    else:
        ys, xs = np.nonzero(border)
        check(len(ys) and ys.min() >= y + n * sh + 16, f"{label}: only the mark, well below the code")

    a = b = 0
    for wide in (1000, 1700):
        for i in range(4):
            im = photo(shot, wide, wide / 1500 * (1 + i * .4), i - 2, i)
            a += any(r.text == link for r in zxingcpp.read_barcodes(im))
            b += cv2.QRCodeDetector().detectAndDecode(im)[0] == link
    check(a == 8, f"{label}: zxing reads {a} of 8 photos, OpenCV {b} of 8")
sys.exit(bool(bad))
