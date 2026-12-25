#!/usr/bin/env python3
"""Renders GUP's card picture for The Firmware Hub: twelve screens around the guppy and the name.

    python3 tools/hub_card.py      # builds build/h1host first, writes docs/img/hub-card.webp

Each tile is the host renderer's 240 x 240 frame, taken while a chord plays, so the pictures are
the real firmware. The guppy is core/ui.c's draw_guppy() drawn again at this size. The Hub wants
a square of 240 to 1024 px, 300 KB at most (fmhub.json's "image"). Needs Pillow.
"""
import math
import os
import subprocess
import sys
import tempfile

from PIL import Image, ImageChops, ImageDraw

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import guide_media as g  # noqa: E402

OUT = os.path.join(g.ROOT, "docs", "img", "hub-card.webp")
SIZE, SS, TILE, GAP = 1024, 2, 256, 8       # drawn at twice the size, then halved
CREAM = (255, 240, 214)
# column, row, instrument, variation
TILES = [(0, 0, 2, 5), (1, 0, 5, 6), (2, 0, 7, 2), (3, 0, 3, 1), (3, 1, 6, 5), (3, 2, 0, 8),
         (3, 3, 4, 4), (2, 3, 6, 6), (1, 3, 1, 4), (0, 3, 7, 4), (0, 2, 5, 2), (0, 1, 2, 3)]


def shade(v):
    return tuple(int(c * v) for c in CREAM)


def turn(a):
    return math.cos(2 * math.pi * a), math.sin(2 * math.pi * a)


def stroke(d, pts, w, col, close=False):
    pts = pts + pts[:1] if close else pts
    d.line(pts, fill=col, width=max(1, int(w)), joint="curve")
    for x, y in pts:
        d.ellipse([x - w / 2, y - w / 2, x + w / 2, y + w / 2], fill=col)


def shot(tmp, i, algo):
    n = "s%d_%d" % (i, algo)
    g.run(tmp, ["inst", str(i), "algo", str(algo), "run", "1600", "key", "3", "1", "run", "150",
                "key", "10", "1", "run", "60", "key", "19", "1", "run", "70", "shot", n])
    size = (TILE - GAP) * SS
    return Image.open(os.path.join(tmp, n + ".ppm")).convert("RGB").resize((size, size), Image.LANCZOS)


def glow(im, x, y, r, col, a):
    k = 8
    m = Image.new("L", (im.width // k,) * 2, 0)
    d = ImageDraw.Draw(m)
    for q in range(60, 0, -1):
        rr = r / k * q / 60
        d.ellipse([x / k - rr, y / k - rr, x / k + rr, y / k + rr], fill=int(255 * a * (1 - q / 60) ** 1.6))
    lit = Image.composite(Image.new("RGB", im.size, col), Image.new("RGB", im.size), m.resize(im.size, Image.BICUBIC))
    im.paste(ImageChops.lighter(im, lit))


def guppy(d, x, y, s, tilt, beat=0.1):
    ct, st = turn(tilt / 360)

    def at(dx, dy):
        return x + s * (dx * ct - dy * st), y + s * (dx * st + dy * ct)

    def disc(cx, cy, r, col):
        px, py = at(cx, cy)
        d.ellipse([px - r * s, py - r * s, px + r * s, py + r * s], fill=col)

    def arc(cx, cy, r, a, b):
        stroke(d, [at(cx + r * c, cy + r * q) for c, q in (turn(a + (b - a) * k / 24) for k in range(25))],
               2 * s, (0, 0, 0))

    fan = [at(-24, 0)]
    for i in range(7):
        c, q = turn(0.5 + (i - 3) * 0.045 + 0.045 * turn(beat)[1] * (0.5 + 0.165 * abs(i - 3)))
        r = 56 + (0 if i & 1 else 6) + 3 * turn(beat + i * 0.14)[1]
        fan.append(at(-24 + c * r, q * r))
    for i in range(1, 7):
        d.polygon([fan[0], fan[i], fan[i + 1]], fill=shade(0.5 if i & 1 else 0.34))
    stroke(d, fan, 2.6 * s, CREAM, True)
    for i in range(2, 7):
        stroke(d, [fan[0], fan[i]], 1.2 * s, shade(0.7))
    fin = [at(-14, -15), at(10, -17), at(-22 + 4 * turn(beat)[1], -36)]
    d.polygon(fin, fill=shade(0.55))
    stroke(d, fin, 2 * s, shade(0.95), True)
    d.polygon([at(34 * c, 19 * q) for c, q in (turn(k / 200) for k in range(200))], fill=CREAM)
    disc(18, -4, 6, (0, 0, 0))
    disc(20, -6, 2, CREAM)
    arc(-6, 1, 13, 0.90, 1.10)
    arc(25, 4, 5, 0.10, 0.42)


def name(d, x, y, h, w):
    c, r = h * 0.24, h * 0.78
    letters = [[(r, c), (r - c, 0), (c, 0), (0, c), (0, h - c), (c, h), (r - c, h), (r, h - c), (r, h * 0.52),
                (r * 0.55, h * 0.52)],
               [(0, 0), (0, h - c), (c, h), (r - c, h), (r, h - c), (r, 0)],
               [(0, h), (0, 0), (r - c, 0), (r, c), (r, h * 0.55 - c * 0.3), (r - c, h * 0.58), (0, h * 0.58)]]
    for k, pts in enumerate(letters):
        stroke(d, [(x + k * (r + h * 0.36) + a, y + b) for a, b in pts], w, CREAM)


def main():
    subprocess.run([os.path.join(g.ROOT, "tools", "build_host.sh")], check=True, stdout=subprocess.DEVNULL)
    card = Image.new("RGB", (SIZE * SS,) * 2, (0, 0, 0))
    with tempfile.TemporaryDirectory() as tmp:
        for x, y, i, algo in TILES:
            card.paste(shot(tmp, i, algo), ((x * TILE + GAP // 2) * SS, (y * TILE + GAP // 2) * SS))
    glow(card, 512 * SS, 470 * SS, 250 * SS, (120, 105, 80), 0.7)
    d = ImageDraw.Draw(card)
    guppy(d, 575 * SS, 455 * SS, 3.9 * SS, -8)
    for x, y, r in ((722, 390, 10), (736, 350, 14), (716, 308, 8)):
        d.ellipse([(x - r) * SS, (y - r) * SS, (x + r) * SS, (y + r) * SS], outline=shade(0.85), width=4 * SS)
    name(d, 388 * SS, 610 * SS, 96 * SS, 16 * SS)
    card.resize((SIZE, SIZE), Image.LANCZOS).save(OUT, quality=92, method=6)
    print("wrote", OUT, os.path.getsize(OUT), "bytes")


if __name__ == "__main__":
    main()
