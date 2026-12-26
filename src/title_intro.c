/*
 * title_intro.c — Intro Animée 4 Actes (Splash Studios + Viseur + Chute HUNTER + Slash PREDATOR + START)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "title_intro.h"
#include "video.h"
#include "fix_hud.h"
#include "rpg_save.h"
#include "sound.h"
#include "crom_assets.h"

#define ACT_SPLASH      0u
#define ACT_TITLE_ANIM  1u
#define ACT_TITLE_READY 2u

static u8  g_act;
static u16 g_tick;

void title_intro_reset(void) {
    g_act = ACT_SPLASH;
    g_tick = 0u;
    sound_play_bgm(BGM_MENU);
}

static void draw_bg_slices_shake(u16 base_id, s16 sx_off, s16 sy_off) {
    u8 i;
    for (i = 0u; i < 5u; i++) {
        (void)video_draw_asset((u16)(base_id + i), (s16)(((u16)i << 6) + sx_off), sy_off, 0u);
    }
}

u8 title_intro_update_and_render(const arcade_input_t *in, u8 is_splash_only) {
    u8 skip = (u8)(((in->sys_pressed & SYS_BTN_START) != 0u) ||
                   ((in->pressed & (INPUT_BTN_A | INPUT_BTN_B)) != 0u));
    (void)is_splash_only;
    g_tick++;

    if (g_act == ACT_SPLASH) {
        /* Acte 1: Fade-in RGB555 -> hold 160 frames -> fade-out on hd_splash_studios */
        if (g_tick < 16u || g_tick > 176u) {
            video_set_thermal_flash(PAL_MODE_NIGHTFALL);
        } else {
            video_set_thermal_flash(PAL_MODE_DAY);
        }
        draw_bg_slices_shake(CROM_ID_UI_SPLASH_0, 0, 0);
        if ((skip != 0u && g_tick > 8u) || g_tick >= 192u) {
            video_set_thermal_flash(PAL_MODE_DAY);
            g_act = ACT_TITLE_ANIM;
            g_tick = 0u;
            fix_hud_clear();
            if (skip != 0u) sound_play_sfx(SND_SFX_UI_BLIP);
        }
        return 0u;
    }

    if (g_act == ACT_TITLE_ANIM) {
        /* Acte 2 & 3 (SANS texte APPUYEZ SUR START) */
        s16 shx = 0, shy = 0;
        u8 flash = (u8)(g_tick == 10u || g_tick == 11u || g_tick == 48u || g_tick == 68u);
        if (g_tick >= 48u && g_tick < 60u) {
            shx = ((g_tick & 1u) != 0u) ? 3 : -3;
            shy = ((g_tick & 2u) != 0u) ? 2 : -2;
        }
        if (g_tick >= 68u && g_tick < 82u) {
            shx = ((g_tick & 1u) != 0u) ? -3 : 3;
            shy = ((g_tick & 2u) != 0u) ? -3 : 3;
        }

        video_set_thermal_flash(flash ? PAL_MODE_WHITEOUT : PAL_MODE_DAY);
        draw_bg_slices_shake(CROM_ID_UI_TITLE_BG_0, shx, shy);

        /* Phase A (0..36): Verrouillage du viseur laser 3 points */
        if (g_tick < 36u) {
            s16 lx = (s16)(64 + (s16)(g_tick * 2u));
            if (lx > 128) lx = 128;
            (void)video_draw_asset(CROM_ID_LOGO_LASER_LOCK, lx, 52, 0u);
        }

        /* Phase B (36..): Chute lourde de HUNTER (shake +-3px à t=48) */
        if (g_tick >= 36u) {
            s16 hy = (g_tick < 48u) ? (s16)(-36 + (s16)((g_tick - 36u) * 4u)) : 12;
            if (g_tick == 48u) sound_play_sfx(SND_SFX_LOG_EXPLODE);
            (void)video_draw_asset(CROM_ID_LOGO_HUNTER, (s16)(80 + shx), (s16)(hy + shy), 0u);
        }

        /* Phase C (68..): Impact explosif de PREDATOR + 3 frames slash plasma cyan-orange */
        if (g_tick >= 68u) {
            if (g_tick == 68u) sound_play_sfx(SND_SFX_MUD_SWITCH);
            (void)video_draw_asset(CROM_ID_LOGO_PREDATOR, (s16)(32 + shx), (s16)(44 + shy), 0u);
            if (g_tick < 92u) {
                u8 sf = (u8)((g_tick - 68u) >> 3);
                if (sf > 2u) sf = 2u;
                (void)video_draw_asset((u16)(CROM_ID_LOGO_SLASH_0 + sf), 128, 44, 0u);
            }
        }

        /* Phase D (96..127): 4 frames de reflet métallique */
        if (g_tick >= 96u && g_tick < 128u) {
            u8 shf = (u8)((g_tick - 96u) >> 3);
            if (shf > 3u) shf = 3u;
            (void)video_draw_asset((u16)(CROM_ID_LOGO_SHEEN_0 + shf), (s16)(40 + (s16)(shf * 52u)), 56, 0u);
        }

        if ((skip != 0u && g_tick > 6u) || g_tick >= 128u) {
            video_set_thermal_flash(PAL_MODE_DAY);
            g_act = ACT_TITLE_READY;
            g_tick = 0u;
        }
        return 0u;
    }

    /* Acte 4: Logo complet + apparition différée de la plaque clignotante APPUYEZ SUR START */
    video_set_thermal_flash(PAL_MODE_DAY);
    draw_bg_slices_shake(CROM_ID_UI_TITLE_BG_0, 0, 0);
    (void)video_draw_asset(CROM_ID_LOGO_HUNTER, 80, 12, 0u);
    (void)video_draw_asset(CROM_ID_LOGO_PREDATOR, 32, 44, 0u);
    (void)video_draw_asset(((g_tick & 16u) != 0u) ? CROM_ID_LOGO_START_ON : CROM_ID_LOGO_START_OFF, 80, 180, 0u);

    fix_hud_puts(1u, 0u, HUD_PAL_STEEL, "RECORD:");
    fix_hud_put_u32_7(8u, 0u, HUD_PAL_GOLD, rpg_get_high_score());
    fix_hud_puts(26u, 0u, HUD_PAL_GREEN, "PLAQUES:");
    fix_hud_put_u16(34u, 0u, HUD_PAL_GOLD, rpg_get_save()->total_dog_tags, 4u);

    if (skip != 0u && g_tick > 4u) {
        sound_play_sfx(SND_SFX_UI_BLIP);
        return TITLE_ACT_START;
    }
    if (g_tick >= 360u) {
        return TITLE_ACT_ATTRACT;
    }
    return TITLE_ACT_NONE;
}
