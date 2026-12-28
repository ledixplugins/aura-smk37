#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Thiago R. Galvão (Ledix Plugins)
"""The solid parts of AURA Keys' screens, drawn once here and copied by the firmware: the aluminium knob (two sizes), the rocker
key of a switch, and the soft round shapes (lamps, cells, tones). Writes firmware/src/aura_dial.h.   python3 tools/gen_dial.py

A knob's byte: 0 nothing, 1..80 the knurled skirt (1 + shade * 16 + phase: it turns with the pointer, 24 ribs a turn, 16 phases a rib),
81..94 the smooth skirt (a dark ramp), 95 the gap round the cap, 96..255 the cap's grey (dithered on the chip)."""
import math
from pathlib import Path
SS = 6
OUT = Path(__file__).resolve().parents[1] / "firmware/src/aura_dial.h"
CONE = [(0, 251), (.1, 189), (.24, 229), (.37, 158), (.5, 240), (.62, 179), (.76, 221), (.88, 162), (1, 251)]


def cone(u):
    u %= 1
    for (a, x), (b, y) in zip(CONE, CONE[1:]):
        if u <= b:
            k = (u - a) / (b - a)
            return x + (y - x) * (k * k * (3 - 2 * k))
    return CONE[-1][1]


def cap(x, y, r):                       # turned aluminium: two bright cones, fine grooves, a bright edge above left
    d = math.hypot(x, y)
    a = math.atan2(y, x)
    v = cone((a + .75) / (2 * math.pi)) if d > .3 else 205
    v -= 11 * (math.cos(d * 2 * math.pi / 2.4) > .55)
    if d > r - 1.1:
        v = 252 if 3.5 < a % (2 * math.pi) < 5.7 else 170
    v = 214 + (v - 214) * min(1, .3 + d / r * .8)            # calmer in the middle: the value is written there
    return max(97, min(252, v))


def knob(r, k):                         # k: how much larger than the page's knob
    g, s0, s1 = 1.8 * k, 4.5 * k, 10 * k
    c = math.ceil(r + s1 + 1)
    out = []
    for j in range(2 * c + 1):
        for i in range(2 * c + 1):
            x, y = i - c, j - c
            d = math.hypot(x, y)
            lit = max(0, min(1, .5 - (x * .55 + y * .83) / (2.2 * (r + s1))))    # the light from above left
            if d > r + s1 + .3:
                v = 0
            elif d > r + s0:
                v = 1 + 16 * min(4, int(lit * 5)) + int((math.atan2(x, -y) / (2 * math.pi) * 24 % 1) * 16) % 16
            elif d > r + g:
                v = 81 + min(13, int(lit * 14))
            else:
                t = n = 0
                for b in range(SS):
                    for a in range(SS):
                        u, w = x + (a + .5) / SS - .5, y + (b + .5) / SS - .5
                        if math.hypot(u, w) <= r:
                            t += cap(u, w, r)
                        n += 1
                v = 95 if t / n < 60 else max(96, round(t / n))
            out.append(v)
    return 2 * c + 1, c, out


RAMP_ON = [(0, 0, 0, 0), (.2, 74, 26, 4), (.4, 165, 60, 6), (.55, 200, 82, 16), (.75, 251, 111, 30), (.87, 255, 138, 66), (1, 255, 205, 168)]
RAMP_OFF = [(0, 0, 0, 0), (.2, 18, 18, 17), (.4, 38, 37, 36), (.55, 50, 49, 47), (.75, 88, 86, 82), (.87, 112, 110, 104), (1, 176, 172, 162)]
KEY_W, KEY_H, KEY_N = 116, 55, 96       # the rocker key; its shades


def steps(p, u):                        # a line through the points of p
    for a, b in zip(p, p[1:]):
        if u <= b[0]:
            k = (u - a[0]) / (b[0] - a[0])
            return [x + (y - x) * k for x, y in zip(a[1:], b[1:])]
    return p[-1][1:]


def inside(x, y, x0, y0, w, h, r):      # a round rectangle
    dx, dy = max(x0 + r - x, x - (x0 + w - r), 0), max(y0 + r - y, y - (y0 + h - r), 0)
    return x0 <= x <= x0 + w and y0 <= y <= y0 + h and math.hypot(dx, dy) <= r


def key():                              # 116 x 55, the left half chosen: it catches the light; the right half is this one mirrored
    x0, y0, w, h = 6, 6, 104, 42        # a byte: 0 nothing, 1 .. 3 the frame (dark, its edge, the gap), 4 + n shade n
    out = []
    for y in range(KEY_H):
        for x in range(KEY_W):
            t, n = 0, 0
            for b in range(4):
                for a in range(4):
                    u, v = x + (a + .5) / 4, y + (b + .5) / 4
                    if inside(u, v, x0, y0, w, h, 6):
                        q, c = (v - y0) / h, u - (x0 + w / 2)
                        if c < 0:
                            g = steps([(0, .96), (.07, .86), (.5, .76), (.93, .68), (1, .42)], q)[0] + .2 * max(0, 1 + c / 16)
                        else:
                            g = steps([(0, .3), (.25, .42), (1, .5)], q)[0] * (1 - .6 * max(0, 1 - c / 20)) * (1 - .55 * max(0, 1 - (w / 2 - c) / 12))
                        t += min(1, g)
                        n += 1
            cx, cy = x + .5, y + .5
            if n:
                d = ((x & 1) * 2 + (y & 1 ^ x & 1)) / 4 - .375                    # (dithered: the panel has 32 levels of red)
                out.append(4 + max(0, min(KEY_N - 1, round(t / 16 * (KEY_N - 1) + d * 2))))
            else:
                out.append(3 if inside(cx, cy, 2, 2, w + 8, h + 8, 9) else 2 if inside(cx, cy, 1, 1, w + 10, h + 10, 10) else
                           1 if inside(cx, cy, 0, 0, w + 12, h + 13, 11) else 0)
    return out


def rgb(r, g, b):                       # RGB565, bytes swapped: as the panel takes it
    c = (min(31, round(r * 31 / 255)) << 11) | (min(63, round(g * 63 / 255)) << 5) | min(31, round(b * 31 / 255))
    return (c & 255) << 8 | c >> 8


def soft(n, f):                         # a coverage picture, 0..255, f(distance from the centre)
    c = (n - 1) / 2
    return [round(255 * max(0, min(1, f(math.hypot(i - c, j - c))))) for j in range(n) for i in range(n)]


def disc(r):
    return lambda d: r + .5 - d


with OUT.open("w") as f:
    f.write("/* SPDX-License-Identifier: GPL-3.0-only\n * Generated by tools/gen_dial.py: do not edit (what a byte means is told there). */\n"
            "typedef struct {\n    uint8_t n, c, r;                                      /* the side, the centre, the cap's radius */\n    const uint8_t *px;\n} dial_t;\n")

    def table(name, px, w):
        f.write(f"static const uint8_t {name}[{len(px)}] = {{\n")
        for k in range(0, len(px), w):
            f.write("    " + ",".join(map(str, px[k:k + w])) + ",\n")
        f.write("};\n")
        print(name, len(px), "bytes")
    BY = ((0, 4, 1, 5), (6, 2, 7, 3), (1, 5, 0, 4), (7, 3, 6, 2))    # the panel has 32 greys: the caps' are dithered here
    knobs, caps = [], set()
    for name, r, k in (("KNOB", 40, 1), ("KNOB_L", 62, 1.45)):
        n, c, px = knob(r, k)
        for i, g in enumerate(px):
            if g >= 96:
                q = BY[i // n & 3][i % n & 3]
                v, m = min(255, g + q) >> 3, min(255, g + q // 2) >> 2
                px[i] = (v << 11 | m << 5 | v,)
                caps.add(px[i][0])
        knobs.append((name, r, n, c, px))
    caps = sorted(caps)
    assert len(caps) <= 160
    f.write(f"static const uint16_t KNOB_CAP[{len(caps)}] = {{   /* a cap's colours, as the panel takes them (bytes swapped) */\n    "
            + ",".join(str((c & 255) << 8 | c >> 8) for c in caps) + "};\n")
    for name, r, n, c, px in knobs:
        px = [96 + caps.index(g[0]) if isinstance(g, tuple) else g for g in px]
        table(name + "_PX", px, n)
        f.write(f"static const dial_t {name} = {{{n}, {c}, {r}, {name}_PX}};\n")
    table("KEY_PX", key(), KEY_W)
    f.write(f"#define KEY_W {KEY_W}\n#define KEY_H {KEY_H}\n")
    for name, ramp in (("KEY_ON", RAMP_ON), ("KEY_OFF", RAMP_OFF)):               # the colours of a byte: orange; graphite, a switch that is OFF
        c = [rgb(8, 8, 8), rgb(4, 4, 4), rgb(48, 47, 46), 0] + [rgb(*steps(ramp, n / (KEY_N - 1))) for n in range(KEY_N)]
        f.write(f"static const uint16_t {name}[{len(c)}] = {{\n    " + ",".join(map(str, c)) + "};\n")
    # an envelope's scale: 1 ms .. 12 s as gen_tables.py makes them (ms = 12000 ** (v / 127)); a mark is where it stands, 0..1000,
    # + 1024 with its number (1 10 100 1 12)
    marks = [d * k for d in (1, 10, 100, 1000, 10000) for k in range(1, 10) if d * k <= 10000] + [12000]
    marks.remove(10000)
    t = [round(1000 * math.log(m) / math.log(12000)) + 1024 * (m in (1, 10, 100, 1000, 12000)) for m in marks]
    f.write(f"static const uint16_t AK_TIME[{len(t)}] = {{{','.join(map(str, t))}}};\n#define AK_TIME_N {len(t)}\n")
    table("AK_GLOW", soft(19, lambda d: .75 * max(0, 1 - d / 9.5) ** 1.15), 19)      # a lamp's light
    table("AK_LAMP", soft(9, disc(3)), 9)
    table("AK_CELL", soft(13, disc(5.5)), 13)                                        # the sequencer's lamps
    table("AK_TONE", soft(33, disc(15.6)), 33)                                       # the twelve tones
    table("AK_HALO", soft(49, lambda d: .62 * max(0, 1 - (d - 12) / 12.5) if d > 12 else .62), 49)
