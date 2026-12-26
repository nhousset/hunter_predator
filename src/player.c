/*
 * player.c — Physique 24.8, Course-Tir 8-Directions Continue, Hystérésis 8f & Roulade 6 Frames
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "player.h"
#include "physics.h"
#include "camera.h"
#include "render_sort.h"
#include "squad.h"
#include "enemies.h"
#include "proc_map.h"
#include "palm_grid.h"
#include "destructibles.h"
#include "hostages.h"
#include "hunt_xp.h"
#include "heli_extract.h"
#include "weapons.h"
#include "rpg_save.h"
#include "sound.h"
#include "video.h"
#include "crom_assets.h"

/* Directions canoniques avant H-Flip matériel SCB1 : 0=N, 1=NE, 2=E, 3=SE, 4=S */
static const u8 k_oct_to_dir5[8]  = { 0u, 1u, 2u, 3u, 4u, 3u, 2u, 1u };
static const u8 k_oct_to_hflip[8] = { 0u, 0u, 0u, 0u, 0u, 1u, 1u, 1u };
static const u8 k_roll_f18[18]    = { 0u,0u,0u, 1u,1u,1u, 2u,2u,2u, 3u,3u,3u, 4u,4u,4u, 5u,5u,5u };

/* Cycles de course 4 frames (N, NE, E-fallback, SE, S) à 15 fps (4 VBlanks/frame) */
static const u16 k_hero_run4[HERO_COUNT][5][4] = {
    {   /* DUTCH — vraies 8 directions harmonisées */
        { CROM_ID_D8_DUTCH_N_0,  CROM_ID_D8_DUTCH_N_1,  CROM_ID_D8_DUTCH_N_2,  CROM_ID_D8_DUTCH_N_3  },
        { CROM_ID_D8_DUTCH_NE_0, CROM_ID_D8_DUTCH_NE_1, CROM_ID_D8_DUTCH_NE_2, CROM_ID_D8_DUTCH_NE_3 },
        { CROM_ID_D8_DUTCH_E_0,  CROM_ID_D8_DUTCH_E_1,  CROM_ID_D8_DUTCH_E_3,  CROM_ID_D8_DUTCH_E_4  },
        { CROM_ID_D8_DUTCH_SE_0, CROM_ID_D8_DUTCH_SE_1, CROM_ID_D8_DUTCH_SE_2, CROM_ID_D8_DUTCH_SE_3 },
        { CROM_ID_D8_DUTCH_S_0,  CROM_ID_D8_DUTCH_S_1,  CROM_ID_D8_DUTCH_S_2,  CROM_ID_D8_DUTCH_S_3  },
    },
    {   /* BLAIN — Minigun M134 */
        { CROM_ID_D8_BLAIN_N_0,  CROM_ID_D8_BLAIN_N_1,  CROM_ID_D8_BLAIN_N_2,  CROM_ID_D8_BLAIN_N_1  },
        { CROM_ID_D8_BLAIN_N_0,  CROM_ID_D8_BLAIN_N_1,  CROM_ID_D8_BLAIN_N_2,  CROM_ID_D8_BLAIN_N_1  },
        { CROM_ID_D8_BLAIN_SE_0, CROM_ID_D8_BLAIN_SE_1, CROM_ID_D8_BLAIN_E_0,  CROM_ID_D8_BLAIN_E_1  },
        { CROM_ID_D8_BLAIN_SE_0, CROM_ID_D8_BLAIN_SE_1, CROM_ID_D8_BLAIN_E_0,  CROM_ID_D8_BLAIN_E_1  },
        { CROM_ID_D8_BLAIN_S_0,  CROM_ID_D8_BLAIN_S_1,  CROM_ID_D8_BLAIN_S_2,  CROM_ID_D8_BLAIN_S_1  },
    },
    {   /* BILLY — Pompe + Machette */
        { CROM_ID_D8_BILLY_N_0,  CROM_ID_D8_BILLY_N_1,  CROM_ID_D8_BILLY_N_2,  CROM_ID_D8_BILLY_N_1  },
        { CROM_ID_D8_BILLY_NE_0, CROM_ID_D8_BILLY_N_1,  CROM_ID_D8_BILLY_NE_0, CROM_ID_D8_BILLY_N_2  },
        { CROM_ID_D8_BILLY_E_0,  CROM_ID_D8_BILLY_E_1,  CROM_ID_D8_BILLY_E_2,  CROM_ID_D8_BILLY_E_1  },
        { CROM_ID_D8_BILLY_E_0,  CROM_ID_D8_BILLY_E_1,  CROM_ID_D8_BILLY_E_2,  CROM_ID_D8_BILLY_E_1  },
        { CROM_ID_D8_BILLY_S_0,  CROM_ID_D8_BILLY_S_1,  CROM_ID_D8_BILLY_S_2,  CROM_ID_D8_BILLY_S_1  },
    },
    {   /* DILLON — Double MP5 */
        { CROM_ID_DILLON_UP_0,   CROM_ID_DILLON_UP_1,   CROM_ID_DILLON_UP_0,   CROM_ID_DILLON_UP_1   },
        { CROM_ID_DILLON_UP_0,   CROM_ID_D8_DILLON_E_2, CROM_ID_DILLON_UP_1,   CROM_ID_D8_DILLON_E_2 },
        { CROM_ID_D8_DILLON_E_0, CROM_ID_D8_DILLON_E_1, CROM_ID_D8_DILLON_E_2, CROM_ID_D8_DILLON_E_3 },
        { CROM_ID_D8_DILLON_SE_0,CROM_ID_D8_DILLON_SE_1,CROM_ID_D8_DILLON_SE_2,CROM_ID_D8_DILLON_SE_1},
        { CROM_ID_D8_DILLON_S_0, CROM_ID_D8_DILLON_S_1, CROM_ID_D8_DILLON_S_2, CROM_ID_D8_DILLON_S_1 },
    },
    {   /* ANNA — Carabine */
        { CROM_ID_ANNA_UP_0,     CROM_ID_ANNA_UP_1,     CROM_ID_ANNA_UP_0,     CROM_ID_ANNA_UP_1     },
        { CROM_ID_ANNA_UP_0,     CROM_ID_ANNA_SIDE,     CROM_ID_ANNA_UP_1,     CROM_ID_ANNA_SIDE_1   },
        { CROM_ID_ANNA_SIDE,     CROM_ID_ANNA_SIDE_1,   CROM_ID_ANNA_SIDE,     CROM_ID_ANNA_SIDE_1   },
        { CROM_ID_ANNA_SIDE,     CROM_ID_ANNA_DOWN_1,   CROM_ID_ANNA_SIDE_1,   CROM_ID_ANNA_DOWN_0   },
        { CROM_ID_ANNA_DOWN_0,   CROM_ID_ANNA_DOWN_1,   CROM_ID_ANNA_DOWN_0,   CROM_ID_ANNA_DOWN_1   },
    },
};

/* Cycles de course Profil Est/Ouest 6 frames (15 fps = 4 VBlanks/frame) */
static const u16 k_hero_prof6[HERO_COUNT][6] = {
    { CROM_ID_D8_DUTCH_E_0,  CROM_ID_D8_DUTCH_E_1,  CROM_ID_D8_DUTCH_E_2,
      CROM_ID_D8_DUTCH_E_3,  CROM_ID_D8_DUTCH_E_4,  CROM_ID_D8_DUTCH_E_5  },
    { CROM_ID_D8_BLAIN_SE_0, CROM_ID_D8_BLAIN_SE_1, CROM_ID_D8_BLAIN_E_0,
      CROM_ID_D8_BLAIN_E_1,  CROM_ID_D8_BLAIN_E_0,  CROM_ID_D8_BLAIN_SE_1 },
    { CROM_ID_D8_BILLY_E_0,  CROM_ID_D8_BILLY_E_1,  CROM_ID_D8_BILLY_E_2,
      CROM_ID_BILLY_SIDE_1,  CROM_ID_D8_BILLY_E_2,  CROM_ID_D8_BILLY_E_1  },
    { CROM_ID_D8_DILLON_E_0, CROM_ID_D8_DILLON_E_1, CROM_ID_D8_DILLON_E_2,
      CROM_ID_D8_DILLON_E_3, CROM_ID_D8_DILLON_E_2, CROM_ID_D8_DILLON_E_1 },
    { CROM_ID_ANNA_SIDE,     CROM_ID_ANNA_SIDE_1,   CROM_ID_ANNA_SIDE,
      CROM_ID_ANNA_SIDE_1,   CROM_ID_ANNA_SIDE,     CROM_ID_ANNA_SIDE_1   },
};

static player_t g_player;

u8 player_vec_to_octant(s16 dx, s16 dy) {
    s32 ax = (dx < 0) ? -(s32)dx : (s32)dx;
    s32 ay = (dy < 0) ? -(s32)dy : (s32)dy;
    if ((ax << 8) < (ay * 106)) return (dy < 0) ? OCT_N : OCT_S;
    if ((ay << 8) < (ax * 106)) return (dx >= 0) ? OCT_E : OCT_W;
    if (dx >= 0) return (dy < 0) ? OCT_NE : OCT_SE;
    return (dy < 0) ? OCT_NW : OCT_SW;
}

void player_redeploy_next_loop(s16 spawn_px, s16 spawn_py) {
    g_player.x_fp = PX_TO_FP(spawn_px); g_player.y_fp = PX_TO_FP(spawn_py);
    g_player.vx_fp = 0; g_player.vy_fp = 0; g_player.push_vx_fp = 0; g_player.push_vy_fp = 0;
    g_player.px = spawn_px; g_player.py = spawn_py;
    g_player.facing_dx = 0; g_player.facing_dy = 1; g_player.dash_dx = 0; g_player.dash_dy = 1;
    g_player.move_octant = OCT_S; g_player.aim_octant = OCT_S;
    g_player.display_octant = OCT_S; g_player.turn_tick = 0u;
    g_player.aim_hyst_timer = 0u; g_player.aim_active_timer = 0u;
    g_player.is_moving = 0u; g_player.anim_tick = 0u; g_player.prof_frame = 0u;
    g_player.shoot_anim_timer = 0u; g_player.shoot_dir_x = 1; g_player.shoot_alt = 0u;
    g_player.recoil_timer = 0u; g_player.ambush_boost_timer = 0u;
    g_player.dash_timer = 0u; g_player.dash_cooldown = 0u; g_player.invuln_timer = 60u;
    g_player.is_muddy = 0u; g_player.under_palm = 0u; g_player.in_cover = 0u;
    g_player.cover_charge = 0u; g_player.mud_timer = 0u;
    g_player.terrain_under_feet = TILE_GROUND; g_player.silent_magnet_mode = 0u;
    g_player.heat = 0u; g_player.cool_tick = 0u; g_player.water_wash_tick = 0u;
    camera_snap(g_player.x_fp, g_player.y_fp);
    g_player.cam_x = camera_get()->px; g_player.cam_y = camera_get()->py;
}

void player_init(s16 spawn_px, s16 spawn_py) {
    g_player.score = 0u; g_player.dog_tags = 0u;
    player_redeploy_next_loop(spawn_px, spawn_py);
    g_player.invuln_timer = 30u;
}

void player_notify_aim_vec(s16 aim_dx, s16 aim_dy) {
    u8 want;
    if (aim_dx == 0 && aim_dy == 0) return;
    want = player_vec_to_octant(aim_dx, aim_dy);
    if (g_player.aim_active_timer == 0u || (want != g_player.aim_octant && g_player.aim_hyst_timer == 0u)) {
        g_player.aim_octant = want;
        g_player.aim_hyst_timer = AIM_HYSTERESIS_FRAMES;
    }
    g_player.aim_active_timer = 14u;
    if (g_player.aim_octant >= OCT_NE && g_player.aim_octant <= OCT_SE)      g_player.shoot_dir_x = 1;
    else if (g_player.aim_octant >= OCT_SW && g_player.aim_octant <= OCT_NW) g_player.shoot_dir_x = -1;
}

void player_notify_shot(s8 target_dir_x) {
    g_player.shoot_anim_timer = 8u;
    g_player.shoot_alt ^= 1u;
    if (target_dir_x != 0 && g_player.aim_active_timer == 0u) player_notify_aim_vec((s16)target_dir_x * 32, 0);
}

void player_add_soft_push(s16 away_dx, s16 away_dy, s16 impulse_fp) {
    if (g_player.dash_timer > 0u) return;
    physics_add_soft_repel_24_8(&g_player.push_vx_fp, &g_player.push_vy_fp, away_dx, away_dy, impulse_fp);
}

void player_update(const arcade_input_t *in) {
    const hero_def_t *def;
    const squad_state_t *sq = squad_get();
    s8 move_dx, move_dy;
    s32 step_vx, step_vy;
    u8 terrain, target_oct, was_muddy = g_player.is_muddy;
    u8 lv_boots = hunt_xp_get_level(UPG_BOOTS), lv_roll = hunt_xp_get_level(UPG_ROLL);
    u8 lv_armor = hunt_xp_get_level(UPG_MUD_ARMOR);

    if (sq->alive_count == 0u || heli_extract_is_player_boarded() != 0u) return;

    /* Cadence de foulée constante à 4 VBlanks/frame (15 fps) sans jamais reset lors d'un virage ! */
    g_player.is_moving = (u8)(in->dx != 0 || in->dy != 0);
    if (g_player.is_moving != 0u) {
        g_player.facing_dx = in->dx; g_player.facing_dy = in->dy;
        g_player.move_octant = player_vec_to_octant((s16)in->dx, (s16)in->dy);
        g_player.anim_tick++;
        if ((g_player.anim_tick & 3u) == 0u) {
            g_player.prof_frame = (u8)((g_player.prof_frame + 1u >= 6u) ? 0u : (g_player.prof_frame + 1u));
        }
    } else {
        g_player.anim_tick = 0u; g_player.prof_frame = 0u;
    }

    if (g_player.aim_hyst_timer > 0u)     g_player.aim_hyst_timer--;
    if (g_player.aim_active_timer > 0u)   g_player.aim_active_timer--;
    if (g_player.shoot_anim_timer > 0u)   g_player.shoot_anim_timer--;
    if (g_player.recoil_timer > 0u)       g_player.recoil_timer--;
    if (g_player.ambush_boost_timer > 0u) g_player.ambush_boost_timer--;
    if (g_player.invuln_timer > 0u)       g_player.invuln_timer--;
    if (g_player.dash_cooldown > 0u)      g_player.dash_cooldown--;

    g_player.silent_magnet_mode = (u8)((in->held & INPUT_BTN_A) != 0u);
    if (g_player.silent_magnet_mode != 0u) g_player.aim_active_timer = 0u;

    /* Interpolation de rotation progressive sur la rose 0..7 (+-1 cran toutes les 2 frames = 8f pour 180°) */
    target_oct = (g_player.aim_active_timer > 0u) ? g_player.aim_octant : g_player.move_octant;
    if (g_player.display_octant != target_oct) {
        if (g_player.turn_tick > 0u) g_player.turn_tick--;
        else {
            u8 cw = (u8)((target_oct - g_player.display_octant) & 7u);
            g_player.display_octant = (cw <= 4u) ? (u8)((g_player.display_octant + 1u) & 7u)
                                                 : (u8)((g_player.display_octant + 7u) & 7u);
            g_player.turn_tick = 1u;
        }
    } else {
        g_player.turn_tick = 0u;
    }

    /* Bouton B : Roulade tactique 6 frames x 3 ticks = 18 frames (ou déclenchement de piège) */
    if ((in->pressed & INPUT_BTN_B) != 0u) {
        u8 handled = (g_player.is_muddy != 0u)
                     ? squad_try_mud_switch(g_player.px, g_player.py)
                     : traps_try_context_trigger(g_player.px, g_player.py);
        if (handled == 0u && g_player.dash_timer == 0u && g_player.dash_cooldown == 0u) {
            u8 cd_cut = (lv_roll > 0u) ? (u8)(lv_roll * 3u) : 0u;
            u8 bonus_inv = (u8)((rpg_get_dash_frames() > 15u ? 6u : 0u) + (lv_roll << 2));
            g_player.dash_timer = ROLL_TOTAL_FRAMES;
            g_player.dash_cooldown = (u8)(ROLL_TOTAL_FRAMES + MUD_DASH_COOLDOWN -
                                          ((cd_cut < MUD_DASH_COOLDOWN) ? cd_cut : 12u));
            g_player.dash_dx = (in->dx != 0 || in->dy != 0) ? in->dx : g_player.facing_dx;
            g_player.dash_dy = (in->dx != 0 || in->dy != 0) ? in->dy : g_player.facing_dy;
            if (bonus_inv > 0u) player_grant_invuln((u8)(ROLL_TOTAL_FRAMES + bonus_inv));
            sound_play_sfx(SND_SFX_MUD_SWITCH);
            if (lv_roll >= 2u) {
                weapons_fire_angle32(g_player.px, g_player.py, 0u,  4u, 2u, 0u);
                weapons_fire_angle32(g_player.px, g_player.py, 16u, 4u, 2u, 0u);
            }
            if (g_player.in_cover == 0u) (void)enemies_try_perfect_dodge();
        }
    }

    if ((in->pressed & INPUT_BTN_C) != 0u &&
        squad_try_overdrive(g_player.px, g_player.py) == 0u && g_player.in_cover != 0u) {
        g_player.is_muddy = 0u; g_player.mud_timer = 0u; g_player.ambush_boost_timer = 150u;
        destructibles_spawn_explosion(g_player.px, g_player.py);
        enemies_aoe_blast(g_player.px, g_player.py, 76, 5u, 240u);
        sound_play_sfx(SND_SFX_LOG_EXPLODE);
    }

    def = squad_active_def();
    if (g_player.dash_timer > 0u) {
        physics_calc_roll_vel_24_8(g_player.dash_timer, g_player.dash_dx, g_player.dash_dy,
                                   lv_roll, &g_player.vx_fp, &g_player.vy_fp);
        g_player.dash_timer--;
        move_dx = g_player.dash_dx; move_dy = g_player.dash_dy;
    } else if (sq->active_idx == HERO_BILLY && sq->ovr_timer > 0u) {
        move_dx = (in->dx != 0 || in->dy != 0) ? in->dx : g_player.facing_dx;
        move_dy = (in->dx != 0 || in->dy != 0) ? in->dy : g_player.facing_dy;
        physics_step_inertia_24_8(&g_player.vx_fp, &g_player.vy_fp, move_dx, move_dy, 960);
    } else {
        u16 walk_spd = (u16)(rpg_modify_walk_speed(def->speed_fp) + (u16)lv_boots * 48u);
        s32 max_spd = (g_player.silent_magnet_mode != 0u) ? (PLAYER_SPEED_FOCUS + (s32)lv_boots * 32) : (s32)walk_spd;
        move_dx = in->dx; move_dy = in->dy;
        physics_step_inertia_24_8(&g_player.vx_fp, &g_player.vy_fp, move_dx, move_dy, max_spd);
    }

    step_vx = g_player.vx_fp + g_player.push_vx_fp;
    step_vy = g_player.vy_fp + g_player.push_vy_fp;
    physics_move_with_corner_slide(&g_player.x_fp, &g_player.y_fp, step_vx, step_vy);
    physics_damp_pushback_24_8(&g_player.push_vx_fp, &g_player.push_vy_fp);
    g_player.px = FP_TO_PX(g_player.x_fp);
    g_player.py = FP_TO_PX(g_player.y_fp);

    g_player.under_palm = palm_grid_is_under_intact(g_player.px, g_player.py);
    if (g_player.under_palm != 0u && g_player.silent_magnet_mode != 0u) {
        if (g_player.cover_charge < 45u) g_player.cover_charge++;
        g_player.heat = (g_player.heat > 2u) ? (u8)(g_player.heat - 2u) : 0u;
    } else {
        if (g_player.cover_charge >= 20u) g_player.ambush_boost_timer = (u8)(120u + lv_armor * 20u);
        g_player.cover_charge = 0u;
    }

    terrain = map_sample_foot_terrain(g_player.px, (s16)(g_player.py - 2));
    g_player.terrain_under_feet = terrain;
    if (terrain == TILE_WATER) {
        g_player.is_muddy = 0u; g_player.mud_timer = 0u; g_player.water_wash_tick = 0u;
    } else {
        g_player.water_wash_tick = 0u;
        if (terrain == TILE_MUD) {
            if (g_player.is_muddy == 0u) sound_play_sfx(SND_SFX_MUD_SWITCH);
            g_player.is_muddy = 1u; g_player.mud_timer = 180u; g_player.heat = 0u;
        } else if (g_player.is_muddy != 0u) {
            u8 dec = (g_player.shoot_anim_timer > 0u) ? 2u : 1u;
            if (g_player.mud_timer > dec) { g_player.mud_timer = (u16)(g_player.mud_timer - dec); g_player.heat = 0u; }
            else                          { g_player.mud_timer = 0u; g_player.is_muddy = 0u; }
        }
    }

    g_player.in_cover = (u8)((g_player.is_muddy != 0u) ||
                             (g_player.under_palm != 0u && g_player.silent_magnet_mode != 0u));
    if (g_player.heat > 0u && g_player.in_cover == 0u) {
        u8 cool_period = (g_player.silent_magnet_mode != 0u) ? 4u : 22u;
        g_player.cool_tick++;
        if (g_player.cool_tick >= cool_period) { g_player.cool_tick = 0u; g_player.heat--; }
    } else {
        g_player.cool_tick = 0u;
    }

    if (rpg_get_bonus_range() > 0 || hunt_xp_get_level(UPG_RADAR) >= 2u) {
        enemies_aoe_blast(g_player.px, g_player.py, 72, 0u, 90u);
    }

    squad_tick(g_player.in_cover, was_muddy, g_player.px, g_player.py);
    camera_update(g_player.x_fp, g_player.y_fp, move_dx, move_dy);
    g_player.cam_x = camera_get()->px;
    g_player.cam_y = camera_get()->py;
}

void player_add_heat(u8 amount) {
    u16 next;
    if (g_player.in_cover != 0u) { g_player.heat = 0u; return; }
    next = (u16)(g_player.heat + amount);
    g_player.heat = (next > HEAT_MAX) ? HEAT_MAX : (u8)next;
}

void player_add_score(u16 pts)   { g_player.score += (u32)pts; }
void player_add_score32(u32 pts) { g_player.score += pts; }

void player_add_dog_tag(void) {
    if (g_player.dog_tags < 9999u) g_player.dog_tags++;
    g_player.score += rpg_calc_score(25u, 1u, 0u);
    squad_add_overdrive(4u);
    hunt_xp_grant_dogtag();
    rpg_on_dog_tags_gained(1u);
}

void player_add_dog_tags_bulk(u16 count) {
    u32 tot = (u32)g_player.dog_tags + (u32)count;
    g_player.dog_tags = (tot > 9999u) ? 9999u : (u16)tot;
    rpg_on_dog_tags_gained(count);
}

void player_grant_invuln(u8 frames) {
    if (frames > g_player.invuln_timer) g_player.invuln_timer = frames;
}

void player_try_damage(u8 dmg) {
    if (g_player.dash_timer > 0u || g_player.invuln_timer > 0u || heli_extract_is_player_boarded() != 0u) return;
    if (hunt_xp_get_level(UPG_MUD_ARMOR) >= 3u && dmg > 1u) dmg--;
    if (squad_take_damage(dmg, g_player.px, g_player.py) != 0u) {
        g_player.recoil_timer = 8u;
    }
}

u8 pl_mud_ambush_bonus(void) {
    return (u8)(g_player.in_cover != 0u || squad_get()->post_mud_timer > 0u || g_player.ambush_boost_timer > 0u);
}

void player_render_shadow(s16 cam_x, s16 cam_y) {
    if (squad_get()->alive_count == 0u || heli_extract_is_player_boarded() != 0u) return;
    /* Ombre portée ovale constante 18x7 px centrée sur (x >> 8, y_feet >> 8) */
    (void)video_draw_asset(CROM_ID_FX_SHADOW_OVAL, (s16)(g_player.px - cam_x - 16), (s16)(g_player.py - cam_y - 9), 0u);
}

void player_render(s16 cam_x, s16 cam_y) {
    const hero_def_t *def = squad_active_def();
    const squad_state_t *sq = squad_get();
    u8 hero = (sq->active_idx < HERO_COUNT) ? sq->active_idx : 0u;
    s16 y_feet = (s16)(g_player.py - cam_y);
    s16 sx = (s16)(g_player.px - cam_x - 24);
    s16 sy = (s16)(y_feet - 46);
    u8 oct = g_player.display_octant & 7u;
    u8 dir5 = k_oct_to_dir5[oct];
    u8 hflip = k_oct_to_hflip[oct];
    u8 pal_override = 0u;
    u16 asset;

    if (sq->alive_count == 0u) return;
    (void)video_draw_hud_asset((g_player.in_cover != 0u) ? def->spr_port_mud : def->spr_port, 4, 2, 0u, 0u);
    if (heli_extract_is_player_boarded() != 0u) return;

    if (g_player.dash_timer > 0u) {
        u8 idx18 = (g_player.dash_timer <= ROLL_TOTAL_FRAMES) ? (u8)(ROLL_TOTAL_FRAMES - g_player.dash_timer) : 17u;
        u16 base_roll = (hero == HERO_BLAIN) ? CROM_ID_D8_BLAIN_ROLL_0 : CROM_ID_D8_DUTCH_ROLL_0;
        asset = (u16)(base_roll + k_roll_f18[idx18]);
        hflip = (u8)(g_player.dash_dx < 0);
        if (hero != HERO_DUTCH && hero != HERO_BLAIN && def->spr_down_0 < CROM_ASSET_COUNT)
            pal_override = g_crom_assets[def->spr_down_0].palette_slot;
    } else if (hero == HERO_BILLY && sq->machete_cd > 8u && g_player.is_moving == 0u) {
        asset = CROM_ID_BILLY_MACH_0; hflip = (u8)(g_player.shoot_dir_x < 0);
    } else if (g_player.is_moving != 0u) {
        asset = (dir5 == 2u) ? k_hero_prof6[hero][g_player.prof_frame]
                             : k_hero_run4[hero][dir5][(g_player.anim_tick >> 2) & 3u];
    } else if (g_player.recoil_timer > 0u && (hero == HERO_DUTCH || hero == HERO_BLAIN)) {
        u16 base_hit = (hero == HERO_BLAIN) ? CROM_ID_D8_BLAIN_HIT_0 : CROM_ID_D8_DUTCH_HIT_0;
        asset = (g_player.recoil_timer > 4u) ? base_hit : (u16)(base_hit + 1u);
    } else if ((g_player.shoot_anim_timer > 0u || sq->ovr_timer > 0u) && (g_player.shoot_alt & 1u) != 0u) {
        if (hero == HERO_DUTCH && dir5 > 0u) {
            static const u16 k_dutch_rg[5] = {
                CROM_ID_D8_DUTCH_N_0, CROM_ID_D8_DUTCH_RG_NE, CROM_ID_D8_DUTCH_RG_E,
                CROM_ID_D8_DUTCH_RG_SE, CROM_ID_D8_DUTCH_RG_S
            };
            asset = k_dutch_rg[dir5];
        } else {
            asset = (dir5 == 2u) ? def->spr_shoot_1 : k_hero_run4[hero][dir5][0];
        }
    } else {
        asset = (dir5 == 2u) ? k_hero_prof6[hero][0] : k_hero_run4[hero][dir5][0];
    }

    if (g_player.is_muddy != 0u && (g_player.mud_timer > 45u || (g_player.mud_timer & 4u) == 0u)) {
        pal_override = def->pal_mud;
    }
    if (g_player.recoil_timer >= 7u) {
        pal_override = PAL_HIT_FLASH_WHITE;
    } else if (g_player.invuln_timer > 0u && ((g_player.invuln_timer & 4u) != 0u)) {
        pal_override = PAL_INVULN_TINT;
    }
    render_sort_add(asset, sx, sy, y_feet, pal_override, hflip);
}

const player_t *player_get(void) { return &g_player; }
