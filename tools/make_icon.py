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
    d.rectangle((0, 0, s, s), fill=(245, 230, 200))
    # Sea with a wavy edge over the sand.
    edge = [(x, s * (0.40 + 0.05 * sin(x / s * 4 * pi))) for x in range(0, s + 1, 4)]
    d.polygon([(0, 0), *edge, (s, s * 0.4), (s, 0)], fill=(47, 140, 140))
    c = s / 2
    pts = []
    n = 13 if size < 32 else 17
    for i in range(n * 2):
        r = s * (0.23 if i % 2 else (0.45 if i % 4 else 0.38))
        a = pi * i / n - pi / 2
        pts.append((c + r * cos(a), c + r * sin(a)))
    d.polygon(pts, fill=(62, 34, 88))
    r = s * 0.22
    d.ellipse((c - r, c - r, c + r, c + r), fill=(128, 78, 168))
    for i in range(5):
        a, r = 2 * pi * i / 5 - pi / 2, s * 0.03
        x, y = c + s * 0.125 * cos(a), c + s * 0.125 * sin(a)
        d.ellipse((x - r, y - r, x + r, y + r), fill=(244, 204, 232))
    im.putalpha(mask)
    return im.resize((size, size), Image.LANCZOS)


sizes = [16, 20, 24, 32, 40, 48, 64, 128, 256]
images = [icon(n) for n in sizes]
out = Path(__file__).resolve().parent.parent / "res" / "app.ico"
images[-1].save(out, sizes=[(n, n) for n in sizes], append_images=images[:-1])
