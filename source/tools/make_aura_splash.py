#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# AURA Keys: draws the power-on picture assets/aura-splash.png (the mark, dark A and orange wave, engraved on the aluminium knob).
import math, pathlib
from PIL import Image, ImageDraw, ImageFont
root = pathlib.Path(__file__).resolve().parent.parent
S = 6; W = 240 * S
BG, WH, OR, MU, INK = (8, 8, 8), (240, 236, 224), (248, 104, 24), (150, 146, 136), (19, 18, 17)   # fmini_app.c's palette
cx, cy, R = 120.0, 101.0, 54.0
CONE = [(0, 251), (.1, 187), (.24, 229), (.37, 157), (.5, 241), (.62, 179), (.76, 221), (.88, 161), (1, 251)]    # turned aluminium


def grey(u):
    for (a, p), (b, q) in zip(CONE, CONE[1:]):
        if u <= b:
            return p + (q - p) * (u - a) / (b - a)
    return CONE[0][1]


im = Image.new("RGB", (W, W), BG)
d = ImageDraw.Draw(im)


def disc(x, y, r, col):
    d.ellipse([(x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S], fill=col)


def stroke(pts, w, col, ends=True):
    pts = [(x * S, y * S) for x, y in pts]
    d.line(pts, fill=col, width=round(w * S), joint="curve")
    if ends:
        for x, y in (pts[0], pts[-1]):
            d.ellipse([x - w * S / 2, y - w * S / 2, x + w * S / 2, y + w * S / 2], fill=col)


def ray(a, r0, r1, w, col, ends=False):
    stroke([(cx + r * math.sin(a), cy - r * math.cos(a)) for r in (r0, r1)], w, col, ends)


for i in range(31):                                  # the scale: 270 degrees, lit up to the pointer
    big = i % 3 == 0
    ray(math.radians(-135 + 9 * i), R + 14.5, R + (22 if big else 19.5), 1.8 if big else 1.2, WH if i <= 15 else (92, 88, 84))
disc(cx, cy + 4, R + 10, (0, 0, 0))
px = im.load()
for y in range(int((cy - R - 11) * S), int((cy + R + 11) * S)):      # the skirt, lit from above left
    for x in range(int((cx - R - 11) * S), int((cx + R + 11) * S)):
        u, v = x / S - cx, y / S - cy
        if u * u + v * v <= (R + 10) ** 2:
            k = min(1.0, max(0.0, (math.hypot(u + R * .4, v + R * .5) - 6) / (R * 1.35)))
            px[x, y] = tuple(round(a + (b - a) * k) for a, b in ((84, 24), (81, 23), (77, 22)))
for i in range(48):
    ray(i / 48 * math.tau + .065, R + 4.5, R + 10, 2, (69, 66, 62) if i & 1 else (14, 14, 13))
disc(cx, cy, R + 1.8, (8, 8, 8))
for y in range(int((cy - R - 1) * S), int((cy + R + 1) * S)):        # the cap, with its fine grooves
    for x in range(int((cx - R - 1) * S), int((cx + R + 1) * S)):
        u, v = x / S - cx, y / S - cy
        r = math.hypot(u, v)
        if r <= R:
            g = grey(((math.atan2(v, u) + .75) / math.tau) % 1.0)
            if r > R - 1.2:
                g += (255 - g) * .6 * max(0.0, -(u * .6 + v * .8) / r)
            elif 6 < r < R - 3 and (r * S) % (2.4 * S) < S:
                g *= .94
            px[x, y] = (round(g), round(g * .996), round(g * .985))
ray(0, R - 6, R + 11, 4.2, OR, True)
A = [(95, 130), (120, 74), (145, 130)]               # the mark
stroke(A, 11, INK, False)
d.polygon([(120 * S, 61.7 * S), ((120 - 5.02) * S, (74 - 2.24) * S), (120 * S, 80 * S), ((120 + 5.02) * S, (74 - 2.24) * S)], fill=INK)
wave = [(105 + 30 * u / 90, 114 - 9 * math.sin(u / 90 * math.tau)) for u in range(91)]
for x, y in wave:
    disc(x, y, 2.5, OR)
f = ImageFont.truetype(str(root / "assets/fonts/InterTight[wght].ttf"), 25 * S); f.set_variation_by_axes([700])
sp, t = 2.2 * S, "AURA KEYS"
x = W / 2 - (sum(d.textlength(c, font=f) + sp for c in t) - sp) / 2
for c in t:
    d.text((x, 211 * S), c, font=f, fill=WH, anchor="ls"); x += d.textlength(c, font=f) + sp
im.resize((240, 240), Image.LANCZOS).save(root / "assets" / "aura-splash.png")
print("ok")
