"""Draws res/app.ico. Needs Pillow; only rerun it when the icon changes."""
from math import cos, pi, sin
from pathlib import Path

from PIL import Image, ImageDraw


def icon(size):
    s = size * 8
    im = Image.new("RGBA", (s, s))
    d = ImageDraw.Draw(im)
    mask = Image.new("L", (s, s))
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, s - 1, s - 1), s * 0.2, fill=255)
    for y in range(s):  # leafy green, darker towards the bottom
        k = y / s
        d.line((0, y, s, y), fill=(int(134 - 52 * k), int(197 - 43 * k), int(88 - 25 * k)))
    c = s / 2
    # Five coral petals around a golden centre.
    for length, r, colour in ((0.23, 0.185, (255, 128, 112)), (0.17, 0.06, (255, 184, 160))):
        for i in range(5):
            a = 2 * pi * i / 5 - pi / 2
            x, y, q = c + s * length * cos(a), c + s * length * sin(a), s * r
            d.ellipse((x - q, y - q, x + q, y + q), fill=colour)
    for r, colour in ((0.12, (255, 226, 110)), (0.055, (232, 160, 48))):
        q = s * r
        d.ellipse((c - q, c - q, c + q, c + q), fill=colour)
    im.putalpha(mask)
    return im.resize((size, size), Image.LANCZOS)


sizes = [16, 20, 24, 32, 40, 48, 64, 128, 256]
images = [icon(n) for n in sizes]
out = Path(__file__).resolve().parent.parent / "res" / "app.ico"
images[-1].save(out, sizes=[(n, n) for n in sizes], append_images=images[:-1])
