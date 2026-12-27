/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Thiago R. Galvão (Ledix Plugins)
 * AURA Keys, the new look (graphite and aluminium), drawing only: it reads the page's values as fa_knob_ring and fa_graph do and
 * writes nothing but the canvas. FILT for now (the trial of the new look): fa_scene calls ak_filter for that page.
 * The knob is a picture (aura_dial.h); the pointer is the only part drawn at its angle. Included by fmini_app.c. */
#include "aura_dial.h"
#define AK_BG FA_RGB(16, 16, 16)
#define AK_PAN FA_RGB(32, 32, 32)
#define AK_LINE FA_RGB(64, 64, 64)
#define AK_TICK FA_RGB(112, 108, 104)
#define AK_ALU FA_RGB(200, 200, 200)
#define AK_WH FA_RGB(248, 244, 232)
#define AK_MU FA_RGB(184, 180, 176)                      /* secondary text: light enough for a stage */
#define AK_AMB FA_RGB(240, 172, 64)
#define AK_ORG FA_RGB(240, 100, 32)
#define AK_FILL FA_RGB(72, 52, 24)
#define AK_INK FA_RGB(16, 16, 16)

/* a pixel of the canvas mixed with c, t 0..256 */
static void ak_mix(int32_t x, int32_t y, uint16_t c, uint32_t t)
{
    uint16_t *p;
    y += cv_oy;
    if ((uint32_t)x >= cv_w || (uint32_t)y >= cv_h)
        return;
    p = cv_px + (uint32_t)y * cv_w + (uint32_t)x;
    *p = swap16(t >= 255u ? c : fa_mix(swap16(*p), c, t));
}
/* the pointer: a line w/16 px thick from r0 to r1 (1/16 px) at the ratio 0..1000 of the 270 degrees */
static void ak_needle(int32_t cx, int32_t cy, int32_t ratio, int32_t r0, int32_t r1, int32_t w, uint16_t c)
{
    uint32_t a = (uint32_t)(ratio * 768 / 1000 + 640) & 1023u;
    int32_t ux = SINE[a], uy = -SINE[(a + 256u) & 1023u], x, y, h = w / 2 + 8;
    int32_t ax = (ux * r0) >> 19, bx = (ux * r1) >> 19, ay = (uy * r0) >> 19, by = (uy * r1) >> 19, m = (h >> 4) + 2;    /* its two ends, px */
    int32_t xa = (ax < bx ? ax : bx) - m, xb = (ax > bx ? ax : bx) + m, ya = (ay < by ? ay : by) - m, yb = (ay > by ? ay : by) + m;
    for (y = ya; y <= yb; y++)
        for (x = xa; x <= xb; x++) {
            int32_t t = (x * ux + y * uy) >> 11, s = (x * uy - y * ux) >> 11, k;
            if (s < 0)
                s = -s;
            if (s >= h || t <= r0 - 8 || t >= r1 + 8)
                continue;
            k = h - s;
            if (t - r0 + 8 < k)
                k = t - r0 + 8;
            if (r1 + 8 - t < k)
                k = r1 + 8 - t;
            ak_mix(cx + x, cy + y, c, k >= 16 ? 256u : (uint32_t)k * 16u);
        }
}
static void ak_dial(int32_t cx, int32_t cy, int32_t ratio, int hot)
{
    int32_t x, y, x0 = cx - DIAL_C, y0 = cy - DIAL_C + cv_oy;
    uint32_t i;
    if (y0 >= (int32_t)cv_h || y0 + DIAL_N <= 0)
        return;                                           /* not in this band of the screen */
    for (y = 0; y < DIAL_N; y++) {
        const uint8_t *s = DIAL_PX + y * DIAL_N;
        if ((uint32_t)(y0 + y) < cv_h)
            for (x = 0; x < DIAL_N; x++) {
                uint32_t g = s[x];
                if (g != 2u && (uint32_t)(x0 + x) < cv_w)     /* (2: the background) */
                    cv_px[(uint32_t)(y0 + y) * cv_w + (uint32_t)(x0 + x)] = swap16(g << 11 | g << 6 | g);
            }
    }
    for (i = 0; i < DIAL_NMARK; i++) {
        const uint8_t *m = DIAL_MARK[i];
        ak_mix(cx - DIAL_C + m[0], cy - DIAL_C + m[1], hot && m[3] * 100 <= ratio ? AK_AMB : m[3] % 5u ? AK_TICK : AK_MU, m[2]);
    }
    ak_needle(cx, cy, ratio, 3 * 16, 16 * 16, 44, hot ? AK_ORG : AK_INK);
    if (!hot)
        ak_needle(cx, cy, ratio, 12 * 16, 16 * 16, 38, AK_WH);
}
static void ak_text(int32_t x, int32_t y, const aafont_t *f, const char *s, uint16_t c, uint16_t bg) { cv_text_on(x, y - fa_cap_y(f), f, s, c, bg); }
static void ak_ctext(int32_t cx, int32_t y, const aafont_t *f, const char *s, uint16_t c, uint16_t bg) { ak_text(cx - text_w(f, s) / 2, y, f, s, c, bg); }

/* the title and where this page is among the seven; MIDI ONLY or the pad that sounds, as the old title row had */
static void ak_head(uint32_t pg, const char *title)
{
    uint32_t i;
    char p[8];
    const char *tag = 0;
    ak_text(12, 9, &AF_N, title, AK_WH, AK_BG);
    for (i = 0; i < FA_NPAGE; i++) {
        int32_t x = 151 + (int32_t)i * 11;
        if (i == pg)
            cv_rrect(x - 1, 14, 11, 6, -3, AK_AMB, AK_BG);
        else
            cv_rrect(x, 15, 8, 4, -2, AK_LINE, AK_BG);
    }
    if (trk[0].p[P_MUTE])
        tag = "MIDI ONLY";
#if BOARD_SMK37
    else if (fa_pad_tag(p))
        tag = p;
#endif
    (void)p;
    if (tag)
        ak_text(144 - text_w(&AF_S, tag), 12, &AF_S, tag, AK_AMB, AK_BG);
}
static void ak_pill(int32_t x, int32_t y, int on, int hot)
{
    if (hot) {
        cv_rrect(x - 3, y - 3, 42, 26, -13, AK_AMB, AK_BG);
        cv_rrect(x - 1, y - 1, 38, 22, -11, AK_BG, AK_AMB);
    }
    cv_rrect(x, y, 36, 20, -10, on ? AK_AMB : AK_LINE, AK_BG);
    cv_rrect(on ? x + 18 : x + 2, y + 2, 16, 16, -8, on ? AK_WH : AK_MU, on ? AK_AMB : AK_LINE);
}
static void ak_seg(int32_t x, int32_t y, int32_t w, const char *a, const char *b, int right, int hot)
{
    int32_t hw = w / 2;
    if (hot) {
        cv_rrect(x - 3, y - 3, w + 6, 26, -11, AK_AMB, AK_BG);
        cv_rrect(x - 1, y - 1, w + 2, 22, -9, AK_BG, AK_AMB);
    }
    cv_rrect(x, y, w, 20, -8, AK_PAN, AK_BG);
    cv_rrect(right ? x + hw : x, y, hw, 20, -8, AK_ALU, AK_PAN);
    ak_ctext(x + hw / 2, y + 6, &AF_S, a, right ? AK_MU : AK_INK, right ? AK_PAN : AK_ALU);
    ak_ctext(x + hw + hw / 2, y + 6, &AF_S, b, right ? AK_INK : AK_MU, right ? AK_ALU : AK_PAN);
}
/* FILT: the response at the left, the selected control's name and value large beside it, the knobs, LP | HP and FILT. MOD */
static void ak_filter(uint32_t cur)
{
    const int16_t (*T)[73] = (fmg_byte(FG_SW2) & FT_HP) ? FMINI_GRAPH_HP : FMINI_GRAPH;
    const int32_t gx = 18, gw = 128;
    int32_t fo = FMINI_CUT[clamp((int32_t)TSEL->p[P_E0], 0, 127)], e = clamp((int32_t)TSEL->p[P_E1], 0, 127);
    int32_t er = e >= 120 ? 15 : e >> 3, ef = e >= 120 ? (e - 120) * 256 / 7 : (e & 7) * 32, x, py = 0;
    const char *name = cur == 4u ? "TYPE" : fmg_field(3u, 5u)->lb, *big = 0;
    char val[16], sel[16];
    uint32_t i;
    cv_rrect(12, 32, 140, 60, -8, AK_PAN, AK_BG);
    for (x = 0; x <= gw && cv_oy == 0; x++) {             /* fa_graph's response, a column a pixel, its line smoothed (all in the top band) */
        int32_t c = clamp(((24 * 16 + x * (112 * 16) / gw) - fo) * 256 / 24 + 48 * 256, 0, 71 * 256), ix = c >> 8, fr = c & 255, a, b, y, lo, hi, r;
        a = T[er][ix] * 256 + (T[er][ix + 1] - T[er][ix]) * fr;
        b = T[er + 1][ix] * 256 + (T[er + 1][ix + 1] - T[er + 1][ix]) * fr;
        y = clamp(a + (((b - a) >> 8) * ef), -50 * 8 * 256, 30 * 8 * 256);    /* dB x 8 x 256 */
        y = 86 * 16 - (y + 50 * 8 * 256) / 218;           /* 1/16 px: 80 dB over 47 px */
        if (!x)
            py = y;
        lo = (y < py ? y : py) - 16;
        hi = (y > py ? y : py) + 16;
        for (r = lo >> 4; r <= hi >> 4; r++) {            /* the line: how much of the pixel row r it covers */
            int32_t t = (hi < (r + 1) * 16 ? hi : (r + 1) * 16) - (lo > r * 16 ? lo : r * 16);
            if (r < 88 && t > 0)
                ak_mix(gx + x, r, AK_AMB, (uint32_t)t * 16u);
        }
        if ((hi >> 4) + 1 < 88)
            cv_rect(gx + x, (hi >> 4) + 1, 1, 87 - (hi >> 4), AK_FILL);
        py = y;
    }
    for (i = 0; i < 4u; i++) {
        const char *lb, *un;
        int32_t ratio, cx = 33 + (int32_t)i * 58;
        uint32_t ic;
        const fmgf_t *f = fmg_field(3u, i);
        fmg_card_at(3u, i, -1, &lb, val, &un, &ratio, &ic);
        fa_val(val, ratio, f);
        ak_dial(cx, 119, ratio < 0 ? 0 : ratio, cur == i);
        ak_ctext(cx, 145, &AF_N, val, cur == i ? AK_AMB : AK_WH, AK_BG);
        ak_ctext(cx, 166, &AF_X, f->lb, cur == i ? AK_WH : AK_MU, AK_BG);
        if (cur == i) {
            name = f->lb;
            str_cpy(sel, val, 16);
            big = sel;
        }
    }
    if (!big)
        big = cur == 4u ? (fmg_byte(FG_SW2) & FT_HP ? "HP" : "LP") : fmg_sw_on(fmg_field(3u, 5u)) ? "ON" : "OFF";
    ak_text(160, 40, &AF_S, name, AK_MU, AK_BG);
    ak_text(159, 57, &AF_L, big, AK_WH, AK_BG);
    ak_seg(12, 182, 92, "LP", "HP", (fmg_byte(FG_SW2) & FT_HP) != 0u, cur == 4u);
    ak_text(118, 188, &AF_S, fmg_field(3u, 5u)->lb, cur == 5u ? AK_WH : AK_MU, AK_BG);
    ak_pill(192, 182, fmg_sw_on(fmg_field(3u, 5u)), cur == 5u);
}
