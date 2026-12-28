/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Thiago R. Galvão (Ledix Plugins)
 * AURA Keys, the look of its screens (2.6.9: graphite and aluminium): the parts every screen is made of, and the seven pages.
 * Drawing only: it reads the values the way the earlier screens did and writes nothing but the canvas. The knobs are pictures
 * (aura_dial.h, tools/gen_dial.py): only their pointer is drawn at its angle. Included by fmini_app.c, which has the pop-ups. */
#include "aura_dial.h"

/* ------------------------------------------------------------ parts --- */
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
static int ak_out(int32_t y0, int32_t y1) { return y1 + cv_oy < 0 || y0 + cv_oy >= (int32_t)cv_h; }    /* rows y0..y1: not in this band */
static int32_t ak_sqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v)
        b >>= 2;
    for (; b; b >>= 2)
        if (v >= r + b) {
            v -= r + b;
            r = (r >> 1) + b;
        } else
            r >>= 1;
    return (int32_t)r;
}
/* a smooth line from (x0, y0) to (x1, y1), w thick, all in 1/16 px; only the pixels near it are visited */
static void ak_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, uint16_t c)
{
    int32_t dx = x1 - x0, dy = y1 - y0, len = ak_sqrt((uint32_t)(dx * dx + dy * dy)), h = w / 2 + 8, x, y;
    int32_t ya = (y0 < y1 ? y0 : y1) - h, yb = (y0 > y1 ? y0 : y1) + h, xl = (x0 < x1 ? x0 : x1) - h, xh = (x0 > x1 ? x0 : x1) + h;
    if (len < 1)
        return;
    for (y = ya >> 4; y <= (yb >> 4) + 1; y++) {
        int32_t ry = y * 16 - y0, xa = xl, xb = xh;
        if (ak_out(y, y))
            continue;
        if (dy) {
            int32_t m = x0 + ry * dx / dy, r = h * len / (dy < 0 ? -dy : dy) + 16;
            if (m - r > xa)
                xa = m - r;
            if (m + r < xb)
                xb = m + r;
        }
        for (x = xa >> 4; x <= (xb >> 4) + 1; x++) {
            int32_t rx = x * 16 - x0, s = (rx * dy - ry * dx) / len, t = (rx * dx + ry * dy) / len, k;
            k = h - (s < 0 ? -s : s);
            if (t + h < k)
                k = t + h;
            if (len + h - t < k)
                k = len + h - t;
            if (k > 0)
                ak_mix(x, y, c, k >= 16 ? 256u : (uint32_t)k * 16u);
        }
    }
}
static void ak_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t x, y;
    for (y = -r - 1; y <= r + 1; y++)
        for (x = -r - 1; x <= r + 1; x++) {
            int32_t k = r * 16 + 8 - ak_sqrt((uint32_t)(x * x + y * y) << 8);
            if (k > 0)
                ak_mix(cx + x, cy + y, c, k >= 16 ? 256u : (uint32_t)k * 16u);
        }
}
/* text with its capitals starting at row y; centred on cx; ending at xr */
static void ak_text(int32_t x, int32_t y, const aafont_t *f, const char *s, uint16_t c, uint16_t bg) { cv_text_on(x, y - fa_cap_y(f), f, s, c, bg); }
static void ak_ctext(int32_t cx, int32_t y, const aafont_t *f, const char *s, uint16_t c, uint16_t bg) { ak_text(cx - text_w(f, s) / 2, y, f, s, c, bg); }
static void ak_rtext(int32_t xr, int32_t y, const aafont_t *f, const char *s, uint16_t c, uint16_t bg) { ak_text(xr - text_w(f, s), y, f, s, c, bg); }

/* a knob: its picture, the scale (amber up to the value when selected) and the pointer at the ratio 0..1000 of the 270 degrees */
static void ak_dial(const dial_t *d, int32_t cx, int32_t cy, int32_t ratio, int hot, uint16_t bg)
{
    int32_t n = d->n, x, y, x0 = cx - d->c, y0 = cy - d->c + cv_oy, sn, cs, e;
    uint32_t i, a;
    ratio = clamp(ratio, 0, 1000);
    if (y0 >= (int32_t)cv_h || y0 + n <= 0)
        return;                                           /* not in this band of the screen */
    for (y = 0; y < n; y++) {
        const uint8_t *s = d->px + y * n;
        if ((uint32_t)(y0 + y) < cv_h)
            for (x = 0; x < n; x++) {
                uint32_t g = s[x];
                if (g != 2u && (uint32_t)(x0 + x) < cv_w)     /* (2: the background) */
                    cv_px[(uint32_t)(y0 + y) * cv_w + (uint32_t)(x0 + x)] = swap16((uint16_t)(g << 11 | g << 6 | g));
            }
    }
    for (i = 0; i < d->npx; i++) {
        const uint8_t *m = d->mark[i];
        ak_mix(cx - d->c + m[0], cy - d->c + m[1], hot && m[3] * 1000 <= ratio * (d->nmark - 1) ? AK_AMB : m[3] % d->every ? AK_TICK : AK_MU, m[2]);
    }
    a = (uint32_t)(ratio * 768 / 1000 + 640) & 1023u;
    sn = SINE[a];
    cs = -SINE[(a + 256u) & 1023u];
    e = d == &DIAL ? 16 : d == &DIAL_S ? 9 : 44;          /* the pointer's end, px from the centre */
    x = d == &DIAL ? 44 : d == &DIAL_S ? 34 : 80;         /* its thickness, 1/16 px */
    ak_line(cx * 16 + (sn * e >> 13), cy * 16 + (cs * e >> 13), cx * 16 + (sn * e >> 11), cy * 16 + (cs * e >> 11), x, hot ? AK_ORG : AK_INK);
    if (!hot)
        ak_line(cx * 16 + (sn * e * 3 >> 13), cy * 16 + (cs * e * 3 >> 13), cx * 16 + (sn * e >> 11), cy * 16 + (cs * e >> 11), x - 6, AK_WH);
    (void)bg;
}
static void ak_focus(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t bg)    /* the selected control's amber frame, 3 px outside it */
{
    cv_rrect(x - 3, y - 3, w + 6, h + 6, -8, AK_AMB, bg);
    cv_rrect(x - 1, y - 1, w + 2, h + 2, -6, bg, AK_AMB);
}
/* a switch, 34 x 18: amber with the thumb right when on */
static void ak_pill(int32_t x, int32_t y, int on, int hot, uint16_t bg)
{
    uint16_t tk = on ? AK_AMB : AK_LINE;
    if (hot)
        ak_focus(x, y, 34, 18, bg);
    cv_rrect(x, y, 34, 18, -8, tk, bg);
    cv_rrect(on ? x + 18 : x + 2, y + 2, 14, 14, -7, on ? AK_WH : AK_MU, tk);
}
/* two choices side by side, the chosen one in aluminium */
static void ak_seg(int32_t x, int32_t y, int32_t w, const char *a, const char *b, int right, int hot)
{
    int32_t hw = w / 2;
    if (hot)
        ak_focus(x, y, w, 20, AK_BG);
    cv_rrect(x, y, w, 20, -8, AK_PAN, AK_BG);
    cv_rrect(right ? x + hw : x, y, w - hw, 20, -8, AK_ALU, AK_PAN);
    ak_ctext(x + hw / 2, y + 6, &AF_S, a, right ? AK_MU : AK_INK, right ? AK_PAN : AK_ALU);
    ak_ctext(x + hw + hw / 2, y + 6, &AF_S, b, right ? AK_INK : AK_MU, right ? AK_ALU : AK_PAN);
}
static void ak_panel(int32_t x, int32_t y, int32_t w, int32_t h) { cv_rrect(x, y, w, h, -8, AK_PAN, AK_BG); }
/* a small pop-up over the page: a panel with a hairline edge; its corners let the page show (cv_rrect wants one colour under them) */
static void ak_round(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    int32_t i, j;
    cv_rect(x + r, y, w - 2 * r, h, c);
    cv_rect(x, y + r, r, h - 2 * r, c);
    cv_rect(x + w - r, y + r, r, h - 2 * r, c);
    for (j = 0; j < r; j++)
        for (i = 0; i < r; i++) {
            int32_t dx = 2 * (r - i) - 1, dy = 2 * (r - j) - 1, k = r * 16 + 8 - ak_sqrt((uint32_t)(dx * dx + dy * dy) << 6);
            uint32_t t = k >= 16 ? 256u : k > 0 ? (uint32_t)k * 16u : 0u;
            if (t) {
                ak_mix(x + i, y + j, c, t);
                ak_mix(x + w - 1 - i, y + j, c, t);
                ak_mix(x + i, y + h - 1 - j, c, t);
                ak_mix(x + w - 1 - i, y + h - 1 - j, c, t);
            }
        }
}
static void ak_card(int32_t x, int32_t y, int32_t w, int32_t h)
{
    ak_round(x, y, w, h, 12, AK_EDGE);
    ak_round(x + 1, y + 1, w - 2, h - 2, 11, AK_CARD);
}
/* a round sign: a tick (amber) or an exclamation mark (orange) */
static void ak_sign(int32_t cx, int32_t cy, int32_t r, int ok)
{
    ak_disc(cx, cy, r, ok ? AK_AMB : AK_ORG);
    if (ok) {
        ak_line(cx * 16 - r * 7, cy * 16, cx * 16 - r * 2, cy * 16 + r * 5, 40, AK_INK);
        ak_line(cx * 16 - r * 2, cy * 16 + r * 5, cx * 16 + r * 7, cy * 16 - r * 5, 40, AK_INK);
    } else {
        ak_line(cx * 16, cy * 16 - r * 8, cx * 16, cy * 16 + r, 44, AK_WH);
        ak_disc(cx, cy + r / 2, 1, AK_WH);
    }
}
/* the title of a screen, top left: in the largest size that leaves w px */
static void ak_title(const char *t, int32_t w)
{
    const aafont_t *f = text_w(&AF_N, t) > w ? &AF_M : &AF_N;
    ak_text(12, f == &AF_N ? 9 : 12, f, t, AK_WH, AK_BG);
}
/* a line of a list: the label at the left, the value at the right, the chosen line on aluminium */
static void ak_row(int32_t y, int32_t h, int32_t w, const char *lb, const char *val, int hot)
{
    uint16_t bg = hot ? AK_ALU : AK_BG;
    if (hot)
        cv_rrect(8, y, w, h, -7, AK_ALU, AK_BG);
    ak_text(16, y + (h - AF_M_CAP_H) / 2, &AF_M, lb, hot ? AK_INK : AK_WH, bg);
    ak_rtext(w, y + (h - AF_M_CAP_H) / 2, &AF_M, val, hot ? AK_INK : AK_MU, bg);
}
static void ak_hint(int32_t y, const char *s) { ak_ctext(120, y, &AF_X, s, AK_MU, AK_BG); }

/* ------------------------------------------------------------ pages --- */
#if BOARD_SMK37
static int fa_pad_tag(char *b);
#endif
#define AK_KX(i) (33 + (int32_t)(i) * 58)                 /* the four knobs' columns */

/* the title and where this page is among the seven; under the marks MIDI ONLY, or the pad that sounds */
static void ak_head(uint32_t pg, const char *title)
{
    uint32_t i;
    int32_t y = 14;
    char p[8];
    const char *tag = 0;
    ak_title(title, 134);
    if (trk[0].p[P_MUTE])
        tag = "MIDI ONLY";
#if BOARD_SMK37
    else if (fa_pad_tag(p))
        tag = p;
#endif
    (void)p;
    if (tag) {
        ak_rtext(228, 19, &AF_X, tag, AK_AMB, AK_BG);
        y = 7;
    }
    for (i = 0; i < FA_NPAGE; i++) {
        int32_t x = 151 + (int32_t)i * 11;
        if (i == pg)
            cv_rrect(x - 1, y, 11, 6, -3, AK_AMB, AK_BG);
        else
            cv_rrect(x, y + 1, 8, 4, -2, AK_LINE, AK_BG);
    }
}
/* control i of page pg: its value as the screen writes it, its gauge (0..1000), its name */
static const char *ak_get(uint32_t pg, uint32_t i, char *val, int32_t *ratio)
{
    const char *lb, *un;
    uint32_t ic;
    const fmgf_t *f = fmg_field(pg, i);
    fmg_card_at(pg, i, -1, &lb, val, &un, ratio, &ic);
    if (f->kind == FK_NAME && f->b == FN_RANGE)
        str_cpy(val, FMG_RANGE[clamp((int32_t)fmg_byte(f->a), 0, 5)], 16);
    else
        fa_val(val, *ratio, f);
    if (*ratio < 0)
        *ratio = 0;
    return f->lb;
}
/* the page's four knobs, their centres on row cy, the values and the names under them */
static void ak_knobs(uint32_t pg, uint32_t cur, int32_t cy)
{
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        char val[16];
        int32_t ratio, cx = AK_KX(i);
        int hot = cur == i;
        const char *lb = ak_get(pg, i, val, &ratio);
        const aafont_t *f = text_w(&AF_N, val) > 56 ? &AF_M : &AF_N;
        ak_dial(&DIAL, cx, cy, ratio, hot, AK_BG);
        ak_ctext(cx, cy + (f == &AF_N ? 26 : 28), f, val, hot ? AK_AMB : AK_WH, AK_BG);
        ak_ctext(cx, cy + 47, &AF_X, lb, hot ? AK_WH : AK_MU, AK_BG);
    }
}

/* CTRL: the knobs, the four switches two by two, MONO | POLY */
static void ak_ctrl(uint32_t cur)
{
    uint32_t i;
    ak_knobs(0u, cur, 55);
    ak_panel(12, 116, 216, 58);
    for (i = 0; i < 4u; i++) {
        const fmgf_t *f = fmg_field(0u, 4u + i);
        int32_t x = (i & 1u) ? 126 : 20, y = (i & 2u) ? 149 : 123;
        int hot = cur == 4u + i;
        ak_text(x, y + 6, &AF_X, f->lb, hot ? AK_WH : AK_MU, AK_PAN);
        ak_pill(x + 60, y, fmg_sw_on(f), hot, AK_PAN);
    }
    ak_seg(12, 181, 216, "MONO", "POLY", TSEL->p[P_VOICE] == V_POLY, cur == 8u);
}

/* OSC: the knobs, then the three waveforms and DET 3, each in a panel */
static void ak_wave(uint32_t w, int32_t x, int32_t y, uint16_t c)    /* 38 x 30, y its middle */
{
    const int16_t *p = FA_WAVE[w];
    uint32_t i;
    for (i = 0; i + 1u < FA_WAVE_N[w]; i++, p += 2)
        ak_line(x * 16 + p[0] * 38 * 16 / 100, y * 16 - p[1] * 15 * 16 / 100, x * 16 + p[2] * 38 * 16 / 100, y * 16 - p[3] * 15 * 16 / 100, 32, c);
}
static void ak_osc(uint32_t cur)
{
    static const char *const WV[7] = {"TRI", "SHARK", "SAW", "SQR", "PULSE W", "PULSE N", "SIN"};
    uint32_t j;
    ak_knobs(1u, cur, 55);
    for (j = 0; j < 4u; j++) {
        int32_t cx = AK_KX(j), x = cx - 25;
        int hot = cur == 4u + j;
        if (hot) {
            cv_rrect(x - 1, 118, 52, 80, -8, AK_AMB, AK_BG);
            cv_rrect(x + 1, 120, 48, 76, -6, AK_PAN, AK_AMB);
        } else
            ak_panel(x, 119, 50, 78);
        if (j < 3u) {
            uint32_t w = (uint32_t)clamp((int32_t)fmg_byte(FG_W1 + j), 0, 6);
            ak_wave(w, x + 6, 148, hot ? AK_AMB : AK_WH);
            ak_ctext(cx, 180, &AF_X, WV[w], hot ? AK_WH : AK_MU, AK_PAN);
        } else {
            char val[16];
            int32_t ratio;
            const char *lb = ak_get(1u, 7u, val, &ratio);
            ak_ctext(cx, 126, &AF_X, lb, hot ? AK_WH : AK_MU, AK_PAN);
            ak_dial(&DIAL_S, cx, 154, ratio, hot, AK_PAN);
            ak_ctext(cx, 179, &AF_S, val, hot ? AK_AMB : AK_WH, AK_PAN);
        }
    }
}

/* MIXER: the levels, each source's switch under its knob, the noise colour */
static void ak_mixer(uint32_t cur)
{
    uint32_t i;
    ak_knobs(2u, cur, 55);
    ak_panel(8, 117, 224, 52);
    for (i = 0; i < 4u; i++) {
        int on = fmg_sw_on(fmg_field(2u, 4u + i));
        ak_pill(AK_KX(i) - 17, 125, on, cur == 4u + i, AK_PAN);
        ak_ctext(AK_KX(i), 153, &AF_X, on ? "ON" : "OFF", on ? AK_WH : AK_MU, AK_PAN);
    }
    ak_text(12, 187, &AF_S, "NOISE COLOR", cur == 8u ? AK_WH : AK_MU, AK_BG);
    ak_seg(112, 181, 116, "WHITE", "PINK", fmg_sw_on(fmg_field(2u, 8u)), cur == 8u);
}

/* FILT: the response at the left, the selected control's name and value large beside it, the knobs, LP | HP and FILT. MOD */
static void ak_filter(uint32_t cur)
{
    const int16_t (*T)[73] = (fmg_byte(FG_SW2) & FT_HP) ? FMINI_GRAPH_HP : FMINI_GRAPH;    /* the ladder's response, the cutoff's singing pitch moving across it */
    const int32_t gx = 18, gw = 128;
    int32_t fo = FMINI_CUT[clamp((int32_t)TSEL->p[P_E0], 0, 127)], e = clamp((int32_t)TSEL->p[P_E1], 0, 127);
    int32_t er = e >= 120 ? 15 : e >> 3, ef = e >= 120 ? (e - 120) * 256 / 7 : (e & 7) * 32, x, py = 0;    /* between two of the table's 17 emphasis rows */
    const fmgf_t *fm = fmg_field(3u, 5u);
    const char *name = cur == 4u ? "TYPE" : fm->lb;
    char val[16];
    int hp = (fmg_byte(FG_SW2) & FT_HP) != 0u;
    ak_panel(12, 32, 140, 60);
    for (x = 0; x <= gw && !ak_out(32, 92); x++) {        /* a column a pixel (the screen: MIDI 24 .. 136), its line smoothed */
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
    if (cur < 4u)
        name = ak_get(3u, cur, val, &x);
    else
        str_cpy(val, cur == 4u ? (hp ? "HP" : "LP") : fmg_sw_on(fm) ? "ON" : "OFF", 4);
    ak_text(160, 40, &AF_S, name, AK_MU, AK_BG);
    ak_text(159, 57, &AF_L, val, AK_WH, AK_BG);
    ak_knobs(3u, cur, 119);
    ak_seg(12, 181, 92, "LP", "HP", hp, cur == 4u);
    ak_text(118, 187, &AF_S, fm->lb, cur == 5u ? AK_WH : AK_MU, AK_BG);
    ak_pill(192, 182, fmg_sw_on(fm), cur == 5u, AK_BG);
}

/* F.ENV, A.ENV: the contour and its four knobs; the point the selected knob moves is orange */
static void ak_contour(uint32_t pg, uint32_t cur)
{
    int32_t k[4], X[5], Y[5], j, x, tot;
    char val[16];
    for (j = 0; j < 4; j++)
        ak_get(pg, (uint32_t)j, val, &k[j]);              /* 0..1000 */
    /* the times in 100 units as ever: ATTACK 5..30, DECAY 5..35, the sustain 16, RELEASE 5..27; longer in all: it narrows to fit */
    X[0] = 0;
    X[1] = 50 + k[0] / 4;
    X[2] = X[1] + 50 + k[1] * 3 / 10;
    X[3] = X[2] + 160;
    X[4] = X[3] + 50 + k[3] * 22 / 100;
    tot = X[4] > 1000 ? X[4] : 1000;
    for (j = 0; j < 5; j++)
        X[j] = 22 * 16 + X[j] * 196 * 16 / tot;
    Y[0] = Y[4] = 110 * 16;
    Y[1] = 44 * 16;
    Y[2] = Y[3] = 110 * 16 - k[2] * 66 * 16 / 1000;
    ak_panel(12, 32, 216, 86);
    for (x = (X[0] >> 4) + 1; x < X[4] >> 4; x++) {       /* the area under it */
        int32_t y;
        for (j = 0; j < 3 && x * 16 > X[j + 1]; j++)
            ;
        y = Y[j] + (Y[j + 1] - Y[j]) * (x * 16 - X[j]) / (X[j + 1] - X[j]);
        if (y >> 4 < 110)
            cv_rect(x, y >> 4, 1, 111 - (y >> 4), AK_FILL);
    }
    for (j = 0; j < 4; j++)
        ak_line(X[j], Y[j], X[j + 1], Y[j + 1], 32, AK_AMB);
    for (j = 1; j < 5; j++)                               /* ATTACK's end, DECAY's, the SUSTAIN's, the RELEASE's */
        ak_disc((X[j] + 8) >> 4, (Y[j] + 8) >> 4, 3, (uint32_t)j == cur + 1u ? AK_ORG : AK_WH);
    ak_knobs(pg, cur, 146);
}

/* FX: the four amounts, the type each effect is set to, lit while it sounds */
static void ak_effects(uint32_t cur)
{
    uint32_t i;
    ak_knobs(6u, cur, 60);
    for (i = 0; i < 4u; i++) {
        const char *lb, *un;
        char val[16];
        int32_t cx = AK_KX(i), ratio;
        uint32_t ic;
        int on = fmg_sw_on(fmg_field(8u + i, 0u)) || TSEL->p[fmg_field(6u, i)->a] > 0;
        fmg_card_at(8u + i, 1u, -1, &lb, val, &un, &ratio, &ic);
        ak_panel(cx - 26, 124, 52, 42);
        ak_disc(cx, 135, 3, on ? AK_AMB : AK_LINE);
        ak_ctext(cx, 150, &AF_X, val, on ? AK_WH : AK_MU, AK_PAN);
    }
    ak_ctext(120, 183, &AF_S, "Press FX to edit effects.", AK_MU, AK_BG);
}
