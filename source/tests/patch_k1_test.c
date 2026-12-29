/* SPDX-License-Identifier: GPL-3.0-only */
/* PATCH + K1 (the preset's VOLUME) on the SMK-37's own input code, in the browser's build of the firmware:
 *   cc -O1 -ffp-contract=off -w -DBOARD_SMK37=1 -Itests/smk_fake -Ibuild/gen -Ifirmware/src -Iweb/emu tests/patch_k1_test.c -lm */
#include "felucca_web.c"
#include <stdio.h>
#define PATCH (1u << panel.btn[B_HOME])
#define GT (1u << SMK_BTN_RIGHT)
static int bad;
static uint32_t cc102, ccs;                              /* K1's CC on the TRS jack, every CC */
static void ms(int n)
{
    int b = (n * 441 + 1279) / 1280;
    static uint8_t m[3], k;
    while (b--) {
        web_render(128);
        for (; trs_r != trs_w; trs_r++) {
            uint8_t q = trs_ring[trs_r % TRS_RING];
            if (q & 0x80u) { m[0] = q; k = 1; }
            else if (k) { m[k++] = q; if (k == 3) { k = 1; if ((m[0] & 0xF0u) == 0xB0u) { ccs++; cc102 += m[1] == SMK_CC_KNOB0; } } }
        }
    }
}
static void ok(int c, const char *w) { if (!c) { printf("FAIL %s: level %d master %d on %d cur %d e7 %d pop %d/%d\n", w, trk[0].p[P_LEVEL], smk_master, bk_on, bk_cur, trk[0].p[P_E7], fa_mv_on(), fa_mv_pre); bad++; } }
static void load(uint32_t k) { apply_preset_to(TSEL, k); TSEL->p[P_E7] = (int16_t)k; fa_factory_extras(TSEL, k); ms(1500); }
static uint32_t mid(void) { uint32_t k; for (k = 1; k < 28u; k++) { load(k); if (trk[0].p[P_LEVEL] > 20 && trk[0].p[P_LEVEL] < 115) return k; } return 1; }
static void bank(int on, uint32_t cur) { bk_on = (uint8_t)on; bk_cur = (uint8_t)cur; fa_gl = fa_sv = fa_sq = fa_ar = fa_sc = 0; ms(1500); }
static void down(uint32_t m) { web_smk_buttons(m); }
int main(void)
{
    uint32_t i, k, n;
    int32_t m, l;
    web_nor_erase();
    web_boot();
    trs_on = 1;
    ms(3300);
    bk_cnt[0] = bk_cnt[1] = 0;
    for (k = 0; k < 3u; k++) { bk_cur = 0; bk_add(k); bk_cur = 1; bk_add(k + 3u); }
    n = mid();
    for (i = 0; i < 4u; i++) {                           /* banks off; bank A; AURA PAD; DRUM KIT */
        static const uint8_t ON[4] = {0, 1, 1, 1}, CUR[4] = {0, 0, BK_PADS, BK_DRUMS};
        int on = ON[i];
        uint32_t cur = CUR[i];
        printf("banks %s\n", !on ? "off" : i == 1u ? "A" : i == 2u ? "AURA PAD" : "DRUM KIT");
        load(n); bank(on, cur);
        smk_master = 500; ms(1300);
        /* K1 alone: MASTER and its CC */
        m = smk_master; l = trk[0].p[P_LEVEL]; cc102 = 0;
        web_smk_enc(0, 2); ms(60);
        ok(smk_master > m && trk[0].p[P_LEVEL] == l && trk[0].p[P_E7] == (int32_t)n && fa_mv_on() && !fa_mv_pre && cc102, "K1 alone");
        ms(1300);
        /* PATCH + K1: the preset's level, one a detent; no MASTER, no CC, no bank change */
        m = smk_master; ccs = 0;
        down(PATCH); ms(60); web_smk_enc(0, -3); ms(60);
        ok(trk[0].p[P_LEVEL] == l - 3 && smk_master == m && !ccs && fa_mv_on() && fa_mv_pre && trk[0].p[P_E7] == FMINI_OWN && ak_own() && fa_cur_slot() == n, "PATCH + K1");
        for (k = 0; k < 5u; k++) { web_smk_enc(0, 1); ms(20); }
        ok(trk[0].p[P_LEVEL] == l + 2, "one a detent");
        ms(900); ok(bk_on == on && bk_cur == cur, "held after K1");
        web_smk_enc(0, 200); ms(40); ok(trk[0].p[P_LEVEL] == 127, "127");
        web_smk_enc(0, -300); ms(40); ok(trk[0].p[P_LEVEL] == 0 && smk_master == m, "0");
        web_smk_enc(0, l); ms(20); ok(trk[0].p[P_LEVEL] == l, "back");
        ms(1100); ok(fa_mv_on(), "pop-up under 1.2 s");
        ms(180); ok(!fa_mv_on(), "pop-up gone");
        down(0); ms(60); ok(bk_on == on && bk_cur == cur && !ccs, "let go after K1");
        /* the last detent in the very frame PATCH is let go */
        down(PATCH); ms(60); web_smk_enc(0, 1); ms(30); down(0); web_smk_enc(0, 1); ms(60);
        ok(trk[0].p[P_LEVEL] == l + 2 && smk_master == m && bk_on == on && bk_cur == cur, "turned as it is let go");
        web_smk_enc(0, 1); ms(60); ok(smk_master != m && !fa_mv_pre, "K1 alone after it");
        ms(1300); m = smk_master; k = trk[0].p[P_LEVEL];
        web_smk_enc(0, 3); down(PATCH); ms(60);          /* turned just before PATCH: MASTER's */
        ok(smk_master != m && trk[0].p[P_LEVEL] == (int32_t)k && !fa_mv_pre, "turned before it"); down(0);
        ms(1300);
        /* loaded again: the preset is as it was saved */
        load(n); ok(trk[0].p[P_LEVEL] == l && !ak_own(), "loaded again");
        /* held 0.5 s, then K1: the mode goes back */
        bank(on, cur);
        down(PATCH); ms(700); ok(bk_on == !on, "held switches the mode");
        web_smk_enc(0, 1); ms(40); ok(bk_on == on && bk_cur == cur && trk[0].p[P_LEVEL] == l + 1 && fa_mv_on() && !fa_bp_on(), "K1 undoes it");
        web_smk_enc(0, 1); ms(700); down(0); ms(60); ok(bk_on == on && bk_cur == cur && trk[0].p[P_LEVEL] == l + 2, "and only once");
        /* what PATCH does without K1 */
        load(n); bank(on, cur);
        down(PATCH); ms(100); down(0); ms(60);
        ok(bk_on == on && bk_cur == (!on ? cur : i == 1u ? 1u : i == 2u ? BK_DRUMS : 0u), "a tap");
        bank(on, cur);
        down(PATCH); ms(700); down(0); ms(60); ok(bk_on == !on && bk_cur == cur && trk[0].p[P_LEVEL] == l, "a hold");
        bank(on, cur);
        if (cur < BK_PADS) {                              /* > adds the preset to the bank */
            load(9); k = bk_cnt[0];
            down(PATCH); ms(60); down(PATCH | GT); ms(60); down(0); ms(60);
            ok(bk_cnt[0] == k + 1u && bk_on == on && bk_cur == cur, "PATCH + >");
            bk_del(9);
        } else {                                          /* > is that bank's own level */
            k = i == 2u ? fa_pad_level() : fa_dr_level();
            down(PATCH); ms(60); down(PATCH | (1u << SMK_BTN_LEFT)); ms(60); down(0); ms(60);
            ok((i == 2u ? fa_pad_level() : fa_dr_level()) == k - 1u && bk_on == on && bk_cur == cur, "PATCH + <");
        }
        bank(on, cur);
        l = trk[0].p[P_LEVEL];
        down(PATCH); ms(60); web_smk_pad(1, 100); ms(30); web_smk_pad(1, 0); ms(60); down(0); ms(60);
        ok(bk_cur == 1u && bk_on == on && trk[0].p[P_LEVEL] == l, "PATCH + pad 2");
    }
    /* an open window: nothing (the mode on, or PATCH's press closes it first, as it always did) */
    load(n); l = trk[0].p[P_LEVEL];
    for (i = 0; i < 5u; i++) {
        bank(1, 0);
        fa_gl = i == 0u; fa_ar = i == 1u; fa_sq = i == 2u; fa_sc = i == 3u;
        if (i == 4u) fa_sv_open();
        ms(60); m = smk_master;
        down(PATCH); ms(60); web_smk_enc(0, 4); ms(60);
        ok(trk[0].p[P_LEVEL] == l && smk_master == m && !fa_mv_on(), "under a window");
        down(0); ms(60);
        ok(trk[0].p[P_LEVEL] == l && smk_master == m, "after a window");
    }
    /* saved, it stays */
    bank(0, 0); load(2);
    down(PATCH); ms(60); web_smk_enc(0, -9); ms(40); down(0); ms(1300);
    l = trk[0].p[P_LEVEL];
    ok(fa_save_slot(2, "LEVEL") == 0, "save"); load(3); load(2);
    ok(trk[0].p[P_LEVEL] == l, "kept once saved");
    printf("patch_k1_test: %s\n", bad ? "FAILED" : "ok");
    return bad != 0;
}
