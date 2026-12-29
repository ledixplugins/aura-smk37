/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* MASTER (#137): the pot read before the audio starts, so the first block plays at its level (it was 2048, about
 * 70 % of the knob, until the main loop's first read after the splash, then a 1/8-per-frame glide from mid-scale:
 * the keys, live from the audio ISR at once, sounded loud under the splash with the knob turned down).
 * master_knob: the pot x16, smoothed per UI frame (master_poll) */
static int32_t master_knob = 512 * 16;
#if BOARD_SMK37 && FELUCCA_FMINI_ONLY
/* PATCH held: K1 is the preset's volume (fmini_app.c fa_k1_level), so its detents never reach the pot; the ones turned as
 * PATCH is let go are still PATCH's. Called by the screen's input and before each read of the pot */
static int32_t k1_patch AURA_OWN;                       /* the detents waiting for the screen */
static uint8_t k1_was AURA_OWN;
static void k1_patch_take(void)
{
    uint8_t down = (uint8_t)((fm1_in.buttons >> panel.btn[B_HOME]) & 1u);
    if (k1_was)
        k1_patch += fm1_enc_take(SMK_ENC_MASTER);
    else if (down)                                      /* (turned before PATCH: the pot's) */
        (void)fm1_adc_read(FM1_ADC_MASTER);
    k1_was = down;
}
#endif
static void master_poll(void)
{
#if BOARD_SMK37 && FELUCCA_FMINI_ONLY
    k1_patch_take();
#endif
    int32_t a = fm1_adc_read(FM1_ADC_MASTER);
    if (a >= 0) {
        master_knob += (a * 16 - master_knob) / 8;
        song.master_q12 = master_of_pot((uint32_t)(master_knob / 16));
    }
}
/* power-on (main.c), before audio_init: the knob as it stands, no glide */
static void master_boot(void)
{
    uint32_t i;
    (void)fm1_adc_read(FM1_ADC_MASTER);                 /* (the first conversion after the pin setup: dropped) */
    for (i = 0; i < 3u; i++) {
        int32_t a = fm1_adc_read(FM1_ADC_MASTER);
        if (a >= 0) {
            master_knob = a * 16;
            song.master_q12 = master_of_pot((uint32_t)a);
            return;
        }
    }                                                   /* (no reading: felucca_init's level, the loop glides on) */
}
