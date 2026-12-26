/*
 * title_intro.c — Séquence d'Ouverture 2 Écrans (Bellevue Studio + URL -> Le Bunker) & Titre PREDATOR / HUNTER
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "title_intro.h"
#include "video.h"
#include "fix_hud.h"
#include "sound.h"
#include "crom_assets.h"

#define ACT_SPLASH_BELLEVUE  0u
#define ACT_SPLASH_BUNKER    1u
#define ACT_TITLE_ANIM       2u
#define ACT_TITLE_WAIT_START 3u

static u8  g_act;
static u16 g_tick;
static u8  g_blink_sub;
static u8  g_start_lit;

/* Courbe de fondu 25 pas (0..24 -> 0..16) sans division 68000 */
static u8 fade24_level(u16 step_0_24) {
    if (step_0_24 >= 24u) return 16u;
    return (u8)((step_0_24 * 171u) >> 8);
}

static void draw_bg_slices_shake(u16 base_id, s16 sx_off, s16 sy_off) {
    u8 i;
    for (i = 0u; i < 5u; i++) {
        (void)video_draw_asset((u16)(base_id + i), (s16)(((u16)i << 6) + sx_off), sy_off, 0u);
    }
}

static void jump_to_title_anim(u8 play_blip) {
    video_set_thermal_flash(PAL_MODE_DAY);
    video_set_master_fade(16u);
    video_set_slot_fade(0u, 16u);
    fix_hud_clear();
    g_act = ACT_TITLE_ANIM;
    g_tick = 0u;
    if (play_blip != 0u) sound_play_sfx(SND_SFX_UI_BLIP);
}

void title_intro_reset(void) {
    g_act = ACT_SPLASH_BELLEVUE;
    g_tick = 0u;
    g_blink_sub = 0u;
    g_start_lit = 1u;
    video_set_bg_enabled(0u);
    video_set_thermal_flash(PAL_MODE_DAY);
    video_set_master_fade(0u);
    video_set_slot_fade(0u, 16u);
    /* Lance dès la frame 0 la nouvelle piste CD-DA TRACK 02 (02_menu) sans coupure lecteur CD */
    sound_play_bgm(BGM_MENU);
}

u8 title_intro_update_and_render(const arcade_input_t *in, u8 is_splash_only) {
    /* Skip propre via START (REG_STATUS_B $380000) ou Bouton A */
    u8 skip = (u8)(((in->sys_pressed & SYS_BTN_START) != 0u) ||
                   ((in->pressed & (INPUT_BTN_A | INPUT_BTN_B)) != 0u));
    (void)is_splash_only;

    /* 1. Écran 1 — Bellevue Studio (220 frames ≈ 3,6 s, fond #000000 + URL différée à t=70) */
    if (g_act == ACT_SPLASH_BELLEVUE) {
        if (skip != 0u && g_tick > 6u) {
            jump_to_title_anim(1u);
            return TITLE_ACT_NONE;
        }
        if (g_tick <= 24u) {
            video_set_master_fade(fade24_level(g_tick));
        } else if (g_tick >= 196u) {
            u16 rem = (g_tick < 220u) ? (u16)(220u - g_tick) : 0u;
            video_set_master_fade(fade24_level(rem));
        } else {
            video_set_master_fade(16u);
        }

        if (g_tick < 220u) {
            draw_bg_slices_shake(CROM_ID_UI_BELLEVUE_0, 0, 0);
            if (g_tick >= 70u) {
                u8 url_lv = (g_tick < 86u) ? (u8)(g_tick - 70u) : 16u;
                if (g_tick == 70u) sound_play_sfx(SND_SFX_UI_BLIP);
                video_set_slot_fade(PAL_BELLEVUE_URL, url_lv);
                (void)video_draw_asset(CROM_ID_LOGO_BELLEVUE_URL, 88, 192, 0u);
            }
        }

        g_tick++;
        if (g_tick > 220u) {
            video_set_slot_fade(0u, 16u);
            video_set_master_fade(0u);
            g_act = ACT_SPLASH_BUNKER;
            g_tick = 0u;
        }
        return TITLE_ACT_NONE;
    }

    /* 2. Écran 2 — Le Bunker — Un jeu de Nicolas Duplessier (190 frames ≈ 3,1 s) */
    if (g_act == ACT_SPLASH_BUNKER) {
        if (skip != 0u && g_tick > 4u) {
            jump_to_title_anim(1u);
            return TITLE_ACT_NONE;
        }
        if (g_tick == 1u) {
            sound_play_sfx(SND_SFX_SHOT_HEAVY);
        }
        if (g_tick <= 24u) {
            video_set_master_fade(fade24_level(g_tick));
        } else if (g_tick >= 166u) {
            u16 rem = (g_tick < 190u) ? (u16)(190u - g_tick) : 0u;
            video_set_master_fade(fade24_level(rem));
        } else {
            video_set_master_fade(16u);
        }

        if (g_tick < 190u) {
            draw_bg_slices_shake(CROM_ID_UI_BUNKER_0, 0, 0);
        }

        g_tick++;
        if (g_tick > 190u) {
            jump_to_title_anim(0u);
        }
        return TITLE_ACT_NONE;
    }

    /* 3. Chorégraphie Écran-Titre (Frames 0..79 : PREDATOR en haut, HUNTER en dessous, ZÉRO plaque START !) */
    if (g_act == ACT_TITLE_ANIM) {
        static const s16 k_pred_drop_y[13] = {
            -52, -34, -18, -4, 7, 15, 20, 23, 25, 26, 25, 24, 24
        };
        s16 shx = 0, shy = 0;
        u8 flash = (u8)(g_tick == 16u || g_tick == 48u);

        if (skip != 0u && g_tick > 6u) {
            video_set_thermal_flash(PAL_MODE_DAY);
            video_set_master_fade(16u);
            video_set_slot_fade(0u, 16u);
            g_act = ACT_TITLE_WAIT_START;
            g_tick = 0u;
            g_blink_sub = 0u;
            g_start_lit = 1u;
            sound_play_sfx(SND_SFX_UI_BLIP);
            return TITLE_ACT_NONE;
        }

        /* Micro screen-shake +-2 px sur 5 frames lors de l'impact de PREDATOR (t=48..52) */
        if (g_tick >= 48u && g_tick <= 52u) {
            shx = ((g_tick & 1u) != 0u) ? 2 : -2;
            shy = ((g_tick & 2u) != 0u) ? 2 : -2;
        }

        video_set_master_fade((g_tick < 16u) ? (u8)g_tick : 16u);
        video_set_thermal_flash(flash ? PAL_MODE_WHITEOUT : PAL_MODE_DAY);
        draw_bg_slices_shake(CROM_ID_UI_TITLE_BG_0, shx, shy);

        /* Frames 0..35 : Verrouillage du viseur laser rouge à 3 points au centre-haut */
        if (g_tick <= 35u) {
            s16 lx = (s16)(68 + (s16)(g_tick * 2u));
            if (lx > 128) lx = 128;
            if (g_tick == 24u) sound_play_sfx(SND_SFX_LASER_LOCK);
            (void)video_draw_asset(CROM_ID_LOGO_LASER_LOCK, lx, 26, 0u);
        }

        /* Frames 36..56+ : Entrée franche du grand bloc PREDATOR en haut (X=160 -> sx=32, Y_top=24) */
        if (g_tick >= 36u) {
            u16 idx = (u16)(g_tick - 36u);
            s16 py = (idx <= 12u) ? k_pred_drop_y[idx] : 24;
            if (g_tick == 48u) sound_play_sfx(SND_SFX_LOG_EXPLODE);
            (void)video_draw_asset(CROM_ID_LOGO_PREDATOR, (s16)(32 + shx), (s16)(py + shy), 0u);
        }

        /* Frames 58..76+ : Apparition sobre de HUNTER en dessous (X=160 -> sx=80, Y_top=88) */
        if (g_tick >= 58u) {
            u16 hd = (u16)(g_tick - 58u);
            s16 hy = (hd < 10u) ? (s16)(98 - (s16)hd) : 88;
            u8 h_lv = (hd < 16u) ? (u8)(hd + 1u) : 16u;
            if (g_tick == 58u) sound_play_sfx(SND_SFX_PREDATOR_CLICK);
            video_set_slot_fade(PAL_LOGO_HUNTER, h_lv);
            (void)video_draw_asset(CROM_ID_LOGO_HUNTER, (s16)(80 + shx), (s16)(hy + shy), 0u);
        }

        g_tick++;
        if (g_tick >= 80u) {
            video_set_thermal_flash(PAL_MODE_DAY);
            video_set_master_fade(16u);
            video_set_slot_fade(0u, 16u);
            g_act = ACT_TITLE_WAIT_START;
            g_tick = 0u;
            g_blink_sub = 0u;
            g_start_lit = 1u;
        }
        return TITLE_ACT_NONE;
    }

    /* 4. TITLE_WAIT_START (dès Frame 80 uniquement) : PREDATOR (haut) + HUNTER (dessous) + APPUYEZ SUR START */
    video_set_thermal_flash(PAL_MODE_DAY);
    video_set_master_fade(16u);
    video_set_slot_fade(0u, 16u);

    g_blink_sub++;
    if (g_blink_sub >= 30u) {
        g_blink_sub = 0u;
        g_start_lit ^= 1u;
    }

    draw_bg_slices_shake(CROM_ID_UI_TITLE_BG_0, 0, 0);
    (void)video_draw_asset(CROM_ID_LOGO_PREDATOR, 32, 24, 0u);
    (void)video_draw_asset(CROM_ID_LOGO_HUNTER,   80, 88, 0u);
    (void)video_draw_asset((g_start_lit != 0u) ? CROM_ID_LOGO_START_ON : CROM_ID_LOGO_START_OFF, 88, 178, 0u);

    g_tick++;
    if (skip != 0u && g_tick > 4u) {
        sound_play_sfx(SND_SFX_UI_BLIP);
        return TITLE_ACT_START;
    }
    if (g_tick >= 420u) {
        return TITLE_ACT_ATTRACT;
    }
    return TITLE_ACT_NONE;
}
