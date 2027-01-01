/*
 * howto_hostages.c — Second Écran Tutoriel Animé « OBJECTIF : SAUVER LES OTAGES » (60 FPS)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "howto_hostages.h"
#include "player.h"
#include "anim.h"
#include "squad.h"
#include "video.h"
#include "sound.h"
#include "crom_assets.h"

#define HTH_LOOP_FRAMES     240u
#define HTH_MAX_SHOTS       3u

typedef struct {
    s16 x, y;
    u8  active;
} hth_shot_t;

static hth_shot_t g_shots[HTH_MAX_SHOTS];
static u16 g_loop_tick;
static u16 g_alive_ticks;
static u8  g_is_attract;
static u8  g_anim_div, g_step4, g_step6, g_fire_cd;

void howto_hostages_reset(u8 is_attract) {
    u8 i;
    for (i = 0u; i < HTH_MAX_SHOTS; i++) {
        g_shots[i].active = 0u;
    }
    g_is_attract = is_attract;
    g_loop_tick = 0u;
    g_alive_ticks = 0u;
    g_anim_div = 0u;
    g_step4 = 0u;
    g_step6 = 0u;
    g_fire_cd = 2u;
}

/* 1. Boîte Gauche (REPÉRER LES CAGES, X = 60) : Cage fermée + SOS cyan + indicateur radar cyan */
static void render_left_box(void) {
    u8 blink_sos = (u8)((g_loop_tick & 16u) == 0u);
    u8 blink_wav = (u8)(((g_loop_tick + 8u) & 16u) == 0u);
    s16 bob = ((g_loop_tick & 16u) != 0u) ? -2 : 0;

    /* Balise SOS cyan clignotante + antenne radio cyan au-dessus de la cage */
    (void)video_draw_asset(blink_sos ? CROM_ID_SOS_BEACON_0 : CROM_ID_SOS_BEACON_1,
                           44, (s16)(82 + bob), 0u);
    if (blink_wav != 0u) {
        (void)video_draw_asset(CROM_ID_HTH_BEACON_WAVE, 62, 81, 0u);
    }

    /* Cage fermée avec otage captif */
    (void)video_draw_asset(CROM_ID_HTH_CAGE_CLOSED, 36, 95, 0u);

    /* Mini-radar tactique en bas de boîte avec ping commando blanc et balise otage cyan clignotante */
    (void)video_draw_asset(CROM_ID_RADAR_FRAME, 28, 139, 0u);
    (void)video_draw_asset(CROM_ID_RADAR_PING_0, 41, 160, 0u);
    if ((g_loop_tick & 16u) < 12u) {
        (void)video_draw_asset(CROM_ID_RADAR_PING_1, 69, 155, 0u);
        (void)video_draw_asset(CROM_ID_RADAR_HOSTAGE_ON, 74, 150, 0u);
    } else {
        (void)video_draw_asset(CROM_ID_RADAR_HOSTAGE_OFF, 74, 150, 0u);
    }
}

/* 2. Boîte Centrale (BRISER LA CAGE, X = 160) : Rafale auto 0..110 -> Éclatement 111..180 -> Otage debout */
static void step_and_render_center_box(u8 hero) {
    u8 i, hflip = 0u;
    u16 hero_spr;
    s16 hero_x = 117, hero_y = 116, sx, sy;

    if (g_loop_tick <= 110u) {
        s16 jx = ((g_loop_tick & 2u) != 0u) ? 1 : -1;
        u8 spark_frame = (u8)((g_loop_tick & 4u) != 0u);

        hero_spr = anim_get_hero_frame(hero, HERO_ANIM_FIRE, (u8)((g_loop_tick >> 2) & 3u));

        if (g_fire_cd > 0u) {
            g_fire_cd--;
        } else {
            g_fire_cd = 9u;
            for (i = 0u; i < HTH_MAX_SHOTS; i++) {
                if (g_shots[i].active == 0u) {
                    g_shots[i].active = 1u;
                    g_shots[i].x = 143;
                    g_shots[i].y = (s16)(122 + ((i & 1u) != 0u ? 3 : -2));
                    break;
                }
            }
        }

        (void)video_draw_asset(CROM_ID_FX_SHADOW_OVAL, (s16)(hero_x + 8), (s16)(hero_y + 22), 0u);
        anim_calc_foot_xy(hero_spr, (s16)(hero_x + 16), (s16)(hero_y + 30), &sx, &sy);
        (void)video_draw_asset_ex(hero_spr, sx, sy, 0u, 0u);
        if ((g_loop_tick & 3u) < 2u) {
            (void)video_draw_asset(CROM_ID_SPARK_0, 143, 120, 0u);
        }

        /* Cage vibrante + étincelles vives sur le cadenas */
        (void)video_draw_asset(spark_frame ? CROM_ID_HTH_CAGE_SPARKS : CROM_ID_HTH_CAGE_CLOSED,
                               (s16)(152 + jx), 102, 0u);

        for (i = 0u; i < HTH_MAX_SHOTS; i++) {
            if (g_shots[i].active != 0u) {
                g_shots[i].x = (s16)(g_shots[i].x + 5);
                if (g_shots[i].x >= 166) {
                    (void)video_draw_asset(CROM_ID_SPARK_0, 166, g_shots[i].y, 0u);
                    g_shots[i].active = 0u;
                } else {
                    (void)video_draw_asset(CROM_ID_FX_TRACER_1, g_shots[i].x, g_shots[i].y, 0u);
                }
            }
        }
    } else if (g_loop_tick <= 180u) {
        static const s8 k_arc_dy[16] = { -6, -11, -15, -18, -19, -19, -17, -14, -10, -5, 1, 8, 15, 22, 28, 34 };
        u16 dt = (u16)(g_loop_tick - 111u);
        u8 arc_i = (dt < 32u) ? (u8)(dt >> 1) : 15u;

        for (i = 0u; i < HTH_MAX_SHOTS; i++) g_shots[i].active = 0u;
        if (g_is_attract == 0u && g_loop_tick == 111u) {
            sound_play_sfx(SND_SFX_LOG_EXPLODE);
        }

        hero_spr = anim_get_hero_frame(hero, HERO_ANIM_IDLE, 0u);
        (void)video_draw_asset(CROM_ID_FX_SHADOW_OVAL, (s16)(hero_x + 8), (s16)(hero_y + 22), 0u);
        anim_calc_foot_xy(hero_spr, (s16)(hero_x + 16), (s16)(hero_y + 30), &sx, &sy);
        (void)video_draw_asset_ex(hero_spr, sx, sy, 0u, 0u);

        /* La cage éclate en éclats de bambou + cadenas éjecté en cloche */
        (void)video_draw_asset(CROM_ID_HTH_CAGE_BURST, 152, 100, 0u);
        if (dt < 32u) {
            s16 lx = (s16)(176 + (s16)(dt >> 1));
            s16 ly = (s16)(120 + (s16)k_arc_dy[arc_i]);
            if (lx > 188) lx = 188;
            (void)video_draw_asset(CROM_ID_HTH_LOCK_OPEN, lx, ly, 0u);
        }
        if (dt < 20u) {
            (void)video_draw_asset((u16)(CROM_ID_FX_EXPL_0 + (dt >> 3)), 158, 108, 0u);
        }
    } else {
        hero_spr = player_get_hero_run_asset(hero, OCT_E, g_step4, g_step6, &hflip);
        (void)video_draw_asset(CROM_ID_FX_SHADOW_OVAL, (s16)(hero_x + 8), (s16)(hero_y + 22), 0u);
        anim_calc_foot_xy(hero_spr, (s16)(hero_x + 16), (s16)(hero_y + 30), &sx, &sy);
        (void)video_draw_asset_ex(hero_spr, sx, sy, 0u, hflip);
        (void)video_draw_asset(CROM_ID_HTH_WRECK_STAND, 152, 114, 0u);
    }
}

/* 3. Boîte Droite (OTAGE LIBÉRÉ !, X = 260) : Otage debout/salue/court + Medkit +20 PV + Plaque + Clé/Pont */
static void render_right_box(void) {
    s16 bob = ((g_loop_tick & 16u) != 0u) ? -2 : 0;

    if (g_loop_tick < 24u) {
        (void)video_draw_asset(CROM_ID_HTH_WRECK_KNEEL, 236, 108, 0u);
    } else if (g_loop_tick < 48u) {
        (void)video_draw_asset(CROM_ID_HTH_WRECK_STAND, 236, 108, 0u);
    } else if (g_loop_tick < 96u) {
        (void)video_draw_asset(CROM_ID_FX_SHADOW_OVAL, 252, 132, 0u);
        (void)video_draw_asset(CROM_ID_HTH_POW_CHEER, 244, (s16)(108 + bob), 0u);
    } else if (g_loop_tick < 150u) {
        u16 spr = ((g_loop_tick & 16u) != 0u) ? CROM_ID_HTH_POW_CHEER : CROM_ID_HTH_POW_SALUTE;
        (void)video_draw_asset(CROM_ID_FX_SHADOW_OVAL, 252, 132, 0u);
        (void)video_draw_asset(spr, 244, 108, 0u);
    } else {
        s16 run_dx = (s16)(((g_loop_tick - 150u) >> 2) & 15u) - 7;
        u16 spr = ((g_loop_tick & 8u) != 0u) ? CROM_ID_HTH_POW_RUN : CROM_ID_HTH_POW_SALUTE;
        (void)video_draw_asset(CROM_ID_FX_SHADOW_OVAL, (s16)(252 + run_dx), 132, 0u);
        (void)video_draw_asset(spr, (s16)(244 + run_dx), 108, 0u);
    }

    /* Pack Médical +20 PV (croix rouge préservée !) + Plaque Militaire dès que l'otage se relève */
    if (g_loop_tick >= 40u) {
        (void)video_draw_asset(CROM_ID_HTH_MEDKIT, 228, (s16)(85 + bob), 0u);
        (void)video_draw_asset(CROM_ID_HTH_DOGTAG, 274, (s16)(84 - bob), 0u);
    }

    /* En bas : Clé Dorée + Pont au cadenas vert ouvert illuminés */
    if (g_loop_tick >= 56u) {
        (void)video_draw_asset(CROM_ID_HTH_GOLD_KEY, 226, 147, 0u);
        (void)video_draw_asset(CROM_ID_HTH_BRIDGE_OPEN, 266, 147, 0u);
        if ((g_loop_tick & 16u) < 12u) {
            (void)video_draw_asset(CROM_ID_HTH_GOLD_STAR, 253, 154, 0u);
        }
    } else {
        /* Silhouettes présentes en veille douce en début de boucle */
        (void)video_draw_asset(CROM_ID_HTH_BRIDGE_OPEN, 266, 147, 0u);
    }
}

u8 howto_hostages_update_and_render(const arcade_input_t *in) {
    u8 i;
    u8 hero = (g_is_attract != 0u) ? HERO_DUTCH : squad_get()->active_idx;
    u8 confirm = (u8)(((in->pressed & (INPUT_BTN_A | INPUT_BTN_B)) != 0u) ||
                      ((in->sys_pressed & SYS_BTN_START) != 0u));

    if (hero >= 4u) hero = HERO_BILLY;

    g_alive_ticks++;
    g_loop_tick++;
    if (g_loop_tick >= HTH_LOOP_FRAMES) {
        if (g_is_attract != 0u) return HTH_ACT_ATTRACT_DONE;
        g_loop_tick = 0u;
    }

    g_anim_div++;
    if (g_anim_div >= 4u) {
        g_anim_div = 0u;
        g_step4 = (u8)((g_step4 + 1u) & 3u);
        g_step6++;
        if (g_step6 >= 6u) g_step6 = 0u;
    }

    /* 1. Fond multi-palettes RGB555 hd_hostage_howto_screen (5 tranches 64x224) */
    for (i = 0u; i < 5u; i++) {
        (void)video_draw_asset((u16)(CROM_ID_UI_HOSTAGE_HOWTO_0 + i), (s16)((u16)i << 6), 0, 0u);
    }

    /* 2. Chorégraphie 60 FPS des 3 boîtes (boucle 240 frames) */
    render_left_box();
    step_and_render_center_box(hero);
    render_right_box();

    /* 3. Validation par A, B ou START (REG_STATUS_B $380000) pour lancer la mission */
    if (g_alive_ticks > 10u && confirm != 0u) {
        sound_play_sfx(SND_SFX_UI_BLIP);
        return HTH_ACT_CONFIRM;
    }
    return HTH_ACT_NONE;
}
