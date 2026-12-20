/*
 * player.c — 8.8 Fixed-Point Movement, Sliding AABB, Mud/Water, Dash & RPG Skills
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#include "player.h"
#include "squad.h"
#include "enemies.h"
#include "map_poi.h"
#include "traps.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "tate_video.h"
#include "crom_assets.h"

#define HITBOX_HALF_W       7
#define HITBOX_TOP_OFF      4
#define HITBOX_BOT_OFF      11

static player_t g_player;

static void update_camera(void) {
    s16 cx = (s16)(g_player.px - (TATE_WIDTH >> 1));
    s16 cy = (s16)(g_player.py - (TATE_HEIGHT >> 1));

    if (cx < 0) cx = 0;
    else if (cx > CAM_MAX_X) cx = CAM_MAX_X;
    if (cy < 0) cy = 0;
    else if (cy > CAM_MAX_Y) cy = CAM_MAX_Y;

    g_player.cam_x = cx;
    g_player.cam_y = cy;
}

void player_redeploy_next_loop(s16 spawn_px, s16 spawn_py) {
    g_player.x_fp = PX_TO_FP(spawn_px);
    g_player.y_fp = PX_TO_FP(spawn_py);
    g_player.px = spawn_px;
    g_player.py = spawn_py;
    g_player.facing_dx = 0;
    g_player.facing_dy = -1;
    g_player.dash_dx = 0;
    g_player.dash_dy = -1;
    g_player.dash_timer = 0u;
    g_player.dash_cooldown = 0u;
    g_player.invuln_timer = 60u;
    g_player.is_muddy = 0u;
    g_player.mud_timer = 0u;
    g_player.terrain_under_feet = TILE_GROUND;
    g_player.silent_magnet_mode = 0u;
    g_player.heat = 0u;
    g_player.cool_tick = 0u;
    g_player.water_wash_tick = 0u;
    update_camera();
}

void player_init(s16 spawn_px, s16 spawn_py) {
    g_player.score = 0u;
    g_player.dog_tags = 0u;
    player_redeploy_next_loop(spawn_px, spawn_py);
    g_player.invuln_timer = 30u;
}

static void move_with_sliding_aabb(s32 vx_fp, s32 vy_fp) {
    if (vx_fp != 0) {
        s32 cand_x = g_player.x_fp + vx_fp;
        s16 cpx = FP_TO_PX(cand_x);
        s16 cpy = FP_TO_PX(g_player.y_fp);
        if (map_aabb_hits_solid((s16)(cpx - HITBOX_HALF_W), (s16)(cpy - HITBOX_TOP_OFF),
                                (s16)(cpx + HITBOX_HALF_W), (s16)(cpy + HITBOX_BOT_OFF)) == 0u) {
            g_player.x_fp = cand_x;
        }
    }
    if (vy_fp != 0) {
        s32 cand_y = g_player.y_fp + vy_fp;
        s16 cpx = FP_TO_PX(g_player.x_fp);
        s16 cpy = FP_TO_PX(cand_y);
        if (map_aabb_hits_solid((s16)(cpx - HITBOX_HALF_W), (s16)(cpy - HITBOX_TOP_OFF),
                                (s16)(cpx + HITBOX_HALF_W), (s16)(cpy + HITBOX_BOT_OFF)) == 0u) {
            g_player.y_fp = cand_y;
        }
    }
    g_player.px = FP_TO_PX(g_player.x_fp);
    g_player.py = FP_TO_PX(g_player.y_fp);
}

void player_update(const arcade_input_t *in) {
    const hero_def_t *def;
    const squad_state_t *sq = squad_get();
    s8 move_dx, move_dy;
    s32 speed_fp, vx_fp, vy_fp;
    u8 terrain, was_muddy = g_player.is_muddy;

    if (sq->alive_count == 0u) return;

    if (in->dx != 0 || in->dy != 0) {
        g_player.facing_dx = in->dx;
        g_player.facing_dy = in->dy;
    }

    if (g_player.invuln_timer > 0u) g_player.invuln_timer--;
    if (g_player.dash_cooldown > 0u) g_player.dash_cooldown--;

    g_player.silent_magnet_mode = (u8)((in->held & INPUT_BTN_A) != 0u);

    if ((in->pressed & INPUT_BTN_B) != 0u) {
        u8 handled = (g_player.is_muddy != 0u)
                     ? squad_try_mud_switch(g_player.px, g_player.py)
                     : traps_try_context_trigger(g_player.px, g_player.py);
        if (handled == 0u && g_player.dash_timer == 0u && g_player.dash_cooldown == 0u) {
            u8 dash_f = rpg_get_dash_frames(); /* 21f with Roulade Commando, 15f base */
            g_player.dash_timer = dash_f;
            g_player.dash_cooldown = (u8)(dash_f + MUD_DASH_COOLDOWN);
            if (in->dx != 0 || in->dy != 0) {
                g_player.dash_dx = in->dx;
                g_player.dash_dy = in->dy;
            } else {
                g_player.dash_dx = g_player.facing_dx;
                g_player.dash_dy = g_player.facing_dy;
            }
            sound_play_sfx(SND_SFX_MUD_SWITCH);
            if (g_player.is_muddy == 0u) (void)enemies_try_perfect_dodge();
        }
    }

    if ((in->pressed & INPUT_BTN_C) != 0u) {
        (void)squad_try_overdrive(g_player.px, g_player.py);
    }

    def = squad_active_def();
    if (g_player.dash_timer > 0u) {
        g_player.dash_timer--;
        move_dx = g_player.dash_dx;
        move_dy = g_player.dash_dy;
        speed_fp = PLAYER_SPEED_DASH;
    } else if (sq->active_idx == HERO_BILLY && sq->ovr_timer > 0u) {
        move_dx = (in->dx != 0 || in->dy != 0) ? in->dx : g_player.facing_dx;
        move_dy = (in->dx != 0 || in->dy != 0) ? in->dy : g_player.facing_dy;
        speed_fp = 960;
    } else {
        u16 walk_spd = rpg_modify_walk_speed(def->speed_fp);
        move_dx = in->dx;
        move_dy = in->dy;
        speed_fp = (g_player.silent_magnet_mode != 0u) ? PLAYER_SPEED_FOCUS : (s32)walk_spd;
    }

    if (move_dx != 0 && move_dy != 0) speed_fp = (speed_fp * 181) >> 8;

    vx_fp = (s32)move_dx * speed_fp;
    vy_fp = (s32)move_dy * speed_fp;
    move_with_sliding_aabb(vx_fp, vy_fp);

    /* Terrain rules: Mud (scaled by Loop + Dutch + Peau de Boue + Swamp Boots) vs Water */
    terrain = map_sample_foot_terrain(g_player.px, (s16)(g_player.py + 8));
    g_player.terrain_under_feet = terrain;

    if (terrain == TILE_WATER) {
        if (g_player.is_muddy != 0u) {
            u8 wash_req = rpg_get_water_wash_frames(); /* 0 instant, 120f (2s) Sang Froid */
            if (g_player.water_wash_tick >= wash_req) {
                g_player.is_muddy = 0u;
                g_player.mud_timer = 0u;
                g_player.water_wash_tick = 0u;
            } else {
                g_player.water_wash_tick++;
            }
        }
    } else {
        g_player.water_wash_tick = 0u;
        if (terrain == TILE_MUD) {
            u16 max_mud = rpg_get_hero_mud_frames((u8)(sq->active_idx == HERO_DUTCH));
            if (g_player.is_muddy == 0u) sound_play_sfx(SND_SFX_MUD_SWITCH);
            g_player.is_muddy = 1u;
            if (g_player.mud_timer < max_mud) g_player.mud_timer = max_mud;
            g_player.heat = 0u;
        } else if (g_player.is_muddy != 0u) {
            if (g_player.mud_timer > 0u) {
                g_player.mud_timer--;
                g_player.heat = 0u;
            }
            if (g_player.mud_timer == 0u) g_player.is_muddy = 0u;
        }
    }

    if (g_player.heat > 0u && g_player.is_muddy == 0u) {
        u8 cool_period = (g_player.silent_magnet_mode != 0u) ? 4u : 22u;
        g_player.cool_tick++;
        if (g_player.cool_tick >= cool_period) {
            g_player.cool_tick = 0u;
            g_player.heat--;
        }
    } else {
        g_player.cool_tick = 0u;
    }

    /* Motion Tracker Drop Card: passive close-range Predator radar reveal (<= 56 px) */
    if (rpg_get_bonus_range() > 0) {
        enemies_aoe_blast(g_player.px, g_player.py, 56, 0u, 90u);
    }

    squad_tick(g_player.is_muddy, was_muddy, g_player.px, g_player.py);
    update_camera();
}

void player_add_heat(u8 amount) {
    u16 next;
    if (g_player.is_muddy != 0u) { g_player.heat = 0u; return; }
    next = (u16)(g_player.heat + amount);
    g_player.heat = (next > HEAT_MAX) ? HEAT_MAX : (u8)next;
}

void player_add_score(u16 pts)   { g_player.score += (u32)pts; }
void player_add_score32(u32 pts) { g_player.score += pts; }

void player_add_dog_tag(void) {
    if (g_player.dog_tags < 9999u) g_player.dog_tags++;
    g_player.score += rpg_calc_score(25u, 1u, 0u);
    squad_add_overdrive(4u);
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
    if (g_player.dash_timer > 0u || g_player.invuln_timer > 0u) return;
    (void)squad_take_damage(dmg, g_player.px, g_player.py);
}

u8 pl_mud_ambush_bonus(void) {
    return (u8)(g_player.is_muddy != 0u || squad_get()->post_mud_timer > 0u);
}

void player_render(s16 cam_x, s16 cam_y) {
    const hero_def_t *def = squad_active_def();
    const squad_state_t *sq = squad_get();
    s16 sx = (s16)(g_player.px - cam_x - 16);
    s16 sy = (s16)(g_player.py - cam_y - 16);
    u8 asset = (g_player.is_muddy != 0u) ? def->asset_mud : def->asset_norm;
    u8 pal_override = 0u;

    if (sq->alive_count == 0u) return;

    if (sq->mud_wave_timer > 0u) {
        s16 r = (s16)((18u - sq->mud_wave_timer) << 1);
        s16 cx = (s16)(g_player.px - cam_x - 8);
        s16 cy = (s16)(g_player.py - cam_y - 8);
        u8 fx = (sq->active_idx == HERO_ANNA && sq->mud_wave_timer > 14u) ? CROM_ID_FX_PLASMA : CROM_ID_FX_GRENADE;
        (void)tate_video_draw_asset(fx, (s16)(cx - r), cy, 0u);
        (void)tate_video_draw_asset(fx, (s16)(cx + r), cy, 0u);
        (void)tate_video_draw_asset(fx, cx, (s16)(cy - r), 0u);
        (void)tate_video_draw_asset(fx, cx, (s16)(cy + r), 0u);
    }

    if ((g_player.dash_timer > 0u && ((g_player.dash_timer & 2u) != 0u)) ||
        (g_player.invuln_timer > 0u && ((g_player.invuln_timer & 2u) != 0u))) {
        pal_override = 34u;
    }
    (void)tate_video_draw_asset(asset, sx, sy, pal_override);
}

const player_t *player_get(void) { return &g_player; }
