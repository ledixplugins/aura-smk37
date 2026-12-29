/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * FMini-1: the whole user interface of the FMINI-only firmware (FELUCCA_FMINI_ONLY=1). Felucca's menu, layers, sequencer
 * pages and the rest of its screens are not reachable: main.c calls fa_input / fa_leds / fa_draw instead of
 * ui_input / ui_leds / ui_draw, and fa_splash instead of draw_splash. The sound engine, the FX, MIDI, USB and the
 * storage are Felucca's.
 *
 * The screen is the approved panel (a 240 x 240 version of the 320 x 240 prototype): wood sides, the tabs
 * CTRL OSC MIX FILT F.ENV A.ENV FX, four fluted knobs with a silver cap and a 0..10 scale, the sliding-box switches
 * (CTRL red, MIX blue, FX orange), the waveform boxes, the filter and contour graphs, the patch number and name
 * bottom left and "n/7" small bottom right.
 *
 * Controls: KNOB 1..4 the page's four knobs. SELECT moves a highlight over every control of every page (the knobs, the
 * switches, the waveforms; past the last control of a page it goes on to the next); ALGORITHM changes the highlighted
 * control (a switch: right = on, left = off). PRESETS: the factory patch F1..F8. Buttons: FX, ENV (F.ENV, again
 * A.ENV), LFO (CTRL), EDIT (FILT), SCL (OSC, again MIX) open a page, HOME the first one (FILT), GLO the global pop-up;
 * OCT- / OCT+ the keys' octave. The keys, MIDI
 * and the MASTER pot play and sound as in Felucca. Track 1 is the instrument; the other tracks are muted.
 * Included by felucca.c before main.c. */
#if FELUCCA_FMINI_ONLY
#define FA_RGB(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))
/* AURA Keys' colours (3.0.0, the owner's): near black, aluminium, warm white and one colour, orange */
#define AK_BG FA_RGB(8, 8, 8)                            /* the screen */
#define AK_PAN FA_RGB(24, 24, 24)                        /* a value's plate, an empty cell */
#define AK_CARD FA_RGB(32, 32, 32)                       /* a small pop-up over the page, and its edge */
#define AK_EDGE FA_RGB(80, 80, 80)
#define AK_LINE FA_RGB(48, 48, 48)                       /* a rule, the window's edge */
#define AK_SOCK FA_RGB(32, 32, 32)                       /* round a lamp */
#define AK_DIM FA_RGB(88, 84, 80)                        /* a mark or a lamp that is not lit */
#define AK_ALU FA_RGB(216, 216, 216)                     /* aluminium: what is chosen */
#define AK_WH FA_RGB(240, 236, 224)                      /* warm white: values, names */
#define AK_MU FA_RGB(168, 164, 152)                      /* secondary text: light enough for a stage */
#define AK_ORG FA_RGB(248, 104, 24)                      /* the pointer, a lamp, a warning */
#define AK_HOT FA_RGB(248, 160, 88)                      /* a lit lamp's middle */
#define AK_FILL FA_RGB(64, 28, 8)                        /* under a curve */
#define AK_INK FA_RGB(16, 16, 16)                        /* text on aluminium */
#define AK_ORG_INK FA_RGB(192, 64, 8)                    /* orange text on aluminium */
#define FA_OR AK_ORG                                     /* (the names the code below had) */
#define FA_WH AK_WH
#define FA_CR AK_WH
#define FA_MU AK_MU
#define FA_RED AK_ORG
#define FA_BGF AK_BG
#define FA_POP AK_BG
#define FA_NPAGE 7u

#include "fmini_banks.c"                              /* AURA Keys banks of presets (also included by editor_fmini.c: it has a guard) */
static uint8_t fa_page;                                  /* 0..6 */
#if BOARD_SMK37                                          /* the knobs by their SMK-37 names: K2 PRESETS, K3 SELECT, K4 ALGORITHM, the
                                                          * page's four K5..K8; its SCL button SCALE */
#define FA_K14 "K2-K5"
#define FA_K13 "K2-K4"
#define FA_SCL "SCALE"
#define FA_SEL "K6"
#define FA_ALG "K7"
#define FA_PRS "K8"
#define FA_GLO "GLOBE"                                    /* the buttons by their SMK-37 names in the hints */
#define FA_EDT "PARA"
#define FA_SAV "BT"
#else
#define FA_K14 "K1-K4"
#define FA_K13 "K1-K3"
#define FA_SCL "SCL"
#define FA_SEL "SELECT"
#define FA_ALG "ALGO"
#define FA_PRS "PRESETS"
#define FA_GLO "GLO"
#define FA_EDT "EDIT"
#define FA_SAV "SAVE"
#endif
static uint8_t fa_env_last;                              /* ENV: the page it opened last (F.ENV or A.ENV) */
static uint32_t fa_sig_prev = 0xFFFFFFFFu;


/* ---------------------------------------------------------- colours --- */
static uint16_t fa_mix(uint16_t a, uint16_t b, uint32_t t)   /* a + (b - a) * t / 256 per channel */
{
    uint32_t r = ((a >> 11) * (256u - t) + (b >> 11) * t) >> 8, g = (((a >> 5) & 63u) * (256u - t) + ((b >> 5) & 63u) * t) >> 8,
             bl = ((a & 31u) * (256u - t) + (b & 31u) * t) >> 8;
    return (uint16_t)(r << 11 | g << 5 | bl);
}
/* ------------------------------------------------------------- text --- */
static int32_t fa_cap_y(const aafont_t *f) { return f == &AF_O ? AF_O_CAP_Y : f == &AF_P ? AF_P_CAP_Y : f == &AF_Q ? AF_Q_CAP_Y : f == &AF_V ? AF_V_CAP_Y : f == &AF_Z ? AF_Z_CAP_Y : f == &AF_L ? AF_L_CAP_Y : f == &AF_N ? AF_N_CAP_Y : f == &AF_X ? AF_X_CAP_Y : f == &AF_S ? AF_S_CAP_Y : AF_M_CAP_Y; }
static int32_t fa_cap_h(const aafont_t *f) { return f == &AF_O ? AF_O_CAP_H : f == &AF_P ? AF_P_CAP_H : f == &AF_Q ? AF_Q_CAP_H : f == &AF_V ? AF_V_CAP_H : f == &AF_Z ? AF_Z_CAP_H : f == &AF_L ? AF_L_CAP_H : f == &AF_N ? AF_N_CAP_H : f == &AF_X ? AF_X_CAP_H : f == &AF_S ? AF_S_CAP_H : AF_M_CAP_H; }
#ifdef FMINI_DIAG
static void fa_pc_text(int32_t cx, int32_t ytop, const aafont_t *f, const char *s, uint16_t fg, uint16_t bg)
{
    cv_text_on(cx - text_w(f, s) / 2, ytop - fa_cap_y(f), f, s, fg, bg);
}
#endif

static const int16_t FA_WAVE[7][26] = {                 /* TRI SHARK SAW SQR PULSE W PULSE N SIN: x 0..100, y -100..100 */
    {0, 0, 25, 100, 75, -100, 100, 0, -1, -1, -1, -1},
    {0, -100, 40, 100, 60, -20, 100, -100, -1, -1, -1, -1},
    {0, 0, 50, 100, 50, -100, 100, 0, -1, -1, -1, -1},
    {0, -100, 0, 100, 50, 100, 50, -100, 100, -100, -1, -1},
    {0, -100, 0, 100, 33, 100, 33, -100, 100, -100, -1, -1},
    {0, -100, 0, 100, 12, 100, 12, -100, 100, -100, -1, -1},
    {0, 0, 8, 50, 17, 87, 25, 100, 33, 87, 42, 50, 50, 0, 58, -50, 67, -87, 75, -100, 83, -87, 92, -50, 100, 0}};  /* SIN: one period, 13 points */
static const uint8_t FA_WAVE_N[7] = {4, 4, 4, 5, 5, 5, 13};

/* ------------------------------------------------------------ scene --- */
static void fa_num(char *s, int32_t ratio)               /* 0..1000 -> "0.0" .. "10.0" */
{
    ratio = clamp(ratio, 0, 1000);
    fmt_int(s, ratio / 100);
    s += str_len(s);
    *s++ = '.';
    *s++ = (char)('0' + ratio % 100 / 10);
    *s = 0;
}

/* a knob's number. AURA Keys (the owner's): a control that holds 0..127 shows that value itself, one more a detent or a
 * fader step, from 0 to 127 (the cutoff and the emphasis too); the others keep what they showed (TUNE's 0.0 .. 10.0, DET's
 * semitones) */
static int fa_is_raw(const fmgf_t *f)
{
    const param_desc_t *d;
    switch (f->kind) {
    case FK_VOL:
    case FK_WHEEL:
        return 1;
    case FK_FREL:
        d = track_desc(TSEL, P_E4);
        return d->fmt != F_ENUM && d->max - d->min == 127;
    case FK_BYTE:
    case FK_GLIDE:
        return f->a != FG_TUNE && f->a != FG_F2 && f->a != FG_F3;
    case FK_PAR:
        d = track_desc(TSEL, f->a);
        return d->fmt != F_ENUM && d->min == 0 && d->max == 127;
    case FK_GLB:
        d = &GP[f->a];
        return d->fmt == F_PCT && d->min == 0 && d->max == 127;
    default:
        return 0;
    }
}
static void fa_val(char *s, int32_t ratio, const fmgf_t *f)
{
    if (f->kind == FK_BYTE && (f->a == FG_F2 || f->a == FG_F3))    /* DET 2 / 3: the signed semitones (fmg_card_at) */
        return;
    if (ratio >= 0 && fa_is_raw(f)) {
        fmt_int(s, (ratio * 127 + 999) / 1000);               /* (the ratio is v * 1000 / 127, rounded down: this gives v back) */
        return;
    }
    if (f->kind == FK_PAR && (f->a == P_E0 || f->a == P_E1))
        return;
    fa_num(s, ratio);
}

/* ------------------------------------------------------------ pages --- */
#include "aura_screen.c"                                 /* the parts of the screens, and the seven pages */

/* an effect's four knobs (the FX button), each with the name of what it sets */
static void fa_fx_dialog(void) { ak_page(7u + fmg_fx, fmg_cur[7u + fmg_fx] & 3u); }

/* ------------------------------------------------------- presets --- */
static uint8_t fa_base;                                   /* the factory patch last loaded (0..199): the one PRESETS goes on from, edited or not (an edit makes SLOT OWN) */
/* 1.14.1: no user bank. The 200 slots are the presets, all of them the same way (000..199, all factory patches, then
 * whatever was saved): PRESETS walks them, SAVE writes one (fmini_bank.c) */
static int fa_on_user(void) { return 0; }                 /* (kept for the callers: a track is never on a user preset now) */
/* the slot number on the screen: three digits, 000..199 */
static void fa_slot_num(char *l, uint32_t k)
{
    l[0] = (char)('0' + (k / 100u) % 10u);
    l[1] = (char)('0' + (k / 10u) % 10u);
    l[2] = (char)('0' + k % 10u);
    l[3] = 0;
}

/* SAVE: a small dialog. PRESETS picks the slot U01..U32, SELECT moves along the name and ALGORITHM changes the letter,
 * SAVE writes it, any page button cancels */
static uint8_t fa_sv;                                     /* 1: the dialog is open */
static uint8_t fa_sv_conf, fa_sv_yes;                     /* 1: the OVERWRITE question is up; yes: ALGORITHM put it on YES (NO by default) */
static uint8_t fa_sv_slot, fa_sv_pos;
static char fa_sv_name[13];
static uint32_t fa_msg_until;                             /* "SAVED U05" shown until fm1_ms passes this */
static char fa_msg[16];
static const char FA_CH[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";

static uint32_t fa_sv_n(void)                             /* AURA Keys: the SAVE dialog's slots, the presets and one NEW */
{
    uint32_t n = fb_count();
    return n < FMINI_NSLOT ? n + 1u : n;
}
static uint32_t fa_cur_slot(void)                         /* the slot the track plays (OWN: the patch it came from) */
{
    const track_t *t = TSEL;
    return t->p[P_E7] >= 0 && t->p[P_E7] < (int32_t)FMINI_NSLOT ? (uint32_t)t->p[P_E7] : fa_base % FMINI_NSLOT;
}
static void fa_sv_fill(void)                              /* the playing slot's name, when the dialog opens (another slot
                                                           * picked keeps it: 2.5.1) */
{
    str_cpy(fa_sv_name, ENGINES[ENGI_FMINI]->presets[fa_sv_slot].name, 13);
}
static void fa_sv_open(void)
{
    fa_sv = 1;
    fa_sv_conf = 0;
    fa_sv_pos = 0;
    fa_sv_slot = (uint8_t)fa_cur_slot();                  /* the slot being played: SAVE overwrites it */
    fa_sv_fill();
}
static void fa_say(const char *a, uint32_t k)
{
    char l[4];
    fa_slot_num(l, k);
    str_cpy(fa_msg, a, 9);
    str_cpy(fa_msg + str_len(fa_msg), l, 4);
    fa_msg_until = fm1_ms + 1500u;
}
static uint8_t fa_last_user;
static int fa_save_slot(uint32_t k, const char *name);    /* (below: the track's sound into slot k) */
static void fa_sv_do(void)
{
    uint32_t k = fa_sv_slot, n = str_len(fa_sv_name);
    int rc;
    fa_sv_conf = 0;
    while (n && fa_sv_name[n - 1u] == ' ')                /* no trailing blanks */
        fa_sv_name[--n] = 0;
    rc = fa_save_slot(k, fa_sv_name);
    fa_sv = 0;
    if (rc == 0) {
        TSEL->p[P_E7] = (int16_t)k;                       /* the track now plays the slot it saved */
        fa_base = (uint8_t)k;
        fa_say("SAVED ", k);
    } else
        str_cpy(fa_msg, "SAVE ERROR", 16), fa_msg_until = fm1_ms + 1500u;
    ui.force = 1;
}
static void fa_sv_press(void)                             /* SAVE in the dialog: the question, then YES writes / NO goes back */
{
    if (!fa_sv_conf && fa_sv_slot >= fb_count()) {      /* AURA Keys: a NEW slot loses nothing, no question */
        fa_sv_do();
        return;
    }
    if (!fa_sv_conf) {
        fa_sv_conf = 1;
        fa_sv_yes = 0;
        ui.force = 1;
        return;
    }
    if (fa_sv_yes)
        fa_sv_do();
    else {
        fa_sv_conf = 0;
        ui.force = 1;
    }
}
static int fa_msg_on(void) { return fa_msg_until && (int32_t)(fm1_ms - fa_msg_until) < 0; }

static void fa_dialog(void)
{
    uint32_t k = fa_sv_slot, i;
    int fresh = k >= fb_count();                          /* past the list: NEW, nothing is lost */
    const char *tg = fresh ? "NEW" : "OVERWRITE";
    char l[4];
    int32_t x;
    fa_slot_num(l, k);
    ak_title("Save Preset", 216);
    ak_text(11, 50, &AF_Z, l, AK_WH, AK_BG);
    x = 11 + text_w(&AF_Z, l) + 12;
    cv_rrect(x, 52, text_w(&AF_M, tg) + 20, 24, -8, fresh ? AK_ORG : AK_PAN, AK_BG);
    ak_text(x + 10, 58, &AF_M, tg, fresh ? AK_WH : AK_ORG, fresh ? AK_ORG : AK_PAN);
    for (i = 0; i < 12u; i++) {                           /* the name, twelve places; the one in hand on aluminium */
        char c[2] = {fa_sv_name[i] ? fa_sv_name[i] : ' ', 0};
        int hot = i == fa_sv_pos;
        x = 12 + (int32_t)i * 18;
        if (hot)
            ak_alu(x - 1, 101, 19, 31, 5);
        if (c[0] != ' ')
            ak_ctext(x + 8, 109, &AF_Q, c, hot ? AK_INK : AK_WH, hot ? AK_ALU : AK_BG);
        cv_rect(x + 1, 137, 15, hot ? 3 : 1, hot ? AK_ORG : AK_LINE);
    }
    ak_text(12, 160, &AF_S, FA_SEL " POSITION    " FA_ALG " LETTER", AK_MU, AK_BG);
    ak_text(12, 178, &AF_S, FA_PRS " SLOT    ANY PAGE CANCELS", AK_MU, AK_BG);
    ak_alu(136, 200, 96, 30, 8);
    ak_ctext(184, 209, &AF_M, fresh ? FA_SAV "  SAVE" : FA_SAV "  NEXT", AK_INK, AK_ALU);
}

/* a question: what would happen, to what, NO | YES (the choice in aluminium) */
static void fa_ask(const char *top, const char *what, const aafont_t *f, int yes, const char *hint)
{
    static const char *const BL[2] = {"NO", "YES"};
    uint32_t i;
    ak_sign(120, 34, 15, 0);
    ak_ctext(120, 66, text_w(&AF_L, top) > 228 ? &AF_N : &AF_L, top, AK_WH, AK_BG);
    ak_ctext(120, f == &AF_L ? 100 : 104, f, what, AK_MU, AK_BG);
    for (i = 0; i < 2u; i++) {
        int32_t x = i ? 124 : 16;
        int hot = (i == 1u) == (yes != 0);
        if (hot)
            ak_alu(x, 142, 100, 46, 8);
        else
            cv_rrect(x, 142, 100, 46, -8, AK_PAN, AK_BG);
        ak_ctext(x + 50, 155, &AF_L, BL[i], hot ? AK_INK : AK_WH, hot ? AK_ALU : AK_PAN);
    }
    ak_ctext(120, 209, &AF_S, hint, AK_MU, AK_BG);
}
/* SAVE again: the question. NO is the default; ALGORITHM turns it to YES, SAVE on YES writes the slot, SAVE on NO
 * goes back to the name */
static void fa_confirm_dialog(void)
{
    char l[4], nm[24];
    const aafont_t *f = &AF_L;
    /* the preset that would be lost: the slot's number and its name as it is now, as large as OVERWRITE? (2.5.1, the
     * owner's); a name too wide for the line drops the number, then takes the next size */
    fa_slot_num(l, fa_sv_slot);
    str_cpy(nm, l, 24);
    str_cpy(nm + str_len(nm), " ", 24 - str_len(nm));
    str_cpy(nm + str_len(nm), ENGINES[ENGI_FMINI]->presets[fa_sv_slot].name, 24 - str_len(nm));
    if (text_w(f, nm) > 216)
        str_cpy(nm, ENGINES[ENGI_FMINI]->presets[fa_sv_slot].name, 24);
    if (text_w(f, nm) > 216)
        f = &AF_N;
    fa_ask("OVERWRITE?", nm, f, fa_sv_yes, FA_ALG ": YES / NO   " FA_SAV ": OK");
}

/* RESTORE: the editor asks to write all the presets. NO is the default; ALGORITHM turns it to YES, SAVE on YES accepts
 * (then the progress), SAVE on NO or a page button refuses */
static void fa_restore_dialog(void)
{
    /* what it is about: a backup (all 200 presets), one preset's reset, or every factory preset's */
    char q[24] = "ALL PRESETS";                       /* (AURA Keys: the 200 slots, empty ones too) */
    const char *top = fb_rs_k == FB_RS_ALL ? "RESET ALL" : fb_rs_k == FB_NSLOT ? "OVERWRITE" : "RESET";
    if (fb_rs_k < FB_NSLOT) {
        str_cpy(q, "PRESET ", 24);
        fa_slot_num(q + 7, fb_rs_k);
    } else if (fb_rs_k == FB_RS_ALL)
        str_cpy(q, "28 FACTORY", 24);                   /* AURA Keys: 000..027 */
    if (fb_rs == FB_RS_OK) {                              /* accepted: the device is writing (a backup) or has reset */
        ak_ctext(120, 74, &AF_L, fb_rs_k == FB_NSLOT ? "RESTORING" : "RESETTING", AK_WH, AK_BG);
        ak_ctext(120, 112, &AF_M, q, AK_WH, AK_BG);
        ak_ctext(120, 160, &AF_S, "DO NOT TURN OFF", AK_MU, AK_BG);
        return;
    }
    str_cpy(q + str_len(q), "?", 2);
    fa_ask(top, q, &AF_M, fb_rs_yes, FA_ALG ": YES / NO   " FA_SAV ": OK");
}

/* AURA KEYS: the tempo goes one BPM per click of ALGORITHM (the original's slowest turn was two, so 171 could not be
 * reached from 170). A faster turn keeps the original's acceleration. Only the tempo's step: nothing of the sound */
static int32_t fa_bpm_step(int32_t s)
{
    int32_t a = fmg_acc(EN_ALGO, s, 200), m = a < 0 ? -a : a, n = s < 0 ? -s : s;
    return m <= 2 * n ? s : a;
}
/* ARP: a pop-up like SAVE's. KNOB 1..4 are MODE, RATE, OCT, GATE; SELECT picks a line (the fifth is the tempo) and
 * ALGORITHM changes it; ARP again, HOME or a page button closes it. The arpeggio goes on after closing */
static uint8_t fa_ar;                                     /* 1: the pop-up is open */
static uint8_t fa_ar_row;                                 /* 0 MODE, 1 RATE, 2 OCT, 3 GATE, 4 HOLD, 5 BPM */
#define FA_AR_N 6u
static const uint8_t FA_AR_ID[5] = {P_AMODE, P_ARATE, P_AOCT, P_AGATE, P_AHOLD};
static const char *const FA_AR_LB[FA_AR_N] = {"MODE", "RATE", "OCTAVES", "GATE", "HOLD", "TEMPO"};

static void fa_ar_turn(uint32_t row, int32_t s)
{
    track_t *t = TSEL;
    if (row < 5u) {
        const param_desc_t *d = track_desc(t, FA_AR_ID[row]);
        int16_t *vp = &t->p[FA_AR_ID[row]];
        *vp = (int16_t)param_turn(d, *vp, s);
        motion_capture(t, FA_AR_ID[row], *vp);
        ml_knob(t, FA_AR_ID[row]);
    } else {
        song.g[G_BPM] = (int16_t)clamp(song.g[G_BPM] + fa_bpm_step(s), GP[G_BPM].min, GP[G_BPM].max);
        fmg_tempo_sync();
    }
}
static void fa_ar_dialog(void)
{
    const track_t *t = TSEL;
    uint32_t i;
    ak_title("Arpeggiator", 216);
    for (i = 0; i < FA_AR_N; i++) {
        char val[16];
        const char *un;
        if (i < 5u)
            param_format(track_desc(t, FA_AR_ID[i]), t->p[FA_AR_ID[i]], val, &un);
        else
            fmt_int(val, song.g[G_BPM]);
        ak_row(40 + (int32_t)i * 30, 28, 228, FA_AR_LB[i], val, i == fa_ar_row);
    }
    ak_hint(227, FA_SEL "  " FA_ALG "  " FA_K14 "  ARP=CLOSE");
}

/* the ARP button: a tap turns it on / off (on another screen, while it is on, a tap only opens the pop-up); held HOLD on / off.
 * The pop-up stays open until it is closed: no timeout */
static uint8_t fa_arp_down, fa_arp_done, fa_ar_last = 1;
/* SEQ held (as ARP's HOLD): the sequencer's settings pop-up, MODE RATE GATE TEMPO (the TEMPO row: TAP TEMPO). A tap on
 * the SEQ button is the sequence pop-up as before (the grid); the hold is decided on release (fa_seq_done: it was one) */
static uint8_t fa_sc;                                     /* 1: the settings pop-up is open */
static uint8_t fa_sc_row;                                 /* 0 MODE, 1 RATE, 2 GATE, 3 TEMPO */
#define FA_SC_N 4u
static const uint8_t FA_SC_ID[3] = {P_SMODE, P_SDIV, P_SGATE};
static const char *const FA_SC_LB[FA_SC_N] = {"MODE", "RATE", "GATE", "TEMPO"};
static uint8_t fa_seq_down, fa_seq_done;
static uint32_t fa_seq_t0;
static uint32_t fa_arp_t0;

/* ----------------------------------------------------------- SEQ --- */
/* SEQ: a pop-up with the 64 slots of a sequence of up to 64 notes. REC (it lights) records the notes you play into the
 * next slots (a take of 64 ends by itself; REC again ends it); while it records, SELECT right leaves a rest and SELECT left
 * goes back one slot and empties it (fa_seq_rest). PLAY / STOP plays the loop at the TEMPO (ALGORITHM changes it); the
 * slot playing is lit, and so are the keys of the notes that sound. The steps are the track's own */
static uint8_t fa_sq;                                     /* 1: the pop-up is open */
static uint8_t fa_sq_rec;                                 /* REC armed */
static uint8_t fa_sq_cur;                                 /* the slot the next note goes into */
static uint8_t fa_sq_fresh;                               /* armed, nothing played yet: the old take is still there */
static uint32_t fa_sq_blink(void) { return fa_sq_rec ? (fm1_ms >> 8) & 1u : 0u; }
static uint32_t fa_sq_title_until;                        /* SEQ opened: the word SEQUENCER shows over the grid for 0.5 s */
static int fa_sq_title_on(void) { return fa_sq_title_until && (int32_t)(fm1_ms - fa_sq_title_until) < 0; }
static uint8_t fa_rec_down, fa_rec_done;                  /* REC held: the tap is due on release; HOLD REC TO CLEAR done */
static uint32_t fa_rec_t0;

#if BOARD_SMK37
static uint8_t fa_sq_dfresh AURA_OWN;                     /* the same for the sequence's drums (aura_drums.c) */
static uint8_t fa_sq_last AURA_OWN;                       /* what went in last: 1 a drum, 2 a note; */
static uint32_t fa_sq_t AURA_OWN;                         /* and when: a note and a drum struck together share a slot */
#define FA_SQ_JOIN 120u
static int fa_sq_notes(void)
{
    uint32_t i;
    for (i = 0; i < NSTEP; i++)
        if (trk[0].step[i].n)
            return 1;
    return 0;
}
/* the take's length: the slots gone by; drums put over a sequence of notes never make it shorter */
static void fa_sq_len(track_t *t)
{
    int16_t n = fa_sq_cur ? fa_sq_cur : 1;
    if (!(fa_sq_fresh && fa_sq_notes()) || n > t->p[P_SLEN])
        t->p[P_SLEN] = n;
}
/* a pad struck with REC armed and the sequence stopped (the audio interrupt): into the next slot, as a note. The first one of a
 * take empties the old drums; the notes stay (until a key is played) */
static void fa_seq_drum(uint32_t piece)
{
    if (!fa_sq_rec)
        return;
    if (fa_sq_dfresh) {
        memset(drums_pat, 0, sizeof drums_pat);
        fa_sq_dfresh = 0;
    }
    if (!(fa_sq_cur && fa_sq_last && (uint32_t)(fm1_ms - fa_sq_t) < FA_SQ_JOIN)) {
        if (fa_sq_cur >= NSTEP) {                         /* 64 slots: the take is done */
            fa_sq_rec = 0;
            return;
        }
        drums_pat[fa_sq_cur++] = 0;
        fa_sq_t = fm1_ms;
        fa_sq_last = 1;
    }
    drums_pat[fa_sq_cur - 1u] |= (uint16_t)(1u << piece);
    drums_new = 1;
    fa_sq_len(&trk[0]);
}
#endif

/* HOLD REC TO CLEAR: the 64 steps go empty; the REC lamp keeps its state */
static void fa_seq_clear(void)
{
    uint32_t i;
#if BOARD_SMK37
    memset(drums_pat, 0, sizeof drums_pat);               /* the drums too; in the DRUM KIT bank only they go */
    drums_new = 1;
    fa_sq_dfresh = 1;
    if (!bk_drums())
#endif
    for (i = 0; i < NSTEP; i++)
        memset(&trk[0].step[i], 0, sizeof trk[0].step[i]);
    fa_sq_cur = 0;
    fa_sq_fresh = 1;
}

/* TAP TEMPO (over the ARP or SEQ pop-up): the BPM in big type, EDIT taps it (the EDIT lamp blinks at the tempo);
 * ALGORITHM turns the tempo; SELECT, a knob or any other button closes it (and that press does nothing else) */
static uint8_t fa_tp;                                     /* 1: the TAP TEMPO pop-up is open */
#define FA_TP_N 5u                                        /* the taps averaged: the last five (four beats) */
static uint32_t fa_tp_ts[FA_TP_N];                        /* the times of the taps of this measurement, the last one last */
static uint32_t fa_tp_n;                                  /* their number (0 at the start: the first tap sets no tempo) */
static void fa_tp_begin(void)
{
    fa_tp = 1;
    fa_tp_n = 0;
}
static void fa_tp_turn(int32_t s)
{
    song.g[G_BPM] = (int16_t)clamp(song.g[G_BPM] + fa_bpm_step(s), GP[G_BPM].min, GP[G_BPM].max);
    fmg_tempo_sync();
}
/* the tempo is the mean beat of the taps of this measurement: from the first two taps on, the span of the last five
 * (or fewer) over its beats, so one early or late tap moves it little. A tap less than 250 ms after the last is a
 * bounce (no tap); one more than 1500 ms after it starts a new measurement (40..240 BPM is what counts) */
static void fa_tp_tap(void)
{
    uint32_t now = fm1_ms, span, beats, k;
    if (fa_tp_n) {
        uint32_t dt = now - fa_tp_ts[fa_tp_n - 1u];
        if (dt < 250u)
            return;
        if (dt > 1500u)
            fa_tp_n = 0;
    }
    if (fa_tp_n == FA_TP_N) {                             /* full: the oldest tap goes */
        for (k = 1; k < FA_TP_N; k++)
            fa_tp_ts[k - 1u] = fa_tp_ts[k];
        fa_tp_n--;
    }
    fa_tp_ts[fa_tp_n++] = now;
    if (fa_tp_n < 2u)
        return;
    span = now - fa_tp_ts[0];
    beats = fa_tp_n - 1u;                                 /* the intervals: each one a beat */
    song.g[G_BPM] = (int16_t)clamp((int32_t)((60000u * beats + span / 2u) / span), GP[G_BPM].min, GP[G_BPM].max);
    fmg_tempo_sync();
}
static void fa_tp_draw(void)
{
    char b[8];
    uint32_t k;
    ak_card(18, 44, 204, 152);
    ak_ctext(120, 54, &AF_P, "TAP TEMPO", AK_MU, AK_CARD);
    fmt_int(b, song.g[G_BPM]);
    ak_ctext(120, 76, &AF_Z, b, AK_WH, AK_CARD);
    ak_ctext(120, 110, &AF_P, "BPM", AK_ORG, AK_CARD);
    for (k = 0; k < 4u; k++)                              /* one lamp per tap, up to four */
        cv_rrect(76 + (int32_t)k * 24, 134, 14, 14, -7, k < fa_tp_n ? AK_ORG : AK_BG, AK_CARD);
    ak_ctext(120, 158, &AF_S, "TAP " FA_EDT, AK_WH, AK_CARD);
    ak_ctext(120, 177, &AF_X, FA_ALG "=FINE TUNE", AK_MU, AK_CARD);
}
/* EDIT held 0.5 s, on any screen: TAP TEMPO over it, with nothing under it changed. EDIT taps, ALGORITHM turns the tempo, and it
 * closes 3 s after the last of them. Every other button closes it and does its own work (tap, then PLAY); the keys, the pads
 * and the other knobs go on as if it were not there. So that the hold changes no screen, EDIT's own tap comes on release */
#define FA_TF_HOLD 500u
#define FA_TF_STAY 3000u
static uint8_t fa_tf AURA_OWN;                            /* 1: it is open */
static uint8_t fa_ed_down AURA_OWN;                       /* EDIT is down and has done nothing yet */
static uint32_t fa_tf_t AURA_OWN;                         /* EDIT's press; open: the last thing done on it */
static uint32_t fa_tf_poll(uint32_t pressed)              /* the buttons pressed in, the ones left for the screen out */
{
    uint32_t e = 1u << panel.btn[B_EDIT], down = fm1_in.buttons & e;
    int32_t s;
    if (fa_tf) {
        if (pressed & e)
            fa_tp_tap();
        if ((s = panel_enc(EN_ALGO)) != 0)
            fa_tp_turn(s);
        if ((pressed & e) || down || s)
            fa_tf_t = fm1_ms;
        pressed &= ~e;
        if (pressed || (uint32_t)(fm1_ms - fa_tf_t) >= FA_TF_STAY)
            fa_tf = 0;
        return pressed;
    }
    if (fa_tp)                                            /* (TAP TEMPO of the TEMPO line: its own) */
        return pressed;
    if (pressed == e && down) {
        fa_ed_down = 1;
        fa_tf_t = fm1_ms;
        return 0;
    }
    if (fa_ed_down) {
        if (!down || pressed) {                           /* let go, or another button: the tap */
            fa_ed_down = 0;
            return pressed | e;
        }
        if ((uint32_t)(fm1_ms - fa_tf_t) >= FA_TF_HOLD) {
            fa_ed_down = 0;
            fa_tf = 1;
            fa_tp_n = 0;
            fa_tf_t = fm1_ms;
        }
    }
    return pressed;
}
/* the SEQ settings pop-up: ALGORITHM turns the line SELECT picked; the TEMPO line opens TAP TEMPO (as the ARP's) */
static void fa_sc_turn(uint32_t row, int32_t s)
{
    track_t *t = TSEL;
    if (row < 3u) {
        const param_desc_t *d = track_desc(t, FA_SC_ID[row]);
        int16_t *vp = &t->p[FA_SC_ID[row]];
        *vp = (int16_t)param_turn(d, *vp, s);
        motion_capture(t, FA_SC_ID[row], *vp);
        ml_knob(t, FA_SC_ID[row]);
    } else {
        fa_tp_turn(s);
    }
}
static void fa_sc_dialog(void)
{
    const track_t *t = TSEL;
    uint32_t i;
    ak_title("Sequencer Settings", 216);
    for (i = 0; i < FA_SC_N; i++) {
        char val[16];
        const char *un;
        if (i < 3u)
            param_format(track_desc(t, FA_SC_ID[i]), t->p[FA_SC_ID[i]], val, &un);
        else
            fmt_int(val, song.g[G_BPM]);
        ak_row(44 + (int32_t)i * 40, 34, 228, FA_SC_LB[i], val, i == fa_sc_row);
    }
    ak_hint(227, FA_SEL "  " FA_ALG "  " FA_K13 "  SEQ=CLOSE");
}

static void fa_seq_note(track_t *t, uint32_t note)
{
    step_t *s;
    uint32_t i;
    if (!fa_sq_rec || t != &trk[0] || note > 127u)
        return;
    if (fa_sq_fresh) {                                    /* the first note of a take: the old one goes */
        for (i = 0; i < NSTEP; i++)
            memset(&t->step[i], 0, sizeof t->step[i]);
        fa_sq_fresh = 0;
#if BOARD_SMK37
        if (fa_sq_dfresh)                                 /* (not over the drums this take has begun with) */
#endif
        fa_sq_cur = 0;
    }
#if BOARD_SMK37
    if (fa_sq_cur && fa_sq_last == 1u && !fa_sq_dfresh && (uint32_t)(fm1_ms - fa_sq_t) < FA_SQ_JOIN)
        fa_sq_cur--;                                      /* struck with a drum: its slot */
    fa_sq_last = 2;
    fa_sq_t = fm1_ms;
#endif
    if (fa_sq_cur >= NSTEP)
        return;
    s = &t->step[fa_sq_cur];
    memset(s, 0, sizeof *s);
    s->note[0] = (uint8_t)note;
    s->n = 1;
    s->time = ST_NOTE;
    s->vel = 100;
    fa_sq_cur++;
    t->p[P_SLEN] = fa_sq_cur;
    if (fa_sq_cur >= NSTEP)
        fa_sq_rec = 0;                                    /* 64 notes: the take is done */
}

/* SELECT while REC is armed (1.22.0, the owner's): right, a rest (the slot left empty, the take goes on; it counts in the
 * length, so trailing rests are a pause before the loop comes round); left, back one slot, which goes empty (a note or a
 * rest taken back). A rest also starts a take (the old one goes, as a first note does); back before anything is played
 * does nothing (the old take stays). s detents, either way */
static void fa_seq_rest(int32_t s)
{
    track_t *t = &trk[0];
    if (!fa_sq_rec || !s)
        return;
#if BOARD_SMK37
    fa_sq_last = 0;
    if (bk_drums() && fa_sq_dfresh && s > 0) {            /* DRUM KIT: a take of drums begins with a rest */
        memset(drums_pat, 0, sizeof drums_pat);
        fa_sq_dfresh = 0;
    }
    if (!fa_sq_dfresh) {                                  /* a take with drums in it: the slot's drums, and its note if notes were played */
        for (; s > 0 && fa_sq_rec; s--) {
            drums_pat[fa_sq_cur] = 0;
            if (!fa_sq_fresh)
                memset(&t->step[fa_sq_cur], 0, sizeof t->step[fa_sq_cur]);
            if (++fa_sq_cur >= NSTEP)
                fa_sq_rec = 0;
        }
        for (; s < 0 && fa_sq_cur; s++) {
            drums_pat[--fa_sq_cur] = 0;
            if (!fa_sq_fresh)
                memset(&t->step[fa_sq_cur], 0, sizeof t->step[fa_sq_cur]);
        }
        fa_sq_len(t);
        drums_new = 1;
        return;
    }
#endif
    if (fa_sq_fresh) {
        uint32_t i;
        if (s < 0)
            return;
        for (i = 0; i < NSTEP; i++)
            memset(&t->step[i], 0, sizeof t->step[i]);
        fa_sq_fresh = 0;
        fa_sq_cur = 0;
    }
    for (; s > 0 && fa_sq_rec; s--) {
        memset(&t->step[fa_sq_cur], 0, sizeof t->step[fa_sq_cur]);
        fa_sq_cur++;
        t->p[P_SLEN] = fa_sq_cur;
        if (fa_sq_cur >= NSTEP)
            fa_sq_rec = 0;                                /* 64 slots: the take is done */
    }
    for (; s < 0 && fa_sq_cur; s++) {
        fa_sq_cur--;
        memset(&t->step[fa_sq_cur], 0, sizeof t->step[fa_sq_cur]);
        t->p[P_SLEN] = fa_sq_cur ? fa_sq_cur : 1u;
    }
}

/* the SEQUENCER: the whole screen. 64 lamps, 8 by 8: dark = empty, orange = recorded, dark orange = a rest, white = the step that plays
 * now; while REC is armed the next lamp blinks white; a bar under one: drums on it */
static void fa_seq_dialog(void)
{
    const track_t *t = TSEL;
    uint32_t i, len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), now = song.playing ? t->seq_idx % len : 99u;
    char b[16];
    uint32_t notes = 0;
    ak_title("Sequencer", 130);
    fmt_int(b, song.g[G_BPM]);
    ak_rtext(228, 9, &AF_V, b, AK_WH, AK_BG);
    ak_rtext(222 - text_w(&AF_V, b), 15, &AF_X, "TEMPO", AK_MU, AK_BG);
    for (i = 0; i < len; i++)
        notes |= t->step[i].n;
#if BOARD_SMK37
    for (i = 0; i < len; i++)
        notes |= drums_pat[i];
#endif
    for (i = 0; i < NSTEP; i++) {
        int32_t x = 22 + (int32_t)(i % 8u) * 28, y = 50 + (int32_t)(i / 8u) * 20;
        uint16_t c = AK_SOCK;                             /* empty */
        if (i == now)
            c = AK_WH;
        else if (i < len && t->step[i].n)
            c = AK_ORG;                                   /* recorded */
        else if (fa_sq_rec && i == fa_sq_cur && fa_sq_blink())
            c = AK_WH;                                    /* the next slot of the take */
        else if (i < len && (notes || fa_sq_cur))
            c = AK_FILL;                                  /* a rest of the take (SELECT, 1.22.0) */
        if (c == AK_WH)
            ak_stamp(AK_GLOW, 19, x, y, AK_WH);
        ak_stamp(AK_CELL, 13, x, y, c);
#if BOARD_SMK37
        if (i < len && drums_pat[i])                      /* drums on it */
            cv_rect(x - 5, y + 8, 11, 2, AK_WH);
#endif
    }
    cv_rect(0, 203, 240, 1, AK_LINE);
    str_cpy(b, fa_sq_rec ? "REC" : song.playing ? "PLAY" : "STOP", 5);
    ak_stamp(AK_CELL, 13, 19, 217, AK_SOCK);
    if (fa_sq_rec || song.playing)
        ak_stamp(AK_GLOW, 19, 19, 217, AK_ORG);
    ak_stamp(AK_LAMP, 9, 19, 217, fa_sq_rec || song.playing ? AK_HOT : AK_DIM);
    ak_text(32, 212, &AF_M, b, AK_WH, AK_BG);
    ak_rtext(228, 210, &AF_X, fa_sq_rec ? FA_SEL ": REST / BACK" : bk_drums() ? "HOLD REC TO CLEAR DRUMS" : "HOLD REC TO CLEAR", AK_MU, AK_BG);
    ak_rtext(228, 224, &AF_X, "REC  PLAY  " FA_ALG "=TEMPO  SEQ=CLOSE", AK_MU, AK_BG);
}

/* the keys of the notes that sound (the arpeggio, the sequence, MIDI): lit like the keys held */
static uint32_t fa_sound_keys(void)
{
    const track_t *t = &trk[0];
    uint32_t m = 0, i, k;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].gate)
            for (k = 0; k < 27u; k++)
                if (kb_map(t, k) == t->v[i].note)
                    m |= 1u << k;
    return m;
}

/* ----------------------------------------------------------- GLO --- */
/* GLO opens the global settings pop-up: MIDI IN (USB / MIDI / ALL), CHANNEL (ALL / 1..16), MIDI CC (every
 * knob, switch and wave box of every screen and the ARP's lines, each with its own CC, 0 = none; a CC sent from the
 * controller while the list is open is taken for the highlighted line), PITCH BEND (the range) and ABOUT (the splash
 * with the version).
 * SELECT picks a line, ALGORITHM changes it (or opens MIDI CC / ABOUT); GLO goes back, then closes. The settings are
 * kept in the flash settings record (favorites.factory rows 7 to 9: no engine of this firmware uses them).
 * MIDI CLOCK (OFF by default: the internal clock, or USB / TRS) makes the ARP and the SEQ follow that input's MIDI clock. */
#define FA_NPG 47u                                        /* the controls of the seven screens (FMG_PAGE: 8+8+9+6+4+4+8; CTRL's VOICES has no CC) */
#define FA_NCC (FA_NPG + FA_AR_N)                         /* .. and the ARP pop-up's six lines */
#ifndef FA_VIEW_ROW
#define FA_VIEW_ROW 1u                                    /* 0: a build without SCREEN VIEW, whose menus are 2.6.9's (the comparison of the two) */
#endif
#ifndef FA_TMP_ROW
#define FA_TMP_ROW 1u                                     /* 0: a build without GLOBAL > TEMPO (the comparison with 3.0.0's first build) */
#endif
static uint8_t fa_gl;                                     /* 0 closed, 1 the list, 2 MIDI CC, 3 ABOUT */
#if BOARD_SMK37
#define FA_GL_N (8u + FA_VIEW_ROW + FA_TMP_ROW)                                        /* GLOBAL's rows: the SMK-37 has PEDAL POLARITY (4) before FACTORY RESET */
#define FA_GL_PED 4u
#define FA_GL_VIEW 5u                                     /* SCREEN VIEW: KNOB, WAVE (AURA Keys 3.0.0) */
#define FA_GL_TMP (5u + FA_VIEW_ROW)                      /* TEMPO: PRESET, LOCK */
#define FA_GL_FR (FA_GL_TMP + FA_TMP_ROW)
#define FA_GL_SUP (FA_GL_FR + 1u)
#define FA_GL_ABT (FA_GL_FR + 2u)
#else
#define FA_GL_N (7u + FA_VIEW_ROW + FA_TMP_ROW)
#define FA_GL_VIEW 4u
#define FA_GL_TMP (4u + FA_VIEW_ROW)
#define FA_GL_FR (FA_GL_TMP + FA_TMP_ROW)
#define FA_GL_SUP (FA_GL_FR + 1u)
#define FA_GL_ABT (FA_GL_FR + 2u)
#endif
#define FA_GL_H (FA_TMP_ROW ? 19 : 21)                    /* a line of the list, and where line r starts */
#define FA_GL_Y(r) (37 + FA_GL_H * (int32_t)(r))
static uint8_t fa_gl_row;                                 /* GLOBAL (fa_gl 1): 0 MIDI SETTINGS, 1 TUNING, 2 TRANSPOSE, 3 NOTE PRIORITY,
                                                           * 4 FACTORY RESET (fa_gl 8: its question), 5 SUPPORT, 6 ABOUT;
                                                           * MIDI SETTINGS (fa_gl 4): 0 MIDI IN, 1 CHANNEL, 2 MIDI CC, 3 CLOCK;
                                                           * on the SMK-37 (FA_MS_*): 0 MIDI OUT, 1 MIDI OUT CH, 2 MIDI IN CH, 3 MIDI IN CC,
                                                           * 4 MIDI CLOCK, 5 MIDI IN MONITOR (MIDI IN is always USB: its TRS jack is an OUT) */
static uint16_t fa_tune_hz = 440;                         /* TUNING: the reference A, 410 .. 470 Hz (the global glo_tune_c) */
/* the TUNING in cents from A 440, for 410 .. 470 Hz: round(1200 * log2(hz / 440)) */
static const int16_t FA_TUNE_C[61] = {-122, -118, -114, -110, -105, -101, -97, -93, -89, -85, -81, -76, -72, -68, -64, -60, -56, -52, -48, -44, -40, -36, -32, -28, -24, -20, -16, -12, -8, -4, 0, 4, 8, 12, 16, 20, 23, 27, 31, 35, 39, 43, 47, 50, 54, 58, 62, 66, 69, 73, 77, 81, 84, 88, 92, 96, 99, 103, 107, 111, 114};
static uint8_t fa_clk;                                    /* MIDI CLOCK: 0 OFF (internal), 1 USB, 2 TRS: the global CLK */
static const char *const FA_CLK[3] = {"OFF", "USB", "TRS"};
#if BOARD_SMK37
#define FA_NCLK 2u                                        /* SMK-37: OFF, USB (no MIDI IN on its jack) */
#define FA_MS_N 7u                                        /* MIDI SETTINGS' lines */
#define FA_MS_CC 3u                                       /* MIDI IN CC */
#define FA_MS_CLK 4u
#define FA_MS_MON 5u                                      /* MIDI IN MONITOR */
#define FA_MS_MID 6u                                      /* AURA: MIDI ONLY (track 1's own MUTE: the keys play MIDI OUT alone;
                                                           * OFF again at every power-on, fa_init) */
static const char *const FA_OUT[3] = {"ALL", "USB", "TRS"};   /* MIDI OUT: smk_midi_out.c smk_out_mode */
#else
#define FA_NCLK 3u
#define FA_MS_N 6u
#define FA_MS_CC 2u
#define FA_MS_CLK 3u
#define FA_MS_MON 4u
#define FA_MS_MID 5u                                      /* AURA: MIDI ONLY (as on the SMK-37) */
#endif
static uint8_t fa_cc_i;                                   /* the control highlighted in MIDI CC */
static uint8_t fa_cc[FA_NCC];                             /* its CC, 0 = none */
static uint8_t fa_cfg_dirty;
static const char *const FA_SRC[3] = {"USB", "MIDI", "ALL"};       /* fm_midi_src 0, 1, 3 (2 was Bluetooth: gone) */
static const char *const FA_BEND[4] = {"+/-2", "+/-12", "+2/-12", "+2/-24"};
static const char *const FA_PG_TAG[8] = {"CTRL", "OSC", "MIX", "FILT", "F.ENV", "A.ENV", "FX", "ARP"};
/* the CC each control answers to out of the box: the usual ones where there is one (5 glide time, 7 volume, 71 emphasis,
 * 73 attack, 74 cutoff, 75 decay, 91 / 93 / 94 sends), the free ones in order for the rest */
static const uint8_t FA_CC0[FA_NCC] = {
    20, 5, 21, 22, 23, 24, 25, 26,                        /* CTRL: TUNE GLIDE MOD MIX LFO RATE, MOD OSC MOD FLT GLIDE LFO SQR */
    27, 28, 29, 30, 31, 33, 34, 62,                       /* OSC: ranges, DETUNE 2, waves, DETUNE 3 */
    35, 36, 37, 39, 40, 41, 42, 43, 63,                   /* MIX: levels, NOISE, switches, the noise colour (PINK / WHITE; 63 is free) */
    74, 71, 44, 45, 72, 76,                               /* FILT: CUTOFF EMPHASIS CONTOUR KBD CTRL, LP / HP (72), FILT. MOD (76): free */
    46, 47, 48, 49,                                       /* F.ENV */
    73, 75, 50, 7,                                        /* A.ENV: ATTACK DECAY SUSTAIN LEVEL */
    91, 94, 93, 51, 52, 53, 54, 55,                       /* FX: REVERB DELAY CHORUS DRIVE, switches */
    56, 57, 58, 59, 60, 61,                               /* ARP: MODE RATE OCTAVES GATE HOLD TEMPO */
};
static int fa_cc_valid(uint32_t cc) { return cc == 0u || ml_free_cc(cc); }

/* the FX pop-ups' other globals (the settings still keep their bytes; a factory patch, a saved one and the autosave set them) */
static const uint8_t FA_GID2[8] = {G_RTYPE, G_RDAMP, G_DTIME, G_DFDBK, G_ENGGO, G_CDEPTH, G_INFO, G_MIDI};
static uint8_t *fa_cfg_byte(uint32_t i) { return &favorites.factory[7u + i / 32u][i % 32u]; }
static void fa_cfg_defaults(void)                         /* GLOBAL's settings as they come (also FACTORY RESET) */
{
    fm_midi_src = 3;
    fm_midi_ch = 0;
#if BOARD_SMK37
    fm_midi_src = 0;                                        /* MIDI IN: USB, always; MIDI OUT ALL on channel 1 */
    smk_out_mode = 0;
    smk_out_ch = 0;
#endif
    fm_bend_mode = 0;
    fm_vel_sens = 0;
    fm_bt = 0;
    fa_view = 0;
    tempo_lock = 0;
    fa_clk = 0;
    glo_note_prio = 0;                      /* LAST: the default (2.6.3) */
    sus_rev = 0;                            /* PEDAL POLARITY: NORMAL */
    fa_tune_hz = 440;
    glo_tune_c = 0;
    glo_transpose = 0;
    memcpy(fa_cc, FA_CC0, sizeof fa_cc);
}
static void fa_cfg_load(void)
{
    uint32_t i;
    if (*fa_cfg_byte(0) == 0xA7u && *fa_cfg_byte(1) == 0x52u) {   /* 0x52: the controls' layout with FILT. MOD (0x51: LP / HP; 0x50: MIXER's ninth) */
        uint32_t src = *fa_cfg_byte(2), ch = *fa_cfg_byte(3);
        fm_midi_src = (uint8_t)(src == 0u || src == 1u ? src : 3u);   /* (2 was Bluetooth) */
        fm_midi_ch = (uint8_t)(ch > 16u ? 0u : ch);
        fm_bend_mode = (uint8_t)(*fa_cfg_byte(4u + FA_NCC) & 3u);
        {   uint32_t vb = *fa_cfg_byte(23u + FA_NCC);   /* VELOCITY SENS. as the last sound had it: 0xD0 | v; else OFF */
            fm_vel_sens = (uint8_t)((vb & 0xFEu) == 0xD0u ? vb & 1u : 0u);
        }
        {   uint32_t np = *fa_cfg_byte(20u + FA_NCC);   /* NOTE PRIORITY 0 LAST, 1 LOW, 2 HIGH; erased (0xFF): LAST, the default */
            glo_note_prio = (uint8_t)(np <= 2u ? np : 0u);
        }
        {   uint32_t b = *fa_cfg_byte(17u + FA_NCC);   /* 0xC0 | clock; an erased byte (0xFF) reads OFF */
            fa_clk = (b & 0xFCu) == 0xC0u && (b & 3u) < FA_NCLK ? (uint8_t)(b & 3u) : 0u;
        }
#if BOARD_SMK37
        {   uint32_t mo = *fa_cfg_byte(21u + FA_NCC), oc = *fa_cfg_byte(22u + FA_NCC);   /* 0x80 | MIDI OUT, MIDI OUT CH 0..15;
                                                                                         * anything else (erased): ALL, 1 */
            smk_out_mode = (uint8_t)((mo & 0xFCu) == 0x80u && (mo & 3u) <= 2u ? mo & 3u : 0u);
            smk_out_ch = (uint8_t)(oc <= 15u ? oc : 0u);
        }
        fm_midi_src = 0;                                    /* MIDI IN: USB, always */
#endif
#if BOARD_SMK37
        {   uint32_t pb = *fa_cfg_byte(24u + FA_NCC);   /* PEDAL POLARITY: 0xE0 | 0 NORMAL, 1 REVERSE; erased (0xFF): NORMAL */
            sus_rev = (pb & 0xFEu) == 0xE0u ? (uint8_t)(pb & 1u) : 0u;
        }
#endif
        {   uint32_t tb = *fa_cfg_byte(18u + FA_NCC), tr = *fa_cfg_byte(19u + FA_NCC);   /* TUNING 410 + v Hz, TRANSPOSE v - 12; erased (0xFF): 440, 0 */
            fa_tune_hz = (uint16_t)(tb <= 60u ? 410u + tb : 440u);
            glo_transpose = tr <= 24u ? (int32_t)tr - 12 : 0;
            glo_tune_c = FA_TUNE_C[fa_tune_hz - 410u];
        }
        /* (the FX settings are not read back: each factory patch carries its own, a saved one and the autosave theirs) */
        fm_bt = 0;
        {   uint32_t vb = FA_VIEW_ROW ? *fa_cfg_byte(25u + FA_NCC) : 0xFFu;   /* SCREEN VIEW: 0x90 | 0 KNOB, 1 WAVE; anything else: KNOB */
            fa_view = (vb & 0xFEu) == 0x90u ? (uint8_t)(vb & 1u) : 0u;
        }
        {   uint32_t lb = FA_TMP_ROW ? *fa_cfg_byte(26u + FA_NCC) : 0xFFu;    /* TEMPO: 0xB0 | 0 PRESET, 1 LOCK; anything else: PRESET */
            tempo_lock = (lb & 0xFEu) == 0xB0u ? (uint8_t)(lb & 1u) : 0u;
        }
        for (i = 0; i < FA_NCC; i++) {
            uint32_t c = *fa_cfg_byte(4u + i);
            fa_cc[i] = (uint8_t)(fa_cc_valid(c) ? c : FA_CC0[i]);
        }
    } else
        fa_cfg_defaults();
}
static void fa_cfg_save(void)
{
    uint32_t i;
    if (!fa_cfg_dirty && !fmg_gdirty)
        return;
    fa_cfg_dirty = 0;
    fmg_gdirty = 0;
    *fa_cfg_byte(0) = 0xA7;
    *fa_cfg_byte(1) = 0x52;
    *fa_cfg_byte(2) = fm_midi_src;
    *fa_cfg_byte(3) = fm_midi_ch;
    for (i = 0; i < FA_NCC; i++)
        *fa_cfg_byte(4u + i) = fa_cc[i];
    *fa_cfg_byte(4u + FA_NCC) = fm_bend_mode;
    *fa_cfg_byte(23u + FA_NCC) = (uint8_t)(0xD0u | (fm_vel_sens & 1u));
    *fa_cfg_byte(18u + FA_NCC) = (uint8_t)(fa_tune_hz - 410u);
    *fa_cfg_byte(19u + FA_NCC) = (uint8_t)(glo_transpose + 12);
    *fa_cfg_byte(20u + FA_NCC) = glo_note_prio;
    *fa_cfg_byte(17u + FA_NCC) = (uint8_t)(0xC0u | fa_clk);
#if BOARD_SMK37
    *fa_cfg_byte(21u + FA_NCC) = (uint8_t)(0x80u | smk_out_mode);
    *fa_cfg_byte(22u + FA_NCC) = smk_out_ch;
    *fa_cfg_byte(24u + FA_NCC) = (uint8_t)(0xE0u | sus_rev);
#endif
    if (FA_VIEW_ROW)
        *fa_cfg_byte(25u + FA_NCC) = (uint8_t)(0x90u | fa_view);
    if (FA_TMP_ROW)
        *fa_cfg_byte(26u + FA_NCC) = (uint8_t)(0xB0u | tempo_lock);
    {
        static const uint8_t GID[4] = {G_RSIZE, G_DRREV, G_CRATE, G_DRLVL};
        for (i = 0; i < 4u; i++)
            *fa_cfg_byte(5u + FA_NCC + i) = (uint8_t)song.g[GID[i]];
        for (i = 0; i < 8u; i++)
            *fa_cfg_byte(9u + FA_NCC + i) = (uint8_t)song.g[FA_GID2[i]];
    }
    settings_save();                                      /* (deferred while anything plays) */
}
static void fa_gl_close(void)
{
    fa_gl = 0;
    fa_cfg_save();
}
static void fa_arp_show(void)
{
    fa_sv = 0;
    fa_sq = 0;
    fa_sq_rec = 0;
    fa_gl_close();
    fa_sc = 0;
    fa_ar = 1;
}

/* control n of the list -> its page and place, its tag and name */
static void fa_ctl_loc(uint32_t n, uint32_t *pg, uint32_t *i)
{
    uint32_t p = 0;
    while (p < 7u && n >= fmg_count(p) - (p == 0u)) {   /* (CTRL's VOICES has no CC: the list keeps its numbers) */
        n -= fmg_count(p) - (p == 0u);
        p++;
    }
    *pg = p;
    *i = n;
}
static void fa_ctl_name(uint32_t n, const char **tag, char *name)
{
    uint32_t pg, i;
    const char *lb;
    if (n >= FA_NPG) {
        *tag = FA_PG_TAG[7];
        str_cpy(name, FA_AR_LB[n - FA_NPG], 16);
        return;
    }
    fa_ctl_loc(n, &pg, &i);
    lb = fmg_field(pg, i)->lb;
    *tag = FA_PG_TAG[pg];
    str_cpy(name, lb, 16);
    if (pg == 1u)
        if (i < 3u)
            str_cpy(name + str_len(name), " RANGE", 7);
        else if (i >= 4u && i < 7u)
            str_cpy(name + str_len(name), " WAVE", 7);
    else if (pg == 2u)
        str_cpy(name + str_len(name), i < 4u ? " LEVEL" : " ON", 7);
    else if (pg == 0u && i == 1u)
        str_cpy(name, "GLIDE TIME", 16);
    else if (pg == 0u && i == 6u)
        str_cpy(name, "GLIDE ON", 16);
    else if (pg == 6u && i >= 4u)
        str_cpy(name, i == 4u ? "REVERB DECAY" : i == 5u ? "DELAY TIME" : i == 6u ? "CHORUS RATE" : "DRIVE TONE", 16);
}

/* a CC value v (0..127) for control n */
static void fa_ctl_apply(uint32_t n, uint32_t v)
{
    uint32_t pg, i;
    const fmgf_t *f;
    track_t *t = TSEL;
    if (n >= FA_NPG) {
        n -= FA_NPG;
        if (n < 5u)
            midi_cc_set(t, FA_AR_ID[n], v);
        else
            song.g[G_BPM] = (int16_t)(40 + (int32_t)v * 200 / 127);
            fmg_tempo_sync();
        return;
    }
    fa_ctl_loc(n, &pg, &i);
    if (pg == 6u && i >= 4u) {                            /* the FX page's slots 4..7 kept their CCs: DECAY TIME RATE TONE, now in the pop-ups */
        static const uint8_t POPI[4] = {2, 2, 3, 2};
        pg = 7u + (i - 3u);                               /* (the FX pop-ups are FMG pages 8..11, after PRESET SETTINGS) */
        i = POPI[i - 4u];
    }
    f = fmg_field(pg, i);
    switch (f->kind) {
    case FK_PAR:
        midi_cc_set(t, f->a, v);
        break;
    case FK_NONE:
        break;
    case FK_FREL:                                         /* the filter contour's RELEASE: a CC is its value, from now on explicit */
        t->frel = (uint8_t)(0x80u | (v & 127u));
        break;
    case FK_NAME:
        fmg_write(f->a, v * 6u / 128u);
        break;
    case FK_GLIDE:
        fmg_write(f->a, v);
        {
            uint32_t sw2 = fmg_byte(FG_SW2), want = v ? (sw2 | FT_GLIDE) : (sw2 & ~(uint32_t)FT_GLIDE);
            if (want != sw2)
                fmg_write(FG_SW2, want);
        }
        fmg_glide_sync();
        break;
    case FK_BYTE:
        if (f->a == FG_F2 || f->a == FG_F3)
            fmg_det_cc(f->a, v);
        else
            fmg_write(f->a, v);
        break;
    case FK_GLB: {
        const param_desc_t *d = &GP[f->a];
        int32_t n = d->max - d->min + 1;
        song.g[f->a] = (int16_t)(d->min + (d->fmt == F_ENUM ? (int32_t)v * n / 128 : ((int32_t)v * (n - 1) + 63) / 127));
        fmg_gdirty = 1;
        break;
    }
    default:                                              /* a switch: on from 64 */
        fmg_turn(pg, i, v >= 64u ? 1 : -1, EN_ALGO);
        break;
    }
}
/* the CCs the ISR has noted: applied here (the main loop), or, in the MIDI CC list, taken for the highlighted line */
static void fa_cc_poll(void)
{
    uint32_t w, b, pend[4];
    fm1_irq_off();
    for (w = 0; w < 4u; w++) {
        pend[w] = fm_cc_pend[w];
        fm_cc_pend[w] = 0;
    }
    fm1_irq_on();
    for (w = 0; w < 4u; w++)
        for (b = 0; b < 32u && pend[w] >> b; b++)          /* (b < 32: a shift by 32 is undefined, and on a target that masks the count it
                                                            * never ended for CC 31, 63, 95 and 127: fm_cc_rx was read past its 128 bytes) */
            if ((pend[w] >> b) & 1u) {
                uint32_t cc = w * 32u + b, n, v = fm_cc_rx[cc];
                if (fa_gl == 2u) {                         /* the list: no control moves; MIDI LEARN: the CC is the highlighted line's */
                    if (ml_free_cc(cc)) {
                        for (n = 0; n < FA_NCC; n++)       /* (a CC has one control: the line that had it is OFF) */
                            if (fa_cc[n] == cc)
                                fa_cc[n] = 0;
                        fa_cc[fa_cc_i] = (uint8_t)cc;
                        fa_cfg_dirty = 1;
                    }
                    continue;
                }
                for (n = 0; n < FA_NCC; n++)
                    if (fa_cc[n] == cc) {
                        fmg_force_page = (int8_t)fa_page;
                        fa_ctl_apply(n, v);
                    }
            }
}

/* MIDI CLOCK: the ARP and the SEQ follow the clock of the chosen input (USB or TRS; OFF: the internal clock). It is the
 * global CLK of Felucca (0 INT, 1 USB, 2 TRS): the engine takes Start, Stop and Continue from that input only */
static void fa_clk_apply(void)
{
    song.g[G_CLOCK] = (int16_t)fa_clk;
}
/* MIDI MONITOR (MIDI SETTINGS, row 4): the last messages that arrive, the newest at the bottom; any key or ALGORITHM goes back */
#define MON_SHOW 8u                                   /* the lines on the screen; the monitor keeps 25 (usb.c MON_N) */
static uint32_t fa_mon_off;                           /* the scroll: 0 = the newest at the bottom, n = n messages older */
static uint32_t fa_mon_max(void)
{
    uint32_t t = midi_mon_total();
    return t > MON_SHOW ? t - MON_SHOW : 0u;
}
static void fa_mon_close(void)                         /* back to MIDI SETTINGS, the messages gone */
{
    midi_mon_clear();
    fa_mon_off = 0;
    fa_gl = 4u;
}
static void fa_hex(char *d, uint32_t v)
{
    static const char HX[] = "0123456789ABCDEF";
    d[0] = HX[(v >> 4) & 15u];
    d[1] = HX[v & 15u];
    d[2] = 0;
}
static void fa_mon_line(uint32_t pkt, uint32_t src, char *l, char *r)
{
    uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0xFFu, d2 = (pkt >> 24) & 0xFFu, kind = st & 0xF0u;
    uint32_t nb = st >= 0xF8u ? 0u : (kind == 0xC0u || kind == 0xD0u) ? 1u : 2u, ch = (st & 15u) + 1u;
    char h[4];
    l[0] = src == 2u ? 'T' : 'U';
    l[1] = ' ';
    l[2] = 0;
    fa_hex(h, st);
    str_cpy(l + str_len(l), h, 4);
    if (nb >= 1u) {
        str_cpy(l + str_len(l), " ", 2);
        fa_hex(h, d1);
        str_cpy(l + str_len(l), h, 4);
    }
    if (nb == 2u) {
        str_cpy(l + str_len(l), " ", 2);
        fa_hex(h, d2);
        str_cpy(l + str_len(l), h, 4);
    }
    r[0] = 0;
    if (st >= 0xF8u) {
        str_cpy(r, st == 0xF8u ? "CLOCK" : st == 0xFAu ? "START" : st == 0xFBu ? "CONT" : st == 0xFCu ? "STOP" : "SYSTEM", 24);
        return;
    }
    switch (kind) {
    case 0x80u: case 0x90u:
        str_cpy(r, kind == 0x80u || d2 == 0u ? "NOTE OFF " : "NOTE ON ", 24);
        fmt_int(r + str_len(r), (int32_t)d1);
        if (kind == 0x90u && d2) {
            str_cpy(r + str_len(r), " V", 4);
            fmt_int(r + str_len(r), (int32_t)d2);
        }
        break;
    case 0xA0u:
        str_cpy(r, "POLY ", 8);
        fmt_int(r + str_len(r), (int32_t)d1);
        break;
    case 0xB0u:
        str_cpy(r, "CC ", 8);
        fmt_int(r + str_len(r), (int32_t)d1);
        str_cpy(r + str_len(r), " = ", 6);
        fmt_int(r + str_len(r), (int32_t)d2);
        break;
    case 0xC0u:
        str_cpy(r, "PC ", 8);
        fmt_int(r + str_len(r), (int32_t)d1);
        break;
    case 0xD0u:
        str_cpy(r, "AFTER ", 8);
        fmt_int(r + str_len(r), (int32_t)d1);
        break;
    default:                                          /* 0xE0: the bend, 14 bits */
        str_cpy(r, "BEND ", 8);
        fmt_int(r + str_len(r), (int32_t)(d1 | d2 << 7));
        break;
    }
    str_cpy(r + str_len(r), " C", 4);
    fmt_int(r + str_len(r), (int32_t)ch);
}
uint32_t midi_mon_total(void);
uint32_t midi_mon_get(uint32_t age, uint32_t *src);
uint32_t midi_mon_rx(void);
uint32_t midi_mon_seq(void);
uint32_t midi_mon_trs(void);
void midi_mon_clear(void);
static void fa_mon_clamp(void)
{
    if (fa_mon_off > fa_mon_max())
        fa_mon_off = fa_mon_max();
}
static void fa_mon_dialog(void)
{
    char l[16], r[24];
    uint32_t total = midi_mon_total(), k;
    char hd[32] = "USB ", nb[12];
    ak_title("MIDI Monitor", 136);
    fmt_int(nb, (int32_t)midi_mon_rx());                  /* the diagnosis: USB packets taken (and, on the FM-1, MIDI messages queued) */
    str_cpy(hd + str_len(hd), nb, 12);
#if !BOARD_SMK37
    str_cpy(hd + str_len(hd), "  TRS ", 10);
    fmt_int(nb, (int32_t)midi_mon_trs());
    str_cpy(hd + str_len(hd), nb, 12);
#endif
    ak_rtext(228, 14, &AF_S, hd, AK_MU, AK_BG);
    if (!total)
        ak_ctext(120, 118, &AF_M, "WAITING FOR MIDI", AK_MU, AK_BG);
    fa_mon_clamp();
    for (k = 0; k < MON_SHOW && fa_mon_off + k < total; k++) {   /* row k = the message fa_mon_off + k back; the newest at the bottom */
        uint32_t src, age = fa_mon_off + k, pkt = midi_mon_get(age, &src);
        int32_t y = 204 - 20 * (int32_t)k;
        fa_mon_line(pkt, src, l, r);
        ak_text(12, y, &AF_S, l, age == 0u ? AK_ORG : AK_MU, AK_BG);
        ak_rtext(218, y, &AF_S, r, age == 0u ? AK_ORG : AK_WH, AK_BG);
    }
    if (total > MON_SHOW) {                               /* the scroll bar: the track, and the thumb where the window is */
        int32_t th = (int32_t)(164u * MON_SHOW / total), tp;
        if (th < 8)
            th = 8;
        tp = 48 + (int32_t)((164 - th) * (fa_mon_max() - fa_mon_off) / (fa_mon_max() ? fa_mon_max() : 1u));
        cv_rect(226, 48, 3, 164, AK_LINE);
        cv_rect(226, tp, 3, th, AK_ALU);
    }
    ak_hint(227, FA_SEL ": SCROLL   " FA_ALG "/KEY: BACK");
}

/* GLOBAL > FACTORY RESET (2.5.3, the owner's): the question, as SAVE's OVERWRITE one. NO is the default; ALGORITHM
 * turns it to YES, SAVE on YES resets every preset to its factory one and GLOBAL's settings to theirs (fa_factory_reset);
 * SAVE on NO, or any other key, goes back to GLOBAL */
static uint8_t fa_fr_yes;
static void fa_fr_dialog(void) { fa_ask("FACTORY RESET", "ALL PRESETS AND GLOBAL SETTINGS", &AF_S, fa_fr_yes, FA_ALG ": YES / NO   " FA_SAV ": OK"); }

/* GLOBAL > CREDITS: the product's own screen. The QR code opens the site: "HTTPS://LEDIXPLUGINS.COM.BR" (alphanumeric
 * mode, version 2, error correction Q: 25 x 25 modules, bit 24 = column 0; in decimal, as hex rows read as register
 * addresses to the build's checks), drawn as FMini-1's support QR was */
static const uint32_t FA_SITE_QR[25] = {33330303u, 17148225u, 24443997u, 24483933u, 24448349u, 17061185u, 33379711u, 122368u, 12422106u, 30494668u, 8268193u, 29535086u, 23955470u, 28374296u, 31792344u, 21133959u, 19702263u, 68888u, 33315670u, 17120031u, 24505334u, 24501525u, 24384439u, 17148978u, 33307523u};
static void fa_support_dialog(void)
{
    const int32_t qx = 77, qy = 34;                       /* the white square: 25 modules of 3 px + a 2-module margin */
    int32_t r, c;
    cv_rect(0, 0, 240, 240, AK_BG);
    ak_ctext(120, 6, &AF_Q, "AURA KEYS", AK_WH, AK_BG);
    ak_ctext(120, 25, &AF_X, "Ledix Plugins", AK_WH, AK_BG);
    cv_rect(qx, qy, 87, 87, FA_RGB(255, 255, 255));
    for (r = 0; r < 25; r++) {
        c = 0;
        while (c < 25) {                                  /* one rectangle per run of dark modules */
            int32_t st = c;
            if (!((FA_SITE_QR[r] >> (24 - c)) & 1u)) {
                c++;
                continue;
            }
            while (c < 25 && ((FA_SITE_QR[r] >> (24 - c)) & 1u))
                c++;
            cv_rect(qx + 6 + st * 3, qy + 6 + r * 3, (c - st) * 3, 3, FA_RGB(0, 0, 0));
        }
    }
    ak_ctext(120, 127, &AF_S, "ledixplugins.com.br", AK_WH, AK_BG);
    /* the GPL-3.0's Appropriate Legal Notices (section 0, 5 d): the copyright, no warranty, the licence */
    ak_ctext(120, 146, &AF_X, "\xA9 2026 Leo Kuroshita, H\xFCgelton Instruments", AK_WH, AK_BG);
    ak_ctext(120, 158, &AF_X, "\xA9 2026 Thiago R. Galv\xE3o, Ledix Plugins", AK_WH, AK_BG);
    ak_ctext(120, 174, &AF_X, "Free software under the GNU GPL-3.0,", AK_MU, AK_BG);
    ak_ctext(120, 186, &AF_X, "WITHOUT ANY WARRANTY. Source and licence:", AK_MU, AK_BG);
    ak_ctext(120, 198, &AF_X, "github.com/ledixplugins/aura-smk37", AK_MU, AK_BG);
    ak_ctext(120, 220, &AF_S, FMINI_VERSION, AK_WH, AK_BG);
}

static void fa_pset_rows(void)                           /* PRESET SETTINGS: its four options as a list, GLOBAL's style */
{
    uint32_t i;
    for (i = 0; i < 5u; i++) {
        const char *lb = "", *un = "";
        char val[16];
        int32_t ratio = 0;
        uint32_t ic = 0;
        val[0] = '\0';
        fmg_card_at(7u, i, -1, &lb, val, &un, &ratio, &ic);
        ak_row(42 + (int32_t)i * 35, 31, 228, lb, val, fmg_cur[7] == i);
    }
}

static void fa_gl_dialog(void)
{
    char b[24];
    if (fa_gl == 7u) {                                    /* PRESET SETTINGS (over FILT) */
        ak_title("Preset Settings", 216);
        fa_pset_rows();
        ak_hint(227, FA_SEL "  " FA_ALG "  " FA_EDT "=BACK");
        return;
    }
    if (fa_gl == 1u) {
        ak_title("Global", 216);
        ak_row(FA_GL_Y(0u), FA_GL_H - 1, 228, "MIDI SETTINGS", ">", fa_gl_row == 0u);
        {   char tn[12], tr[8];
            fmt_int(tn, fa_tune_hz);
            str_cpy(tn + str_len(tn), " HZ", 4);
            if (glo_transpose > 0) {
                tr[0] = '+';
                fmt_int(tr + 1, glo_transpose);
            } else if (glo_transpose < 0) {
                tr[0] = '-';
                fmt_int(tr + 1, -glo_transpose);
            } else
                str_cpy(tr, "0", 8);
            ak_row(FA_GL_Y(1u), FA_GL_H - 1, 228, "TUNING", tn, fa_gl_row == 1u);
            ak_row(FA_GL_Y(2u), FA_GL_H - 1, 228, "TRANSPOSE", tr, fa_gl_row == 2u);
        }
        ak_row(FA_GL_Y(3u), FA_GL_H - 1, 228, "NOTE PRIORITY", glo_note_prio == 2u ? "HIGH" : glo_note_prio == 0u ? "LAST" : "LOW", fa_gl_row == 3u);
#if BOARD_SMK37
        if (FA_VIEW_ROW)
            ak_row(FA_GL_Y(FA_GL_VIEW), FA_GL_H - 1, 228, "SCREEN VIEW", fa_view ? "WAVE" : "KNOB", fa_gl_row == FA_GL_VIEW);
        if (FA_TMP_ROW)
            ak_row(FA_GL_Y(FA_GL_TMP), FA_GL_H - 1, 228, "TEMPO", tempo_lock ? "LOCK" : "PRESET", fa_gl_row == FA_GL_TMP);
        ak_row(FA_GL_Y(FA_GL_PED), FA_GL_H - 1, 228, "PEDAL POLARITY", sus_rev ? "REVERSE" : "NORMAL", fa_gl_row == FA_GL_PED);
#endif
        ak_row(FA_GL_Y(FA_GL_FR), FA_GL_H - 1, 228, "FACTORY RESET", ">", fa_gl_row == FA_GL_FR);
        ak_row(FA_GL_Y(FA_GL_SUP), FA_GL_H - 1, 228, "CREDITS", ">", fa_gl_row == FA_GL_SUP);
        ak_row(FA_GL_Y(FA_GL_ABT), FA_GL_H - 1, 228, "ABOUT", ">", fa_gl_row == FA_GL_ABT);
        ak_hint(229, FA_SEL "  " FA_ALG "  " FA_GLO "=BACK");
    } else if (fa_gl == 4u) {                             /* MIDI SETTINGS: the MIDI options, one folder down */
        ak_title("MIDI Settings", 216);
#if BOARD_SMK37
        ak_row(40, 25, 228, "MIDI OUT", FA_OUT[smk_out_mode % 3u], fa_gl_row == 0u);
        fmt_int(b, (int32_t)(smk_out_ch & 15u) + 1);
        ak_row(67, 25, 228, "MIDI OUT CH", b, fa_gl_row == 1u);
        if (fm_midi_ch)
            fmt_int(b, fm_midi_ch);
        else
            str_cpy(b, "ANY", 4);
        ak_row(94, 25, 228, "MIDI IN CH", b, fa_gl_row == 2u);
        ak_row(121, 25, 228, "MIDI IN CC", ">", fa_gl_row == 3u);
        ak_row(148, 25, 228, "MIDI CLOCK", FA_CLK[fa_clk], fa_gl_row == 4u);
        ak_row(175, 25, 228, "MIDI IN MONITOR", ">", fa_gl_row == 5u);
        ak_row(202, 25, 228, "MIDI ONLY", trk[0].p[P_MUTE] ? "ON" : "OFF", fa_gl_row == FA_MS_MID);
#else
        ak_row(40, 25, 228, "MIDI IN", FA_SRC[fm_midi_src == 3u ? 2u : fm_midi_src & 1u], fa_gl_row == 0u);
        if (fm_midi_ch)
            fmt_int(b, fm_midi_ch);
        else
            str_cpy(b, "ALL", 4);
        ak_row(67, 25, 228, "MIDI CHANNEL", b, fa_gl_row == 1u);
        ak_row(94, 25, 228, "MIDI CC", ">", fa_gl_row == 2u);
        ak_row(121, 25, 228, "MIDI CLOCK", FA_CLK[fa_clk], fa_gl_row == 3u);
        ak_row(148, 25, 228, "MIDI MONITOR", ">", fa_gl_row == 4u);
        ak_row(175, 25, 228, "MIDI ONLY", trk[0].p[P_MUTE] ? "ON" : "OFF", fa_gl_row == FA_MS_MID);
#endif
        ak_hint(229, FA_SEL "  " FA_ALG "  " FA_GLO "=BACK");
    } else {                                              /* MIDI CC: a window of six lines on the list, a scroll bar */
        uint32_t top = fa_cc_i < 3u ? 0u : fa_cc_i - 3u, k;
        if (top + 6u > FA_NCC)
            top = FA_NCC - 6u;
#if BOARD_SMK37
        ak_title("MIDI In CC", 216);
#else
        ak_title("MIDI CC", 216);
#endif
        for (k = 0; k < 6u; k++) {
            uint32_t n = top + k;
            const char *tag;
            char nm[16], cc[8];
            int32_t y = 40 + (int32_t)k * 29;
            int hot = n == fa_cc_i;
            fa_ctl_name(n, &tag, nm);
            if (fa_cc[n])
                fmt_int(cc, fa_cc[n]);
            else
                str_cpy(cc, "OFF", 4);
            ak_row(y, 27, 214, "", cc, hot);
            ak_text(15, y + 10, &AF_X, tag, hot ? AK_INK : AK_MU, hot ? AK_ALU : AK_BG);
            ak_text(54, y + 8, &AF_M, nm, hot ? AK_INK : AK_WH, hot ? AK_ALU : AK_BG);
        }
        {   /* the scroll bar: the track of the list, the thumb the six lines in view */
            const int32_t ty = 41, th = 170;
            int32_t thumb = (int32_t)(6u * (uint32_t)th / FA_NCC), at;
            if (thumb < 12)
                thumb = 12;
            at = (FA_NCC > 6u) ? (int32_t)top * (th - thumb) / (int32_t)(FA_NCC - 6u) : 0;
            cv_rect(227, ty, 3, th, AK_LINE);
            cv_rect(227, ty + at, 3, thumb, AK_ALU);
        }
        ak_ctext(120, 222, &AF_S, "MIDI LEARN: SEND A CC   " FA_ALG " = CC", AK_ORG, AK_BG);
    }
}

/* the patch shown: a factory one by its number 000..199 and name, or a saved one (U01..) ; the last factory patch loaded
 * stays shown while its sound is edited (SLOT OWN), so there is always a number */
static int16_t fa_last_sl = -2;                           /* SLOT as last seen: -1 = not a factory patch (edited / saved one) */
static uint8_t fa_primed;                                 /* the first frame has been seen: no pop-up at power-on */
static uint32_t fa_pp_until;                              /* the preset pop-up shows until fm1_ms passes this */
#if BOARD_SMK37
static int16_t fa_pp_pend = -1;                           /* < / > held: the slot they have run to, loaded on release (-1 none) */
#endif
/* < / > held (AURA, the owner's): the longer the hold, the faster. held = ms since the press; *step = the slots one
 * repeat moves (always 1: no preset is skipped); returns the ms until the next repeat. Held 0.66 s .. 2 s: 10 a second;
 * from 2 s: 20 a second (the 28 factory presets in ~1.4 s). (unused: the FM-1 build, no < / >) */
static __attribute__((unused)) uint32_t fa_lr_rate(uint32_t held, int32_t *step)
{
    *step = 1;
    return held >= 2000u ? 50u : 100u;
}
static void fa_preset_label(char *num, char *name)
{
    uint32_t k = fa_cur_slot();
    fa_slot_num(num, k);
    str_cpy(name, ENGINES[ENGI_FMINI]->presets[k].name, 16);
}
static int fa_pp_on(void) { return fa_pp_until && (int32_t)(fm1_ms - fa_pp_until) < 0; }
/* a preset change, 1 s: the preset large on aluminium between the two that < and > would go to on each side (the bank's, in banks mode) */
static int32_t fa_near(int32_t k, int32_t d)
{
    int32_t m = (int32_t)fb_count();
#if BOARD_SMK37
    if (bk_on)
        return bk_step(k, d);
#endif
    return m > 0 ? ((k + d) % m + m) % m : -1;
}
static void fa_pp_near(int32_t k, int32_t y, int far)     /* (the farther ones smaller and darker: a drum that turns) */
{
    char num[8];
    const char *nm = ENGINES[ENGI_FMINI]->presets[k].name;
    fa_slot_num(num, (uint32_t)k);
    ak_text(18, far ? y : y + 3, far ? &AF_X : &AF_S, num, AK_DIM, AK_BG);
    ak_text(54, y, far ? &AF_S : text_w(&AF_N, nm) > 176 ? &AF_M : &AF_N, nm, far ? FA_RGB(112, 108, 104) : AK_MU, AK_BG);
}
static void fa_pp_draw(void)
{
    char num[8], nm[16];
    const aafont_t *f = &AF_L;
    int32_t k = (int32_t)fa_cur_slot(), a, b, c, d;
#if BOARD_SMK37
    if (fa_pp_pend >= 0) {                                /* < / > held: the slot they would load */
        k = fa_pp_pend;
        fa_slot_num(num, (uint32_t)k);
        str_cpy(nm, ENGINES[ENGI_FMINI]->presets[k].name, 16);
    } else
#endif
    fa_preset_label(num, nm);
    if (text_w(&AF_L, nm) > 204)
        f = &AF_N;
    a = fa_near(k, -1);                                   /* the neighbours, each shown once (a short bank has fewer) */
    b = fa_near(k, 1);
    c = a < 0 ? -1 : fa_near(a, -1);
    d = b < 0 ? -1 : fa_near(b, 1);
    if (b == k)
        b = -1;
    if (a == k || a == b)
        a = -1;
    if (d == k || d == a || d == b)
        d = -1;
    if (c == k || c == a || c == b || c == d)
        c = -1;
    if (c >= 0)
        fa_pp_near(c, 18, 1);
    if (a >= 0)
        fa_pp_near(a, 48, 0);
    ak_alu(6, 82, 228, 76, 8);
    ak_text(18, 94, &AF_M, num, AK_ORG_INK, AK_ALU);
    ak_text(17, f == &AF_L ? 119 : 122, f, nm, AK_INK, AK_ALU);
    if (b >= 0)
        fa_pp_near(b, 177, 0);
    if (d >= 0)
        fa_pp_near(d, 212, 1);
#if BOARD_SMK37
    if (bk_on) {                                          /* banks mode: the bank and the place in it, top right of the preset */
        char tg[24];
        uint32_t n = 0;
        int32_t at = bk_find(bk_cur, (uint32_t)k);
        tg[n++] = (char)('A' + bk_cur);
        if (at >= 0) {
            tg[n++] = ' ';
            tg[n++] = (char)('1' + at);
            tg[n++] = '/';
            tg[n++] = (char)('0' + bk_cnt[bk_cur]);
        }
        tg[n] = 0;
        ak_rtext(222, 94, &AF_M, tg, AK_INK, AK_ALU);
    }
#endif
}
/* the CPU warning: over the critical level the audio cuts voices (audio.c shed_check) and this pop-up shows 0.3 s; one per episode
 * (a new one only after 0.3 s without an overload) */
static uint32_t fa_cpu_until, fa_cpu_last, fa_cpu_seen;
extern volatile uint32_t cpu_crit;
static int fa_cpu_on(void) { return fa_cpu_until && (int32_t)(fm1_ms - fa_cpu_until) < 0; }
static void fa_cpu_watch(void)
{
    if (cpu_crit == fa_cpu_seen)
        return;
    fa_cpu_seen = cpu_crit;
    if ((int32_t)(fm1_ms - fa_cpu_last) >= 300)
        fa_cpu_until = fm1_ms + 300u;
    fa_cpu_last = fm1_ms;
}
static void fa_cpu_draw(void)
{
    ak_card(12, 88, 216, 42);
    ak_sign(35, 109, 11, 0);
    ak_text(56, 104, &AF_M, "Warning: CPU High", AK_WH, AK_CARD);
}
/* a message (SAVED 012, SAVE ERROR, RESET DONE..), 1.5 s */
static void fa_msg_draw(void)
{
    uint32_t i, bad = 0;
    int32_t w = text_w(&AF_N, fa_msg) + 58, x = 120 - w / 2;
    for (i = 0; fa_msg[i]; i++)
        bad |= (uint32_t)(fa_msg[i] == 'E' && fa_msg[i + 1u] == 'R' && fa_msg[i + 2u] == 'R');    /* .. ERROR */
    ak_card(x, 84, w, 50);
    ak_sign(x + 25, 109, 11, !bad);
    ak_text(x + 45, 102, &AF_N, fa_msg, AK_WH, AK_CARD);
}
/* every frame: a new preset (PRESETS, a Program Change, a saved one loaded) is shown in the pop-up; 1 = it changed now
 * (the screen stays where it is) */
static uint32_t fa_track_preset(void)
{
    const track_t *t = TSEL;
    int32_t sl = t->p[P_E7];
    uint32_t u = fa_on_user() ? t->user : 0u, ch = 0;
    if (sl >= 0 && sl < (int32_t)FMINI_NSLOT) {
        if (sl != fa_last_sl) {
            fa_base = (uint8_t)sl;
            fa_last_sl = (int16_t)sl;
            if (fa_primed) {
                fa_pp_until = fm1_ms + 1000u;
                ch = 1;
            }
        }
    } else
        fa_last_sl = -1;
    if (u != fa_last_user) {
        fa_last_user = (uint8_t)u;
        if (u && fa_primed) {
            fa_pp_until = fm1_ms + 1000u;
            ch = 1;
        }
    }
    return ch;
}

/* The battery, bottom right (1.8.0): a horizontal icon of four bars. The level comes from the ADC thresholds the firmware always had
 * (531 / 561 / 591: ui_draw.c batt_level), so 4 bars from 591, 3 from 561, 2 from 531 and 1 below; that last one is red (FA_BATT_LOW,
 * the stock "empty": calibrate it against song.batt_raw, which the console prints as batt_raw). USB power has no charger line to
 * read (ui_draw.c batt_shown): a host that has configured us and is not suspended counts as charging, and a bolt crosses the icon.
 * Not yet read (raw 0: the emulator, the first blocks): full. Bits 0..2 the bars, bit 3 low, bit 4 charging. */
#define FA_BATT_LOW 531
static uint32_t fa_batt(void)
{
    int32_t r = song.batt_raw;
    uint32_t bars = r == 0 || r >= 591 ? 4u : r >= 561 ? 3u : r >= FA_BATT_LOW ? 2u : 1u;
    return bars | (uint32_t)(bars == 1u) << 3 | (uint32_t)(usb.config && !usb.suspended) << 4;
}
/* xr: the right edge of the nub, y: the top of the 10 px body */
static void fa_battery(int32_t xr, int32_t y)
{
    uint32_t st = fa_batt(), bars = st & 7u, i;
    uint16_t bg = FA_BGF, ink = st & 8u ? FA_RED : FA_MU, lit = st & 8u ? FA_RED : FA_CR;
    int32_t x = xr - 25;
    cv_rect(x, y, 23, 10, ink);                              /* the outline: a 23 x 10 body and a 2 x 4 nub */
    cv_rect(x + 1, y + 1, 21, 8, bg);
    cv_rect(x + 23, y + 3, 2, 4, ink);
    for (i = 0; i < bars; i++)
        cv_rect(x + 2 + (int32_t)i * 5, y + 2, 4, 6, lit);
    if (st & 16u) {                                          /* the bolt over the bars: rows of {y, x0, x1} in the body, a dark edge, then an orange core (white when the last bar is orange) */
        static const uint8_t R[7][3] = {{1, 12, 13}, {2, 11, 12}, {3, 10, 11}, {4, 9, 12}, {5, 10, 11}, {6, 9, 10}, {7, 8, 9}};
        for (i = 0; i < 7u; i++)
            cv_rect(x + (int32_t)R[i][1] - 1, y + (int32_t)R[i][0], (int32_t)(R[i][2] - R[i][1]) + 3, 1, FA_BGF);
        for (i = 0; i < 7u; i++)
            cv_rect(x + (int32_t)R[i][1], y + (int32_t)R[i][0], (int32_t)(R[i][2] - R[i][1]) + 1, 1, st & 8u ? AK_WH : AK_ORG);
    }
}

#if BOARD_SMK37
/* the AURA PAD bank's screen: the pad's number and name, and the twelve tones with the one that sounds lit */
static uint32_t fa_pad_level(void) { return bk_plev ? bk_plev - 1u : DRUMS_LEVEL; }
/* the key that gave the tone sounding (-1: none), which is the one that stops it: under TRANSPOSE the tone itself is that many semitones away */
static int32_t fa_pad_key(void) { return pads_tone < 0 ? -1 : ((int32_t)pads_tone - glo_transpose + 120) % 12; }
static int fa_pad_tag(char *b)                            /* "PAD C#": the pad that sounds under another bank; 0 none */
{
    static const char TN[12][3] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    int32_t t = fa_pad_key();
    if (t < 0)
        return 0;
    str_cpy(b, "PAD ", 5);
    str_cpy(b + 4, TN[t], 3);
    return 1;
}
static void fa_pads_scene(void)
{
    static const char TN[12][3] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const char *nm = AURA_PADS[bk_pad].name;
    int32_t tone = fa_pad_key(), i;
    char b[24];
    fmt_int(b, (int32_t)bk_pad + 1);
    i = (int32_t)str_len(b);
    str_cpy(b + i, " / ", 4);
    fmt_int(b + i + 3, (int32_t)AURA_NPAD);
    ak_title(nm, 206 - text_w(&AF_S, b));
    ak_rtext(228, 13, &AF_S, b, AK_MU, AK_BG);
    for (i = 0; i < 12; i++) {                            /* the twelve tones in a circle, C at the top; the one that sounds is lit */
        int32_t a = i * 1024 / 12, x = 120 + (AK_SN(a) * 75 >> 15), y = 128 - (AK_CS(a) * 75 >> 15), sharp = TN[i][1] != 0;
        uint16_t c = i == tone ? AK_ORG : sharp ? AK_SOCK : AK_ALU;
        if (i == tone)
            ak_stamp(AK_HALO, 49, x, y, AK_ORG);
        ak_stamp(AK_TONE, 33, x, y, c);
        ak_ctext(x, y - 5, &AF_M, TN[i], i == tone ? AK_WH : sharp ? AK_MU : AK_INK, c);
    }
    ak_knob_at(&KNOB, 120, 128, tone >= 0 ? tone * 1024 / 12 : ak_ang(0));   /* (it points at the tone that sounds) */
    if (tone >= 0) {
        ak_ctext(120, 113, &AF_L, TN[tone], AK_INK, AK_ALU);
        ak_ctext(120, 141, &AF_X, "PLAYING", AK_INK, AK_ALU);
    } else {
        ak_ctext(120, 116, &AF_P, "PRESS", AK_INK, AK_ALU);
        ak_ctext(120, 130, &AF_P, "A KEY", AK_INK, AK_ALU);
    }
    if (trk[0].p[P_MUTE]) {
        cv_rrect(8, 40, text_w(&AF_P, "MIDI ONLY") + 12, 16, -8, AK_ORG, AK_BG);
        ak_text(14, 44, &AF_P, "MIDI ONLY", AK_WH, AK_ORG);
    }
    if (glo_transpose) {                                  /* (the keys sound this far from their names: said here) */
        ak_text(12, 199, &AF_X, "TRANSPOSE", AK_MU, AK_BG);
        b[0] = glo_transpose > 0 ? '+' : '-';
        fmt_int(b + 1, glo_transpose > 0 ? glo_transpose : -glo_transpose);
        ak_text(12, 210, &AF_P, b, AK_ORG, AK_BG);
    }
    ak_text(12, 227, &AF_X, "< > SOUND    KEYS TONE", AK_MU, AK_BG);
    str_cpy(b, "LEVEL ", 7);
    fmt_int(b + 6, (int32_t)fa_pad_level());
    ak_rtext(196, 226, &AF_P, b, AK_WH, AK_BG);
    fa_battery(232, 226);
    if (fa_cpu_on())
        fa_cpu_draw();
}
#endif

/* the foot of the DRUM KIT bank: the preset the keys play, the battery at the right */
static void fa_foot(void)
{
    char b[8], nm[16];
    fa_preset_label(b, nm);
    ak_text(12, 224, &AF_S, b, AK_MU, AK_BG);
    ak_text(38, 223, ak_fit(nm, 160, &AF_M, &AF_S, &AF_S), nm, AK_WH, AK_BG);
    fa_battery(232, 224);
}

#if BOARD_SMK37
/* the DRUM KIT bank's screen: the two rows of pads with their pieces, and the preset the keys play. A knob, a fader or a page
 * button brings the synth's own page for 2.5 s; an open pop-up stays */
static uint32_t fa_dr_t AURA_OWN;                                  /* until when the synth's page shows */
static void fa_dr_away(void) { fa_dr_t = (fm1_ms + 2500u) | 1u; }
static int fa_dr_view(void)
{
    if (!bk_drums() || fa_gl || fa_sc || fa_sq || fa_ar || fa_sv || fmg_fx || fa_tp || fb_rs_state() == FB_RS_ASK || fb_rs == FB_RS_OK)
        return 0;
    if (fa_dr_t && (int32_t)(fm1_ms - fa_dr_t) < 0)
        return 0;
    fa_dr_t = 0;
    return 1;
}
/* what is being played shows on the screen: the piece struck (a pad, MIDI, the sequence) turns orange, then keeps an orange edge while
 * it fades. Only its cell is drawn again. The main loop looks at the pads' lights and at the sequence's place; the sound does not know */
#define FA_DR_FULL 110u
#define FA_DR_EDGE 280u
#define FA_DR_X(k) (8 + (int32_t)((k) % 4u) * 57)
#define FA_DR_Y(k) (54 + (int32_t)((k) / 8u) * 84 + (int32_t)((k) % 8u / 4u) * 33)
static uint32_t fa_dr_at[SMK_NPAD] AURA_OWN;              /* when the piece of each place on the screen was struck; 0: no more */
static uint32_t fa_dr_lt[SMK_NPAD] AURA_OWN;              /* the pad's light last seen */
static uint8_t fa_dr_st[SMK_NPAD] AURA_OWN;               /* as drawn: 0 at rest, 1 struck, 2 its edge */
static uint32_t fa_dr_pos AURA_OWN;
static void fa_dr_poll(void)
{
    const track_t *t = &trk[0];
    uint32_t k, b, pos = t->seq_pos;
    for (k = 0; k < SMK_NPAD; k++) {
        uint32_t l = drums_lit[k];
        if (l && l != fa_dr_lt[k])
            fa_dr_at[k] = l;
        if (l)
            fa_dr_lt[k] = l;
    }
    if (!song.playing)
        pos = 0xFFFFFFFFu;
    else if (pos < fa_dr_pos && pos < 0x7FFFFFFFu)        /* a step has begun (aura_drums.c drums_tick) */
        for (k = 0, b = drums_pat[t->seq_idx % NSTEP]; b; k++, b >>= 1)
            if (b & 1u)
                fa_dr_at[(k / DKIT_NPC + DKIT_NKIT - bk_dkit) % DKIT_NKIT * DKIT_NPC + k % DKIT_NPC] = fm1_ms | 1u;
    fa_dr_pos = pos;
}
static uint8_t fa_dr_now(uint32_t k)
{
    uint32_t dt = fm1_ms - fa_dr_at[k];
    if (!fa_dr_at[k])
        return 0;
    if ((int32_t)dt >= (int32_t)FA_DR_EDGE) {
        fa_dr_at[k] = 0;
        return 0;
    }
    return (int32_t)dt < (int32_t)FA_DR_FULL ? 1u : 2u;
}
static void fa_dr_cell(uint32_t k, int32_t x, int32_t y)  /* place k (0..7 the upper row's kit), drawn at x, y */
{
    const char *nm = DKIT_PIECES[(bk_dkit + k / DKIT_NPC) % DKIT_NKIT * DKIT_NPC + k % DKIT_NPC].name;
    const aafont_t *f = text_w(&AF_P, nm) <= 49 ? &AF_P : &AF_X;
    int low = k >= DKIT_NPC;
    uint8_t st = fa_dr_st[k];
    uint16_t c = st == 1u ? AK_ORG : low ? AK_CARD : AK_ALU;
    if (low || st)
        cv_rrect(x, y, 53, 30, -7, st ? AK_ORG : c, AK_BG);
    if (st == 2u)
        cv_rrect(x + 2, y + 2, 49, 26, -5, c, AK_ORG);
    if (!low && !st)
        ak_alu(x, y, 53, 30, 7);
    ak_ctext(x + 26, y + (30 - fa_cap_h(f)) / 2, f, nm, low || st == 1u ? AK_WH : AK_INK, c);
}
static void fa_dr_step(void)                              /* each frame nothing else has changed in: the places that did */
{
    uint32_t k, mono = ux.mono;
    ux.mono = 0;
    for (k = 0; k < SMK_NPAD; k++) {
        uint8_t st = fa_dr_now(k);
        if (st == fa_dr_st[k])
            continue;
        fa_dr_st[k] = st;
        cv_begin(53, 30, AK_BG);
        fa_dr_cell(k, 0, 0);
        cv_blit((uint32_t)FA_DR_X(k), (uint32_t)FA_DR_Y(k));
    }
    ux.mono = mono;
}
static uint32_t fa_dr_level(void) { return bk_dlev ? bk_dlev - 1u : DRUMS_LEVEL; }
static void fa_drums_scene(void)
{
    char b[24];
    uint32_t r, i;
    if (!cv_oy)                                           /* (the first half of the screen: both show the same moment) */
        for (i = 0; i < SMK_NPAD; i++)
            fa_dr_st[i] = fa_dr_now(i);
    ak_title("Drum Kit", 110);
    str_cpy(b, "LEVEL ", 7);
    fmt_int(b + 6, (int32_t)fa_dr_level());
    ak_rtext(228, 13, &AF_S, trk[0].p[P_MUTE] ? "MIDI ONLY" : b, trk[0].p[P_MUTE] ? AK_ORG : AK_MU, AK_BG);
    if (fa_pad_tag(b)) {
        int32_t tw = text_w(&AF_P, b) + 12;
        cv_rrect(134 - tw / 2, 9, tw, 16, -8, AK_ORG, AK_BG);
        ak_text(140 - tw / 2, 13, &AF_P, b, AK_WH, AK_ORG);
    }
    for (r = 0; r < 2u; r++) {
        uint32_t k = (bk_dkit + r) % DKIT_NKIT;
        int32_t y = 41 + (int32_t)r * 84;
        ak_text(10, y, &AF_P, DKIT_KITS[k], AK_WH, AK_BG);
        ak_rtext(230, y + 1, &AF_X, r ? "PADS 9-16" : "PADS 1-8", AK_MU, AK_BG);
        for (i = r * DKIT_NPC; i < (r + 1u) * DKIT_NPC; i++)
            fa_dr_cell(i, FA_DR_X(i), FA_DR_Y(i));
    }
    ak_text(12, 210, &AF_X, "< > SWAP ROWS", AK_MU, AK_BG);
    ak_rtext(228, 210, &AF_X, "PATCH + < > LEVEL", AK_MU, AK_BG);
    fa_foot();
    if (fa_msg_on())
        fa_msg_draw();
    if (fa_cpu_on())
        fa_cpu_draw();
}
#endif

static int fa_restoring(void) { return fb_rs_state() == FB_RS_ASK || fb_rs == FB_RS_OK; }    /* the restore question, or its progress */
static void fa_scene(void)
{
#if BOARD_SMK37
    if (fa_dr_view()) {
        fa_drums_scene();
        if (fa_tf)
            fa_tp_draw();
        return;
    }
    if (bk_pads() && !fa_restoring()) {
        fa_pads_scene();
        if (fa_tf)
            fa_tp_draw();
        return;
    }
#endif
    uint32_t pg = fa_page, cur = fmg_curi(pg);
    if (fa_pp_on() && !fa_restoring() && !fa_tf) {        /* a new preset: its own screen for 1 s */
        if (fa_gl == 5u)
            fa_mon_clamp();
        fa_pp_draw();
        if (fa_cpu_on())
            fa_cpu_draw();
        return;
    }
    if (fa_restoring())
        fa_restore_dialog();                              /* the restore question / its progress: over everything */
    else if (fa_gl == 6u)
        fa_support_dialog();
    else if (fa_gl == 8u)
        fa_fr_dialog();
    else if (fa_gl == 5u)
        fa_mon_dialog();
    else if (fa_gl == 1u || fa_gl == 2u || fa_gl == 4u || fa_gl == 7u)
        fa_gl_dialog();
    else if (fa_sc)
        fa_sc_dialog();
    else if (fa_sq)
        fa_seq_dialog();
    else if (fa_ar)
        fa_ar_dialog();
    else if (fa_sv)
        fa_sv_conf ? fa_confirm_dialog() : fa_dialog();
    else if (fmg_fx)
        fa_fx_dialog();
    else {
        ak_page(pg, cur);
        if (fa_msg_on())
            fa_msg_draw();
    }
    if (fa_restoring())
        return;                                          /* the restore question is up: no other pop-up over it */
    if (fa_tp || fa_tf)
        fa_tp_draw();
    if (fa_cpu_on())
        fa_cpu_draw();
}

static uint32_t fa_signature(void)
{
    const track_t *t = TSEL;
    uint32_t h = 2166136261u, i;
#ifdef FMINI_DIAG                                    /* the diagnostic pop-up redraws when its numbers move */
    h = (h ^ dg_bend_n ^ dg_on_n << 8 ^ (uint32_t)dg_bend_raw << 12 ^ (uint32_t)dg_run_q8 << 20) * 16777619u;
#endif
    h = (h ^ fa_page ^ (uint32_t)fb_rs_state() << 8 ^ (uint32_t)fb_rs_yes << 12) * 16777619u;
    for (i = 0; i < FMG_NPG; i++)
        h = (h ^ fmg_cur[i]) * 16777619u;
    for (i = 0; i < FG_SIZE; i++)
        h = (h ^ fmini_patch[0][i]) * 16777619u;
    for (i = 0; i < P_COUNT; i++)
        h = (h ^ (uint32_t)t->p[i]) * 16777619u;
    h = (h ^ (uint32_t)t->frel ^ (uint32_t)t->mw << 8) * 16777619u;   /* the RELEASE of the filter, the MOD WHEEL: redraw as they move */
    h = (h ^ fa_base ^ (uint32_t)fa_pp_on() << 8 ^ (uint32_t)fa_cpu_on() << 9) * 16777619u;
    if (fa_gl == 5u)                                      /* the monitor redraws with each message and each scroll step */
        h = (h ^ midi_mon_seq() ^ fa_mon_off << 16) * 16777619u;
    h = (h ^ fa_gl ^ (uint32_t)fa_gl_row << 3 ^ (uint32_t)fa_cc_i << 6 ^ (uint32_t)fm_midi_src << 12 ^ (uint32_t)fm_bt << 17 ^ (uint32_t)fm_midi_ch << 14 ^ (uint32_t)fm_bend_mode << 19 ^ (uint32_t)fa_fr_yes << 24 ^ (uint32_t)fm_vel_sens << 25) * 16777619u;
    h = (h ^ (uint32_t)fa_tune_hz << 7 ^ (uint32_t)(glo_transpose + 16) << 24 ^ (uint32_t)glo_note_prio << 29) * 16777619u;   /* TUNING, TRANSPOSE: the list redraws as they change */
    for (i = 0; i < FA_NCC; i++)
        h = (h ^ fa_cc[i]) * 16777619u;
    h = (h ^ fa_tp ^ (uint32_t)fa_clk << 1) * 16777619u;
    h = (h ^ fa_tf ^ (uint32_t)tempo_lock << 1 ^ fa_tp_n << 2) * 16777619u;   /* TAP TEMPO over any screen, its lamps; GLOBAL's TEMPO */
#if BOARD_SMK37
    h = (h ^ smk_out_mode ^ (uint32_t)smk_out_ch << 2) * 16777619u;   /* MIDI OUT, MIDI OUT CH */
#endif
    h = (h ^ fa_sv ^ (uint32_t)fa_ar << 4 ^ (uint32_t)fa_ar_row << 5 ^ (uint32_t)song.g[G_BPM] << 8) * 16777619u;
    h = (h ^ (uint32_t)song.g[G_RSIZE] ^ (uint32_t)song.g[G_DRREV] << 7 ^ (uint32_t)song.g[G_CRATE] << 14 ^ (uint32_t)song.g[G_DRLVL] << 21) * 16777619u;   /* FX: DECAY TIME RATE TONE */
    for (i = 0; i < 8u; i++)                                 /* the pop-ups' others, and which pop-up is open */
        h = (h ^ (uint32_t)song.g[FA_GID2[i]]) * 16777619u;
    h = (h ^ fmg_fx) * 16777619u;
    h = (h ^ fa_sv_slot ^ (uint32_t)fa_sv_pos << 8 ^ (uint32_t)(fa_sv_conf | fa_sv_yes << 1) << 12 ^ (uint32_t)t->user << 16 ^ (uint32_t)fa_msg_on() << 24) * 16777619u;
    for (i = 0; i < 12u; i++)
        h = (h ^ (uint8_t)fa_sv_name[i]) * 16777619u;
    h = (h ^ fa_sq ^ (uint32_t)fa_sq_rec << 1 ^ (uint32_t)fa_sq_cur << 2 ^ (uint32_t)song.playing << 8 ^ (uint32_t)fa_sq_title_on() << 7 ^
         (uint32_t)(song.playing ? t->seq_idx : 0u) << 9 ^ (uint32_t)fa_sq_blink() << 16 ^ (uint32_t)fa_sc << 20 ^ (uint32_t)fa_sc_row << 21) * 16777619u;
    for (i = 0; i < NSTEP; i++)
        h = (h ^ (uint32_t)(t->step[i].n ? t->step[i].note[0] : 0u)) * 16777619u;
    h = (h ^ fa_batt() ^ (uint32_t)fa_view << 8) * 16777619u; /* the battery icon, SCREEN VIEW */
    return (h ^ t->preset) * 16777619u;
}

static void fa_splash(void);
#ifdef FMINI_DIAG
/* diagnostic build: the bend's path at the last note-on (the wheel's message count and value, the note's bend, its target, the voice's bend) */
static void fa_cat(char *d, const char *s)
{
    uint32_t n = str_len(d), i = 0;
    while (s[i] && n < 39u)
        d[n++] = s[i++];
    d[n] = 0;
}
/* the diagnostic pop-up (drawn over the whole screen, like SAVE's): the bend's path at the last note-on */
static void fa_diag(void)
{
    char b[40], t[16];
    const uint16_t bgd = FA_POP;
    cv_rect(6, 14, 228, 212, FA_OR);
    cv_rect(8, 16, 224, 208, bgd);
    fa_pc_text(120, 24, &AF_M, "BEND - DIAGNOSTICO", FA_CR, bgd);
    b[0] = 0; fa_cat(b, "MENSAGENS DA RODA: "); fmt_int(t, (int32_t)dg_bend_n); fa_cat(b, t);
    fa_pc_text(120, 64, &AF_S, b, FA_CR, bgd);
    b[0] = 0; fa_cat(b, "ULTIMO VALOR (RAW): "); fmt_int(t, dg_bend_raw); fa_cat(b, t);
    fa_pc_text(120, 84, &AF_S, b, FA_CR, bgd);
    b[0] = 0; fa_cat(b, "NOTA: "); fmt_int(t, dg_on_note); fa_cat(b, t);
    fa_cat(b, "   NOTAS: "); fmt_int(t, (int32_t)dg_on_n); fa_cat(b, t);
    fa_pc_text(120, 104, &AF_S, b, FA_CR, bgd);
    b[0] = 0; fa_cat(b, "BEND NO NOTE-ON: "); fmt_int(t, dg_on_bend); fa_cat(b, t);
    fa_pc_text(120, 124, &AF_S, b, FA_CR, bgd);
    b[0] = 0; fa_cat(b, "ALVO: "); fmt_int(t, dg_on_tgt); fa_cat(b, t);
    fa_cat(b, "   Q8 NO ON: "); fmt_int(t, dg_on_q8); fa_cat(b, t);
    fa_pc_text(120, 144, &AF_S, b, FA_CR, bgd);
    b[0] = 0; fa_cat(b, "BEND DA VOZ AGORA: "); fmt_int(t, dg_run_q8); fa_cat(b, t);
    fa_pc_text(120, 164, &AF_S, b, FA_CR, bgd);
    b[0] = 0; fa_cat(b, "CANAL DA RODA: "); fmt_int(t, dg_bend_ch); fa_cat(b, t);
    fa_cat(b, "   CANAL DA NOTA: "); fmt_int(t, dg_on_ch); fa_cat(b, t);
    fa_pc_text(120, 184, &AF_S, b, FA_CR, bgd);
    fa_pc_text(120, 206, &AF_S, "(atualiza ao tocar e mexer a roda)", FA_MU, bgd);
}
#endif

#if BOARD_SMK37
/* K1 (the virtual MASTER pot, smk_input.h smk_master) turned: the MASTER VOLUME pop-up, 0..100 with its bar, 1.2 s */
/* a fader or K5..K8 moved shows its bank's page for 1 s (after the last move), then the page before comes back (the
 * owner's). Meanwhile "the screen" of the Screen Knobs banks is still that page before (fa_base_page); any button but
 * the four SMK extras brings it back at once, before the button acts */
static uint8_t fa_tmp_back = 0xFF, fa_tmp_pg;            /* the page to come back to (0xFF none), the page shown meanwhile */
static uint32_t fa_tmp_until;
static int fa_tmp_on(void) { return fa_tmp_back != 0xFFu && fa_page == fa_tmp_pg; }
static uint32_t fa_base_page(void) { return fa_tmp_on() ? fa_tmp_back : fa_page; }
static void fa_tmp_end(void)                              /* back to the page before (unless another page was chosen) */
{
    if (fa_tmp_on())
        fa_page = fa_tmp_back;
    fa_tmp_back = 0xFF;
}
static void fa_tmp_show(uint32_t pg)                      /* the bank's page for 1 s; the base page itself: back at once */
{
    uint32_t base = fa_base_page();
    if (pg == base) {
        fa_tmp_end();
        return;
    }
    fa_tmp_back = (uint8_t)base;
    fa_tmp_pg = (uint8_t)pg;
    fa_page = (uint8_t)pg;
    fa_tmp_until = fm1_ms + 1000u;
}
static void fa_tmp_poll(void)
{
    if (fa_tmp_back != 0xFFu && (!fa_tmp_on() || (int32_t)(fm1_ms - fa_tmp_until) >= 0))
        fa_tmp_end();
}
static uint32_t fa_mv_until;
static uint32_t fa_bp_until;                              /* (the bank pop-up's end: below) */
static int32_t fa_mv_last = -1;
static uint32_t fa_mv_val(void) { return (uint32_t)smk_master * 100u / 1023u; }
static uint8_t fa_mv_pre AURA_OWN;                        /* the pop-up is PRESET VOLUME's (PATCH + K1), 0..127 */
static uint32_t fa_mv_shown(void) { return fa_mv_pre ? 0x100u | (uint32_t)(TSEL->p[P_LEVEL] & 127) : fa_mv_val(); }
static int fa_mv_on(void) { return fa_mv_until && (int32_t)(fm1_ms - fa_mv_until) < 0; }
static void fa_mv_poll(void)
{
    int32_t v = (int32_t)fa_mv_val();
    static int32_t cc_last = -1;
    int32_t c = (int32_t)(smk_master >> 3);                /* K1 (MASTER) on MIDI OUT: its CC, 0..127 */
    if (c > 127)
        c = 127;
    if (c != cc_last) {
        if (cc_last >= 0)
            smk_out_cc(SMK_CC_KNOB0, (uint32_t)c);
        cc_last = c;
    }
    if (fa_mv_last >= 0 && v != fa_mv_last) {
        fa_mv_until = fm1_ms + 1200u;
        fa_mv_pre = 0;
        fa_bp_until = 0;                                  /* (one pop-up at a time: the newest) */
    }
    fa_mv_last = v;
}
/* FADER BANK / KNOB BANK pressed: a pop-up naming what the faders / K5..K8 now set, two lines, 1.2 s (the owner's) */
static const char *fa_bp_l1, *fa_bp_l2;
static uint8_t fa_bp_def;                                 /* the bank shown is the default one */
static int fa_bp_on(void) { return fa_bp_until && (int32_t)(fm1_ms - fa_bp_until) < 0; }
static void fa_bp_show(const char *l1, const char *l2, int dflt)
{
    fa_bp_def = (uint8_t)(dflt != 0);
    fa_bp_l1 = l1;
    fa_bp_l2 = l2;
    fa_bp_until = fm1_ms + 1200u;
    fa_mv_until = 0;                                      /* (one pop-up at a time: the newest) */
    ui.force = 1;
}
static void fa_bp_draw(void)
{
    int32_t w1, w2, w;
    if (!fa_bp_on())
        return;
    int dflt = fa_bp_def;                                 /* the default bank: "(default)" on a third line (the owner's) */
    int32_t y = dflt ? 50 : 56, h = dflt ? 116 : 98;
    w1 = text_w(&AF_N, fa_bp_l1);                         /* AF_N: a step under the preset pop-up's AF_L (the owner's) */
    w2 = text_w(&AF_N, fa_bp_l2);
    w = (w1 > w2 ? w1 : w2) + 40;
    if (w < 216)
        w = 216;
    if (w > 236)
        w = 236;
    ak_card(120 - w / 2, y, w, h);
    ak_ctext(120, y + 24, &AF_M, fa_bp_l1, AK_MU, AK_CARD);
    ak_ctext(120, y + 56, &AF_N, fa_bp_l2, AK_WH, AK_CARD);
    if (dflt)
        ak_ctext(120, y + 88, &AF_S, "(default)", AK_MU, AK_CARD);
}
static void fa_mv_draw(void)                              /* the whole screen: a knob as large as it can be, 0..100 (the preset's: 0..127) */
{
    int32_t v = (int32_t)(fa_mv_shown() & 0xFFu), r = fa_mv_pre ? v * 1000 / 127 : v * 10;
    char b[8];
    fmt_int(b, v);
    ak_scale(120, 112, 83, 20, r, 0, 0, 0, -1);
    ak_knob(&KNOB_L, 120, 112, r);
    ak_ctext(120, 112 - AF_Z_CAP_H / 2, &AF_Z, b, AK_INK, AK_ALU);
    ak_ctext(120, 215, &AF_M, fa_mv_pre ? "PRESET VOLUME" : "MASTER VOLUME", AK_WH, AK_BG);
}
#endif

static uint16_t fa_spl_t AURA_OWN;                        /* where the splash's opening is, ms */
static uint8_t fa_ab AURA_OWN;                            /* ABOUT is up: 1, its clock runs: 2 */
static uint32_t fa_ab_t0 AURA_OWN;
static void fa_splash_step(uint32_t t);
static void fa_about(void)
{
    if (!(fa_ab & 2u)) {
        fa_ab |= 2u;
        fa_ab_t0 = fm1_ms;
    }
    fa_splash_step(fm1_ms - fa_ab_t0);
}
#if BOARD_SMK37
#define fa_pop_on() (fa_mv_on() || fa_bp_on())
#else
#define fa_pop_on() 0
#endif
static void fa_draw(void)
{
    uint32_t sig;
    uint32_t band, mono;
    fa_cpu_watch();
    sig = fa_signature();
#if BOARD_SMK37
    sig = (sig ^ (fa_mv_on() ? 0x80000000u | fa_mv_shown() : 0u)) * 16777619u;   /* (the MASTER / PRESET VOLUME pop-up) */
    sig = (sig ^ (fa_bp_on() ? 0x40000000u ^ (uint32_t)(uintptr_t)fa_bp_l2 : 0u)) * 16777619u;   /* (the bank pop-up) */
#endif
    if (sig == fa_sig_prev && !ui.force) {
        if (fa_gl == 3u)
            fa_about();
        else if (fa_msg_on() || fa_cpu_on() || fa_pop_on())
            ak_gs = 0;                                    /* (under a pop-up: its place at once, seen as the pop-up goes) */
#if BOARD_SMK37
        else if (fa_dr_view()) {
            if (!fa_tf)
                fa_dr_step();
        }
#endif
        else {
            mono = ux.mono;
            ux.mono = 0;
            ak_step();
            ux.mono = mono;
        }
        return;
    }
    fa_sig_prev = sig;
    ui.force = 0;
    fmg_force_page = (int8_t)fa_page;
    ak_saved();
    if (fa_gl == 3u) {                                    /* ABOUT: the splash, the version bottom right */
        if (!fa_ab)
            fa_spl_t = 0;                                 /* (the picture comes alive as at power-on) */
        fa_ab |= 1u;
        fa_splash();
        return;
    }
    fa_ab = 0;
    ak_vis = 0;
    mono = ux.mono;                                       /* (the GREY palette turns every text to a grey: not here) */
    ux.mono = 0;
    ux.gen++;
    for (band = 0; band < 2u; band++) {
        cv_begin(240, 120, AK_BG);
        cv_oy = -(int32_t)band * 120;
        cv_cy0 = 0;
#if BOARD_SMK37
        if (fa_mv_on()) {                                 /* (what the scene would have settled: fa_dr_t, the monitor's window) */
            (void)fa_dr_view();
            if (fa_gl == 5u)
                fa_mon_clamp();
            fa_mv_draw();
        } else {
            fa_scene();
            fa_bp_draw();
        }
#else
        fa_scene();
#endif
#ifdef FMINI_DIAG
        fa_diag();
#endif
        cv_oy = 0;
        cv_blit(0, band * 120u);
    }
    ux.mono = mono;
    ux.gen++;
}

#include "fmini_splash.h"
/* The picture (assets/aura-splash.png: the knob, the A, the name) and what moves over it: the pointer turns up from the left and
 * the scale lights behind it, then the wave is drawn across the A. fa_spl_t is where it is, FA_SPL_END and on: all there */
#define FA_SPL_TURN 700u
#define FA_SPL_WAVE 400u
#define FA_SPL_END (FA_SPL_TURN + FA_SPL_WAVE)
static int32_t fa_spl_at(uint32_t t)                      /* the pointer's angle, 1024 a turn: -384 .. 0, softly at both ends */
{
    int32_t u = t >= FA_SPL_TURN ? 256 : (int32_t)(t * 256u / FA_SPL_TURN);
    return -384 + (384 * (u * u >> 8) * (768 - 2 * u) >> 16);
}
static void fa_spl_rows(uint32_t y0, uint32_t h)          /* the canvas: its rows y0 .. y0 + h - 1 */
{
    uint32_t x, y, n = 0, op = 0;
    const uint8_t *q = FMINI_SPLASH;
    uint8_t row[240], c = 0;
    int32_t i, a = fa_spl_at(fa_spl_t), w = fa_spl_t <= FA_SPL_TURN ? 0 : fa_spl_t >= FA_SPL_END ? 30 : (int32_t)((fa_spl_t - FA_SPL_TURN) * 30u / FA_SPL_WAVE);
    memset(row, 0, sizeof row);
    cv_begin(240, h, 0);
    cv_oy = -(int32_t)y0;
    for (y = 0; y < y0 + h; y++)
        for (x = 0; x < 240u; x++) {                      /* (packed: tools/gen_splash.py pack; from the top always) */
            if (!n) {
                op = *q++;
                n = op < 128u ? op + 1u : (op & 63u) + 1u;
            }
            n--;
            c = op < 128u ? row[x] : op < 192u ? c : *q++;
            row[x] = c;
            if (y >= y0)
                cv_px[(y - y0) * 240u + x] = swap16(FMINI_SPLASH_PAL[c]);
        }
    for (i = 0; i <= 30; i++) {                           /* the scale */
        int32_t b = -384 + i * 768 / 30, big = i % 3 == 0, r1 = big ? 1216 : 1176;
        ak_line(120 * 16 + (AK_SN(b) * 1096 >> 15), 101 * 16 - (AK_CS(b) * 1096 >> 15), 120 * 16 + (AK_SN(b) * r1 >> 15), 101 * 16 - (AK_CS(b) * r1 >> 15),
                big ? 29 : 19, b <= a ? AK_WH : AK_DIM);
    }
    ak_line(120 * 16 + (AK_SN(a) * 768 >> 15), 101 * 16 - (AK_CS(a) * 768 >> 15), 120 * 16 + (AK_SN(a) * 1040 >> 15), 101 * 16 - (AK_CS(a) * 1040 >> 15), 67, AK_ORG);
    for (i = 0; i < w; i++)                               /* the wave: 30 px, 9 high */
        ak_line((105 + i) * 16, 114 * 16 - (AK_SN(i * 1024 / 30) * 144 >> 15), (106 + i) * 16, 114 * 16 - (AK_SN((i + 1) * 1024 / 30) * 144 >> 15), 80, AK_ORG);
}
static void fa_splash_step(uint32_t t)                    /* what moved since the last one, and only that part of the screen */
{
    int32_t a0 = fa_spl_at(fa_spl_t), a1, x0, x1, y0, y1, k;
    uint32_t p = fa_spl_t;
    if (t > FA_SPL_END)
        t = FA_SPL_END;
    if (t < p + 20u && t < FA_SPL_END)
        return;
    if (p >= FA_SPL_END)
        return;
    fa_spl_t = (uint16_t)t;
    a1 = fa_spl_at(t);
    if (p >= FA_SPL_TURN) {
        x0 = 101; x1 = 139; y0 = 101; y1 = 127;
    } else {
        x0 = y0 = 240;
        x1 = y1 = 0;
        for (k = 0; k < 6; k++) {                         /* the arc between the two, the knob's edge to the scale's end */
            int32_t a = a0 + (a1 - a0) * (k >> 1) / 2, q = k & 1 ? 78 : 45, x = 120 + (AK_SN(a) * q >> 15), y = 101 - (AK_CS(a) * q >> 15);
            x0 = x < x0 ? x : x0;
            x1 = x > x1 ? x : x1;
            y0 = y < y0 ? y : y0;
            y1 = y > y1 ? y : y1;
        }
        x0 -= 4; x1 += 5; y0 -= 4; y1 += 5;
        if (t > FA_SPL_TURN) {                            /* (a late step: the wave has begun) */
            x0 = x0 < 101 ? x0 : 101;
            x1 = x1 > 139 ? x1 : 139;
            y1 = y1 > 127 ? y1 : 127;
        }
    }
    fa_spl_rows((uint32_t)y0, (uint32_t)(y1 - y0));
    cv_oy = 0;
    ak_blit((uint32_t)x0, (uint32_t)y0, (uint32_t)(x1 - x0));
}
static void fa_splash(void)                               /* the whole of it: power-on (main.c, 3 s) and ABOUT; the version bottom right */
{
    uint32_t band;
    for (band = 0; band < 2u; band++) {
        fa_spl_rows(band * 120u, 120u);
        cv_text_on(232 - text_w(&AF_S, FMINI_VERSION), 220, &AF_S, FMINI_VERSION, AK_MU, AK_BG);
        cv_oy = 0;
        cv_blit(0, band * 120u);
    }
}

/* ---------------------------------------------------------- control --- */
static void fa_goto(uint32_t pg)
{
    fa_page = (uint8_t)(pg % FA_NPAGE);
    fa_cfg_save();                                        /* (the FX page's globals) */
}
/* HOME: the first screen, FILT (1.21.0, the owner's; it was CTRL, which LFO still opens); the pop-ups close. Power-on
 * starts there too (fa_init). A preset change keeps the page (1.18.0, fa_input) */
#define FA_HOME_PAGE 3u
static void fa_home(void)
{
    fa_sv = 0;
    fa_ar = 0;
    fa_sc = 0;
    fa_sq = 0;
    fa_sq_rec = 0;
    fa_gl_close();
    fa_goto(FA_HOME_PAGE);
}

/* SELECT: one control on; past a page's last control the next page's first (the other way: the last) */
static void fa_select(int32_t s)
{
    uint32_t pg = fa_page, n = pg == 6u ? 4u : fmg_count(pg);   /* FX: the four knobs; the EDIT slots 4..7 are not on the face */
    int32_t c = (int32_t)fmg_curi(pg) + (s > 0 ? 1 : -1);
    if (c < 0) {
        fa_page = (uint8_t)((pg + FA_NPAGE - 1u) % FA_NPAGE);
        fmg_cur[fa_page] = (uint8_t)((fa_page == 6u ? 4u : fmg_count(fa_page)) - 1u);
    } else if (c >= (int32_t)n) {
        fa_page = (uint8_t)((pg + 1u) % FA_NPAGE);
        fmg_cur[fa_page] = 0;
    } else {
        fmg_cur[pg] = (uint8_t)c;
    }
}

/* a factory patch n was just loaded into track t: what its preset_t does not carry (eng_fmini.c fmini_x_t): the arpeggiator
 * (on or off, with the MODE the ARP button turns on), the LFO and the common modulation, the FX settings of the pop-ups and the keys' octave.
 * The tempo stays the player's. Also the Program Change's way in (ui.c midi_pc_load) */
static const uint8_t FA_XG[12] = {G_RTYPE, G_RSIZE, G_RDAMP, G_DTIME, G_DRREV, G_DFDBK, G_ENGGO, G_CDEPTH, G_CRATE, G_INFO, G_DRLVL, G_MIDI};
static void fa_factory_extras(track_t *t, uint32_t n)
{
    fmini_x_t xs, *x = &xs;
    uint32_t i;
    if (n >= FMINI_NSLOT)
        return;
    fb_extra(n, x);                             /* the slot's record (saved or factory) */
    {   uint8_t bnd, wh, frl, arl, vs;          /* the preset's PITCH BEND range, MOD WHEEL position, RELEASEs, VELOCITY SENS. */
        uint32_t l = fb_pset(n, &bnd, &wh, &frl, &arl, &vs);
        t->mw = wh;
        if (t == &trk[0]) {
            fm_bend_mode = bnd;
            fm_vel_sens = vs;
        }
        if (l >= 4u) {                          /* the saved releases */
            t->frel = (uint8_t)(0x80u | frl);
            t->p[P_REL] = (int16_t)arl;
        } else {                                /* an older preset: the RELEASEs are its DECAY, as they always sounded */
            t->frel = 0;
            t->p[P_REL] = t->p[P_DEC];
        }
    }
    t->p[P_AMODE] = x->arp[0] ? x->arp[1] : 0;
    t->p[P_ARATE] = x->arp[2];
    t->p[P_AOCT] = x->arp[3];
    t->p[P_AGATE] = x->arp[4];
    t->p[P_ASWING] = x->arp[5];
    t->p[P_APROB] = x->arp[6];
    t->p[P_AHOLD] = 0;
    t->p[P_AORDER] = 0;
    t->p[P_LEVEL] = x->level;
    t->p[P_LRATE] = x->lfo[0];
    t->p[P_LWAVE] = x->lfo[1];
    t->p[P_LFADE] = x->lfo[2];
    t->p[P_LSYNC] = x->lfo[3];
    t->p[P_LD_PIT] = x->mod[0];
    t->p[P_LD_AMP] = x->mod[1];
    t->p[P_ED_PIT] = x->mod[2];
    if (t != &trk[0])
        return;
    for (i = 0; i < 12u; i++)
        song.g[FA_XG[i]] = (int16_t)clamp(x->fx[i], GP[FA_XG[i]].min, GP[FA_XG[i]].max);
    song.octave = x->oct;
    fa_ar_last = x->arp[1] ? x->arp[1] : 1u;
}

/* SAVE: the track's sound (its patch, the knobs, the sends, the arpeggiator, LFO, FX, octave) as slot k's record, with
 * the name; the steps are not in a preset. 0 = saved (the RAM list shows it at once) */
static int fa_save_slot(uint32_t k, const char *name)
{
    static const uint8_t ENV[4] = {P_ATK, P_DEC, P_SUS, P_REL};
    track_t *t = TSEL;
    uint32_t tr = (uint32_t)(t - trk), n = 0, i, nl = 0;
    uint8_t rec[FB_SLOT], patch[FG_SIZE], par[18], nb[12];
    fmini_x_t x;
    if (k >= FMINI_NSLOT)
        return -1;
    memset(&x, 0, sizeof x);
    x.arp[0] = t->p[P_AMODE] != 0;
    x.arp[1] = (uint8_t)t->p[P_AMODE];
    x.arp[2] = (uint8_t)t->p[P_ARATE];
    x.arp[3] = (uint8_t)t->p[P_AOCT];
    x.arp[4] = (uint8_t)t->p[P_AGATE];
    x.arp[5] = (uint8_t)t->p[P_ASWING];
    x.arp[6] = (uint8_t)t->p[P_APROB];
    x.lfo[0] = (uint8_t)t->p[P_LRATE];
    x.lfo[1] = (uint8_t)t->p[P_LWAVE];
    x.lfo[2] = (uint8_t)t->p[P_LFADE];
    x.lfo[3] = (uint8_t)t->p[P_LSYNC];
    x.level = (uint8_t)t->p[P_LEVEL];
    x.mod[0] = (int8_t)t->p[P_LD_PIT];
    x.mod[1] = (int8_t)t->p[P_LD_AMP];
    x.mod[2] = (int8_t)t->p[P_ED_PIT];
    for (i = 0; i < 12u; i++)
        x.fx[i] = (uint8_t)clamp(song.g[FA_XG[i]], 0, 255);
    x.oct = (int8_t)song.octave;
    for (i = 0; i < 8u; i++)
        par[i] = (uint8_t)(int8_t)t->p[P_E0 + i];
    for (i = 0; i < 4u; i++)
        par[8 + i] = (uint8_t)t->p[ENV[i]];
    par[12] = (uint8_t)(int8_t)t->p[P_ED_FLT];
    par[13] = t->p[P_VOICE] == V_POLY ? 0u : 1u;   /* the factory's meaning: 1 = MONO (legato too), 0 = POLY (2.6.2: MONO was saved as POLY) */
    for (i = 0; i < 4u; i++)
        par[14 + i] = (uint8_t)(clamp(t->p[P_DIST + i], 0, 127) + 1);
    memcpy(patch, fmini_patch[tr], FG_SIZE);
    if (tempo_lock) {                                     /* TEMPO LOCK: the preset is saved with the tempo it is heard at */
        fmini_patch[tr][FG_BPML] = patch[FG_BPML] = (uint8_t)(song.g[G_BPM] & 127);   /* (the audio does not read them) */
        fmini_patch[tr][FG_BPMH] = patch[FG_BPMH] = (uint8_t)(song.g[G_BPM] >> 7);
    }
    while (nl < 12u && name[nl]) {
        nb[nl] = (uint8_t)name[nl];
        nl++;
    }
    n = fr_put(rec, FB_SLOT, n, FR_NAME, nb, nl);
    n = fr_put(rec, FB_SLOT, n, FR_PATCH, patch, FG_SIZE);
    n = fr_put(rec, FB_SLOT, n, FR_EXTRA, (const uint8_t *)&x, sizeof x);
    n = fr_put(rec, FB_SLOT, n, FR_PARAM, par, sizeof par);
    {   const uint8_t ps[5] = {(uint8_t)(fm_bend_mode & 3u), (uint8_t)(t->mw & 127u), (uint8_t)FMINI_FREL(t),
                               (uint8_t)(t->p[P_REL] & 127), (uint8_t)(fm_vel_sens & 1u)};   /* as they are now */
        n = fr_put(rec, FB_SLOT, n, FR_PSET, ps, sizeof ps);
    }
    if (!n)
        return -1;
    return fb_write(k, rec, n);                       /* flash (fmini_bank.c), or the host's RAM copy */
}

/* PRESETS: the previous / next patch of the list (factory F1..F8, then the saved ones), round; in the SAVE dialog the slot */
static void fa_preset(int32_t s)
{
    track_t *t = TSEL;
    uint32_t cur, nx;
    if (fa_sv) {
        uint32_t m = fa_sv_n();                           /* AURA Keys: the presets and the NEW slot after them */
        fa_sv_slot = (uint8_t)((fa_sv_slot % m + m + (s > 0 ? 1u : m - 1u)) % m);
        return;                                           /* (2.5.1, the owner's: the name stays, only the slot moves) */
    }
    /* the presets in the list (AURA Keys: 0..fb_count()-1): the one shown, or the patch the track came from (OWN) */
    cur = t->p[P_E7] >= 0 && t->p[P_E7] < (int32_t)FMINI_NSLOT ? (uint32_t)t->p[P_E7] : fa_base % FMINI_NSLOT;
    {   /* one preset per detent, however fast they came (s: the detents since the last frame, signed); round */
        int32_t m = (int32_t)fb_count(), i = ((int32_t)cur % m + s) % m;
        nx = (uint32_t)(i < 0 ? i + m : i);
    }
    t->user = 0;
    apply_preset_to(t, nx);
    t->p[P_E7] = (int16_t)nx;
    fa_factory_extras(t, nx);                         /* its arpeggiator, LFO, FX settings and octave */
    fmini_poll();
}

/* a page button: the tap opens it */
/* the delay pop-up's TAP TEMPO (the SCL button): the time between two taps is the delay TIME (taps further apart than 1.4 s start again) */
static uint32_t fa_tap_t;
static void fa_tap(void)
{
    uint32_t now = fm1_ms, dt = now - fa_tap_t;
    fa_tap_t = now;
    if (dt >= 100u && dt <= 1400u) {
        int32_t v, best = 0, bd = 1 << 30;
        for (v = 0; v < 128; v++) {                       /* the TIME knob value whose milliseconds are the nearest */
            int32_t d = dly_ms(v) - (int32_t)dt;
            d = d < 0 ? -d : d;
            if (d < bd) {
                bd = d;
                best = v;
            }
        }
        song.g[G_DRREV] = (int16_t)best;
        fmg_gdirty = 1;
    }
}

/* FACTORY RESET's YES: every saved preset forgotten (fmini_bank.c fb_reset_all), GLOBAL's settings as they come, saved;
 * the sound playing is its slot's factory preset again */
static void fa_factory_reset(void)
{
    track_t *t = TSEL;
    uint32_t cur = fa_cur_slot();
    int rc = fb_reset_all();
    fa_cfg_defaults();
    fa_clk_apply();
    fa_cfg_dirty = 1;
    fa_cfg_save();
    bk_clear();                                           /* (the banks too: everything back) */
#if BOARD_SMK37
    memset(drums_pat, 0, sizeof drums_pat);
#endif
    bk_store();
    panic_req |= 1u;                                      /* (the notes held: none may hang) */
    t->user = 0;
    apply_preset_to(t, cur);
    t->p[P_E7] = (int16_t)cur;
    fa_factory_extras(t, cur);
    fmini_poll();
    str_cpy(fa_msg, rc == 0 ? "RESET DONE" : "RESET ERROR", 16);
    fa_msg_until = fm1_ms + 1500u;
    ui.force = 1;
}

static void fa_buttons(uint32_t pressed)
{
    static const uint8_t PG_BTN[5] = {B_LFO, B_EDIT, B_SCL, B_FX, B_ENV};   /* (GLO: global, ARP, SEQ, REC, PLAY: their own) */
    uint32_t i;
    if (fa_gl == 6u && pressed) {                         /* SUPPORT: any key goes back to GLOBAL */
        fa_gl = 1u;
        fa_gl_row = FA_GL_SUP;
        return;
    }
    if (fa_gl == 8u && pressed) {                         /* FACTORY RESET's question: SAVE on YES resets, on NO goes back;
                                                           * any other key goes back to GLOBAL */
        if (((pressed >> panel.btn[B_SAVE]) & 1u) && fa_fr_yes) {
            fa_factory_reset();
            fa_gl_close();                                 /* (the RESET DONE message shows over the page) */
            return;
        }
        fa_gl = 1u;
        fa_gl_row = FA_GL_FR;
        return;
    }
    if (fa_gl == 5u && pressed) {                         /* MIDI MONITOR: any key goes back to MIDI SETTINGS, and does nothing else */
        fa_mon_close();
        return;
    }
    if (fa_tp && pressed) {                               /* TAP TEMPO: EDIT taps; any other button closes it, and does nothing else */
        if (pressed == 1u << panel.btn[B_EDIT])
            fa_tp_tap();
        else
            fa_tp = 0;
        return;
    }
    if ((pressed >> panel.btn[B_HOME]) & 1u) {            /* HOME: the first screen, FILT; the pop-ups close */
#if BOARD_SMK37
        if (!bk_on)                                       /* (banks mode on: a tap changes the bank, on release: fa_bk_patch) */
#endif
            fa_home();
        return;
    }
    {   /* GLO held 0.5 s (1.23.0, the owner's): ABOUT, from anywhere (the press did its tap first; the list's
         * cursor on ABOUT, so GLO or an encoder goes back to it) */
        static uint8_t fa_glo_down;
        static uint32_t fa_glo_t0;
        if ((pressed >> panel.btn[B_GLO]) & 1u) {
            fa_glo_down = 1;
            fa_glo_t0 = fm1_ms;
        } else if (fa_glo_down) {
            if (!((fm1_in.buttons >> panel.btn[B_GLO]) & 1u))
                fa_glo_down = 0;
            else if ((uint32_t)(fm1_ms - fa_glo_t0) >= 500u) {
                fa_glo_down = 0;
                fa_sv = 0;
                fa_ar = 0;
                fa_sc = 0;
                fa_sq = 0;
                fa_sq_rec = 0;
                fa_gl_row = FA_GL_ABT;                     /* (ABOUT's row) */
                fa_gl = 3u;
            }
        }
    }
    if ((pressed >> panel.btn[B_GLO]) & 1u) {             /* GLO: the global pop-up; inside a list, one level back */
        fa_sv = 0;
        fa_ar = 0;
        fa_sc = 0;
        fa_sq = 0;
        fa_sq_rec = 0;
        if (!fa_gl) {
            fa_gl = 1;
            fa_gl_row = 0u;
        } else if (fa_gl == 2u)
            fa_gl = 4u;                                    /* MIDI CC -> MIDI SETTINGS (its row kept) */
        else if (fa_gl == 4u || fa_gl == 3u) {             /* MIDI SETTINGS / ABOUT -> GLOBAL */
            fa_gl_row = fa_gl == 3u ? FA_GL_ABT : 0u;
            fa_gl = 1;
        } else
            fa_gl_close();
        return;
    }
    {   /* ARP: a tap turns the arpeggiator on / off (the button lights); held, HOLD on / off. The pop-up shows it.
         * With the pop-up closed and the arpeggiator on, a tap only opens the pop-up: the arpeggio stays on */
        uint32_t down = (fm1_in.buttons >> panel.btn[B_ARP]) & 1u;
        if ((pressed >> panel.btn[B_ARP]) & 1u) {
            fa_arp_down = 1;
            fa_arp_done = 0;
            fa_arp_t0 = fm1_ms;
        }
        if (fa_arp_down) {
            if (!down) {
                fa_arp_down = 0;
                if (!fa_arp_done) {                           /* the tap */
                    track_t *t = TSEL;
                    if (!(t->p[P_AMODE] && !fa_ar)) {         /* (not: on, and off the pop-up: that tap only opens it) */
                        if (t->p[P_AMODE]) {
                            fa_ar_last = (uint8_t)t->p[P_AMODE];
                            t->p[P_AMODE] = 0;
                        } else {
                            t->p[P_AMODE] = fa_ar_last ? fa_ar_last : 1;
                        }
                    }
                    fa_arp_show();
                }
            } else if (!fa_arp_done && (uint32_t)(fm1_ms - fa_arp_t0) >= 450u) {   /* the hold */
                fa_arp_done = 1;
                TSEL->p[P_AHOLD] = (int16_t)!TSEL->p[P_AHOLD];
                fa_arp_show();
            }
        }
    }
    {   /* REC: a tap arms / disarms it (it lights; the next notes go into the SEQ slots). Held (HOLD REC TO CLEAR) empties
         * the sequence, and the release is then no tap */
        uint32_t down = (fm1_in.buttons >> panel.btn[B_REC]) & 1u;
        if ((pressed >> panel.btn[B_REC]) & 1u) {
            fa_rec_down = 1;
            fa_rec_done = 0;
            fa_rec_t0 = fm1_ms;
        }
        if (fa_rec_down) {
            if (!down) {
                fa_rec_down = 0;
                if (!fa_rec_done) {                           /* the tap */
                    fa_sq_rec = (uint8_t)!fa_sq_rec;
                    if (fa_sq_rec) {
                        fa_sq_cur = 0;
                        fa_sq_fresh = 1;
#if BOARD_SMK37
                        fa_sq_dfresh = 1;
                        fa_sq_last = 0;
#endif
                        fa_sv = 0;
                        fa_ar = 0;
                        fa_sc = 0;
                        fa_gl_close();
                        fa_sq = 1;
                    }
                }
            } else if (!fa_rec_done && (uint32_t)(fm1_ms - fa_rec_t0) >= 700u) {   /* HOLD REC TO CLEAR */
                fa_rec_done = 1;
                fa_seq_clear();
            }
        }
    }
    if ((pressed >> panel.btn[B_PLAY]) & 1u)              /* PLAY / STOP the sequence */
        transport_req = (song.playing || transport_req == 1u) ? 2u : 1u;
    {   /* SEQ. Outside the sequencer, a press (not the release) opens its grid, with the word SEQUENCER for 0.5 s, and
         * holding does nothing more. Inside the grid: a tap (decided on release) closes it, and a hold (450 ms) opens the
         * settings pop-up (MODE, RATE, GATE, TEMPO). On the settings pop-up, a press goes back to the grid */
        uint32_t down = (fm1_in.buttons >> panel.btn[B_SEQ]) & 1u;
        if ((pressed >> panel.btn[B_SEQ]) & 1u) {
            fa_seq_down = 1;
            fa_seq_done = 1;                              /* (set below when a hold or a tap is still to come) */
            fa_seq_t0 = fm1_ms;
            if (fa_sc) {                                  /* the settings pop-up: back to the grid */
                fa_sc = 0;
                fa_sq = 1;
                fa_sq_title_until = 0;
            } else if (!fa_sq) {                          /* outside the sequencer: its grid opens now */
                fa_sv = 0;
                fa_ar = 0;
                fa_gl_close();
                fa_sq = 1;
                fa_sq_title_until = fm1_ms + 500u;
            } else {                                      /* inside the grid: a tap closes it, a hold opens the settings */
                fa_seq_done = 0;
            }
        }
        if (fa_seq_down) {
            if (!down) {
                fa_seq_down = 0;
                if (!fa_seq_done) {                       /* the tap inside the grid: it closes */
                    fa_sq = 0;
                    fa_sq_rec = 0;
                }
            } else if (!fa_seq_done && (uint32_t)(fm1_ms - fa_seq_t0) >= 450u) {   /* the hold inside the grid */
                fa_seq_done = 1;
                fa_sq = 0;
                fa_sq_rec = 0;
                fa_sc = 1;
                fa_sc_row = 0;
            }
        }
    }
    if ((pressed >> panel.btn[B_SAVE]) & 1u) {            /* SAVE: open the dialog; again: write */
        fa_ar = 0;
        fa_sc = 0;
        fa_sq = 0;
        fa_sq_rec = 0;
        fa_gl_close();
        if (fa_sv)
            fa_sv_press();
        else
            fa_sv_open();
        return;
    }
    if (fmg_fx == 2u && ((pressed >> panel.btn[B_SCL]) & 1u)) {   /* the delay pop-up: SCL taps the tempo, it does not leave */
        fa_tap();
        pressed &= ~(1u << panel.btn[B_SCL]);
    }
    for (i = 0; i < 5u; i++)
        if ((pressed >> panel.btn[PG_BTN[i]]) & 1u) {
            if (PG_BTN[i] == B_EDIT && fa_page == 3u) {   /* EDIT on FILT: PRESET SETTINGS, the list; EDIT again closes it */
                fa_gl = fa_gl == 7u ? 0u : 7u;
                fmg_cur[7] = 0u;
                fa_sv = 0;
                fa_ar = 0;
                fa_sc = 0;
                fa_sq = 0;
                fa_sq_rec = 0;
                continue;
            }
            if (PG_BTN[i] == B_FX && fa_page == 6u) {     /* FX again: round the four pop-ups, then back to the page */
                fa_sv = 0;
                fa_ar = 0;
                fa_sc = 0;
                fa_sq = 0;
                fa_sq_rec = 0;
                fa_gl_close();
                fmg_fx = (uint8_t)((fmg_fx + 1u) % 5u);
                if (!fmg_fx)
                    fa_cfg_save();
                continue;
            }
            fmg_fx = 0;
            fa_sv = 0;                                    /* a page button cancels the dialog */
            fa_ar = 0;
            fa_sc = 0;
            fa_sq = 0;
            fa_sq_rec = 0;
            fa_gl_close();
            if (PG_BTN[i] == B_ENV) {
                fa_env_last = (uint8_t)(fa_page == 4u ? 5u : 4u);
                fa_goto(fa_env_last);
            } else {
                static const uint8_t TO[5] = {0, 3, 1, 6, 4};      /* LFO CTRL, EDIT FILT, SCL OSC (again: MIX), FX, ENV */
                fa_goto(PG_BTN[i] == B_SCL && fa_page == 1u ? 2u : TO[i]);
            }
        }
    if ((pressed >> panel.btn[B_OCTDN]) & 1u)
        song.octave = song.octave > -3 ? song.octave - 1 : song.octave;
    if ((pressed >> panel.btn[B_OCTUP]) & 1u)
        song.octave = song.octave < 3 ? song.octave + 1 : song.octave;
}

/* the instrument is MONO, like the one it follows (one voice: a new key retriggers the contours and glides when GLIDE
 * is on, the lowest key wins), or POLY (CTRL's VOICES: 12 voices); it is part of the preset (P_VOICE is in its record).
 * Whatever else a patch or a record says (LEGATO, UNISON, a factory patch's own) plays MONO */
static void fa_mono(void)
{
    uint32_t i;
    for (i = 0; i < NTRK; i++) {
        if (trk[i].p[P_VOICE] != V_POLY)
            trk[i].p[P_VOICE] = V_MONO;
        trk[i].p[P_PRIO] = 1;
    }
}

/* a reset (fb_rs_apply) changes the preset's record in flash; the track that shows it keeps the old values in RAM,
 * so it is loaded again here (only the FMINI track on its own preset, or every reset of all of them) */
static void fa_reload_reset(void)
{
    track_t *t = TSEL;
    uint32_t cur;
    if (t->eng_req != ENGI_FMINI)
        return;
    cur = t->p[P_E7] >= 0 && t->p[P_E7] < (int32_t)FMINI_NSLOT ? (uint32_t)t->p[P_E7] : FMINI_NSLOT;
    if (cur >= FMINI_NSLOT || (fb_rs_k != FB_RS_ALL && cur != fb_rs_k))
        return;
    apply_preset_to(t, cur);
    t->p[P_E7] = (int16_t)cur;
    fa_factory_extras(t, cur);
}

#if BOARD_SMK37
/* ------------------------------------------------ the SMK-37's extras --- *
 * (smk37-port.yaml, the owner's choices) The 16 pads are the UI's (smk_input.h smk_pad_ui): a preset picker, the 16
 * presets of the page that holds the loaded one, dim blue (the loaded one bright white), a pad
 * loads its preset; in the SEQ pop-up they show 16 of its 64 slots (the page of the step that plays, or of the slot a
 * take writes next) in the pop-up's colours. FADER BANK: the faders set the four knobs of A.ENV (the default), F.ENV,
 * MIX, or the page on the screen (its four knobs, the FM-1's K1..K4); KNOB BANK: K5..K8 set the four knobs of FILT (the
 * default), CTRL (LFO), FX, or the page on the screen. Each press shows a pop-up naming the bank for 1.2 s; the button
 * is lit off its default. < / >: the previous / next preset; held 1 s, ten a second. K1 (MASTER) turned: the MASTER
 * VOLUME pop-up. */
#define FA_BANK_SCREEN 3u                                 /* the fourth bank of both: the page on the screen */
static uint8_t fa_fbank, fa_fbank_new = 1;                /* 0 A.ENV, 1 F.ENV, 2 MIX, 3 the screen */
static const uint8_t FA_FB_PAGE[3] = {5u, 4u, 2u};
static const char *const FA_FB_NAME[4] = {"AMP ENV", "FILTER ENV", "MIXER", "Screen Knobs"};
static uint8_t fa_kbank = FA_BANK_SCREEN;                                 /* 0 FILT, 1 CTRL (LFO), 2 FX, 3 the screen */
static const uint8_t FA_KB_PAGE[3] = {3u, 0u, 6u};
static const char *const FA_KB_NAME[4] = {"FILTER", "LFO", "FX", "Screen Knobs"};
static uint32_t fa_kbank_page(void)                       /* the page K5..K8 set */
{
    return fa_kbank >= FA_BANK_SCREEN ? fa_base_page() : FA_KB_PAGE[fa_kbank];
}

static uint32_t fa_ctl_of(uint32_t pg, uint32_t i)       /* page pg's control i -> the control number (fa_ctl_apply) */
{
    uint32_t p, n = 0;
    for (p = 0; p < pg; p++)
        n += fmg_count(p) - (p == 0u);                   /* (as fa_ctl_loc) */
    return n + i;
}

/* the four faders on the bank's page (main.c calls it each frame); a fader takes over only once it moves (also after a
 * bank change), so nothing jumps; one moved shows its page (when no pop-up is up) */
static void fa_smk_faders(void)
{
    static uint8_t last[4] = {0xFF, 0xFF, 0xFF, 0xFF};
    if (bk_pads()) {                                      /* AURA PAD: the faders are the presets' (after it each waits to move) */
        fa_fbank_new = 1;
        return;
    }
    uint32_t i, scr = fa_fbank >= FA_BANK_SCREEN, pg = scr ? fa_base_page() : FA_FB_PAGE[fa_fbank % 3u];
    if (fa_fbank_new) {
        fa_fbank_new = 0;
        for (i = 0; i < 4u; i++)
            last[i] = 0xFF;
    }
    for (i = 0; i < 4u; i++) {
        uint32_t v = fm1_in.fader[i];
        if (last[i] == 0xFF || fm1_in.frames < 200u) {   /* (the first readings settle) */
            last[i] = (uint8_t)v;
            continue;
        }
        if (v == last[i])
            continue;
        last[i] = (uint8_t)v;
        fa_dr_away();
        smk_out_cc(SMK_CC_FADER0 + i, v);                 /* the fader's own CC on MIDI OUT (smk_midi_out.c) */
        if (!fa_gl && !fa_sq && !fa_ar && !fa_sv && !fa_sc && !fmg_fx)
            fa_tmp_show(pg);                              /* its page for 1 s (Screen Knobs: the page before, at once) */
        fmg_force_page = (int8_t)pg;
        fa_ctl_apply(fa_ctl_of(pg, i), v);
        fmg_force_page = (int8_t)fa_page;
        ui.force = 1;
    }
}

/* BANKS (fmini_banks.c), PATCH: held 0.5 s, the banks mode turns on / off. A tap with the mode on goes to the next bank (it
 * is decided on release; with the mode off PATCH is HOME on the press, as it always was). PATCH held, > adds the preset to the
 * bank in use, < removes it, pads 1..5 choose the bank A..E, empty or not (the pop-up says what happened). The sound is not
 * touched: only which preset < and > choose. The flash waits for silence (bk_store_later). */
static char bk_l1[20], bk_l2[20];
static void bk_say(const char *a, const char *b)
{
    str_cpy(bk_l1, a, sizeof bk_l1);
    str_cpy(bk_l2, b, sizeof bk_l2);
    fa_bp_show(bk_l1, bk_l2, 0);
}
static void bk_say_bank(const char *a)                    /* a, and the name of the bank in use with its size */
{
    char t[16];
    uint32_t n;
    bk_title(bk_cur, t);
    n = (uint32_t)str_len(t);
    if (n + 4u < sizeof t && bk_cur < BK_N) {
        t[n] = ' ';
        t[n + 1u] = (char)('0' + bk_cnt[bk_cur]);
        t[n + 2u] = 0;
    }
    bk_say(a, t);
}
static uint8_t bk_pd, bk_done;                             /* PATCH is down; it has done its work (no tap, no hold) */
static uint8_t bk_hint AURA_OWN;                           /* this press has said how the pad sounding is stopped */
static uint8_t bk_tog AURA_OWN;                            /* this press has turned the banks mode on or off */
/* PATCH held and K1 turned: the VOLUME of PRESET SETTINGS, one value a detent, in every bank; not under an open window (K1 does
 * nothing then). It is what this press of PATCH did: no next bank on release, no banks mode, and one it has just switched
 * goes back. The preset counts as edited (the orange dot) and keeps the value only if it is saved */
static void fa_k1_level(void)
{
    int32_t s = k1_patch, v = TSEL->p[P_LEVEL];
    k1_patch = 0;
    if (!s || !bk_pd || fa_gl || fa_sv || fa_sq || fa_ar || fa_sc)
        return;
    bk_done = 1;
    if (bk_tog) {
        bk_tog = 0;
        bk_on = (uint8_t)!bk_on;
        bk_store_later();
    }
    fmg_turn(7u, 0u, s, EN_ALGO);
    if (TSEL->p[P_LEVEL] != v) {
        fmini_own_ok &= (uint8_t)~1u;                     /* (as fmg_commit: the track's own sound from here) */
        fmini_slot[0] = FMINI_OWN;
        TSEL->p[P_E7] = FMINI_OWN;
    }
    fa_mv_pre = 1;
    fa_mv_until = (fm1_ms + 1200u) | 1u;
    fa_bp_until = 0;                                      /* (one pop-up at a time: the newest) */
}
static int fa_pad8(void) { return bk_pd && !bk_done && !pads_used && pads_tone >= 0 && !bk_pads(); }   /* pad 8 would stop the pad now */
static void fa_bk_patch(uint32_t pressed)
{
    static uint32_t t0;
    uint32_t down = (fm1_in.buttons >> panel.btn[B_HOME]) & 1u, hit = (pressed >> panel.btn[B_HOME]) & 1u;
    if (hit) {
        bk_pd = 1;
        bk_done = 0;
        bk_tog = 0;
        bk_hint = 0;
        t0 = fm1_ms;
        pads_used = 0;
    }
    fa_k1_level();
    if (bk_pd && !down && !hit) {                          /* let go */
        bk_pd = 0;
        if (!bk_done && bk_on && !fa_gl && !fa_sv && !fa_sq && !fa_ar && !fa_sc) {   /* a tap, the mode on: the next bank */
            uint32_t i, b = bk_cur;
            for (i = 1; i <= BK_N + 1u; i++) {                 /* (A..E with presets in them, then AURA PAD, DRUM KIT) */
                uint32_t nb = (b + i) % (BK_N + 2u);
                if (nb >= BK_PADS || bk_cnt[nb]) {
                    bk_cur = (uint8_t)nb;
                    break;
                }
            }
            bk_store_later();
            bk_say_bank("BANK");
        } else if (!bk_done && bk_on)
            fa_home();                                    /* (a pop-up is up: PATCH closes it, as with the mode off) */
    } else if (fa_pad8() && !bk_hint && (uint32_t)(fm1_ms - t0) >= 250u) {   /* held, a pad sounding under the bank: what stops it */
        char t[12];
        bk_hint = 1;
        (void)fa_pad_tag(t);
        str_cpy(t + str_len(t), " ON", 4);
        bk_say(t, "PAD 8: STOP");
    } else if (bk_pd && !bk_done && pads_used)
        bk_done = 1;                                      /* (a key has set the pad's tone: no tap, no hold) */
    else if (bk_pd && !bk_done && (uint32_t)(fm1_ms - t0) >= (pads_tone >= 0 && !bk_pads() ? 1500u : 500u)) {   /* held: the mode (a pad
                                                           * sounding under it: later, so there is time for a key) */
        bk_done = 1;
        bk_tog = 1;
        bk_on = (uint8_t)!bk_on;
        bk_store_later();
        fa_pp_pend = -1;
        if (bk_on)
            bk_say_bank("BANKS ON");
        else
            bk_say("BANKS OFF", "ALL PRESETS");
    }
    if (bk_pads() && bk_pd && (((pressed >> SMK_BTN_RIGHT) | (pressed >> SMK_BTN_LEFT)) & 1u))
    {                                                     /* AURA PAD: its level */
        uint32_t l = fa_pad_level();
        bk_done = 1;
        l = (pressed >> SMK_BTN_RIGHT) & 1u ? (l < 10u ? l + 1u : l) : l ? l - 1u : l;
        bk_plev = (uint8_t)(l + 1u);
        pads_level = (uint8_t)l;
        bk_store_later();
        ui.force = 1;
    }
    if (bk_drums() && bk_pd && (((pressed >> SMK_BTN_RIGHT) | (pressed >> SMK_BTN_LEFT)) & 1u)) {   /* DRUM KIT: its level */
        uint32_t l = fa_dr_level();
        bk_done = 1;
        l = (pressed >> SMK_BTN_RIGHT) & 1u ? (l < 10u ? l + 1u : l) : l ? l - 1u : l;
        bk_dlev = (uint8_t)(l + 1u);
        drums_level = (uint8_t)l;
        fa_dr_t = 0;
        bk_store_later();
        ui.force = 1;
    }
    if (bk_pd && down && !bk_done && !fa_gl && !fa_sv && !fa_sq && !fa_ar && !fa_sc &&
        (((pressed >> SMK_BTN_RIGHT) & 1u) || ((pressed >> SMK_BTN_LEFT) & 1u))) {   /* held PATCH + > / <: add / remove */
        uint32_t cur = fa_cur_slot(), rc;
        bk_done = 1;
        if ((pressed >> SMK_BTN_RIGHT) & 1u) {
            rc = bk_add(cur);
            if (!rc)
                bk_store_later();
            bk_say_bank(rc == 0u ? "ADDED" : rc == 1u ? "BANK FULL" : rc == 2u ? "ALREADY IN" : "NOT IN LIST");
        } else {
            rc = bk_del(cur);
            if (!rc)
                bk_store_later();
            bk_say_bank(rc == 0u ? "REMOVED" : "NOT IN BANK");
        }
    }
}
/* PATCH held and pads 1..5: the bank A..E in use, an empty one too (so every bank can be filled on the keyboard); pad 6: AURA
 * PAD, pad 7: DRUM KIT, turning the banks mode on (they are nothing without it). The other pads do nothing then. 1: PATCH has the pads, no preset is loaded */
static int fa_bk_pads(uint32_t hits)
{
    uint32_t b;
    if (!bk_pd)
        return 0;
    if (!bk_done && ((hits >> 7) & 1u) && pads_tone >= 0) {   /* pad 8: the pad that sounds stops, from any bank */
        bk_done = 1;
        pads_cmd = 2u;
        bk_say("AURA PAD", "OFF");
        return 1;
    }
    if (!bk_done && !fa_gl && !fa_sv && !fa_sq && !fa_ar && !fa_sc)
        for (b = 0; b <= BK_DRUMS; b++)
            if ((hits >> b) & 1u) {
                bk_done = 1;
                bk_cur = (uint8_t)b;
                if (b >= BK_PADS)
                    bk_on = 1;
                bk_store_later();
                bk_say_bank("BANK");
                break;
            }
    return 1;
}

/* ---- the AURA PAD bank (aura_pads.c): < and > and the pads choose the pad, a key its tone (the same tone again: it stops).
 * PATCH works as in the other banks, PLAY starts and stops the sequence; the other buttons, the knobs and the faders do nothing, so no preset can change unseen.
 * K1 stays the MASTER VOLUME. */
static void fa_pads_sync(void)                             /* main loop, every pass: the bank entered or left */
{
    static int8_t shown = -2;
    int on = bk_pads();
    if (bk_pad >= AURA_NPAD)
        bk_pad = 0;
    pads_level = (uint8_t)fa_pad_level();
    if (on != (int)pads_on) {
        if (on) {
            fa_sv = fa_ar = fa_sc = fa_sq = fa_sq_rec = fa_tp = 0;
            fa_gl = 0;
            fmg_fx = 0;
            fa_pp_pend = -1;
            fa_pp_until = 0;
            pads_sel = bk_pad;
            panic_req |= 1u;                               /* (the notes held end: their keys are tones now) */
        }
        pads_on = (uint8_t)on;                             /* (left: the pad goes on) */
        ui.force = 1;
    }
    if (pads_tone != shown) {
        shown = pads_tone;
        ui.force = 1;
    }
}
static void fa_pads_input(uint32_t pressed)
{
    static uint32_t next, t0;
    uint32_t hits, p, lr = (1u << SMK_BTN_RIGHT) | (1u << SMK_BTN_LEFT);
    int32_t d = ((pressed >> SMK_BTN_RIGHT) & 1u) ? 1 : ((pressed >> SMK_BTN_LEFT) & 1u) ? -1 : 0, st;
    smk_pad_ui = 1;
    fa_bk_patch(pressed);
    if ((pressed >> panel.btn[B_PLAY]) & 1u)               /* the sequence stops and starts from here too */
        transport_req = (song.playing || transport_req == 1u) ? 2u : 1u;
    fa_mv_poll();
    for (p = 0; p < 4u; p++)
        (void)panel_enc(EN_K1 + p);
    (void)panel_enc(EN_PRESET);
    (void)panel_enc(EN_SELECT);
    (void)panel_enc(EN_ALGO);
    if (d) {
        t0 = fm1_ms;
        next = fm1_ms + 660u;
    } else if ((fm1_in.buttons & lr) && (int32_t)(fm1_ms - next) >= 0) {   /* held: they run on, as on the presets */
        next += fa_lr_rate(fm1_ms - t0, &st);
        d = (fm1_in.buttons >> SMK_BTN_RIGHT) & 1u ? 1 : -1;
    }
    if (d && !bk_pd) {
        bk_pad = (uint8_t)((bk_pad + (d > 0 ? 1u : AURA_NPAD - 1u)) % AURA_NPAD);
        ui.force = 1;
    }
    fm1_irq_off();
    hits = smk_pad_hits;
    smk_pad_hits = 0;
    fm1_irq_on();
    if (hits && !fa_bk_pads(hits))
        for (p = 0; p < SMK_NPAD; p++)
            if (((hits >> p) & 1u) && bk_pad / 16u * 16u + p < AURA_NPAD) {
                bk_pad = (uint8_t)(bk_pad / 16u * 16u + p);
                ui.force = 1;
            }
    if (bk_pad != pads_sel && !(fm1_in.buttons & lr)) {   /* chosen (let go): it crosses in if a tone sounds */
        pads_sel = bk_pad;
        pads_cmd = 1u;
        bk_store_later();
    }
}

/* ---- the DRUM KIT bank (aura_drums.c): the pads are struck in the audio interrupt; here only < and > (the rows change places) */
static void fa_drums_sync(void)                            /* main loop, every pass */
{
    static uint8_t was AURA_OWN, view AURA_OWN;
    uint8_t on = (uint8_t)bk_drums(), v = (uint8_t)fa_dr_view();
    drums_kit = bk_dkit;
    drums_level = (uint8_t)fa_dr_level();
    drums_rec = on && fa_sq_rec;
    fa_dr_poll();
    if (drums_new) {                                       /* the sequence's drums changed: kept when all is quiet */
        drums_new = 0;
        bk_store_later();
        ui.force = 1;
    }
    if (on != was) {
        was = on;
        fa_pp_pend = -1;
        fa_pp_until = 0;
        fa_dr_t = 0;
        ui.force = 1;
    }
    drums_hold = 1u << panel.btn[B_HOME];
    drums_on = on && !fa_sv && fb_rs_state() != FB_RS_ASK && fb_rs != FB_RS_OK;   /* (the SAVE dialog's pads are its slots) */
    if (v != view) {
        view = v;
        ui.force = 1;
    }
}

static void fa_smk_input(uint32_t pressed)
{
    static uint32_t lr_t0, lr_next;
    static int32_t lr_dir;
    uint32_t hits, p, cur;
    int32_t d = ((pressed >> SMK_BTN_RIGHT) & 1u) ? 1 : ((pressed >> SMK_BTN_LEFT) & 1u) ? -1 : 0;
    smk_pad_ui = 1;
    fa_bk_patch(pressed);
    if (((fm1_in.buttons >> panel.btn[B_HOME]) & 1u) && d)   /* PATCH held: < and > are the bank's add / remove, not a step */
        d = 0;
    if (bk_drums() && !fa_sv) {
        if (d && !fa_gl && !fa_sq && !fa_ar && !fa_sc) {
            bk_dkit ^= 1u;
            drums_kit = bk_dkit;
            fa_dr_t = 0;
            bk_store_later();
            ui.force = 1;
        }
        d = 0;
    }
    fa_mv_poll();
    fa_tmp_poll();
    if ((pressed >> SMK_BTN_FADER_BANK) & 1u) {            /* FADER BANK: A.ENV -> F.ENV -> MIX -> the screen, its pop-up */
        fa_fbank = (uint8_t)((fa_fbank + 1u) % 4u);
        fa_fbank_new = 1;
        fa_bp_show("Faders:", FA_FB_NAME[fa_fbank], fa_fbank == 0u);
    }
    if ((pressed >> SMK_BTN_KNOB_BANK) & 1u) {             /* KNOB BANK: FILT -> CTRL (LFO) -> FX -> the screen, its pop-up */
        fa_kbank = (uint8_t)((fa_kbank + 1u) % 4u);
        fa_bp_show("Knobs K2-K5:", FA_KB_NAME[fa_kbank], fa_kbank == FA_BANK_SCREEN);
    }
    /* < / >: the previous / next preset; held 0.66 s, they run on and speed up (fa_lr_rate: 10, then 20 a second). They only choose: the
     * pop-up shows the slot they have reached and it is loaded when the button is let go (in the SAVE dialog they move
     * its slot at once, as PRESETS does) */
    if (fa_gl || fa_sq || fa_ar || fa_sc) {               /* (a pop-up opened meanwhile: the run is dropped) */
        if (fa_pp_pend >= 0)
            fa_pp_until = 0;
        fa_pp_pend = -1;
    }
    if (d) {
        lr_dir = d;
        lr_t0 = fm1_ms;
        lr_next = fm1_ms + 660u;
    } else if (lr_dir && !((fm1_in.buttons >> (lr_dir > 0 ? SMK_BTN_RIGHT : SMK_BTN_LEFT)) & 1u)) {
        lr_dir = 0;
        if (fa_pp_pend >= 0) {                            /* let go: the slot reached is loaded */
            int32_t k = fa_pp_pend, c = (int32_t)fa_cur_slot();
            fa_pp_pend = -1;
            if (k != c && !fa_sv)
                fa_preset(k - c);
            ui.force = 1;
        }
    } else if (lr_dir && (int32_t)(fm1_ms - lr_next) >= 0) {
        int32_t st;
        lr_next += fa_lr_rate(fm1_ms - lr_t0, &st);
        d = lr_dir * st;
    }
    if (d && !fa_gl) {
        if (fa_sv)
            fa_preset(d);
        else if (!fa_sq && !fa_ar && !fa_sc) {
            int32_t m = (int32_t)fb_count(), base = fa_pp_pend >= 0 ? fa_pp_pend : (int32_t)fa_cur_slot(), k = base % m + d;
            if (bk_on) {                                  /* banks mode: the bank's presets (an empty bank: nothing moves) */
                k = bk_step(base, d);
                if (k < 0 && !fa_bp_on())
                    bk_say_bank("EMPTY BANK");
                else if (k >= 0)
                    fa_pp_pend = (int16_t)k;
            } else
                fa_pp_pend = (int16_t)(((k % m) + m) % m);
            ui.force = 1;
        }
    }
    if (fa_pp_pend >= 0)
        fa_pp_until = fm1_ms + 1000u;                     /* the pop-up stays while they run */
    fm1_irq_off();
    hits = smk_pad_hits;
    smk_pad_hits = 0;
    fm1_irq_on();
    if (hits && fa_bk_pads(hits))                         /* PATCH held: the bank */
        return;
    if (bk_drums() && !fa_sv)                             /* DRUM KIT: they have played */
        return;
    if (!hits || fa_gl || fa_sq || fa_sc)                 /* (the SEQ's pads show its steps: no action) */
        return;
    cur = fa_sv ? fa_sv_slot : fa_cur_slot();
    for (p = 0; p < SMK_NPAD; p++)
        if ((hits >> p) & 1u) {
            uint32_t k = cur / 16u * 16u + p;             /* pads 1-8 the top row: hardware pads 0..7 */
            if (k >= (fa_sv ? fa_sv_n() : fb_count()))  /* AURA Keys: only the presets in the list (SAVE: and NEW) */
                continue;
            if (fa_sv) {                                  /* the SAVE dialog: the slot it writes */
                fa_sv_slot = (uint8_t)k;                  /* (the name stays: 2.5.1) */
            } else if (k != cur) {
                fa_preset((int32_t)k - (int32_t)cur);
            }
            cur = k;
        }
}

/* the pads' colours, over smk_leds' picture (fa_leds) */
static void fa_pad(uint32_t p, uint32_t rgb, uint32_t lv)   /* lv 0..256 */
{
    padled_set(p, (uint8_t)(((rgb >> 16) & 255u) * lv >> 8), (uint8_t)(((rgb >> 8) & 255u) * lv >> 8),
               (uint8_t)((rgb & 255u) * lv >> 8));
}
static void fa_smk_pads(void)
{
    uint32_t p;
    if ((int32_t)(fm1_ms - padled_hold_until) < 0)        /* (console padtest has them) */
        return;
    if (bk_pads()) {                                      /* AURA PAD: cyan, the chosen one white, amber while it sounds */
        for (p = 0; p < SMK_NPAD; p++) {
            uint32_t k = bk_pad / 16u * 16u + p;
            if (k >= AURA_NPAD)
                fa_pad(p, 0, 0);
            else if (k == bk_pad)
                fa_pad(p, pads_tone >= 0 ? 0xFF9010u : 0xFFFFFFu, 256u);
            else
                fa_pad(p, 0x20C0E0u, 24u);
        }
        return;
    }
    if (bk_drums() && !fa_sv) {                           /* DRUM KIT: a colour a row, white when struck */
        for (p = 0; p < SMK_NPAD; p++) {
            uint32_t t = drums_lit[p];
            if (t && (uint32_t)(fm1_ms - t) < 110u)
                fa_pad(p, 0xFFFFFFu, 256u);
            else {
                drums_lit[p] = 0;
                fa_pad(p, p < 8u ? 0xFF9010u : 0x20C0E0u, 28u);
            }
        }
        return;
    }
    if (fa_sq) {                                          /* the SEQ pop-up: 16 of its 64 slots, as on its grid */
        const track_t *t = TSEL;
        uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), now = song.playing ? t->seq_idx % len : 99u, base;
        base = (now < NSTEP ? now : fa_sq_rec ? fa_sq_cur : 0u) / 16u * 16u;   /* the bank of 16 follows the step that
                                                                                 * plays (stopped: the slot a take writes) */
        for (p = 0; p < SMK_NPAD; p++) {
            uint32_t i = base + p;
            /* (the owner's) each window of 16 its colour: 1..16 blue, 17..32 red, 33..48 yellow, 49..64 green; a step
             * with a note lit in it, the one that plays white, the others (rests, empty) dark */
            static const uint32_t WIN[4] = {0x1E50FFu, 0xFF2010u, 0xFFC000u, 0x18E040u};
            if (i >= NSTEP)
                fa_pad(p, 0, 0);
            else if (i == now)
                fa_pad(p, 0xFFFFFFu, 256u);               /* the step that plays: white */
            else if (i < len && t->step[i].n)
                fa_pad(p, WIN[i / 16u], 128u);            /* a note: its window's colour */
            else if (fa_sq_rec && i == fa_sq_cur && fa_sq_blink())
                fa_pad(p, 0xECE4D0u, 160u);               /* the next slot of the take: cream */
            else
                fa_pad(p, 0, 0);                          /* no note: dark */
        }
        return;
    }
    {
        uint32_t cur = fa_sv ? fa_sv_slot : fa_pp_pend >= 0 ? (uint32_t)fa_pp_pend : fa_cur_slot(), base = cur / 16u * 16u;
        for (p = 0; p < SMK_NPAD; p++) {
            uint32_t k = base + p;
            if (k >= (fa_sv ? fa_sv_n() : fb_count()))  /* AURA Keys: a pad past the list is dark */
                fa_pad(p, 0, 0);
            else
                fa_pad(p, k == cur ? 0xFFFFFFu : 0x1E50FFu, k == cur ? 256u : 20u);   /* (the owner's, 2.5.10) dim blue, the
                                                                                     * chosen one bright white */
        }
    }
}
#endif

static void fa_input(void)
{
    uint32_t pressed = fm1_input_edges(0), k;
    int32_t s;
    (void)fm1_input_note_edges();
    /* any input keeps the screen awake (ui.c scrn.idle, which the idle light show waits 60 s for): a key, a button, a knob.
     * ui_input.c's scr_input does this in Felucca's UI; the FMini-1 screen has its own input, so it does it here */
#if BOARD_SMK37
    k1_patch_take();                                        /* (before PATCH's release is seen: this runs more often than the pot's read) */
    k = panel_took_moved();
    if (k | pressed | fm1_in.notes | fm1_in.buttons)
        scrn.idle = fm1_ms;
    if (fa_restoring()) {
        fa_tf = fa_ed_down = 0;
        k1_patch = 0;
    } else
        pressed = fa_tf_poll(pressed);                      /* EDIT held: TAP TEMPO over the screen */
    if (bk_drums() && !fa_tf && (k || (pressed & ~((1u << panel.btn[B_HOME]) | (1u << SMK_BTN_LEFT) | (1u << SMK_BTN_RIGHT)))))
        fa_dr_away();
#else
    if (panel_took_moved() | pressed | fm1_in.notes | fm1_in.buttons)
        scrn.idle = fm1_ms;
    if (fa_restoring())
        fa_tf = fa_ed_down = 0;
    else
        pressed = fa_tf_poll(pressed);
#endif
    if (fb_rs_state() == FB_RS_ASK || fb_rs == FB_RS_OK) {  /* the restore question (or its progress): nothing else */
        if (fb_rs == FB_RS_ASK) {
            if ((s = panel_enc(EN_ALGO)) != 0)
                fb_rs_yes = s > 0;
            {   static const uint8_t RS_BTN[5] = {B_LFO, B_EDIT, B_SCL, B_FX, B_ENV};   /* the page buttons: NO */
                for (k = 0; k < 5u; k++)
                    if ((pressed >> panel.btn[RS_BTN[k]]) & 1u)
                        fb_rs = FB_RS_NO;
            }
            if ((pressed >> panel.btn[B_SAVE]) & 1u) {
                fb_rs = fb_rs_yes ? FB_RS_OK : FB_RS_NO;
                if (fb_rs == FB_RS_OK && fb_rs_k != FB_NSLOT) {                        /* a reset: done here, at YES */
                    if (fb_rs_apply() != 0)
                        fb_rs = FB_RS_NO;
                    else
                        fa_reload_reset();
                }
            }
            fb_rs_touch();
            ui.force = 1;
        }
        (void)panel_enc(EN_SELECT);
        (void)panel_enc(EN_PRESET);
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        return;
    }
    midi_take();                                            /* MIDI IN notes */
    midi_pc_poll();                                         /* Program Change: a patch */
    fmini_poll();                                            /* SLOT turned: its patch */
    settings_later_poll();
    bk_poll();
    if (TSEL->eng_req != ENGI_FMINI) {                       /* an old autosave: the instrument is FMINI */
        set_engine_of(TSEL, ENGI_FMINI);
        apply_preset_to(TSEL, 0);
        fmini_poll();
    }
    song.sel = 0;
    fa_mono();
    fmg_glide_sync();                                       /* the patch's GLIDE switch and time -> the track's */
    fa_clk_apply();                                         /* MIDI CLOCK: the setting is the global CLK */
#if BOARD_SMK37
    fa_drums_sync();
    fa_pads_sync();
    if (bk_pads()) {
        fa_pads_input(pressed);
        return;
    }
#endif
    fmg_force_page = (int8_t)fa_page;
    if (!fa_ar && !fa_sq && !fa_sc)
        fa_tp = 0;                                          /* the TAP TEMPO pop-up lives over the ARP or SEQ pop-up alone */
#if BOARD_SMK37
    if (pressed & ~((1u << SMK_BTN_KNOB_BANK) | (1u << SMK_BTN_FADER_BANK) | (1u << SMK_BTN_LEFT) | (1u << SMK_BTN_RIGHT)))
        fa_tmp_end();                                       /* a button: the page a fader or K5..K8 showed goes first */
#endif
    fa_buttons(pressed);
#if BOARD_SMK37
    fa_smk_input(pressed);
#endif
#if BOARD_SMK37
    if ((s = panel_enc(EN_PRESET)) != 0 && !fa_gl) {
        /* AURA (the owner's): K8 is fixed to the FILTER's CUTOFF (page FILT, control 0); turned, it shows FILT for 1 s like
         * a fader and the page before comes back; the cursor stays where it is. In the SAVE dialog it still
         * moves the slot (< / > do as well) */
        if (fa_sv)
            fa_preset(s);
        else {
            if (!fa_sq && !fa_ar && !fa_sc && !fmg_fx)
                fa_tmp_show(FA_HOME_PAGE);                 /* as a fader: the FILT page for 1 s, then the page before */
            fmg_force_page = (int8_t)FA_HOME_PAGE;
            fmg_turn(FA_HOME_PAGE, 0u, s, EN_PRESET);
            fmg_force_page = (int8_t)fa_page;
        }
    }
#else
    if ((s = panel_enc(EN_PRESET)) != 0 && !fa_gl)
        fa_preset(s);
#endif
    fa_track_preset();                                      /* a new preset (the knob, a Program Change, a saved one): the screen stays */
    fa_cc_poll();                                         /* the CCs the MIDI inputs brought */
    if (fa_gl || fa_sq || fa_ar || fa_sv || fa_page != 6u)
        fmg_fx = 0;
    if (fa_page != 3u && fa_gl == 7u)
        fa_gl = 0u;                                       /* PRESET SETTINGS lives on FILT alone */
    if (fmg_fx) {                                         /* an FX pop-up: K1..K4 its four knobs, SELECT / ALGO as on a page */
        uint32_t pg = 7u + fmg_fx;
        fmg_force_page = (int8_t)pg;
        if ((s = panel_enc(EN_SELECT)) != 0)
            fmg_cur[pg] = (uint8_t)((fmg_cur[pg] + 4u + (s > 0 ? 1u : 3u)) % 4u);
        if ((s = panel_enc(EN_ALGO)) != 0)
            fmg_turn(pg, fmg_cur[pg] % 4u, s, EN_ALGO);
        for (k = 0; k < 4u; k++)
            if ((s = panel_enc(EN_K1 + k)) != 0) {
                fmg_turn(pg, k, s, EN_K1 + k);
                fmg_cur[pg] = (uint8_t)k;
            }
        return;
    }
    if (fa_gl == 6u) {                                    /* SUPPORT: ALGORITHM goes back to GLOBAL */
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        (void)panel_enc(EN_PRESET);
        (void)panel_enc(EN_SELECT);
        if (panel_enc(EN_ALGO) != 0) {
            fa_gl = 1u;
            fa_gl_row = FA_GL_SUP;
        }
        return;
    }
    if (fa_gl == 8u) {                                    /* FACTORY RESET's question: ALGORITHM YES / NO */
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        (void)panel_enc(EN_PRESET);
        (void)panel_enc(EN_SELECT);
        if ((s = panel_enc(EN_ALGO)) != 0)
            fa_fr_yes = s > 0;
        return;
    }
    if (fa_gl == 5u) {                                    /* MIDI MONITOR: SELECT scrolls, ALGORITHM goes back to MIDI SETTINGS */
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        (void)panel_enc(EN_PRESET);
        if ((s = panel_enc(EN_SELECT)) != 0) {
            if (s > 0 && fa_mon_off < fa_mon_max())
                fa_mon_off++;                             /* clockwise: older */
            else if (s < 0 && fa_mon_off > 0)
                fa_mon_off--;
        }
        if (panel_enc(EN_ALGO) != 0)
            fa_mon_close();
        return;
    }
    if (fa_gl) {                                          /* the GLO pop-up (the page's knobs wait) */
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        (void)panel_enc(EN_PRESET);
        if (fa_gl == 1u) {                                /* GLOBAL: MIDI SETTINGS, TUNING, TRANSPOSE, NOTE PRIORITY, FACTORY RESET,
                                                           * SUPPORT, ABOUT */
            if ((s = panel_enc(EN_SELECT)) != 0)
                fa_gl_row = (uint8_t)((fa_gl_row + FA_GL_N + (s > 0 ? 1u : FA_GL_N - 1u)) % FA_GL_N);
            if ((s = panel_enc(EN_ALGO)) != 0) {
                if (fa_gl_row == 0u) {
                    fa_gl = 4u;                            /* MIDI SETTINGS: its first line */
                    fa_gl_row = 0u;
                } else if (fa_gl_row == 1u) {               /* TUNING: 410 .. 470 Hz, 1 Hz a click */
                    fa_tune_hz = (uint16_t)clamp((int32_t)fa_tune_hz + (s > 0 ? 1 : -1), 410, 470);
                    glo_tune_c = FA_TUNE_C[fa_tune_hz - 410u];
                    fa_cfg_dirty = 1;
                } else if (fa_gl_row == 2u) {               /* TRANSPOSE: -12 .. +12 semitones */
                    glo_transpose = clamp(glo_transpose + (s > 0 ? 1 : -1), -12, 12);
                    panic_req |= 1u;                       /* the notes held now sound elsewhere: none may hang */
                    fa_cfg_dirty = 1;
                } else if (fa_gl_row == 3u) {               /* NOTE PRIORITY: LOW, HIGH, LAST (the order of the list) */
                    static const uint8_t NP[3] = {1, 2, 0};
                    uint32_t k2 = glo_note_prio == 2u ? 1u : glo_note_prio == 0u ? 2u : 0u;
                    k2 = (uint32_t)((k2 + 3u + (s > 0 ? 1u : 2u)) % 3u);
                    glo_note_prio = NP[k2];
                    panic_req |= 1u;                       /* the note sounding may change: none may hang */
                    fa_cfg_dirty = 1;
#if BOARD_SMK37
                } else if (fa_gl_row == FA_GL_PED) {         /* PEDAL POLARITY: NORMAL, REVERSE */
                    sus_rev ^= 1u;
                    fa_cfg_dirty = 1;
#endif
                } else if (FA_VIEW_ROW && fa_gl_row == FA_GL_VIEW) {    /* SCREEN VIEW: KNOB, WAVE (drawing only) */
                    fa_view ^= 1u;
                    fa_cfg_dirty = 1;
                } else if (FA_TMP_ROW && fa_gl_row == FA_GL_TMP) {   /* TEMPO: PRESET (the preset's own comes back), LOCK */
                    uint32_t v = fmini_bpm(fmini_patch[0]);
                    tempo_lock ^= 1u;
                    if (!tempo_lock && v)
                        song.g[G_BPM] = (int16_t)clamp((int32_t)v, 40, 240);
                    fa_cfg_dirty = 1;
                } else if (fa_gl_row == FA_GL_FR) {
                    fa_gl = 8u;                            /* FACTORY RESET: its question, NO first */
                    fa_fr_yes = 0;
                } else if (fa_gl_row == FA_GL_SUP)
                    fa_gl = 6u;                            /* CREDITS (with the site's QR code) */
                else
                    fa_gl = 3u;                            /* ABOUT */
            }
        } else if (fa_gl == 4u) {                         /* MIDI SETTINGS */
            if ((s = panel_enc(EN_SELECT)) != 0)
                fa_gl_row = (uint8_t)((fa_gl_row + FA_MS_N + (s > 0 ? 1u : FA_MS_N - 1u)) % FA_MS_N);
            if ((s = panel_enc(EN_ALGO)) != 0) {
#if BOARD_SMK37
                if (fa_gl_row == 0u) {                      /* MIDI OUT: ALL, USB, TRS */
                    smk_out_mode = (uint8_t)clamp((int32_t)smk_out_mode + (s > 0 ? 1 : -1), 0, 2);
                    smk_trs_reset();                       /* (a jack given up tries again) */
                    panic_req |= 1u;
                    fa_cfg_dirty = 1;
                } else if (fa_gl_row == 1u) {               /* MIDI OUT CH: 1..16 */
                    smk_out_ch = (uint8_t)clamp((int32_t)smk_out_ch + (s > 0 ? 1 : -1), 0, 15);
                    panic_req |= 1u;                       /* (the notes held end on the channel they started on) */
                    fa_cfg_dirty = 1;
                } else if (fa_gl_row == 2u) {               /* MIDI IN CH: ANY, 1..16 */
                    fm_midi_ch = (uint8_t)clamp((int32_t)fm_midi_ch + (s > 0 ? 1 : -1), 0, 16);
                    panic_req |= 1u;
                    fa_cfg_dirty = 1;
                } else
#else
                if (fa_gl_row == 0u) {
                    static const uint8_t SRC[3] = {0, 1, 3};
                    int32_t d = (fm_midi_src == 3u ? 2 : (int32_t)(fm_midi_src & 1u)) + (s > 0 ? 1 : -1);
                    fm_midi_src = SRC[clamp(d, 0, 2)];
                    panic_req |= 1u;                       /* a note of the source left must not hang */
                    fa_cfg_dirty = 1;
                } else if (fa_gl_row == 1u) {
                    fm_midi_ch = (uint8_t)clamp((int32_t)fm_midi_ch + (s > 0 ? 1 : -1), 0, 16);
                    panic_req |= 1u;
                    fa_cfg_dirty = 1;
                } else
#endif
                if (fa_gl_row == FA_MS_CC) {
                    fa_gl = 2u;                            /* MIDI CC: its list (fa_gl_row stays on it) */
                } else if (fa_gl_row == FA_MS_CLK) {        /* MIDI CLOCK: OFF, USB, TRS (the SMK-37: OFF, USB) */
                    fa_clk = (uint8_t)((fa_clk + FA_NCLK + (s > 0 ? 1u : FA_NCLK - 1u)) % FA_NCLK);
                    fa_clk_apply();
                    panic_req |= 1u;                       /* the clock changes: no note may hang */
                    fa_cfg_dirty = 1;
                } else if (fa_gl_row == FA_MS_MON) {
                    fa_gl = 5u;                            /* MIDI MONITOR: its window at the newest */
                    fa_mon_off = 0;
                }
                else if (fa_gl_row == FA_MS_MID) {          /* MIDI ONLY: OFF, ON (track 1's MUTE, voice.c trk_note_on) */
                    trk[0].p[P_MUTE] = (int16_t)(s > 0 ? 1 : 0);
                    panic_req |= 1u;                       /* the notes sounding end */
                }
            }
        } else if (fa_gl == 2u) {
            if ((s = panel_enc(EN_SELECT)) != 0)
                fa_cc_i = (uint8_t)((fa_cc_i + FA_NCC + (s > 0 ? 1u : FA_NCC - 1u)) % FA_NCC);
            if ((s = panel_enc(EN_ALGO)) != 0) {
                int32_t c = fa_cc[fa_cc_i], n;
                for (n = 0; n < 121; n++) {                /* the next valid CC, round through 0 = none */
                    c = (c + 121 + (s > 0 ? 1 : 120)) % 121;
                    if (fa_cc_valid((uint32_t)c))
                        break;
                }
                fa_cc[fa_cc_i] = (uint8_t)c;
                fa_cfg_dirty = 1;
            }
        } else if (fa_gl == 7u) {                         /* PRESET SETTINGS: SELECT moves the option, ALGO changes it */
            if ((s = panel_enc(EN_SELECT)) != 0)
                fmg_cur[7] = (uint8_t)((fmg_cur[7] + 5u + (s > 0 ? 1u : 4u)) % 5u);
            if ((s = panel_enc(EN_ALGO)) != 0)
                fmg_turn(7u, fmg_cur[7], s, EN_ALGO);
        } else {                                            /* ABOUT: either encoder goes back */
            if (panel_enc(EN_SELECT) != 0 || panel_enc(EN_ALGO) != 0)
                fa_gl = 1;
        }
        return;
    }
    if (fa_tp) {                                          /* TAP TEMPO: ALGORITHM turns the tempo; SELECT or a knob closes it */
        int32_t close = 0;
        if ((s = panel_enc(EN_ALGO)) != 0)
            fa_tp_turn(s);
        if (panel_enc(EN_SELECT) != 0)
            close = 1;
        for (k = 0; k < 4u; k++)
            if (panel_enc(EN_K1 + k) != 0)
                close = 1;
        if (close)
            fa_tp = 0;
        return;
    }
    if (fa_sc) {                                          /* the SEQ settings pop-up (as the ARP's): SELECT picks a line, ALGORITHM turns it */
        if ((s = panel_enc(EN_SELECT)) != 0)
            fa_sc_row = (uint8_t)((fa_sc_row + FA_SC_N + (s > 0 ? 1u : FA_SC_N - 1u)) % FA_SC_N);
        if ((s = panel_enc(EN_ALGO)) != 0) {
            fa_sc_turn(fa_sc_row, s);
            if (fa_sc_row == 3u)                          /* TEMPO: the TAP TEMPO pop-up opens */
                fa_tp_begin();
        }
        for (k = 0; k < 3u; k++)
            if ((s = panel_enc(EN_K1 + k)) != 0) {
                fa_sc_turn(k, s);
                fa_sc_row = (uint8_t)k;
            }
        return;
    }
    if (fa_sq) {                                          /* the SEQ pop-up: ALGORITHM is the tempo (its own pop-up opens with it) */
        if ((s = panel_enc(EN_ALGO)) != 0) {
            fa_tp_turn(s);
            fa_tp_begin();
        }
        if ((s = panel_enc(EN_SELECT)) != 0)              /* REC armed: right a rest, left back one slot (fa_seq_rest) */
            fa_seq_rest(s);
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        return;
    }
    if (fa_ar) {                                          /* the ARP pop-up (it stays open until closed) */
        if ((s = panel_enc(EN_SELECT)) != 0)
            fa_ar_row = (uint8_t)((fa_ar_row + FA_AR_N + (s > 0 ? 1u : FA_AR_N - 1u)) % FA_AR_N);
        if ((s = panel_enc(EN_ALGO)) != 0) {
            fa_ar_turn(fa_ar_row, s);
            if (fa_ar_row == 5u)                          /* TEMPO: the TAP TEMPO pop-up opens */
                fa_tp_begin();
        }
        for (k = 0; k < 4u; k++)
            if ((s = panel_enc(EN_K1 + k)) != 0) {
                fa_ar_turn(k, s);
                fa_ar_row = (uint8_t)k;
            }
        return;
    }
    if (fa_sv && fa_sv_conf) {                            /* the question: ALGORITHM is YES / NO, the rest waits */
        (void)panel_enc(EN_SELECT);
        if ((s = panel_enc(EN_ALGO)) != 0)
            fa_sv_yes = s > 0;
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        return;
    }
    if (fa_sv) {                                          /* the SAVE dialog: name editing; the knobs wait */
        if ((s = panel_enc(EN_SELECT)) != 0)
            fa_sv_pos = (uint8_t)((fa_sv_pos + 12u + (s > 0 ? 1u : 11u)) % 12u);
        if ((s = panel_enc(EN_ALGO)) != 0) {
            char *c = &fa_sv_name[fa_sv_pos];
            uint32_t i, n = (uint32_t)sizeof FA_CH - 1u, at = 0;
            for (i = 0; i < fa_sv_pos; i++)               /* a short name: pad with blanks up to the cursor */
                if (!fa_sv_name[i])
                    fa_sv_name[i] = ' ';
            if (!*c)
                *c = ' ';
            for (i = 0; i < n; i++)
                if (FA_CH[i] == *c)
                    at = i;
            *c = FA_CH[(at + n + (s > 0 ? 1u : n - 1u)) % n];
            if (!fa_sv_name[fa_sv_pos + 1u] && fa_sv_pos < 11u)
                fa_sv_name[fa_sv_pos + 1u] = 0;
        }
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        return;
    }
    if ((s = panel_enc(EN_SELECT)) != 0)
        fa_select(s);
    fmg_force_page = (int8_t)fa_page;
    if ((s = panel_enc(EN_ALGO)) != 0)
        fmg_algo(s);
    for (k = 0; k < 4u; k++)
        if ((s = panel_enc(EN_K1 + k)) != 0) {
#if BOARD_SMK37
            {   /* KNOB BANK: K5..K8 set its page's knobs, shown for 1 s (Screen Knobs: the page before stays theirs) */
                uint32_t pg = fa_kbank_page();
                fa_tmp_show(pg);
                fmg_force_page = (int8_t)pg;
                fmg_knob(k, s);
                fmg_cur[pg] = (uint8_t)k;
                fmg_force_page = (int8_t)fa_page;
                continue;
            }
#endif
            fmg_force_page = (int8_t)fa_page;
            fmg_knob(k, s);
            fmg_cur[fa_page] = (uint8_t)k;                  /* the highlight follows the knob last turned */
        }
}

static void fa_leds(void)
{
    uint8_t nl[LED_BUF] = {0}, nd[LED_BUF] = {0}, nb[LED_BUF] = {0}, nm[LED_BUF] = {0};   /* (LED_BUF: FM1_NCOL on the FM-1) */
    uint32_t k, c;
    static uint8_t ready;
    if (idle_leds() || fm1_led_anim_on())
        return;
    if (!ready) {
        led_pos_init();
        ready = 1;
    }
    for (k = 0; k < NB; k++)
        led_put(nd, panel.btn[k], 1);                       /* every button's glow */
    for (k = 0; k < 27u; k++)
        led_put(nd, LED_KEY0 + k, 1);                       /* every key's glow too: the keys lit when held or sounding stand over it */
    {
        static const uint8_t PG_LED[FA_NPAGE] = {B_LFO, B_SCL, B_SCL, B_EDIT, B_ENV, B_ENV, B_FX};
        led_put(nl, panel.btn[PG_LED[fa_page]], 1);          /* the page's button */
        led_put(nl, panel.btn[B_HOME], bk_on ? (uint32_t)((fm1_ms >> 9) & 1u) : fa_page == FA_HOME_PAGE);   /* FILT is HOME's: HOME and EDIT both light */
    }
    led_put(nl, panel.btn[B_ARP], TSEL->p[P_AMODE] != 0);
    led_put(nl, panel.btn[B_SEQ], fa_sq != 0u || fa_sc != 0u);
    led_put(nl, panel.btn[B_REC], fa_sq_rec != 0u);
    if (fa_tp || fa_tf) {                                   /* TAP TEMPO: EDIT blinks at the tempo, on the beat of the last tap */
        uint32_t beat = 60000u / (uint32_t)song.g[G_BPM];
        led_clear(nl, panel.btn[B_EDIT]);                   /* (lit on FILT, whose button it is) */
        led_put(nl, panel.btn[B_EDIT], (fa_tp_n ? fm1_ms - fa_tp_ts[fa_tp_n - 1u] : fm1_ms) % beat < beat / 3u);
    }
    led_put(nl, panel.btn[B_PLAY], song.playing != 0u);
    led_put(nl, panel.btn[B_SAVE], fa_sv);
    led_put(nl, panel.btn[B_GLO], fa_gl != 0u);
    led_put(nl, panel.btn[B_OCTDN], song.octave < 0);
    led_put(nl, panel.btn[B_OCTUP], song.octave > 0);
    c = fm1_in.notes | fa_sound_keys();                     /* the keys held, and the notes sounding: arpeggio, sequence, MIDI */
    for (k = 0; k < 27u; k++)
        led_put(nl, LED_KEY0 + k, (int)((c >> k) & 1u));
#if BOARD_SMK37
    {
        static const uint8_t Z[LED_BUF];                    /* (no DRUM-grid lanes, no SCALE LEDS on FMini-1) */
        smk_leds(nl, nb, nm, Z, Z);                         /* the 19 button LEDs (ui_input.c) */
        fa_smk_pads();                                      /* the pads: the picker or the SEQ's steps */
        if (fa_pad8())                                      /* PATCH held over a pad that sounds: the one that stops it blinks */
            fa_pad(7u, 0xFF9010u, (fm1_ms >> 7) & 1u ? 256u : 24u);
        fm1_led[SMK_BTN_FADER_BANK] = fa_fbank != 0u;       /* FADER BANK / KNOB BANK lit off their default (the owner's) */
        fm1_led[SMK_BTN_KNOB_BANK] = fa_kbank != FA_BANK_SCREEN;
    }
#else
    for (k = 0; k < FM1_NCOL; k++) {
        fm1_led_dim[k] = nd[k];
        fm1_led_breath[k] = nb[k];
        fm1_led_mid[k] = nm[k];
        fm1_led[k] = nl[k];
    }
#endif
}

/* power-on: track 1 is the instrument (the first factory patch), the others are muted FMINI parts */
static void fa_init(void)
{
    uint32_t i;
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        if (t->eng_req != ENGI_FMINI || i) {              /* track 1 keeps its autosaved sound; the rest start fresh and muted */
            set_engine_of(t, ENGI_FMINI);
            apply_preset_to(t, 0);
            t->eng_req = ENGI_FMINI;
            t->engine = t->eng_req;
            fmini_load_slot(i, 0);
            fmini_adopt(i);
            if (!i)
                fa_factory_extras(t, 0);                 /* the first patch's arpeggiator, LFO, FX settings and octave */
        }
        else if (t->p[P_E7] >= 0 && t->p[P_E7] < (int32_t)FMINI_NSLOT) {
            fmini_x_t x;                                   /* the autosaved slot (the octave is not autosaved): its own octave, as a PRESETS turn gives */
            fb_extra((uint32_t)t->p[P_E7], &x);
            song.octave = x.oct;
        }
        t->p[P_MUTE] = i ? 1 : 0;
    }
    song.sel = 0;
    fa_cfg_load();
    bk_load();
    ui_idle |= 1u;                                           /* the idle light show (ui_input.c idle_leds): on, after a minute with no input */
    fa_primed = 0;
    fa_last_sl = -2;
    fa_last_user = 0;
    fa_pp_until = 0;
    fa_cpu_until = 0;
    fa_cpu_seen = cpu_crit;
    fa_cpu_last = fm1_ms - 1000u;
    fa_mono();
    fa_page = FA_HOME_PAGE;                                 /* power-on: HOME's page, FILT (1.21.0) */
    fa_track_preset();                                      /* the patch loaded at power-on: shown, no pop-up */
    fa_primed = 1;
    ui.force = 1;
}
#endif /* FELUCCA_FMINI_ONLY */
