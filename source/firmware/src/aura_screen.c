/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Thiago R. Galvão (Ledix Plugins)
 * AURA Keys, the look of its screens (3.0.0, "the dial"): one aluminium knob shows the control being set, a small window draws the
 * sound, lamps are the page's switches and the four values stand under K2..K5. GLOBAL > SCREEN VIEW = WAVE gives the whole width to
 * the window instead. Drawing only: it reads the values the way the earlier screens did and writes nothing but the canvas (and ak_sv,
 * the values the preset came with, for the marks). The solid parts are pictures (aura_dial.h, tools/gen_dial.py). Included by
 * fmini_app.c, which has the pop-ups. */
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
    int32_t dx = x1 - x0, dy = y1 - y0, len = ak_sqrt((uint32_t)(dx * dx + dy * dy)), h = w / 2 + 8, x, y, ux, uy;
    int32_t ya = (y0 < y1 ? y0 : y1) - h, yb = (y0 > y1 ? y0 : y1) + h, xl = (x0 < x1 ? x0 : x1) - h, xh = (x0 > x1 ? x0 : x1) + h;
    if (len < 1 || ak_out(ya >> 4, (yb >> 4) + 1))
        return;
    ux = (dx << 10) / len;                                /* the direction, 1.0 = 1024 */
    uy = (dy << 10) / len;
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
        xa >>= 4;
        xb = (xb >> 4) + 1;
        {
            int32_t rx = xa * 16 - x0, p = rx * uy - ry * ux, q = rx * ux + ry * uy;    /* across and along it, 1/16 px in Q10 */
            for (x = xa; x <= xb; x++, p += uy * 16, q += ux * 16) {
                int32_t k = p >> 10, t = q >> 10;
                k = h - (k < 0 ? -k : k);
                if (t + h < k)
                    k = t + h;
                if (len + h - t < k)
                    k = len + h - t;
                if (k > 0)
                    ak_mix(x, y, c, k >= 16 ? 256u : (uint32_t)k * 16u);
            }
        }
    }
}
static void ak_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t x, y;
    if (ak_out(cy - r - 1, cy + r + 1))
        return;
    for (y = -r - 1; y <= r + 1; y++)
        for (x = -r - 1; x <= r + 1; x++) {
            int32_t k = r * 16 + 8 - ak_sqrt((uint32_t)(x * x + y * y) << 8);
            if (k > 0)
                ak_mix(cx + x, cy + y, c, k >= 16 ? 256u : (uint32_t)k * 16u);
        }
}
/* a soft shape of aura_dial.h (n x n coverages) with its centre on (cx, cy) */
static void ak_stamp(const uint8_t *t, int32_t n, int32_t cx, int32_t cy, uint16_t c)
{
    int32_t x, y, x0 = cx - n / 2, y0 = cy - n / 2;
    if (ak_out(y0, y0 + n))
        return;
    for (y = 0; y < n; y++)
        for (x = 0; x < n; x++, t++)
            if (*t > 7u)
                ak_mix(x0 + x, y0 + y, c, *t);
}
/* text with its capitals starting at row y; centred on cx; ending at xr */
static int ak_tout(int32_t y, const aafont_t *f) { return ak_out(y - 6, y + fa_cap_h(f) + 9); }    /* (accents, descenders) */
static void ak_text(int32_t x, int32_t y, const aafont_t *f, const char *s, uint16_t c, uint16_t bg)
{
    if (!ak_tout(y, f))
        cv_text_on(x, y - fa_cap_y(f), f, s, c, bg);
}
static void ak_ctext(int32_t cx, int32_t y, const aafont_t *f, const char *s, uint16_t c, uint16_t bg)
{
    if (!ak_tout(y, f))
        cv_text_on(cx - text_w(f, s) / 2, y - fa_cap_y(f), f, s, c, bg);
}
static void ak_rtext(int32_t xr, int32_t y, const aafont_t *f, const char *s, uint16_t c, uint16_t bg)
{
    if (!ak_tout(y, f))
        cv_text_on(xr - text_w(f, s), y - fa_cap_y(f), f, s, c, bg);
}
static const aafont_t *ak_fit(const char *s, int32_t w, const aafont_t *a, const aafont_t *b, const aafont_t *c)    /* the largest that leaves w px */
{
    return text_w(a, s) <= w ? a : text_w(b, s) <= w ? b : c;
}

/* the four round corners of a shape, over whatever is there */
static void ak_corners(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    int32_t i, j;
    for (j = 0; j < r; j++)
        for (i = 0; i < r; i++) {
            uint32_t t = rr_cov_c(r, i, j) * 16u;
            if (t) {
                ak_mix(x + i, y + j, c, t);
                ak_mix(x + w - 1 - i, y + j, c, t);
                ak_mix(x + i, y + h - 1 - j, c, t);
                ak_mix(x + w - 1 - i, y + h - 1 - j, c, t);
            }
        }
}
/* a panel with round corners and a hairline edge, over whatever is there */
static void ak_panel(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t edge, uint16_t c)
{
    if (ak_out(y, y + h))
        return;
    ak_corners(x, y, w, h, r, edge);
    cv_rect(x + r, y, w - 2 * r, 1, edge);
    cv_rect(x + r, y + h - 1, w - 2 * r, 1, edge);
    cv_rect(x, y + r, 1, h - 2 * r, edge);
    cv_rect(x + w - 1, y + r, 1, h - 2 * r, edge);
    ak_corners(x + 1, y + 1, w - 2, h - 2, r - 1, c);
    cv_rect(x + r, y + 1, w - 2 * r, h - 2, c);
    cv_rect(x + 1, y + r, r - 1, h - 2 * r, c);
    cv_rect(x + w - r, y + r, r - 1, h - 2 * r, c);
}
/* the chosen thing: a plate of aluminium, lit from the left (its text is drawn on AK_ALU, the middle grey) */
static const uint8_t AK_BY[4][4] = {{0, 4, 1, 5}, {6, 2, 7, 3}, {1, 5, 0, 4}, {7, 3, 6, 2}};    /* the panel has 32 greys */
static void ak_alu(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r)
{
    int32_t i, j;
    uint32_t step = (46u << 3) / (uint32_t)w;
    if (ak_out(y, y + h))
        return;
    ak_corners(x, y, w, h, r, AK_ALU);
    for (j = 0; j < h; j++) {
        int32_t yy = y + j + cv_oy, e = j < r ? r - j : h - 1 - j < r ? r - (h - 1 - j) : 0;    /* (under the corners) */
        uint16_t *p;
        if ((uint32_t)yy >= cv_h)
            continue;
        p = cv_px + (uint32_t)yy * cv_w + (uint32_t)x;
        if (!e && j >= r + 4 && yy >= 4) {                /* (the dither repeats every four rows) */
            const uint16_t *u = p - 4u * cv_w;
            for (i = 0; i < w; i++)
                p[i] = u[i];
            continue;
        }
        for (i = e; i < w - e; i++) {                     /* 240 at the left to 194, dithered */
            uint32_t g = (240u << 3) - (uint32_t)i * step, q = AK_BY[j & 3][i & 3];
            uint32_t v = (g >> 3) + q, m = (g >> 3) + (q >> 1);
            p[i] = swap16((uint16_t)((v > 255u ? 31u : v >> 3) << 11 | (m > 255u ? 63u : m >> 2) << 5 | (v > 255u ? 31u : v >> 3)));
        }
    }
}
/* a small pop-up over the page: a panel with a hairline edge */
static void ak_card(int32_t x, int32_t y, int32_t w, int32_t h)
{
    ak_panel(x, y, w, h, 12, AK_EDGE, AK_CARD);
}
/* the window: black glass with a hairline edge */
static void ak_glass(int32_t x, int32_t y, int32_t w, int32_t h)
{
    ak_panel(x, y, w, h, 7, AK_LINE, 0);
}
/* a round sign: a tick or an exclamation mark */
static void ak_sign(int32_t cx, int32_t cy, int32_t r, int ok)
{
    ak_disc(cx, cy, r, ok ? AK_ALU : AK_ORG);
    if (ok) {
        ak_line(cx * 16 - r * 7, cy * 16, cx * 16 - r * 2, cy * 16 + r * 5, 40, AK_INK);
        ak_line(cx * 16 - r * 2, cy * 16 + r * 5, cx * 16 + r * 7, cy * 16 - r * 5, 40, AK_INK);
    } else {
        ak_line(cx * 16, cy * 16 - r * 8, cx * 16, cy * 16 + r, 44, AK_WH);
        ak_disc(cx, cy + r / 2, 1, AK_WH);
    }
}
/* a lamp and its name under it; pick: the switch the cursor is on */
static void ak_lamp(int32_t x, int32_t y, const char *s, int on, int pick, uint16_t bg)
{
    ak_stamp(AK_CELL, 13, x, y, AK_SOCK);
    if (on)
        ak_stamp(AK_GLOW, 19, x, y, AK_ORG);
    ak_stamp(AK_LAMP, 9, x, y, on ? AK_HOT : AK_DIM);
    ak_ctext(x, y + 9, &AF_P, s, on || pick ? AK_WH : AK_MU, bg);
    if (pick) {                                           /* (underlined, as the page's name is) */
        int32_t w = text_w(&AF_P, s);
        cv_rect(x - w / 2, y + 20, w, 2, AK_ORG);
    }
}
/* the title of a screen, a word at the right, a rule under them */
static void ak_title(const char *t, int32_t w)
{
    ak_text(12, 11, ak_fit(t, w, &AF_Q, &AF_M, &AF_S), t, AK_WH, AK_BG);
    cv_rect(0, 33, 240, 1, AK_LINE);
}
/* a line of a list: the label at the left, the value at the right, the chosen line on aluminium */
static void ak_row(int32_t y, int32_t h, int32_t w, const char *lb, const char *val, int hot)
{
    uint16_t bg = hot ? AK_ALU : AK_BG;
    if (ak_out(y, y + h))
        return;
    if (hot)
        ak_alu(6, y, w, h, 7);
    ak_text(15, y + (h - AF_M_CAP_H) / 2, &AF_M, lb, hot ? AK_INK : AK_WH, bg);
    ak_rtext(w - 1, y + (h - AF_M_CAP_H) / 2, &AF_M, val, hot ? AK_INK : AK_MU, bg);
}
static void ak_hint(int32_t y, const char *s) { ak_ctext(120, y, &AF_X, s, AK_MU, AK_BG); }

/* ------------------------------------------------------- the knob --- */
#define AK_SN(a) ((int32_t)SINE[(uint32_t)(a) & 1023u])   /* 1024 a turn; 0 up, clockwise */
#define AK_CS(a) ((int32_t)SINE[((uint32_t)(a) + 256u) & 1023u])
static int32_t ak_ang(int32_t ratio) { return clamp(ratio, 0, 1000) * 768 / 1000 + 640; }    /* 0..1000 of the 270 degrees */
/* the knob turned to ratio: its body with the ribs at that angle, the cap (dithered: the panel has 32 greys), the pointer */
static void ak_knob_at(const dial_t *d, int32_t cx, int32_t cy, int32_t a)
{
    static const uint8_t RIB[16] = {14, 14, 14, 14, 14, 14, 14, 26, 52, 66, 70, 70, 68, 62, 44, 22};
    int32_t n = d->n, x, y, x0 = cx - d->c, y0 = cy - d->c, rot = (a * 3 >> 3) & 15, r = d->r, sn = AK_SN(a), cs = -AK_CS(a);
    uint16_t body[96];
    uint32_t i;
    if (ak_out(y0, y0 + n))
        return;
    for (i = 1; i <= 80u; i++) {                          /* the ribs: their light by where they are, their shape turned */
        uint32_t g = (uint32_t)RIB[(i - 1u - (uint32_t)rot) & 15u] * (6u + 3u * ((i - 1u) >> 4)) / 14u;
        body[i] = swap16(FA_RGB(g, g, g * 15u / 16u));
    }
    for (; i <= 94u; i++) {
        uint32_t g = 22u + (i - 81u) * 4u;
        body[i] = swap16(FA_RGB(g, g, g * 15u / 16u));
    }
    body[95] = 0;
    for (y = 0; y < n; y++) {
        const uint8_t *s = d->px + y * n;
        uint16_t *p;
        if ((uint32_t)(y0 + y + cv_oy) >= cv_h)
            continue;
        p = cv_px + (uint32_t)(y0 + y + cv_oy) * cv_w + (uint32_t)x0;
        for (x = 0; x < n; x++) {
            uint32_t g = s[x];
            if (g >= 96u)
                p[x] = KNOB_CAP[g - 96u];
            else if (g)
                p[x] = body[g];
        }
    }
    x = r == 40 ? 70 : 88;                                /* the pointer, from the cap's edge over the skirt */
    ak_line(cx * 16 + (sn * (r - 6) >> 11), cy * 16 + (cs * (r - 6) >> 11), cx * 16 + (sn * (d->c - 2) >> 11), cy * 16 + (cs * (d->c - 2) >> 11), x, AK_ORG);
}
static void ak_knob(const dial_t *d, int32_t cx, int32_t cy, int32_t ratio) { ak_knob_at(d, cx, cy, ak_ang(ratio)); }
/* the scale round a knob: 0..10 with the short marks, or a selector's positions (st: n names, or 0 names). Lit up to the value; mid:
 * from the middle. saved: where the preset has it (-1 none), a small ring. r0: the marks' inner radius, k: their size in 1/16 */
#define AK_MID 1u                                         /* lit from the middle */
#define AK_SECS 4u                                        /* an envelope's time, 1 ms .. 12 s */
#define AK_ZERO 2u                                        /* .. and the numbers count from it */
static void ak_scale(int32_t cx, int32_t cy, int32_t r0, int32_t k, int32_t ratio, const char *const *st, int32_t n, uint32_t fl, int32_t saved)
{
    int32_t i, m = st || n ? n - 1 : fl & AK_SECS ? (int32_t)AK_TIME_N - 1 : 50, at = st || n ? (clamp(ratio, 0, 1000) * m + 500) / 1000 : 0;
    char b[4];
    for (i = 0; i <= m; i++) {
        int32_t u = fl & AK_SECS ? (int32_t)(AK_TIME[i] & 1023u) : m ? i * 1000 / m : 0, a = ak_ang(u), sn = AK_SN(a), cs = -AK_CS(a);
        int32_t big = fl & AK_SECS ? AK_TIME[i] >> 10 : st || n || i % 5 == 0;
        int32_t r1 = r0 + (big ? 8 : 5) * k / 16, on;
        if (st || n)
            on = i == at;
        else if (fl & AK_MID)
            on = u <= 500 ? u >= ratio - 2 : u <= ratio + 2;
        else
            on = u <= ratio + 4;
        ak_line(cx * 16 + (sn * r0 >> 11), cy * 16 + (cs * r0 >> 11), cx * 16 + (sn * r1 >> 11), cy * 16 + (cs * r1 >> 11), (big ? 28 : 16) * k / 16, on ? AK_WH : AK_DIM);
        if (big && !(n && !st)) {
            int32_t r2 = r0 * 16 + 264 * k / 16, v = i / 5;
            const char *s = b;
            if (st)
                s = st[i];
            else if (fl & AK_SECS)
                fmt_int(b, i == 9 ? 10 : i == 18 ? 100 : i == m ? 12 : 1);
            else
                fmt_int(b, fl & AK_ZERO ? (v < 5 ? 5 - v : v - 5) : v);
            ak_ctext(cx + (sn * r2 >> 19), cy + (cs * r2 >> 19) - 4, &AF_P, s, on ? AK_WH : AK_MU, AK_BG);
        }
    }
    if (fl & AK_SECS) {
        ak_ctext(cx - 70, cy - 40, &AF_X, "ms", AK_MU, AK_BG);
        ak_ctext(cx + 71, cy - 46, &AF_X, "s", AK_MU, AK_BG);
    }
    if (saved >= 0 && !st && !n && (saved > ratio + 11 || saved < ratio - 11)) {
        int32_t a = ak_ang(saved), x = cx * 16 + (AK_SN(a) * (r0 + 4) >> 11), y = cy * 16 - (AK_CS(a) * (r0 + 4) >> 11);
        ak_disc((x + 8) >> 4, (y + 8) >> 4, 4, AK_ORG);
        ak_disc((x + 8) >> 4, (y + 8) >> 4, 2, AK_BG);
    }
}
/* a value on the cap */
static void ak_capval(int32_t cx, int32_t cy, const char *v)
{
    const aafont_t *f = ak_fit(v, 62, &AF_L, &AF_V, &AF_M);
    if (f == &AF_L)
        for (const char *s = v; *s; s++)                  /* (L has no lower case: 374ms) */
            if (*s >= 'a')
                f = &AF_V;
    if (f == &AF_M && text_w(f, v) > 66)
        f = &AF_P;
    ak_ctext(cx, cy - fa_cap_h(f) / 2, f, v, AK_INK, AK_ALU);
}

/* ------------------------------------------------- what is saved --- */
/* the values the preset came with, 0..1000 for the four knobs of each page: taken while it loads, so the marks can show the way back.
 * E7 is the slot the track plays, or FMINI_OWN once its sound has been changed */
static int16_t ak_sv[FA_NPAGE][4] AURA_OWN;
static uint8_t ak_sv_ok AURA_OWN;
static uint32_t ak_sv_t AURA_OWN;
static int16_t ak_sv_e7 AURA_OWN;
static int ak_own(void) { return !(TSEL->p[P_E7] >= 0 && TSEL->p[P_E7] < (int32_t)FMINI_NSLOT); }
static int32_t ak_ratio(uint32_t pg, uint32_t i)
{
    const char *lb, *un;
    char val[16];
    int32_t ratio = 0;
    uint32_t ic;
    fmg_card_at(pg, i, -1, &lb, val, &un, &ratio, &ic);
    return ratio < 0 ? 0 : ratio;
}
static void ak_saved(void)                                /* each redraw */
{
    int32_t e7 = TSEL->p[P_E7];
    uint32_t p, i;
    if (e7 != ak_sv_e7) {
        ak_sv_e7 = (int16_t)e7;
        if (!ak_own())
            ak_sv_t = (fm1_ms + 120u) | 1u;
    }
    if (!ak_sv_t)
        return;
    if (!ak_own() && !ak_sv_ok)
        ak_sv_ok = 1;
    for (p = 0; p < FA_NPAGE; p++)
        for (i = 0; i < 4u; i++)
            ak_sv[p][i] = (int16_t)ak_ratio(p, i);
    if ((int32_t)(fm1_ms - ak_sv_t) >= 0)
        ak_sv_t = 0;
}
static int ak_moved(uint32_t pg, uint32_t i, int32_t ratio) { return ak_sv_ok && pg < FA_NPAGE && (ratio > ak_sv[pg][i] + 3 || ratio < ak_sv[pg][i] - 3); }

/* ------------------------------------------------------ the pages --- */
#if BOARD_SMK37
static int fa_pad_tag(char *b);
#endif
static void fa_preset_label(char *num, char *name);
static void fa_battery(int32_t xr, int32_t y);
static uint8_t fa_view;                                   /* GLOBAL > SCREEN VIEW: 0 KNOB, 1 WAVE */

/* the top of the main screens: the preset (a dot: its sound was changed), what else sounds, the battery */
static void ak_top(void)
{
    char b[8], nm[16], p[8];
    const char *tag = 0;
    int32_t w = 160, x;
    const aafont_t *f;
    fa_preset_label(b, nm);
    if (trk[0].p[P_MUTE])
        tag = "MIDI ONLY";
#if BOARD_SMK37
    else if (fa_pad_tag(p))
        tag = p;
#endif
    (void)p;
    if (tag) {
        int32_t tw = text_w(&AF_P, tag) + 12;
        cv_rrect(202 - tw, 6, tw, 16, -8, AK_ORG, AK_BG);
        ak_text(208 - tw, 10, &AF_P, tag, AK_WH, AK_ORG);
        w -= tw + 2;
    }
    ak_text(12, 10, &AF_M, b, AK_MU, AK_BG);
    f = ak_fit(nm, w - 10, &AF_Q, &AF_M, &AF_S);
    x = 43;
    ak_text(x, f == &AF_Q ? 7 : f == &AF_M ? 10 : 11, f, nm, AK_WH, AK_BG);
    if (ak_own())
        ak_disc(x + text_w(f, nm) + 5, 14, 2, AK_ORG);
    fa_battery(232, 9);
}
static void ak_names(uint32_t pg)                         /* the seven pages by name, the open one underlined */
{
    static const char *const N[FA_NPAGE] = {"CTRL", "OSC", "MIX", "FILT", "F.ENV", "A.ENV", "FX"};
    int32_t w[FA_NPAGE], s = 0, i, x = 12;
    for (i = 0; i < (int32_t)FA_NPAGE; i++)
        s += w[i] = text_w(&AF_P, N[i]);
    for (i = 0; i < (int32_t)FA_NPAGE; i++) {
        int32_t gx = 12 + (x - 12) + (216 - s) * i / 6;
        ak_text(gx, 31, &AF_P, N[i], (uint32_t)i == pg ? AK_WH : AK_MU, AK_BG);
        if ((uint32_t)i == pg)
            cv_rect(gx, 43, w[i], 2, AK_ORG);
        x += w[i];
    }
    cv_rect(0, 47, 240, 1, AK_LINE);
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
    else if (pg < 8u || f->kind == FK_PAR || (f->kind == FK_GLB && GP[f->a].fmt == F_PCT))    /* (an effect's TYPE and TIME: as they are) */
        fa_val(val, *ratio, f);
    if (*ratio < 0)
        *ratio = 0;
    return f->lb;
}
/* the four values in the order of K2..K5, the chosen one on aluminium, a dot on one that is not the preset's any more */
static void ak_cols(uint32_t pg, uint32_t cur)
{
    uint32_t i;
    if (ak_out(188, 238))
        return;
    for (i = 0; i < 4u; i++) {
        char val[16];
        int32_t ratio, x = 4 + (int32_t)i * 176 / 3;
        int hot = cur == i;
        uint16_t bg = hot ? AK_ALU : AK_BG;
        const char *lb = ak_get(pg, i, val, &ratio);
        const aafont_t *f = ak_fit(val, 52, &AF_V, &AF_M, &AF_S);
        if (i == 3u && pg == 1u)
            lb = "DETUNE 2";
        if (hot)
            ak_alu(x, 189, 56, 47, 8);
        ak_ctext(x + 28, 196, ak_fit(lb, 55, &AF_O, &AF_X, &AF_X), lb, hot ? AK_INK : AK_MU, bg);
        ak_ctext(x + 28, 219 - fa_cap_h(f) / 2, f, val, hot ? AK_INK : AK_WH, bg);
        if (ak_moved(pg, i, ratio))
            ak_disc(x + 50, 194, 1, AK_ORG);
    }
}

/* the window: what the page does to the sound, in the rectangle x y w h; big: the WAVE view, y0 the row its drawing may start at */
static void ak_poly(const int16_t *p, uint32_t n, int32_t x, int32_t w, int32_t y, int32_t a, int32_t t, uint16_t c)    /* a FA_WAVE outline, all in 1/16 px */
{
    uint32_t i;
    for (i = 0; i + 1u < n; i++, p += 2)
        ak_line(x + p[0] * w / 100, y - p[1] * a / 100, x + p[2] * w / 100, y - p[3] * a / 100, t, c);
}
static void ak_dot(int32_t x, int32_t y, int big)         /* the handle, in 1/16 px */
{
    x = (x + 8) >> 4;
    y = (y + 8) >> 4;
    ak_stamp(AK_GLOW, 19, x, y, AK_ORG);
    ak_disc(x, y, big ? 5 : 3, AK_ORG);
}
static void ak_response(int32_t x, int32_t y, int32_t w, int32_t h, int big)
{
    const int16_t (*T)[73] = (fmg_byte(FG_SW2) & FT_HP) ? FMINI_GRAPH_HP : FMINI_GRAPH;    /* the ladder's response, the cutoff's singing pitch moving across it */
    int32_t fo = FMINI_CUT[clamp((int32_t)TSEL->p[P_E0], 0, 127)], e = clamp((int32_t)TSEL->p[P_E1], 0, 127);
    int32_t er = e >= 120 ? 15 : e >> 3, ef = e >= 120 ? (e - 120) * 256 / 7 : (e & 7) * 32, i, py = 0, fx = (fo - 24 * 16) * w / (112 * 16), fy = 0;
    int32_t th = big ? 11 : 8, yb = y + h;                /* half the line, 1/16 px */
    fx = clamp(fx, 0, w);
    for (i = 0; i <= w; i++) {                            /* a column a pixel (MIDI 24 .. 136 across) */
        int32_t c = clamp(((24 * 16 + i * (112 * 16) / w) - fo) * 256 / 24 + 48 * 256, 0, 71 * 256), ix = c >> 8, fr = c & 255, a, b, v, lo, hi, r;
        a = T[er][ix] * 256 + (T[er][ix + 1] - T[er][ix]) * fr;
        b = T[er + 1][ix] * 256 + (T[er + 1][ix + 1] - T[er + 1][ix]) * fr;
        v = clamp(a + (((b - a) >> 8) * ef), -50 * 8 * 256, 30 * 8 * 256);    /* dB x 8 x 256 */
        v = yb * 16 - ((v + 50 * 8 * 256) >> 7) * h / 80;    /* 80 dB over the height, 1/16 px */
        if (!i)
            py = v;
        if (i == fx)
            fy = v;
        lo = (v < py ? v : py) - 8 - th;
        hi = (v > py ? v : py) + 8 + th;
        if ((hi >> 4) + 1 < yb)
            cv_rect(x + i, (hi >> 4) + 1, 1, yb - 1 - (hi >> 4), AK_FILL);
        for (r = lo >> 4; r <= hi >> 4; r++) {            /* the line: how much of the pixel row r it covers */
            int32_t t = (hi < (r + 1) * 16 ? hi : (r + 1) * 16) - (lo > r * 16 ? lo : r * 16);
            if (r < yb && t > 0)
                ak_mix(x + i, r, AK_WH, (uint32_t)t * 16u);
        }
        py = v;
    }
    if (big && ak_sv_ok && ak_moved(3u, 0u, ak_ratio(3u, 0u))) {    /* where the preset has the cutoff */
        int32_t sx = (FMINI_CUT[clamp((ak_sv[3][0] * 127 + 999) / 1000, 0, 127)] - 24 * 16) * w / (112 * 16);
        for (i = y; i < yb; i += 5)
            cv_rect(x + clamp(sx, 0, w), i, 1, 2, AK_ORG);
    }
    ak_dot((x + fx) * 16, fy, big);
}
static void ak_contour(uint32_t pg, uint32_t cur, int32_t x, int32_t y, int32_t w, int32_t h, int big)
{
    int32_t k[4], X[5], Y[5], j, i, tot;
    for (j = 0; j < 4; j++)
        k[j] = ak_ratio(pg, (uint32_t)j);                 /* 0..1000 */
    /* the times in 100 units as ever: ATTACK 5..30, DECAY 5..35, the sustain 16, RELEASE 5..27; it fills the width from 60 of them */
    X[0] = 0;
    X[1] = 50 + k[0] / 4;
    X[2] = X[1] + 50 + k[1] * 3 / 10;
    X[3] = X[2] + 160;
    X[4] = X[3] + 50 + k[3] * 22 / 100;
    tot = X[4] > 620 ? X[4] : 620;
    for (j = 0; j < 5; j++)
        X[j] = x * 16 + X[j] * w * 16 / tot;
    Y[0] = Y[4] = (y + h) * 16;
    Y[1] = y * 16;
    Y[2] = Y[3] = (y + h) * 16 - k[2] * h * 16 / 1000;
    for (i = (X[0] >> 4) + 1; i < X[4] >> 4; i++) {       /* the area under it */
        int32_t v;
        for (j = 0; j < 3 && i * 16 > X[j + 1]; j++)
            ;
        v = Y[j] + (Y[j + 1] - Y[j]) * (i * 16 - X[j]) / (X[j + 1] - X[j]);
        if (v >> 4 < y + h)
            cv_rect(i, v >> 4, 1, y + h + 1 - (v >> 4), AK_FILL);
    }
    for (j = 0; j < 4; j++)
        ak_line(X[j], Y[j], X[j + 1], Y[j + 1], big ? 42 : 30, AK_WH);
    j = (int32_t)(cur & 3u) + 1;
    ak_dot(X[j], Y[j], big);
}
/* a sine across the window, n turns from the phase ph, gain g (256: as high as a), what goes over a cut flat, in hot */
static int32_t ak_sine_at(int32_t i, int32_t w, int32_t n, int32_t ph, int32_t g) { return (AK_SN(i * 1024 * n / w + ph) >> 5) * g >> 8; }    /* 1024: a */
static void ak_sine(int32_t x, int32_t yc, int32_t w, int32_t a, int32_t n, int32_t ph, int32_t g, int32_t t, uint16_t c, uint16_t hot)
{
    int32_t i, r, v0 = ak_sine_at(-1, w, n, ph, g), v = ak_sine_at(0, w, n, ph, g), v1, m = a * 16 + t / 2;
    for (i = 0; i <= w; i++, v0 = v, v = v1) {            /* a column a pixel; as thick upright as its slope asks */
        int32_t s, y, lo, hi;
        v1 = ak_sine_at(i + 1, w, n, ph, g);
        s = (clamp(v1, -1024, 1024) - clamp(v0, -1024, 1024)) * a >> 7;    /* 1/16 px a pixel */
        s = s < 0 ? -s : s;
        s = t / 2 * (s > 16 ? s + 6 : 16 + s * 3 / 8) / 16;
        y = -clamp(v, -1024, 1024) * a >> 6;
        lo = yc * 16 + (y - s < -m ? -m : y - s);
        hi = yc * 16 + (y + s > m ? m : y + s);
        for (r = lo >> 4; r <= hi >> 4; r++) {
            int32_t k = (hi < (r + 1) * 16 ? hi : (r + 1) * 16) - (lo > r * 16 ? lo : r * 16);
            if (k > 0)
                ak_mix(x + i, r, v > 1024 || v < -1024 ? hot : c, (uint32_t)k * 16u);
        }
    }
}
/* an effect, by what it does to a note (orange): REVERB a tail that fades, DELAY its repeats, CHORUS the wave and its doubles,
 * DRIVE the wave cut flat. The amount, and the effect's own DECAY, TIME, FEEDBACK, DEPTH */
static void ak_effect(uint32_t e, int32_t x, int32_t yc, int32_t w, int32_t a, int big)
{
    static const uint8_t R[8] = {16, 11, 14, 9, 15, 12, 13, 10};    /* (the tail's grain) */
    int32_t v = ak_ratio(6u, e), i, k, t = big ? 42 : 30, bw = big ? 8 : 4;
    if (e == 0u) {
        int32_t st = big ? 5 : 3, n = (w - bw) / st * (480 + ak_ratio(8u, 2u) * 52 / 100) / 1000, h0 = a * (250 + v * 3 / 4) / 1000;
        for (i = 1; v && i < n; i++) {
            int32_t u = (n - i) * 256 / n;
            k = h0 * u * (u + 128) / 384 * R[i & 7] >> 12;
            cv_rect(x + bw + i * st - (big ? 1 : 0), yc - k, big ? 3 : 2, 2 * k + 1, fa_mix(0, AK_WH, 60u + (uint32_t)u * 196u / 256u));
        }
    } else if (e == 1u) {
        int32_t sp = w * (110 + ak_ratio(9u, 2u) * 22 / 100) / 1000, f = 90 + ak_ratio(9u, 3u) * 150 / 1000;
        cv_rect(x, yc, w, 1, AK_LINE);
        k = a * (150 + v * 85 / 100) / 1000;
        for (i = sp; v && i + bw <= w && k > 0; i += sp, k = k * f >> 8)
            cv_rrect(x + i, yc - k, bw, 2 * k + 1, k > 3 ? -bw / 2 : 0, AK_WH, 0);
    } else if (e == 2u) {
        int32_t d = 50 + ak_ratio(10u, 2u) * 130 / 1000, n = big ? 3 : 2;
        uint16_t c = fa_mix(0, AK_ORG, v ? 60u + (uint32_t)v * 196u / 1000u : 0u);
        if (v) {
            ak_sine(x, yc, w, a - 3, n, -d, 256, t * 3 / 4, c, c);
            ak_sine(x, yc, w, a - 3, n, d, 256, t * 3 / 4, c, c);
        }
        ak_sine(x, yc, w, a - 3, n, 0, 256, t, AK_WH, AK_WH);
        return;
    } else {
        k = a - 3;
        cv_rect(x, yc - k, w, 1, AK_LINE);
        cv_rect(x, yc + k, w, 1, AK_LINE);
        ak_sine(x, yc, w, k, big ? 3 : 2, 0, 190 + v * 11 / 10, t, AK_WH, AK_ORG);
        return;
    }
    cv_rrect(x, yc - a, bw, 2 * a, -bw / 2, AK_ORG, 0);    /* the note */
}
static void ak_scope(uint32_t pg, uint32_t cur, int32_t x, int32_t y, int32_t w, int32_t h, int big)
{
    int32_t i, k, t = big ? 42 : 30;
    if (ak_out(y - 12, y + h + 12))
        return;
    if (pg == 3u)
        ak_response(x, y, w, h, big);
    else if (pg == 4u || pg == 5u)
        ak_contour(pg, cur, x, y, w, h, big);
    else if (pg == 1u) {                                  /* the wave of the oscillator in hand, more of it the higher its range */
        static const uint8_t N[6] = {1, 1, 2, 3, 4, 6};
        uint32_t o = cur < 3u ? cur : cur == 3u ? 1u : cur == 7u ? 2u : cur - 4u, v = (uint32_t)clamp((int32_t)fmg_byte(FG_W1 + o), 0, 6);
        int32_t n = N[clamp((int32_t)fmg_byte(FG_R1 + o), 0, 5)] * (big ? 2 : 1);
        for (i = 0; i < n; i++)
            ak_poly(FA_WAVE[v], FA_WAVE_N[v], x * 16 + i * w * 16 / n, w * 16 / n, (y + h / 2) * 16, h * 8 - t / 2, t, AK_WH);
    } else if (pg == 0u) {                                /* the LFO: a triangle, or a square; faster, more of it */
        uint32_t v = fmg_byte(FG_SW2) & FT_SQR ? 3u : 0u;
        int32_t n = 1 + ak_ratio(0u, 3u) * (big ? 7 : 4) / 1000;
        for (i = 0; i < n; i++)
            ak_poly(FA_WAVE[v], FA_WAVE_N[v], x * 16 + i * w * 16 / n, w * 16 / n, (y + h / 2) * 16, h * 8 - t / 2, t, AK_WH);
    } else if (pg == 2u) {                                /* the four sources' levels; one switched off is dark */
        for (i = 0; i < 4; i++) {
            int32_t bw = (w - 9) / 4, bx = x + i * (w + 3) / 4, on = fmg_sw_on(fmg_field(2u, 4u + (uint32_t)i)), v = ak_ratio(2u, (uint32_t)i);
            for (k = 0; k < 10; k++)
                cv_rect(bx, y + h - (k + 1) * h / 10 + 1, bw, h / 10 - (big ? 2 : 1), on && v > k * 100 + 8 ? ((uint32_t)i == (cur & 3u) && cur < 8u ? AK_ORG : AK_WH) : AK_PAN);
        }
    } else
        ak_effect(pg == 6u ? cur & 3u : (pg - 8u) & 3u, x, y + h / 2, w, h / 2, big);
}

/* the page's lamps: their names and which are lit; the control (K6's place) each belongs to in at[] */
static uint32_t ak_lamps(uint32_t pg, uint32_t cur, const char **s, uint8_t *on, uint8_t *at, char *b)
{
    uint32_t i, n = 0;
#define AK_L(nm, v, c) (s[n] = (nm), on[n] = (uint8_t)((v) != 0), at[n++] = (uint8_t)(c))
    if (pg == 0u) {
        AK_L("OSC", fmg_sw_on(fmg_field(0u, 4u)), 4);
        AK_L("FILT", fmg_sw_on(fmg_field(0u, 5u)), 5);
        AK_L("SQR", fmg_sw_on(fmg_field(0u, 7u)), 7);
        AK_L("GLIDE", fmg_sw_on(fmg_field(0u, 6u)), 6);
        AK_L(TSEL->p[P_VOICE] == V_POLY ? "POLY" : "MONO", 1, 8);
    } else if (pg == 2u) {
        static const char *const N[4] = {"1", "2", "3", "NOISE"};
        for (i = 0; i < 4u; i++)
            AK_L(N[i], fmg_sw_on(fmg_field(2u, 4u + i)), 4u + i);
        AK_L(fmg_sw_on(fmg_field(2u, 8u)) ? "PINK" : "WHITE", 1, 8);
    } else if (pg == 3u) {
        int hp = (fmg_byte(FG_SW2) & FT_HP) != 0u;
        AK_L("LP", !hp, hp ? 99 : 4);
        AK_L("HP", hp, hp ? 4 : 99);
        AK_L("MOD", fmg_sw_on(fmg_field(3u, 5u)), 5);
    } else if (pg == 1u) {
        uint32_t o = cur < 3u ? cur : cur == 3u ? 1u : cur == 7u ? 2u : cur - 4u;
        AK_L(FMG_WAVE[clamp((int32_t)fmg_byte(FG_W1 + o), 0, 6)], 1, 99);
    } else if (pg == 6u || pg >= 8u) {                    /* the effect's TYPE, lit while it sounds */
        uint32_t e = pg == 6u ? cur & 3u : (pg - 8u) & 3u, ic;
        const char *lb, *un;
        int32_t ratio;
        fmg_card_at(8u + e, 1u, -1, &lb, b, &un, &ratio, &ic);
        AK_L(b, fmg_sw_on(fmg_field(8u + e, 0u)) || TSEL->p[fmg_field(6u, e)->a] > 0, 99);
    }
#undef AK_L
    return n;
}
/* a control past the four knobs (K6 goes on to them): its name, its value, and whether it is a switch */
static const char *ak_extra(uint32_t pg, uint32_t cur, const char **up, const char **dn, int *on)
{
    static const char *const N0[5] = {"MOD OSC", "MOD FILTER", "GLIDE", "LFO SQUARE", "VOICES"}, *const N2[5] = {"OSC 1", "OSC 2", "OSC 3", "NOISE", "NOISE COLOR"};
    *up = "ON";
    *dn = "OFF";
    *on = fmg_sw_on(fmg_field(pg, cur));
    if (pg == 0u) {
        if (cur == 8u)
            *up = "POLY", *dn = "MONO";
        return N0[(cur - 4u) % 5u];
    }
    if (pg == 2u) {
        if (cur == 8u)
            *up = "PINK", *dn = "WHITE";
        return N2[(cur - 4u) % 5u];
    }
    if (cur == 4u) {
        *up = "HP", *dn = "LP";
        return "FILTER TYPE";
    }
    return "FILTER MOD";
}
/* a switch: a rocker key whose lit half is the choice, dn at the left, up at the right (as K7 turns); graphite while it is OFF */
static void ak_key(int32_t x0, int32_t y0, const char *dn, const char *up, int on)
{
    const uint16_t *c = on || dn[1] != 'F' ? KEY_ON : KEY_OFF;
    const uint8_t *s = KEY_PX;
    int32_t x, y;
    for (y = 0; y < KEY_H; y++, s += KEY_W) {
        uint16_t *p;
        if ((uint32_t)(y0 + y + cv_oy) >= cv_h)
            continue;
        p = cv_px + (uint32_t)(y0 + y + cv_oy) * cv_w + (uint32_t)x0;
        for (x = 0; x < KEY_W; x++) {
            uint32_t v = s[on ? KEY_W - 1 - x : x];
            if (v)
                p[x] = c[v];
        }
    }
    ak_ctext(x0 + 32, y0 + 62, &AF_M, dn, on ? AK_DIM : AK_WH, AK_BG);
    ak_ctext(x0 + 84, y0 + 62, &AF_M, up, on ? AK_WH : AK_DIM, AK_BG);
}

/* the time an envelope's knob is, as the engine's table has it (ATTACK: to the top; DECAY and RELEASE: 24 dB down); 0: not a time */
static int ak_time(uint32_t pg, uint32_t cur, char *b)
{
    const track_t *t = TSEL;
    uint32_t v, ms;
    if ((pg != 4u && pg != 5u) || cur > 3u || cur == 2u)
        return 0;
    v = (uint32_t)(pg == 5u ? t->p[!cur ? P_ATK : cur == 1u ? P_DEC : P_REL] : !cur ? t->p[P_E3] : cur == 1u ? t->p[P_E4] : FMINI_FREL(t)) & 127u;
    ms = TIME_MS_X10[v];                                  /* 1/10 ms */
    if (ms < 100u)
        fmt_fix(b, (int32_t)ms, 1);
    else if (ms < 10000u)
        fmt_int(b, (int32_t)((ms + 5u) / 10u));
    else
        fmt_fix(b, (int32_t)(ms / 1000u), 1);
    str_cpy(b + str_len(b), ms < 10000u ? " ms" : " s", 4);
    return 1;
}
/* a main screen: pg a page (0..6) or an effect being edited (8..11), cur the control in hand */
/* The pointer glides to its place when what it shows changes (another preset, page or control); a turn of the knob itself is
 * followed at once. Only the knob's part of the screen is sent (157 x 140, ~29 ms of the bus against the whole screen's 77) */
#define AK_GLIDE 300u                                     /* ms */
static uint32_t ak_gk AURA_OWN;                           /* what the pointer shows: the preset, the page, the control */
static uint32_t ak_gt AURA_OWN;                           /* since when it moves */
static int16_t ak_g0 AURA_OWN, ak_g1 AURA_OWN, ak_gn AURA_OWN;    /* from, to, now: 0..1000 */
static uint8_t ak_gs AURA_OWN;                            /* 0 still, 1 to begin, 2 moving */
static uint8_t ak_part AURA_OWN;                          /* only the knob's part is being drawn */
static uint8_t ak_vis AURA_OWN, ak_vpg AURA_OWN, ak_vcur AURA_OWN;    /* a main screen is up, and which */
static int32_t ak_glide(uint32_t key, int32_t ratio)
{
    if (key != ak_gk) {
        ak_gk = key;
        ak_g0 = ak_gn;
        ak_gs = ak_gn != ratio;
    } else if (ratio != ak_g1)
        ak_gs = 0;
    ak_g1 = (int16_t)ratio;
    if (!ak_gs)
        ak_gn = (int16_t)ratio;
    return ak_gn;
}
static void ak_page(uint32_t pg, uint32_t cur)
{
    static const char *const WN[3] = {"WAVE 1", "WAVE 2", "WAVE 3"};
    char val[16], tb[16], tm[12];
    const char *lb, *up = "", *dn = "", *s[6];
    uint8_t on[6], at[6];
    int32_t ratio = 0, sel = 0, secs;
    uint32_t n, i;
    int sw = 0, wv = pg == 1u && cur >= 4u && cur < 7u, lev = pg < 7u && pg != 1u && pg != 6u && cur >= 4u;
    if (pg == 6u && cur >= 4u)                            /* (EDIT, the effects' own pop-ups: its effect) */
        cur &= 3u;
    ak_vis = 1;
    ak_vpg = (uint8_t)pg;
    ak_vcur = (uint8_t)cur;
    if (!ak_part) {
        ak_top();
        ak_names(pg >= 8u ? 6u : pg);
    }
    if (lev) {
        lb = ak_extra(pg, cur, &up, &dn, &sw);
        str_cpy(val, sw ? up : dn, 16);
    } else if (wv) {
        sel = clamp((int32_t)fmg_byte(FG_W1 + cur - 4u), 0, 6);
        lb = WN[cur - 4u];
        str_cpy(val, FMG_WAVE[sel], 16);
        ratio = sel * 1000 / 6;
    } else {
        lb = ak_get(pg, cur, val, &ratio);
        if (pg == 1u && (cur == 3u || cur == 7u))
            lb = cur == 3u ? "DETUNE 2" : "DETUNE 3";
    }
    n = ak_lamps(pg, cur, s, on, at, tb);
    secs = ak_time(pg, cur, tm);
    if (lev || fa_view)
        ak_gk = ~0u;
    if (!fa_view) {                                       /* KNOB: the control at the left, the window and the lamps at the right */
        if (lev) {
            ak_key(22, 80, dn, up, sw);
        } else {
            const fmgf_t *f = fmg_field(pg, cur);
            int32_t sv = pg < 7u && cur < 4u && ak_moved(pg, cur, ratio) ? ak_sv[pg][cur] : -1;
            ratio = ak_glide((uint32_t)TSEL->preset << 16 | pg << 8 | cur, ratio);
            if (wv) {
                ak_scale(79, 124, 54, 16, ratio, 0, 7, 0, -1);
                for (i = 0; i < 7u; i++) {                /* the seven waves where the pointer finds them */
                    int32_t a = ak_ang((int32_t)i * 1000 / 6), x = 79 * 16 + (AK_SN(a) * 70 >> 11), y = 124 * 16 - (AK_CS(a) * 68 >> 11);
                    ak_poly(FA_WAVE[i], FA_WAVE_N[i], x - 8 * 16, 256, y, 80, (int32_t)i == sel ? 34 : 22, (int32_t)i == sel ? AK_ORG : AK_MU);
                }
            } else if (f->kind == FK_NAME)
                ak_scale(79, 124, 54, 16, ratio, FMG_RANGE, 6, 0, -1);
            else if (f->kind == FK_GLB && GP[f->a].fmt == F_ENUM)
                ak_scale(79, 124, 54, 16, ratio, 0, clamp(GP[f->a].max - GP[f->a].min + 1, 2, 24), 0, -1);
            else
                ak_scale(79, 124, 54, 16, ratio, 0, 0, pg == 0u && !cur ? AK_MID : pg == 1u ? AK_MID | AK_ZERO : secs ? AK_SECS : 0u, sv);
            ak_knob(&KNOB, 79, 124, ratio);
            ak_capval(79, 124, val);
        }
        if (secs || cur > 3u)                             /* (the four knobs have their names on the plate) */
            ak_ctext(lev ? 80 : 79, lev ? 172 : 178, &AF_P, secs ? tm : lb, secs ? AK_ORG : AK_WH, AK_BG);
        if (ak_part)
            return;
        ak_glass(158, 56, 75, 62);
        ak_scope(pg, cur, 164, 65, 62, 45, 0);
        for (i = 0; i < n; i++)
            ak_lamp(n == 1u ? 195 : i > 2u ? 177 + (int32_t)(i - 3u) * 40 : 170 + (int32_t)i * 26, n > 3u ? i > 2u ? 163 : 132 : 141, s[i], on[i], at[i] == cur && cur >= 4u, AK_BG);
        if (pg >= 8u) {                                   /* an effect's own knobs: the buttons that go on */
            ak_ctext(195, 164, &AF_X, pg == 9u ? "SCALE TAP" : "", AK_MU, AK_BG);
            ak_ctext(195, 176, &AF_X, "FX NEXT", AK_MU, AK_BG);
        }
    } else {                                              /* WAVE: the window takes the width */
        const aafont_t *f = ak_fit(val, pg >= 8u ? 116 : n > 1u ? 126 : 150, &AF_Z, &AF_V, &AF_M);
        ak_glass(6, 54, 228, 129);
        ak_scope(pg, cur, 16, 116, 208, 60, 1);
        ak_text(15, 62, &AF_P, lb, AK_ORG, 0);
        ak_text(14, 77, f, val, AK_WH, 0);
        for (i = 0; i < n; i++)
            ak_lamp(n == 1u ? 206 : i > 2u ? 167 + (int32_t)(i - 3u) * 41 : 161 + (int32_t)i * 26, i > 2u ? 96 : 66, s[i], on[i], at[i] == cur && cur >= 4u, 0);
        if (secs)
            ak_rtext(224, 62, &AF_P, tm, AK_ORG, 0);
        if (pg >= 8u)
            ak_rtext(226, 94, &AF_X, pg == 9u ? "SCALE TAP   FX NEXT" : "FX NEXT", AK_MU, 0);
    }
    ak_cols(pg, cur);
}

/* the canvas's columns x .. x + w - 1 to the screen, its first row at y */
static void ak_blit(uint32_t x, uint32_t y, uint32_t w)
{
    uint32_t i, j;
    for (j = 0; j < cv_h; j++)
        for (i = 0; i < w; i++)
            cv_px[j * w + i] = cv_px[j * cv_w + x + i];
    lcd_blit(x, y, w, cv_h, cv_px);
}

/* one step of the glide, when nothing else is to be drawn */
static void ak_step(void)
{
    uint32_t t, band;
    if (!ak_gs || !ak_vis)
        return;
    if (ak_gs == 1u) {
        ak_gs = 2;
        ak_gt = fm1_ms;
        return;
    }
    t = fm1_ms - ak_gt;
    if (t >= AK_GLIDE) {
        ak_gs = 0;
        ak_gn = ak_g1;
    } else {                                              /* fast, then softly to its place */
        int32_t u = (int32_t)((AK_GLIDE - t) * 256u / AK_GLIDE);
        ak_gn = (int16_t)(ak_g1 - (ak_g1 - ak_g0) * (u * u * u >> 16) / 256);
    }
    ak_part = 1;
    for (band = 0; band < 2u; band++) {
        cv_begin(240, 70, AK_BG);
        cv_oy = -48 - (int32_t)band * 70;
        ak_page(ak_vpg, ak_vcur);
        cv_oy = 0;
        ak_blit(0, 48u + band * 70u, 157);
    }
    ak_part = 0;
}
