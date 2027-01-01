/*
 * howto_anim.c — Écran « COMMENT JOUER » 100 % Animé 60 FPS façon Metal Slug (3 Boîtes + Bandeau)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "howto_anim.h"
#include "player.h"
#include "anim.h"
#include "squad.h"
#include "video.h"
#include "sound.h"
#include "crom_assets.h"

#define HTP_LOOP_FRAMES     360u
#define HTP_BOMB_CYCLE      180u
#define HTP_BTN_PERIOD      75u
#define HTP_MAX_TRACERS     4u

/* Boîte Gauche : cadre intérieur sombre x=[16..105], y=[77..187], centre X=60 */
#define BOX1_CX             60
#define BOX1_CLIP_X0        27
#define BOX1_CLIP_X1        93
#define BOX1_CLIP_Y0        89
#define BOX1_CLIP_Y1        130

/* Boîte Centrale : cadre intérieur sombre x=[119..208], y=[77..187], centre X=160..162 */
#define BOX2_CX             162
#define BOX2_BULLET_X0      127
#define BOX2_BULLET_X1      199

/* Boîte Droite : cadre intérieur sombre x=[216..311], y=[77..187], centre X=260..263 */
#define BOX3_CX             263

typedef struct {
    s16 x, y;
    s8  vx, vy;
    u8  active, spark_ttl;
} htp_tracer_t;

static htp_tracer_t g_tracers[HTP_MAX_TRACERS];
static u16 g_loop_tick;
static u16 g_alive_ticks;
static u8  g_is_attract;
static u8  g_joy_idx, g_joy_sub;
static u8  g_anim_div, g_step4, g_step6, g_shot_cd;
static u8  g_btn_sub, g_btn_which, g_roll_side;
static u8  g_bomb_sub, g_start_sub;
static s16 g_box2_x, g_red_bx;

/* 5 positions du stick boule rouge toutes les 24 frames + direction commando & vecteur balle */
static const u16 k_joy_sprites[5] = {
    CROM_ID_HTP_JOY_3, /* Droite ->   */
    CROM_ID_HTP_JOY_2, /* Diag NE ↗   */
    CROM_ID_HTP_JOY_0, /* Haut / Nord */
    CROM_ID_HTP_JOY_1, /* Gauche <-   */
    CROM_ID_HTP_JOY_4  /* Bas ↓       */
};
static const u8 k_joy_oct[5]   = { OCT_E, OCT_NE, OCT_N, OCT_W, OCT_S };
static const s8 k_joy_vx[5]    = {  5,  4,  0, -5,  0 };
static const s8 k_joy_vy[5]    = {  0, -3, -4,  0,  4 };
static const s8 k_muzzle_dx[5] = {  9,  8,  1, -9, -1 };
static const s8 k_muzzle_dy[5] = {-10,-13,-16,-10, -5 };

void howto_anim_reset(u8 is_attract) {
    u8 i;
    for (i = 0u; i < HTP_MAX_TRACERS; i++) {
        g_tracers[i].active = 0u;
        g_tracers[i].spark_ttl = 0u;
    }
    g_is_attract = is_attract;
    g_loop_tick = 0u;
    g_alive_ticks = 0u;
    g_joy_idx = 0u;
    g_joy_sub = 0u;
    g_anim_div = 0u;
    g_step4 = 0u;
    g_step6 = 0u;
    g_shot_cd = 1u;
    /* Décalage initial calé pour que bouton claqué, stick incliné et bombe C4 brillent ensemble */
    g_btn_sub = 21u;
    g_btn_which = 0u;
    g_roll_side = 0u;
    g_box2_x = BOX2_CX - 9;
    g_red_bx = 0;
    g_bomb_sub = 0u;
    g_start_sub = 0u;
}

static void draw_commando_at(u8 hero, s16 cx, s16 y_feet, u16 asset, u8 pal_ov, u8 hflip) {
    s16 sx, sy;
    (void)hero;
    (void)video_draw_asset(CROM_ID_FX_SHADOW_OVAL, (s16)(cx - 8), (s16)(y_feet - 8), 0u);
    anim_calc_foot_xy(asset, cx, y_feet, &sx, &sy);
    (void)video_draw_asset_ex(asset, sx, sy, pal_ov, hflip);
}

static void step_and_draw_left_box(u8 hero) {
    u8 i, hflip = 0u;
    u16 hero_spr;
    s16 hero_y_feet = (k_joy_oct[g_joy_idx] == OCT_S) ? 123 : 128;

    g_joy_sub++;
    if (g_joy_sub >= 24u) {
        g_joy_sub = 0u;
        g_joy_idx++;
        if (g_joy_idx >= 5u) g_joy_idx = 0u;
    }

    if (g_shot_cd > 0u) g_shot_cd--;
    else {
        g_shot_cd = 5u;
        for (i = 0u; i < HTP_MAX_TRACERS; i++) {
            if (g_tracers[i].active == 0u) {
                g_tracers[i].x = (s16)(BOX1_CX + (s16)k_muzzle_dx[g_joy_idx]);
                g_tracers[i].y = (s16)(hero_y_feet + (s16)k_muzzle_dy[g_joy_idx]);
                g_tracers[i].vx = k_joy_vx[g_joy_idx];
                g_tracers[i].vy = k_joy_vy[g_joy_idx];
                g_tracers[i].spark_ttl = 0u;
                g_tracers[i].active = 1u;
                break;
            }
        }
    }

    hero_spr = player_get_hero_run_asset(hero, k_joy_oct[g_joy_idx], g_step4, g_step6, &hflip);
    draw_commando_at(hero, BOX1_CX, hero_y_feet, hero_spr, 0u, hflip);

    /* Balles traçantes + éclats d'impact clippés strictement à l'intérieur du cadre gauche */
    for (i = 0u; i < HTP_MAX_TRACERS; i++) {
        htp_tracer_t *tr = &g_tracers[i];
        if (tr->active == 0u) continue;
        if (tr->spark_ttl > 0u) {
            tr->spark_ttl--;
            if (tr->spark_ttl == 0u) { tr->active = 0u; continue; }
            (void)video_draw_asset(CROM_ID_SPARK_0, (s16)(tr->x - 8), (s16)(tr->y - 8), 0u);
        } else {
            u16 b_spr = ((i & 1u) != 0u) ? CROM_ID_FX_TRACER_2 : CROM_ID_FX_TRACER_1;
            tr->x = (s16)(tr->x + (s16)tr->vx);
            tr->y = (s16)(tr->y + (s16)tr->vy);
            if (tr->x <= BOX1_CLIP_X0) { tr->x = BOX1_CLIP_X0; tr->spark_ttl = 4u; }
            if (tr->x >= BOX1_CLIP_X1) { tr->x = BOX1_CLIP_X1; tr->spark_ttl = 4u; }
            if (tr->y <= BOX1_CLIP_Y0) { tr->y = BOX1_CLIP_Y0; tr->spark_ttl = 4u; }
            if (tr->y >= BOX1_CLIP_Y1) { tr->y = BOX1_CLIP_Y1; tr->spark_ttl = 4u; }
            (void)video_draw_asset_ex(b_spr, (s16)(tr->x - 8), (s16)(tr->y - 8), 0u, (u8)(tr->vx < 0));
        }
    }

    /* En bas (Y = 158) : Joystick boule rouge animé sur ses 5 inclinaisons */
    (void)video_draw_asset(k_joy_sprites[g_joy_idx], BOX1_CX - 24, 158 - 22, 0u);
}

static void step_and_draw_center_box(u8 hero) {
    static const u8 k_roll_f18[18] = { 0u,0u,0u, 1u,1u,1u, 2u,2u,2u, 3u,3u,3u, 4u,4u,4u, 5u,5u,5u };
    u8 btn_f = 0u, a_f = 0u, b_f = 0u, hflip = 0u, pal_ov = 0u;
    u16 hero_spr;

    g_btn_sub++;
    if (g_btn_sub >= HTP_BTN_PERIOD) {
        g_btn_sub = 0u;
        g_btn_which ^= 1u;
        g_roll_side ^= 1u;
        if (g_is_attract == 0u) sound_play_sfx(SND_SFX_UI_BLIP);
    }

    /* Animation 3 frames du bouton A (rouge) ou B (jaune) en alternance avec couronne d'étincelles */
    if (g_btn_sub < 3u)       btn_f = 1u;
    else if (g_btn_sub < 12u) btn_f = 2u;
    else if (g_btn_sub < 16u) btn_f = 1u;
    if (g_btn_which == 0u) a_f = btn_f; else b_f = btn_f;

    /* Balle rouge ennemie traversant la boîte centrale juste au moment de l'esquive */
    if (g_btn_sub >= 60u) {
        s16 prog = (s16)((g_btn_sub - 60u) * 2u);
        g_red_bx = (g_roll_side == 0u) ? (s16)(BOX2_BULLET_X0 + prog) : (s16)(BOX2_BULLET_X1 - prog);
    } else if (g_btn_sub < 22u) {
        s16 prog = (s16)(30 + (s16)(g_btn_sub * 2u));
        g_red_bx = (g_roll_side == 0u) ? (s16)(BOX2_BULLET_X0 + prog) : (s16)(BOX2_BULLET_X1 - prog);
    } else {
        g_red_bx = 0;
    }

    /* Roulade fluide 6 frames (18 ticks) synchronisée sur le claquement du bouton */
    if (g_btn_sub < 18u) {
        if (g_roll_side != 0u) {
            g_box2_x = (s16)((BOX2_CX - 9) + (s16)g_btn_sub);
            hflip = 0u;
        } else {
            g_box2_x = (s16)((BOX2_CX + 9) - (s16)g_btn_sub);
            hflip = 1u;
        }
        hero_spr = player_get_hero_roll_asset(hero, k_roll_f18[g_btn_sub], &pal_ov);
    } else {
        u8 face_oct = (g_box2_x < BOX2_CX) ? OCT_E : OCT_W;
        hero_spr = player_get_hero_run_asset(hero, face_oct, g_step4, g_step6, &hflip);
    }

    draw_commando_at(hero, g_box2_x, 128, hero_spr, pal_ov, hflip);

    if (g_red_bx >= BOX2_BULLET_X0 && g_red_bx <= BOX2_BULLET_X1) {
        (void)video_draw_asset(CROM_ID_FX_FIREBALL, (s16)(g_red_bx - 8), 106 - 8, 0u);
    }

    /* En bas (Y = 158) : Boutons A rouge et B jaune côte à côte */
    (void)video_draw_asset((u16)(CROM_ID_HTP_BTN_A_0 + a_f), 144 - 16, 158 - 16, 0u);
    (void)video_draw_asset((u16)(CROM_ID_HTP_BTN_B_0 + b_f), 180 - 16, 158 - 16, 0u);
}

static void step_and_draw_right_box(u8 hero) {
    u8 hflip = 0u;
    u16 hero_spr, badge_spr;
    s16 hero_x;

    g_bomb_sub++;
    if (g_bomb_sub >= HTP_BOMB_CYCLE) g_bomb_sub = 0u;

    if (g_bomb_sub <= 35u) {
        /* 0..35 : Le commando avance sur la Sacoche de C4 et la ramasse */
        s16 adv = (g_bomb_sub < 32u) ? (s16)g_bomb_sub : 32;
        hero_x = (s16)(236 + adv);
        hero_spr = player_get_hero_run_asset(hero, OCT_E, g_step4, g_step6, &hflip);
        if (g_bomb_sub < 33u) {
            (void)video_draw_asset(CROM_ID_C4_LOOT_PACK, 270 - 8, 124 - 10, 0u);
        }
        draw_commando_at(hero, hero_x, 128, hero_spr, 0u, hflip);
        badge_spr = CROM_ID_HTP_BADGE_2;
        if (g_is_attract == 0u && g_bomb_sub == 34u) sound_play_sfx(SND_SFX_LASER_LOCK);
    } else if (g_bomb_sub <= 140u) {
        /* 36..140 : Bombe C4 armée sur 5 frames d'alerte rouge + décompte badge 2 -> 1 */
        u8 elapsed = (u8)(g_bomb_sub - 36u);
        s16 ret = (elapsed < 24u) ? (s16)(268 - (s16)elapsed) : 244;
        u8 stage = (elapsed < 21u) ? 0u : ((elapsed < 42u) ? 1u : ((elapsed < 63u) ? 2u :
                   ((elapsed < 84u) ? 3u : 4u)));
        hero_x = ret;
        hero_spr = player_get_hero_run_asset(hero, OCT_E, g_step4, g_step6, &hflip);
        draw_commando_at(hero, hero_x, 128, hero_spr, 0u, hflip);

        if (stage < 3u) {
            (void)video_draw_asset((u16)(CROM_ID_C4_ARMED_0 + stage), 278 - 8, 124 - 10, 0u);
        } else {
            u16 big_c4 = (stage == 3u || ((elapsed & 2u) != 0u)) ? CROM_ID_C4_ARMED_4 : CROM_ID_C4_ARMED_3;
            (void)video_draw_asset(big_c4, 278 - 8, 124 - 10, 0u);
        }
        badge_spr = (g_bomb_sub < 89u) ? CROM_ID_HTP_BADGE_2 : CROM_ID_HTP_BADGE_1;
    } else {
        /* 141..179 : Badge en flash + 4 frames de grosse explosion thermique dans la boîte */
        u8 ex_t = (u8)(g_bomb_sub - 141u);
        u8 ex_f = (ex_t < 10u) ? 0u : ((ex_t < 20u) ? 1u : ((ex_t < 30u) ? 2u : 3u));
        hero_spr = player_get_hero_run_asset(hero, OCT_E, g_step4, g_step6, &hflip);
        draw_commando_at(hero, 240, 128, hero_spr, 0u, hflip);
        (void)video_draw_asset((u16)(CROM_ID_C4_EXPL_0 + ex_f), 276 - 32, 124 - 36, 0u);
        badge_spr = CROM_ID_HTP_BADGE_FLASH;
        if (g_is_attract == 0u && g_bomb_sub == 141u) sound_play_sfx(SND_SFX_LOG_EXPLODE);
    }

    /* En bas (Y = 158) : Badge lumineux 2 billes -> 1 bille -> flash */
    (void)video_draw_asset(badge_spr, BOX3_CX - 24, 158 - 16, 0u);
}

u8 howto_anim_update_and_render(const arcade_input_t *in) {
    u8 i;
    u8 hero = (g_is_attract != 0u) ? HERO_DUTCH : squad_get()->active_idx;
    u8 confirm = (u8)(((in->pressed & (INPUT_BTN_A | INPUT_BTN_B)) != 0u) ||
                      ((in->sys_pressed & SYS_BTN_START) != 0u));

    if (hero >= 4u) hero = HERO_DUTCH;

    g_alive_ticks++;
    g_loop_tick++;
    if (g_loop_tick >= HTP_LOOP_FRAMES) {
        if (g_is_attract != 0u) return HOWTO_ACT_ATTRACT_DONE;
        g_loop_tick = 0u;
    }

    /* Cadence jambes 15 fps (4 VBlanks/frame) commune aux 3 boîtes */
    g_anim_div++;
    if (g_anim_div >= 4u) {
        g_anim_div = 0u;
        g_step4 = (u8)((g_step4 + 1u) & 3u);
        g_step6++;
        if (g_step6 >= 6u) g_step6 = 0u;
    }

    /* 1. Fond multi-palettes RGB555 hd_controls_screen (5 tranches 64x224) */
    for (i = 0u; i < 5u; i++) {
        (void)video_draw_asset((u16)(CROM_ID_UI_CONTROLS_0 + i), (s16)((u16)i << 6), 0, 0u);
    }

    /* 2. Chorégraphie temps réel 60 FPS des 3 boîtes */
    step_and_draw_left_box(hero);
    step_and_draw_center_box(hero);
    step_and_draw_right_box(hero);

    /* 3. Bandeau bas : bouton gris START enfoncé périodiquement à côté de START : PAUSE & CARTE */
    g_start_sub++;
    if (g_start_sub >= 72u) g_start_sub = 0u;
    (void)video_draw_asset((g_start_sub < 18u) ? CROM_ID_HTP_BTN_START_1 : CROM_ID_HTP_BTN_START_0,
                           132, 197, 0u);

    if (g_alive_ticks > 8u && confirm != 0u) {
        sound_play_sfx(SND_SFX_SHOT_M16);
        return HOWTO_ACT_CONFIRM;
    }
    return HOWTO_ACT_NONE;
}
