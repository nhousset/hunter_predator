/*
 * laser_fx.c — Visée Laser 3 Points, Collisions Composites, Trophées Predator & Explosions
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "enemies_priv.h"
#include "director.h"
#include "player.h"
#include "physics.h"
#include "squad.h"
#include "weapons.h"
#include "timed_bombs.h"
#include "proc_map.h"
#include "destructibles.h"
#include "hunt_xp.h"
#include "sound.h"
#include "math_rng.h"
#include "video.h"
#include "crom_assets.h"

void laser_fx_draw_predator_triangle(u8 lock_timer, s16 cam_x, s16 cam_y) {
    const player_t *pl = player_get();
    s16 px_s = (s16)(pl->px - cam_x - 8);
    s16 py_s = (s16)(pl->py - cam_y - 20);
    s16 rad = (s16)((lock_timer >> 1) + 3u);
    u8 base_ang = (u8)((g_enemy_frame_tick >> 1) & 31u);
    static const u8 tri_offs[3] = { 0u, 11u, 21u };
    u8 v;

    for (v = 0u; v < 3u; v++) {
        u8 a = (u8)((base_ang + tri_offs[v]) & 31u);
        s16 lx = (s16)(px_s + ((g_cos32[a] * rad) >> 8));
        s16 ly = (s16)(py_s + ((g_sin32[a] * rad) >> 8));
        (void)video_draw_asset(CROM_ID_FX_LASER_DOT, lx, ly, 0u);
    }
}

void enemy_apply_damage_ex(u8 idx, u8 dmg, u8 is_reveal, u8 is_trap) {
    enemy_slot_t *e = &g_enemy_pool[idx];
    if (e->active == 0u) return;

    if (is_reveal != 0u && e->kind == ENEMY_PREDATOR_SCOUT && e->decloak_timer < PRED_DECLOAK_FRAMES) {
        if (e->decloak_timer == 0u) sound_play_sfx(SND_SFX_PREDATOR_CLICK);
        e->decloak_timer = PRED_DECLOAK_FRAMES;
    }
    e->hit_flash = 2u;
    if (e->hp > dmg) {
        e->hp = (u8)(e->hp - dmg);
        player_add_score(15u);
        return;
    }

    {
        s16 ex = FP_TO_PX(e->x_fp), ey = FP_TO_PX(e->y_fp);
        u8 is_pred = (u8)(e->kind == ENEMY_PREDATOR_SCOUT);
        u8 counter_kill = (u8)(is_pred != 0u && e->state == STATE_LASER_LOCK);
        u16 base_pts = (is_trap != 0u) ? 2500u :
                       ((e->is_elite != 0u) ? 4000u :
                        ((counter_kill != 0u) ? 1000u : ((is_pred != 0u) ? 500u : 120u)));

        if (pl_mud_ambush_bonus() != 0u) base_pts = (u16)(base_pts + 500u);
        if (is_pred != 0u || is_trap != 0u) {
            destructibles_spawn_explosion(ex, (s16)(ey - 10));
        }

        /* Drop Predator Hunt Trophies (+50/+100/+120) or Minor Shard + Dog-Tag + C4/Grenades (~12% / 38%)! */
        if (is_pred != 0u) {
            hunt_xp_on_predator_killed(e->is_elite, 0u, ex, ey);
            weapons_drop_dog_tag(ex, ey, 8);
            timed_bombs_try_drop(ex, (s16)(ey + 6), (e->is_elite != 0u) ? 255u : 96u, 1u);
            if (e->is_elite != 0u) player_add_dog_tags_bulk(12u);
        } else {
            hunt_xp_spawn_trophy(TROPHY_SHARD, ex, ey);
            weapons_drop_dog_tag(ex, ey, -5);
            timed_bombs_try_drop(ex, (s16)(ey + 4), 31u, (u8)(idx & 1u));
        }

        e->active = 0u;
        squad_register_kill_ex(base_pts, counter_kill, is_trap);
    }
}

void enemies_find_auto_targets(s16 px, s16 py, s16 max_range_m, s8 *out_idx1, s8 *out_idx2) {
    u8 i;
    s8 prev1 = *out_idx1;
    s16 d1 = (s16)(max_range_m + 1), d2 = (s16)(max_range_m + 1);
    s8 b1 = -1, b2 = -1;
    s16 bx, by;
    u8 has_radar = (u8)(hunt_xp_get_level(UPG_RADAR) >= 1u);

    for (i = 0u; i < MAX_ENEMIES; i++) {
        const enemy_slot_t *e = &g_enemy_pool[i];
        s16 dist_m, score_d;
        if (e->active == 0u) continue;
        if (e->kind == ENEMY_PREDATOR_SCOUT && e->decloak_timer == 0u && has_radar == 0u) continue;

        dist_m = manhattan16((s16)(FP_TO_PX(e->x_fp) - px), (s16)(FP_TO_PX(e->y_fp) - py));
        if (dist_m <= max_range_m) {
            score_d = ((s8)i == prev1 && dist_m > 24) ? (s16)(dist_m - 24) : dist_m;
            if (score_d < d1)      { d2 = d1; b2 = b1; d1 = score_d; b1 = (s8)i; }
            else if (score_d < d2) { d2 = score_d; b2 = (s8)i; }
        }
    }

    if (director_get_boss_auto_target(&bx, &by) != 0u) {
        s16 bdist = manhattan16((s16)(bx - px), (s16)(by - py));
        if (bdist <= max_range_m) {
            s16 score_b = (prev1 == (s8)BOSS_TARGET_IDX && bdist > 24) ? (s16)(bdist - 24) : bdist;
            if (score_b < d1)      { d2 = d1; b2 = b1; d1 = score_b; b1 = (s8)BOSS_TARGET_IDX; }
            else if (score_b < d2) { d2 = score_b; b2 = (s8)BOSS_TARGET_IDX; }
        }
    }

    *out_idx1 = b1;
    *out_idx2 = b2;
}

u8 enemies_get_pos(u8 idx, s16 *out_x, s16 *out_y) {
    if (idx == (u8)BOSS_TARGET_IDX) return director_get_boss_pos(out_x, out_y);
    if (idx >= MAX_ENEMIES || g_enemy_pool[idx].active == 0u) return 0u;
    *out_x = FP_TO_PX(g_enemy_pool[idx].x_fp);
    *out_y = FP_TO_PX(g_enemy_pool[idx].y_fp);
    return 1u;
}

u8 enemies_is_valid_auto_target(u8 idx, s16 px, s16 py, s16 max_range_m) {
    s16 tx = 0, ty = 0;
    if (idx == (u8)BOSS_TARGET_IDX) {
        if (director_get_boss_auto_target(&tx, &ty) == 0u) return 0u;
    } else {
        const enemy_slot_t *e;
        if (idx >= MAX_ENEMIES) return 0u;
        e = &g_enemy_pool[idx];
        if (e->active == 0u) return 0u;
        if (e->kind == ENEMY_PREDATOR_SCOUT && e->decloak_timer == 0u &&
            hunt_xp_get_level(UPG_RADAR) == 0u) return 0u;
        tx = FP_TO_PX(e->x_fp); ty = FP_TO_PX(e->y_fp);
    }
    return (u8)(manhattan16((s16)(tx - px), (s16)(ty - py)) <= max_range_m);
}

/* Collision projectile -> ennemi strictement O(1) via grille spatiale 32x16 (zéro N_bullets * N_enemies) */
u8 enemies_hit_point_ex(s16 bx, s16 by, u8 hit_rad, u8 dmg, u8 is_reveal, u8 *io_last_hit_idx) {
    u8 last_hit = (io_last_hit_idx != (u8 *)0) ? *io_last_hit_idx : 0xFFu;
    u8 has_radar = (u8)(hunt_xp_get_level(UPG_RADAR) > 0u);
    s16 rx = (s16)hit_rad;
    s16 ry = (s16)(hit_rad + 6u);
    s16 fy_center = (s16)(by + 14);
    s16 cx0 = (s16)((bx - rx) >> 5), cx1 = (s16)((bx + rx) >> 5);
    s16 cy0 = (s16)((fy_center - ry) >> 5), cy1 = (s16)((fy_center + ry) >> 5);
    s16 cy, cx;

    if (last_hit != (u8)BOSS_TARGET_IDX &&
        director_hit_boss_bullet(bx, by, dmg, is_reveal) != 0u) {
        if (io_last_hit_idx != (u8 *)0) *io_last_hit_idx = (u8)BOSS_TARGET_IDX;
        return 1u;
    }

    for (cy = cy0; cy <= cy1; cy++) {
        u16 row = (u16)(((u16)cy & 15u) << 5);
        for (cx = cx0; cx <= cx1; cx++) {
            u8 i = g_enemy_spatial_head[row | ((u16)cx & 31u)];
            while (i != ENEMY_SPATIAL_NONE) {
                const enemy_slot_t *e = &g_enemy_pool[i];
                u8 next_i = e->next_spatial;
                if (e->active != 0u && i != last_hit &&
                    !(e->kind == ENEMY_PREDATOR_SCOUT && e->decloak_timer == 0u &&
                      is_reveal == 0u && has_radar == 0u)) {
                    if (iabs16((s16)(bx - FP_TO_PX(e->x_fp))) <= rx &&
                        iabs16((s16)(by - (FP_TO_PX(e->y_fp) - 14))) <= ry) {
                        if (io_last_hit_idx != (u8 *)0) *io_last_hit_idx = i;
                        enemy_apply_damage_ex(i, dmg, is_reveal, 0u);
                        return 1u;
                    }
                }
                i = next_i;
            }
        }
    }
    return 0u;
}

u8 enemies_hit_point(s16 bx, s16 by, u8 dmg, u8 is_reveal, u8 *io_last_hit_idx) {
    return enemies_hit_point_ex(bx, by, 14u, dmg, is_reveal, io_last_hit_idx);
}

void enemies_aoe_blast(s16 cx, s16 cy, s16 radius_m, u8 dmg, u16 decloak_frames) {
    u8 i;
    (void)director_damage_boss_aoe(cx, cy, radius_m, dmg, decloak_frames);
    for (i = 0u; i < MAX_ENEMIES; i++) {
        enemy_slot_t *e = &g_enemy_pool[i];
        if (e->active == 0u) continue;
        if (manhattan16((s16)(FP_TO_PX(e->x_fp) - cx), (s16)(FP_TO_PX(e->y_fp) - cy)) <= radius_m) {
            if (e->kind == ENEMY_PREDATOR_SCOUT && e->decloak_timer < decloak_frames) {
                e->decloak_timer = decloak_frames;
            }
            if (dmg > 0u) enemy_apply_damage_ex(i, dmg, 1u, 0u);
        }
    }
}

u8 enemies_melee_cleave(s16 cx, s16 cy, s16 radius_m, u8 dmg, u8 decloak) {
    u8 i;
    u8 hit = director_damage_boss_aoe(cx, cy, radius_m, dmg, (decloak != 0u) ? PRED_DECLOAK_FRAMES : 0u);
    for (i = 0u; i < MAX_ENEMIES; i++) {
        if (g_enemy_pool[i].active != 0u &&
            manhattan16((s16)(FP_TO_PX(g_enemy_pool[i].x_fp) - cx),
                        (s16)(FP_TO_PX(g_enemy_pool[i].y_fp) - cy)) <= radius_m) {
            enemy_apply_damage_ex(i, dmg, decloak, 0u);
            hit = 1u;
        }
    }
    return hit;
}

u8 enemies_trap_kill_box(s16 cx, s16 cy, s16 half_w, s16 half_h, u8 dmg, u8 stun_f, u8 decloak) {
    u8 i, kills = 0u;
    for (i = 0u; i < MAX_ENEMIES; i++) {
        enemy_slot_t *e = &g_enemy_pool[i];
        if (e->active == 0u) continue;
        if (iabs16((s16)(FP_TO_PX(e->x_fp) - cx)) <= half_w &&
            iabs16((s16)(FP_TO_PX(e->y_fp) - cy)) <= half_h) {
            if (stun_f > e->stun_timer) e->stun_timer = stun_f;
            enemy_apply_damage_ex(i, dmg, decloak, 1u);
            if (e->active == 0u) kills++;
        }
    }
    return kills;
}

u8 enemies_any_near(s16 cx, s16 cy, s16 radius_m) {
    s16 gx0 = (s16)((cx - radius_m) >> 5), gx1 = (s16)((cx + radius_m) >> 5);
    s16 gy0 = (s16)((cy - radius_m) >> 5), gy1 = (s16)((cy + radius_m) >> 5);
    s16 gy, gx;
    for (gy = gy0; gy <= gy1; gy++) {
        u16 row = (u16)(((u16)gy & 15u) << 5);
        for (gx = gx0; gx <= gx1; gx++) {
            u8 i = g_enemy_spatial_head[row | ((u16)gx & 31u)];
            while (i != ENEMY_SPATIAL_NONE) {
                const enemy_slot_t *e = &g_enemy_pool[i];
                if (e->active != 0u &&
                    manhattan16((s16)(FP_TO_PX(e->x_fp) - cx), (s16)(FP_TO_PX(e->y_fp) - cy)) <= radius_m) {
                    return 1u;
                }
                i = e->next_spatial;
            }
        }
    }
    return 0u;
}

void enemies_repel_radius(s16 cx, s16 cy, s16 radius_m, u8 stun_frames) {
    u8 i;
    for (i = 0u; i < MAX_ENEMIES; i++) {
        enemy_slot_t *e = &g_enemy_pool[i];
        s16 ex, ey, dx, dy;
        if (e->active == 0u) continue;
        ex = FP_TO_PX(e->x_fp); ey = FP_TO_PX(e->y_fp);
        dx = (s16)(ex - cx);    dy = (s16)(ey - cy);
        if (manhattan16(dx, dy) <= radius_m) {
            s32 pvx = (s32)e->push_vx_fp, pvy = (s32)e->push_vy_fp;
            physics_add_soft_repel_24_8(&pvx, &pvy, dx, dy, 640);
            e->push_vx_fp = (s16)pvx; e->push_vy_fp = (s16)pvy;
            if (stun_frames > e->stun_timer) e->stun_timer = stun_frames;
        }
    }
}

void enemies_reveal_all_onscreen(u16 decloak_frames, u8 stun_frames) {
    const player_t *pl = player_get();
    u8 i;
    director_reveal_boss(decloak_frames, stun_frames);
    for (i = 0u; i < MAX_ENEMIES; i++) {
        enemy_slot_t *e = &g_enemy_pool[i];
        s16 ex, ey;
        if (e->active == 0u) continue;
        ex = FP_TO_PX(e->x_fp); ey = FP_TO_PX(e->y_fp);
        if (ex >= pl->cam_x - 24 && ex <= pl->cam_x + SCREEN_W + 24 &&
            ey >= pl->cam_y - 24 && ey <= pl->cam_y + SCREEN_H + 24) {
            if (e->kind == ENEMY_PREDATOR_SCOUT && e->decloak_timer < decloak_frames) {
                e->decloak_timer = decloak_frames;
            }
            if (stun_frames > e->stun_timer) e->stun_timer = stun_frames;
        }
    }
}

u8 enemies_try_perfect_dodge(void) {
    u8 i, triggered = 0u;
    for (i = 0u; i < MAX_ENEMIES; i++) {
        enemy_slot_t *e = &g_enemy_pool[i];
        if (e->active != 0u && e->state == STATE_LASER_LOCK &&
            e->lock_timer > 0u && e->lock_timer <= PRED_PERFECT_WINDOW_F) {
            e->state = STATE_CHASE;
            e->lock_timer = 0u;
            e->attack_cd = 95u;
            triggered = 1u;
        }
    }
    if (triggered != 0u) {
        g_enemy_slowmo_timer = PERFECT_SLOWMO_FRAMES;
        g_enemy_slowmo_sub = 0u;
        squad_on_perfect_dodge();
    }
    return triggered;
}
