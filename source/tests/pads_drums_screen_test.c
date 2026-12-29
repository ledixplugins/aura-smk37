/* SPDX-License-Identifier: GPL-3.0-only */
/* The AURA PAD and DRUM KIT screens on the SMK-37's own input code: the tone shown is the key pressed (under TRANSPOSE too), PATCH held
 * says how the pad sounding is stopped, the piece played lights on the screen. Built as patch_k1_test.c */
#include "felucca_web.c"
#include <stdio.h>
#define PATCH (1u << panel.btn[B_HOME])
static int bad;
static void ms(int n) { int b = (n * 441 + 1279) / 1280; while (b--) web_render(128); }
static void ok(int c, const char *w, int a, int b) { if (!c) { printf("FAIL %s (%d, %d)\n", w, a, b); bad++; } }
static void key(uint32_t k) { web_smk_key(k, 100); ms(40); web_smk_key(k, 0); ms(40); }
static uint16_t keep[57600];
int main(void)
{
    static const uint8_t ON[3] = {0, 1, 1}, CUR[3] = {0, 0, BK_DRUMS};
    int32_t tr;
    uint32_t k, i;
    char t[12];
    web_nor_erase();
    web_boot();
    ms(3300);
    for (tr = -12; tr <= 12; tr++) {
        glo_transpose = tr; bk_on = 1; bk_cur = BK_PADS; ms(60);
        for (k = 0; k < 37u; k++) {
            key(k);
            ok(fa_pad_key() == (int32_t)(k % 12u) && pads_tone == ((int32_t)k + tr + 24) % 12, "key and tone", (int)k, (int)tr);
        }
    }
    for (i = 0; i < 3u; i++) {
        glo_transpose = -1; pads_cmd = 2u; bk_on = 1; bk_cur = BK_PADS; ms(60);
        key(9); bk_on = ON[i]; bk_cur = CUR[i]; ms(1500);
        ok(fa_pad_tag(t) && !strcmp(t, "PAD A"), "tag", (int)i, 0);
        web_smk_buttons(PATCH); ms(150); ok(!fa_bp_on(), "no hint yet", (int)i, 0);
        ms(200); ok(fa_bp_on() && !strcmp(bk_l1, "PAD A ON") && !strcmp(bk_l2, "PAD 8: STOP"), "hint", (int)i, 0);
        web_smk_pad(7, 100); ms(30); web_smk_pad(7, 0); ms(60); web_smk_buttons(0); ms(60);
        ok(pads_tone < 0 && bk_on == ON[i] && bk_cur == CUR[i], "pad 8 stops it", pads_tone, bk_cur);
        web_smk_buttons(PATCH); ms(300); ok(!fa_pad8() && strcmp(bk_l2, "PAD 8: STOP"), "no pad, no hint", (int)i, 0); web_smk_buttons(0); ms(1500);
    }
    glo_transpose = 0; bk_on = 1; bk_cur = BK_DRUMS; bk_dkit = 0; ms(1500);
    memcpy(keep, web_fb, sizeof keep);
    for (k = 0; k < SMK_NPAD; k++) {
        web_smk_pad(k, 100); ms(40); ok(fa_dr_st[k] == 1u && memcmp(keep, web_fb, sizeof keep), "struck", (int)k, fa_dr_st[k]);
        web_smk_pad(k, 0); ms(110); ok(fa_dr_st[k] == 2u, "edge", (int)k, fa_dr_st[k]);
        ms(200); ok(!fa_dr_st[k] && !memcmp(keep, web_fb, sizeof keep), "at rest", (int)k, fa_dr_st[k]);
    }
    for (bk_dkit = 0; bk_dkit < 2u; bk_dkit++) {         /* the sequence's pieces, wherever their kit is */
        uint32_t seen = 0;
        memset(drums_pat, 0, sizeof drums_pat);
        drums_pat[0] = 1u << 2 | 1u << 11;
        trk[0].p[P_SLEN] = 4; transport_req = 1;
        for (i = 0; i < 400u; i++) { web_render(128); for (k = 0; k < SMK_NPAD; k++) seen |= (uint32_t)(fa_dr_st[k] == 1u) << k; }
        ok(seen == (bk_dkit ? 1u << 10 | 1u << 3 : 1u << 2 | 1u << 11), "sequence", (int)bk_dkit, (int)seen);
        transport_req = 2; ms(500);
    }
    printf("pads_drums_screen_test: %s\n", bad ? "FAILED" : "ok");
    return bad != 0;
}
