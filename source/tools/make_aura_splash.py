#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# AURA Keys: draws the power-on picture assets/aura-splash.png (the mark, white A and amber wave, inside a knob's scale).
import math, pathlib
from PIL import Image, ImageDraw, ImageFont
root = pathlib.Path(__file__).resolve().parent.parent
S = 8; W = 240 * S
BG, WH, OR, DIM = (16, 16, 16), (240, 238, 234), (232, 137, 12), (92, 90, 87)   # aura_screen.c's palette
im = Image.new("RGB", (W, W), BG)
d = ImageDraw.Draw(im)
cx, cy, sc = 120 * S, 93 * S, 0.44 * S               # the icon's 512 units -> pixels
def P(x, y): return (cx + (x - 256) * sc, cy + (y - 246) * sc)
def stroke(pts, w, col):                             # round ends and joints
    d.line(pts, fill=col, width=int(w), joint="curve")
    for x, y in pts:
        d.ellipse([x - w / 2, y - w / 2, x + w / 2, y + w / 2], fill=col)
for i in range(41):                                  # the knob's scale: 270 degrees, amber up to the top
    a = math.radians(-135 + 270 * i / 40); big = i % 5 == 0
    r0, r1 = (68, 77) if big else (72, 77)
    stroke([(cx + r * S * math.sin(a), cy - r * S * math.cos(a)) for r in (r0, r1)], (2.2 if big else 1.4) * S, OR if i <= 20 else DIM)
d.line([P(176, 342), P(256, 150), P(336, 342)], fill=WH, width=int(30 * sc), joint="curve")
wave = [P(205 + 85 * u / 200, 280 - 28 * math.sin(u / 200 * math.pi * 2)) for u in range(201)]
stroke(wave, 13 * sc, OR)
def font(px, wt):
    f = ImageFont.truetype(str(root / "assets/fonts/InterTight[wght].ttf"), px * S); f.set_variation_by_axes([wt]); return f
def ctext(base, t, f, col, sp):
    w = sum(d.textlength(c, font=f) + sp for c in t) - sp
    x = W / 2 - w / 2
    for c in t:
        d.text((x, base * S), c, font=f, fill=col, anchor="ls"); x += d.textlength(c, font=f) + sp
ctext(202, "AURA KEYS", font(27, 600), WH, 2.4 * S)
im.resize((240, 240), Image.LANCZOS).save(root / "assets" / "aura-splash.png")
print("ok")
