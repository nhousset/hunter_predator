/*
 * player.c — Physique 8.8, Commandos 32x48, Couvert sous Palmier (+50% Embuscade), Boue & Roulade
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "player.h"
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

#define HITBOX_HALF_W       7
#define HITBOX_TOP_OFF      4
#define HITBOX_BOT_OFF      10

static player_t g_player;

static void update_camera(void) {
    s16 cx = (s16)(g_player.px - (SCREEN_W >> 1));
    s16 cy = (s16)(g_player.py - (SCREEN_H >> 1));
    if (cx < 0) cx = 0; else if (cx > CAM_MAX_X) cx = CAM_MAX_X;
    if (cy < 0) cy = 0; else if (cy > CAM_MAX_Y) cy = CAM_MAX_Y;
    g_player.cam_x = cx;
    g_player.cam_y = cy;
}

void player_redeploy_next_loop(s16 spawn_px, s16 spawn_py) {
    g_player.x_fp = PX_TO_FP(spawn_px);
    g_player.y_fp = PX_TO_FP(spawn_py);
    g_player.px = spawn_px;
    g_player.py = spawn_py;
    g_player.facing_dx = 0;
    g_player.facing_dy = 1;
    g_player.dash_dx = 0;
    g_player.dash_dy = 1;
    g_player.is_moving = 0u;
    g_player.anim_tick = 0u;
    g_player.shoot_anim_timer = 0u;
    g_player.shoot_dir_x = 1;
    g_player.shoot_alt = 0u;
    g_player.ambush_boost_timer = 0u;
    g_player.dash_timer = 0u;
    g_player.dash_cooldown = 0u;
    g_player.invuln_timer = 60u;
    g_player.is_muddy = 0u;
    g_player.under_palm = 0u;
    g_player.in_cover = 0u;
    g_player.cover_charge = 0u;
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

void player_notify_shot(s8 target_dir_x) {
    g_player.shoot_anim_timer = 7u;
    if (target_dir_x != 0) g_player.shoot_dir_x = target_dir_x;
    else if (g_player.facing_dx != 0) g_player.shoot_dir_x = g_player.facing_dx;
    g_player.shoot_alt ^= 1u;
}

static void move_with_sliding_aabb(s32 vx_fp, s32 vy_fp) {
    if (vx_fp != 0) {
        s32 cand_x = g_player.x_fp + vx_fp;
        s16 cpx = FP_TO_PX(cand_x), cpy = FP_TO_PX(g_player.y_fp);
        u8 locked = (u8)(hostages_is_bridge_locked() != 0u && cpx >= (s16)(proc_map_get_info()->bridge_x - 56));
        if (locked == 0u &&
            map_aabb_hits_solid((s16)(cpx - HITBOX_HALF_W), (s16)(cpy - HITBOX_TOP_OFF),
                                (s16)(cpx + HITBOX_HALF_W), (s16)(cpy + HITBOX_BOT_OFF)) == 0u) {
            g_player.x_fp = cand_x;
        }
    }
    if (vy_fp != 0) {
        s32 cand_y = g_player.y_fp + vy_fp;
        s16 cpx = FP_TO_PX(g_player.x_fp), cpy = FP_TO_PX(cand_y);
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
    u8 lv_boots = hunt_xp_get_level(UPG_BOOTS);
    u8 lv_roll  = hunt_xp_get_level(UPG_ROLL);
    u8 lv_armor = hunt_xp_get_level(UPG_MUD_ARMOR);

    if (sq->alive_count == 0u || heli_extract_is_player_boarded() != 0u) return;

    g_player.is_moving = (u8)(in->dx != 0 || in->dy != 0);
    if (g_player.is_moving != 0u) {
        g_player.facing_dx = in->dx;
        g_player.facing_dy = in->dy;
        g_player.anim_tick++;
    }

    if (g_player.shoot_anim_timer > 0u)   g_player.shoot_anim_timer--;
    if (g_player.ambush_boost_timer > 0u) g_player.ambush_boost_timer--;
    if (g_player.invuln_timer > 0u)       g_player.invuln_timer--;
    if (g_player.dash_cooldown > 0u)      g_player.dash_cooldown--;

    g_player.silent_magnet_mode = (u8)((in->held & INPUT_BTN_A) != 0u);

    if ((in->pressed & INPUT_BTN_B) != 0u) {
        u8 handled = (g_player.is_muddy != 0u)
                     ? squad_try_mud_switch(g_player.px, g_player.py)
                     : traps_try_context_trigger(g_player.px, g_player.py);
        if (handled == 0u && g_player.dash_timer == 0u && g_player.dash_cooldown == 0u) {
            u8 dash_f = (u8)(rpg_get_dash_frames() + (lv_roll << 1));
            u8 cd_cut = (lv_roll > 0u) ? (u8)(lv_roll * 3u) : 0u;
            g_player.dash_timer = dash_f;
            g_player.dash_cooldown = (u8)(dash_f + MUD_DASH_COOLDOWN - cd_cut);
            g_player.dash_dx = (in->dx != 0 || in->dy != 0) ? in->dx : g_player.facing_dx;
            g_player.dash_dy = (in->dx != 0 || in->dy != 0) ? in->dy : g_player.facing_dy;
            sound_play_sfx(SND_SFX_MUD_SWITCH);
            if (lv_roll >= 2u) {
                weapons_fire_angle32(g_player.px, g_player.py, 0u,   4u, 2u, 0u);
                weapons_fire_angle32(g_player.px, g_player.py, 16u,  4u, 2u, 0u);
            }
            if (g_player.in_cover == 0u) (void)enemies_try_perfect_dodge();
        }
    }

    if ((in->pressed & INPUT_BTN_C) != 0u) {
        if (squad_try_overdrive(g_player.px, g_player.py) == 0u && g_player.in_cover != 0u) {
            g_player.is_muddy = 0u;
            g_player.mud_timer = 0u;
            g_player.ambush_boost_timer = 150u;
            destructibles_spawn_explosion(g_player.px, g_player.py);
            enemies_aoe_blast(g_player.px, g_player.py, 76, 5u, 240u);
            sound_play_sfx(SND_SFX_LOG_EXPLODE);
        }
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
        walk_spd = (u16)(walk_spd + (u16)lv_boots * 48u);
        move_dx = in->dx;
        move_dy = in->dy;
        speed_fp = (g_player.silent_magnet_mode != 0u) ? (PLAYER_SPEED_FOCUS + (s32)lv_boots * 32) : (s32)walk_spd;
    }

    if (move_dx != 0 && move_dy != 0) speed_fp = (speed_fp * 181) >> 8;
    vx_fp = (s32)move_dx * speed_fp;
    vy_fp = (s32)move_dy * speed_fp;
    move_with_sliding_aabb(vx_fp, vy_fp);

    /* Palm canopy stealth check: holding Button A under an intact palm activates COUVERT! */
    g_player.under_palm = palm_grid_is_under_intact(g_player.px, g_player.py);
    if (g_player.under_palm != 0u && g_player.silent_magnet_mode != 0u) {
        if (g_player.cover_charge < 45u) g_player.cover_charge++;
        g_player.heat = (g_player.heat > 2u) ? (u8)(g_player.heat - 2u) : 0u;
    } else {
        if (g_player.cover_charge >= 20u) {
            g_player.ambush_boost_timer = (u8)(120u + lv_armor * 20u);
        }
        g_player.cover_charge = 0u;
    }

    terrain = map_sample_foot_terrain(g_player.px, (s16)(g_player.py + 2));
    g_player.terrain_under_feet = terrain;

    if (terrain == TILE_WATER) {
        g_player.is_muddy = 0u;
        g_player.mud_timer = 0u;
        g_player.water_wash_tick = 0u;
    } else {
        g_player.water_wash_tick = 0u;
        if (terrain == TILE_MUD) {
            if (g_player.is_muddy == 0u) sound_play_sfx(SND_SFX_MUD_SWITCH);
            g_player.is_muddy = 1u;
            g_player.mud_timer = 180u; /* Strictly 180 frames = 3.0s upon leaving puddle! */
            g_player.heat = 0u;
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
    update_camera();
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
    (void)squad_take_damage(dmg, g_player.px, g_player.py);
}

u8 pl_mud_ambush_bonus(void) {
    return (u8)(g_player.in_cover != 0u || squad_get()->post_mud_timer > 0u || g_player.ambush_boost_timer > 0u);
}

void player_render(s16 cam_x, s16 cam_y) {
    const hero_def_t *def = squad_active_def();
    const squad_state_t *sq = squad_get();
    /* Uniform 48x48 (3x3 tiles) canvas: torso centered at X=24, feet locked at Y=46! */
    s16 sx = (s16)(g_player.px - cam_x - 24);
    s16 sy = (s16)(g_player.py - cam_y - 46);
    u16 asset;
    u8 hflip = 0u, pal_override = 0u;
    u8 step = (u8)((g_player.anim_tick >> 3) & 3u);

    if (sq->alive_count == 0u) return;

    /* 1. Render 32x32 HUD Portrait (clean or muddy) at top-left (4, 2) unobstructed by FIX */
    (void)video_draw_hud_asset((g_player.in_cover != 0u) ? def->spr_port_mud : def->spr_port, 4, 2, 0u, 0u);

    if (heli_extract_is_player_boarded() != 0u) return;

    /* 2. Full Multi-Frame Run / Shoot / Machete / Roll Animation (continues animating in Mud!) */
    if (g_player.dash_timer > 0u) {
        asset = ((g_player.dash_timer & 4u) != 0u) ? CROM_ID_COMMANDO_ROLL_1 : CROM_ID_COMMANDO_ROLL;
        hflip = (u8)(g_player.dash_dx < 0);
        pal_override = (def->spr_down_0 < CROM_ASSET_COUNT) ? g_crom_assets[def->spr_down_0].palette_slot : 0u;
    } else if (sq->active_idx == HERO_BILLY && sq->machete_cd > 8u) {
        asset = CROM_ID_BILLY_MACH_0;
        hflip = (u8)(g_player.shoot_dir_x < 0);
    } else if (g_player.shoot_anim_timer > 0u || sq->ovr_timer > 0u) {
        if ((g_player.shoot_alt & 1u) != 0u) sx = (s16)(sx - (s16)g_player.shoot_dir_x);
        asset = ((g_player.shoot_alt & 1u) != 0u) ? def->spr_shoot_1 : def->spr_shoot_0;
        hflip = (u8)(g_player.shoot_dir_x < 0);
    } else if (g_player.facing_dx != 0) {
        asset = (g_player.is_moving != 0u && (step & 1u) != 0u) ? def->spr_side_1 : def->spr_side;
        hflip = (u8)(g_player.facing_dx < 0);
    } else if (g_player.facing_dy < 0) {
        asset = (g_player.is_moving != 0u && (step & 1u) != 0u) ? def->spr_up_1 : def->spr_up_0;
        hflip = (u8)(g_player.is_moving != 0u && step == 3u);
    } else {
        asset = (g_player.is_moving != 0u && (step & 1u) != 0u) ? def->spr_down_1 : def->spr_down_0;
        hflip = (u8)(g_player.is_moving != 0u && step == 3u);
    }

    /* 3. Apply dedicated Mud Palette (blinks on final 45 frames) without freezing animation! */
    if (g_player.is_muddy != 0u && (g_player.mud_timer > 45u || (g_player.mud_timer & 4u) == 0u)) {
        pal_override = def->pal_mud;
    }

    /* 4. Crisp 2-frame silhouette hit-flash on damage (index 0 transparent, index 1 dark outline) */
    if (g_player.invuln_timer >= 28u) {
        pal_override = PAL_HIT_FLASH_WHITE;
    } else if (g_player.invuln_timer > 0u && ((g_player.invuln_timer & 4u) != 0u)) {
        return;
    }
    (void)video_draw_asset_ex(asset, sx, sy, pal_override, hflip);
}

const player_t *player_get(void) { return &g_player; }
