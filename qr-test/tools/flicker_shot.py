"""The flickering code's pictures: its two frames, and the two together as an eye sees them.

    python3 tools/flicker_shot.py build/qrtest shots
"""
import sys

from PIL import Image

a, b = (Image.open(f"{sys.argv[1]}-f{n}.png").convert("RGB") for n in (120, 121))
a.save(f"{sys.argv[2]}/flicker-half-1.png")
b.save(f"{sys.argv[2]}/flicker-half-2.png")
Image.blend(a, b, .5).save(f"{sys.argv[2]}/flicker.png")
