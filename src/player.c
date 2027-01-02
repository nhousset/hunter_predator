/*
 * player.c — Physique 24.8 & Animations Complètes Shock Troopers 32x48/48x48 (Idle, Run 6f, Tir 4f, Roulade 4f, Machette 3f)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "player.h"
#include "anim.h"
#include "physics.h"
#include "camera.h"
#include "squad.h"
#include "enemies.h"
#include "proc_map.h"
#include "destructibles.h"
#include "hostages.h"
#include "deck.h"
#include "hunt_xp.h"
#include "heli_extract.h"
#include "weapons.h"
#include "rpg_save.h"
#include "sound.h"
#include "video.h"
#include "crom_assets.h"

/* Mapping 18 ticks de roulade -> 4 vraies frames de plongeon/roulade Shock Troopers (0..3) */
static const u8 k_roll_f18_to_4[18] = {
    0u,0u,0u,0u,0u, 1u,1u,1u,1u,1u, 2u,2u,2u,2u, 3u,3u,3u,3u
};

static player_t g_player;
static u8       g_idle_tick;

u8 player_vec_to_octant(s16 dx, s16 dy) {
    s16 ax = (dx < 0) ? (s16)(-dx) : dx;
    s16 ay = (dy < 0) ? (s16)(-dy) : dy;
    if (((s32)ax << 8) < muls16(ay, 106)) return (dy < 0) ? OCT_N : OCT_S;
    if (((s32)ay << 8) < muls16(ax, 106)) return (dx >= 0) ? OCT_E : OCT_W;
    if (dx >= 0) return (dy < 0) ? OCT_NE : OCT_SE;
    return (dy < 0) ? OCT_NW : OCT_SW;
}

void player_redeploy_next_loop(s16 spawn_px, s16 spawn_py) {
    g_player.x_fp = PX_TO_FP(spawn_px); g_player.y_fp = PX_TO_FP(spawn_py);
    g_player.vx_fp = 0; g_player.vy_fp = 0; g_player.push_vx_fp = 0; g_player.push_vy_fp = 0;
    g_player.px = spawn_px; g_player.py = spawn_py;
    g_player.facing_dx = 1; g_player.facing_dy = -1; g_player.dash_dx = 1; g_player.dash_dy = 0;
    g_player.move_octant = OCT_N; g_player.aim_octant = OCT_E;
    g_player.display_octant = OCT_E; g_player.turn_tick = 0u;
    g_player.aim_hyst_timer = 0u; g_player.aim_active_timer = 0u;
    g_player.is_moving = 0u; g_player.anim_tick = 0u; g_player.prof_frame = 0u;
    g_player.shoot_anim_timer = 0u; g_player.melee_anim_timer = 0u;
    g_player.shoot_dir_x = 1; g_player.shoot_alt = 0u;
    g_player.recoil_timer = 0u; g_player.ambush_boost_timer = 0u;
    g_player.dash_timer = 0u; g_player.dash_cooldown = 0u; g_player.invuln_timer = 60u;
    g_player.is_muddy = 0u; g_player.under_palm = 0u; g_player.in_cover = 0u;
    g_player.cover_charge = 0u; g_player.mud_timer = 0u;
    g_player.terrain_under_feet = TILE_GROUND; g_player.silent_magnet_mode = 0u;
    g_player.heat = 0u; g_player.cool_tick = 0u; g_player.water_wash_tick = 0u;
    g_idle_tick = 0u;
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
    if (aim_dx > 4)       g_player.shoot_dir_x = 1;
    else if (aim_dx < -4) g_player.shoot_dir_x = -1;
}

void player_notify_shot(s8 target_dir_x) {
    g_player.shoot_anim_timer = 10u;
    g_player.shoot_alt = (u8)((g_player.shoot_alt + 1u) & 3u);
    if (target_dir_x != 0) {
        g_player.shoot_dir_x = target_dir_x;
        if (g_player.aim_active_timer == 0u) player_notify_aim_vec((s16)target_dir_x * 32, 0);
    }
}

void player_notify_melee(s8 dir_x) {
    g_player.melee_anim_timer = 12u;
    if (dir_x != 0) g_player.shoot_dir_x = dir_x;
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
    u8 lv_boots = deck_get_passive_level(CARD_PAS_BOOTS), lv_roll = lv_boots;

    if (sq->alive_count == 0u || heli_extract_is_player_boarded() != 0u) return;

    g_idle_tick++;
    /* Cadence de course fluide à 4 VBlanks/frame (15 fps = cycle 6 frames Shock Troopers !) */
    g_player.is_moving = (u8)(in->dx != 0 || in->dy != 0);
    if (g_player.is_moving != 0u) {
        u8 prev_step = (u8)(g_player.anim_tick >> 2);
        g_player.facing_dx = in->dx; g_player.facing_dy = in->dy;
        if (in->dx > 0 && g_player.aim_active_timer == 0u)      g_player.shoot_dir_x = 1;
        else if (in->dx < 0 && g_player.aim_active_timer == 0u) g_player.shoot_dir_x = -1;
        g_player.move_octant = player_vec_to_octant((s16)in->dx, (s16)in->dy);
        g_player.anim_tick++;
        if ((u8)(g_player.anim_tick >> 2) != prev_step) {
            g_player.prof_frame = (u8)((g_player.prof_frame + 1u >= 6u) ? 0u : (g_player.prof_frame + 1u));
        }
    } else {
        g_player.anim_tick = 0u; g_player.prof_frame = 0u;
    }

    if (g_player.aim_hyst_timer > 0u)     g_player.aim_hyst_timer--;
    if (g_player.aim_active_timer > 0u)   g_player.aim_active_timer--;
    if (g_player.shoot_anim_timer > 0u)   g_player.shoot_anim_timer--;
    if (g_player.melee_anim_timer > 0u)   g_player.melee_anim_timer--;
    if (g_player.recoil_timer > 0u)       g_player.recoil_timer--;
    if (g_player.ambush_boost_timer > 0u) g_player.ambush_boost_timer--;
    if (g_player.invuln_timer > 0u)       g_player.invuln_timer--;
    if (g_player.dash_cooldown > 0u)      g_player.dash_cooldown--;

    g_player.silent_magnet_mode = 0u;
    target_oct = (g_player.aim_active_timer > 0u) ? g_player.aim_octant : g_player.move_octant;
    if (g_player.display_octant != target_oct) {
        u8 cw = (u8)((target_oct - g_player.display_octant) & 7u);
        g_player.display_octant = (cw <= 4u) ? (u8)((g_player.display_octant + 1u) & 7u)
                                             : (u8)((g_player.display_octant + 7u) & 7u);
    }

    /* Bouton A ou B : Roulade/Plongeon d'esquive 4 frames (18 ticks) avec invincibilité */
    if ((in->pressed & INPUT_BTN_ROLL) != 0u) {
        u8 handled = traps_try_context_trigger(g_player.px, g_player.py);
        if (handled == 0u && g_player.dash_timer == 0u && g_player.dash_cooldown == 0u) {
            u8 cd_cut = (lv_roll > 0u) ? (u8)(lv_roll << 1) : 0u;
            u8 bonus_inv = (u8)(2u + (lv_roll * 3u));
            g_player.dash_timer = ROLL_TOTAL_FRAMES;
            g_player.dash_cooldown = (u8)(MUD_DASH_COOLDOWN - ((cd_cut < MUD_DASH_COOLDOWN) ? cd_cut : 8u));
            g_player.dash_dx = (in->dx != 0 || in->dy != 0) ? in->dx : g_player.facing_dx;
            g_player.dash_dy = (in->dx != 0 || in->dy != 0) ? in->dy : g_player.facing_dy;
            if (g_player.dash_dx == 0 && g_player.dash_dy == 0) g_player.dash_dy = -1;
            player_grant_invuln((u8)(ROLL_TOTAL_FRAMES + bonus_inv));
            sound_play_sfx(SND_SFX_MUD_SWITCH);
            if (lv_roll >= 2u) {
                weapons_fire_angle32(g_player.px, g_player.py, 0u,  4u, 2u, 0u);
                weapons_fire_angle32(g_player.px, g_player.py, 16u, 4u, 2u, 0u);
            }
        }
    }

    def = squad_active_def();
    if (g_player.dash_timer > 0u) {
        physics_calc_roll_vel_24_8(g_player.dash_timer, g_player.dash_dx, g_player.dash_dy,
                                   lv_roll, &g_player.vx_fp, &g_player.vy_fp);
        g_player.dash_timer--;
        move_dx = g_player.dash_dx; move_dy = g_player.dash_dy;
    } else {
        u16 walk_spd = (u16)(rpg_modify_walk_speed(def->speed_fp) + (u16)mulu16(lv_boots, 56u));
        move_dx = in->dx; move_dy = in->dy;
        physics_step_inertia_24_8(&g_player.vx_fp, &g_player.vy_fp, move_dx, move_dy, (s32)walk_spd);
    }

    step_vx = g_player.vx_fp + g_player.push_vx_fp;
    step_vy = g_player.vy_fp + g_player.push_vy_fp;
    physics_move_with_corner_slide(&g_player.x_fp, &g_player.y_fp, step_vx, step_vy);
    if ((g_player.push_vx_fp | g_player.push_vy_fp) != 0) {
        physics_damp_pushback_24_8(&g_player.push_vx_fp, &g_player.push_vy_fp);
    }
    g_player.px = FP_TO_PX(g_player.x_fp);
    g_player.py = FP_TO_PX(g_player.y_fp);

    terrain = map_sample_foot_terrain(g_player.px, (s16)(g_player.py - 2));
    g_player.terrain_under_feet = terrain;
    if (terrain == TILE_WATER) {
        g_player.is_muddy = 0u; g_player.mud_timer = 0u;
    } else if (terrain == TILE_MUD) {
        if (g_player.is_muddy == 0u) sound_play_sfx(SND_SFX_MUD_SWITCH);
        g_player.is_muddy = 1u; g_player.mud_timer = 180u; g_player.heat = 0u;
    } else if (g_player.is_muddy != 0u) {
        u8 dec = (g_player.shoot_anim_timer > 0u) ? 2u : 1u;
        if (g_player.mud_timer > dec) { g_player.mud_timer = (u16)(g_player.mud_timer - dec); g_player.heat = 0u; }
        else                          { g_player.mud_timer = 0u; g_player.is_muddy = 0u; }
    }

    g_player.in_cover = g_player.is_muddy;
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
    if (g_player.dash_timer > 0u || g_player.invuln_timer > 0u ||
        deck_get()->xeno_surge_timer > 0u || heli_extract_is_player_boarded() != 0u) return;
    if (deck_try_absorb_kevlar_hit() != 0u) {
        player_grant_invuln(24u);
        sound_play_sfx(SND_SFX_UI_BLIP);
        return;
    }
    if (deck_get_passive_level(CARD_PAS_KEVLAR) >= 3u && dmg > 1u) dmg--;
    if (squad_take_damage(dmg, g_player.px, g_player.py) != 0u) {
        g_player.recoil_timer = 8u;
    }
}

u8 pl_mud_ambush_bonus(void) {
    return (u8)(g_player.in_cover != 0u || squad_get()->post_mud_timer > 0u || g_player.ambush_boost_timer > 0u);
}

void player_render_shadow(s16 cam_x, s16 cam_y) {
    if (squad_get()->alive_count == 0u || heli_extract_is_player_boarded() != 0u) return;
    (void)video_draw_shadow((s16)(g_player.px - cam_x - 8), (s16)(g_player.py - cam_y - 8));
}

void player_render(s16 cam_x, s16 cam_y) {
    const hero_def_t *def = squad_active_def();
    const squad_state_t *sq = squad_get();
    u8 hero = (sq->active_idx < 4u) ? sq->active_idx : 3u;
    s16 foot_sx = (s16)(g_player.px - cam_x);
    s16 foot_sy = (s16)(g_player.py - cam_y);
    s16 sx, sy;
    u8 oct = g_player.display_octant & 7u;
    u8 hflip = (oct >= OCT_SW && oct <= OCT_NW) ? 1u : ((oct >= OCT_NE && oct <= OCT_SE) ? 0u : (u8)(g_player.shoot_dir_x < 0));
    u8 pal_override = 0u;
    u16 asset;

    if (sq->alive_count == 0u) return;
    (void)video_draw_hud_asset((g_player.in_cover != 0u) ? def->spr_port_mud : def->spr_port, 8, 4, 0u, 0u);
    if (heli_extract_is_player_boarded() != 0u) return;

    if (g_player.dash_timer > 0u) {
        u8 idx18 = (g_player.dash_timer <= ROLL_TOTAL_FRAMES) ? (u8)(ROLL_TOTAL_FRAMES - g_player.dash_timer) : 17u;
        asset = anim_get_hero_frame(hero, HERO_ANIM_ROLL, k_roll_f18_to_4[idx18]);
        hflip = (u8)(g_player.dash_dx < 0);
    } else if (g_player.recoil_timer > 0u) {
        asset = anim_get_hero_frame(hero, HERO_ANIM_HIT, (u8)(g_player.recoil_timer <= 4u));
    } else if (g_player.melee_anim_timer > 0u) {
        u8 mf = (g_player.melee_anim_timer > 8u) ? 0u : ((g_player.melee_anim_timer > 4u) ? 1u : 2u);
        asset = anim_get_hero_frame(hero, HERO_ANIM_MELEE, mf);
        hflip = (u8)(g_player.shoot_dir_x < 0);
    } else if (g_player.is_moving != 0u) {
        if ((g_player.shoot_anim_timer > 0u || sq->ovr_timer > 0u) && (g_player.prof_frame & 1u) != 0u) {
            asset = anim_get_hero_frame(hero, HERO_ANIM_FIRE, g_player.shoot_alt);
        } else {
            asset = anim_get_hero_frame(hero, HERO_ANIM_RUN, g_player.prof_frame);
        }
    } else if (g_player.shoot_anim_timer > 0u || sq->ovr_timer > 0u) {
        asset = anim_get_hero_frame(hero, HERO_ANIM_FIRE, g_player.shoot_alt);
    } else {
        asset = anim_get_hero_frame(hero, HERO_ANIM_IDLE, (u8)((g_idle_tick >> 4) & 1u));
    }

    if (g_player.is_muddy != 0u && (g_player.mud_timer > 45u || (g_player.mud_timer & 4u) == 0u)) {
        pal_override = def->pal_mud;
    }
    if (g_player.recoil_timer >= 7u) {
        pal_override = PAL_HIT_FLASH_WHITE;
    } else if (g_player.invuln_timer > 0u && ((g_player.invuln_timer & 4u) != 0u)) {
        pal_override = PAL_INVULN_TINT;
    }
    anim_calc_foot_xy(asset, foot_sx, foot_sy, &sx, &sy);
    (void)video_draw_asset_ex(asset, sx, sy, pal_override, hflip);
}

u16 player_get_hero_run_asset(u8 hero, u8 octant, u8 step4, u8 step6, u8 *out_hflip) {
    u8 h = (hero < 4u) ? hero : 3u;
    u8 oct = octant & 7u;
    (void)step4;
    if (out_hflip != (u8 *)0) *out_hflip = (u8)(oct >= OCT_SW && oct <= OCT_NW);
    return anim_get_hero_frame(h, HERO_ANIM_RUN, (step6 < 6u) ? step6 : 0u);
}

u16 player_get_hero_roll_asset(u8 hero, u8 roll_frame_0_5, u8 *out_pal_override) {
    u8 h = (hero < 4u) ? hero : 3u;
    u8 f4 = (roll_frame_0_5 >= 4u) ? 3u : roll_frame_0_5;
    if (out_pal_override != (u8 *)0) *out_pal_override = 0u;
    return anim_get_hero_frame(h, HERO_ANIM_ROLL, f4);
}

const player_t *player_get(void) { return &g_player; }
