/*
 * laser_fx.c — Collisions O(1) Cellule 64x64 Unique, Gerbes/Geysers de Sang & Bascule ENEMY_DYING_BLEED
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "enemies_priv.h"
#include "gore_fx.h"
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
    s16 py_s = (s16)(pl->py - cam_y - 16);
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

void enemy_apply_damage_ex(u8 idx, u8 dmg, u8 is_reveal, u8 is_trap, u8 heavy_gore, u8 shot_hflip) {
    enemy_slot_t *e = &g_enemy_pool[idx];
    s16 ex, ey;
    u8 is_pred;
    if (e->active == 0u || e->state == ENEMY_DYING_BLEED) return;

    ex = FP_TO_PX(e->x_fp);
    ey = FP_TO_PX(e->y_fp);
    is_pred = (u8)(e->kind == ENEMY_PREDATOR_SCOUT);

    if (is_reveal != 0u && is_pred != 0u && e->decloak_timer < PRED_DECLOAK_FRAMES) {
        if (e->decloak_timer == 0u) sound_play_sfx(SND_SFX_PREDATOR_CLICK);
        e->decloak_timer = PRED_DECLOAK_FRAMES;
    }
    e->hit_flash = 2u;
    if (e->hp > dmg) {
        /* Impact non-létal : gerbe directionnelle de sang rouge vif (ou vert fluo Predator) */
        e->hp = (u8)(e->hp - dmg);
        gore_fx_on_hit(ex, ey, shot_hflip, is_pred);
        player_add_score(15u);
        return;
    }

    {
        u8 counter_kill = (u8)(is_pred != 0u && e->state == STATE_LASER_LOCK);
        u16 base_pts = (is_trap != 0u) ? 2500u :
                       ((e->is_elite != 0u) ? 4000u :
                        ((counter_kill != 0u) ? 1000u : ((is_pred != 0u) ? 500u : 120u)));

        if (pl_mud_ambush_bonus() != 0u) base_pts = (u16)(base_pts + 500u);
        if (is_pred != 0u || is_trap != 0u) {
            destructibles_spawn_explosion(ex, (s16)(ey - 10));
        }

        /* 1. Geyser vertical 32x32 + 2 gerbes décalées (0f & 10f) + Mare fraîche / bordeaux au sol ! */
        gore_fx_on_kill(ex, ey, is_pred, (u8)(heavy_gore != 0u || is_trap != 0u));

        /* 2. Drop systématique d'une Plaque Militaire à la position exacte de mort (ex, ey) */
        weapons_drop_dog_tag_ex(ex, ey, is_pred);
        if (is_pred != 0u) {
            hunt_xp_on_predator_killed(e->is_elite, 0u, (s16)(ex + 10), (s16)(ey - 4));
            timed_bombs_try_drop(ex, (s16)(ey + 6), (e->is_elite != 0u) ? 255u : 96u, 1u);
            if (e->is_elite != 0u) player_add_dog_tags_bulk(12u);
        } else {
            timed_bombs_try_drop(ex, (s16)(ey + 5), 31u, (u8)(idx & 1u));
        }

        /* 3. L'ennemi NE DISPARAÎT PAS tout de suite : 90 frames (1.5 s) K.O. dans sa mare de sang ! */
        e->hp = 0u;
        e->state = ENEMY_DYING_BLEED;
        e->bleed_timer = ENEMY_BLEED_FRAMES;
        e->lock_timer = 0u;
        e->vx_fp = 0;
        e->vy_fp = 0;
        e->push_vx_fp = (shot_hflip != 0u) ? -140 : 140;
        e->push_vy_fp = -40;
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
        if (e->active == 0u || e->state == ENEMY_DYING_BLEED) continue;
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
    if (idx >= MAX_ENEMIES || g_enemy_pool[idx].active == 0u ||
        g_enemy_pool[idx].state == ENEMY_DYING_BLEED) return 0u;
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
        if (e->active == 0u || e->state == ENEMY_DYING_BLEED) return 0u;
        if (e->kind == ENEMY_PREDATOR_SCOUT && e->decloak_timer == 0u &&
            hunt_xp_get_level(UPG_RADAR) == 0u) return 0u;
        tx = FP_TO_PX(e->x_fp); ty = FP_TO_PX(e->y_fp);
    }
    return (u8)(manhattan16((s16)(tx - px), (s16)(ty - py)) <= max_range_m);
}

/* Collision projectile -> ennemi strictement O(1) dans SA PROPRE cellule 64x64 (bx >> 6, by >> 6) ! */
u8 enemies_hit_point_ex(s16 bx, s16 by, u8 hit_rad, u8 dmg, u8 is_reveal, u8 shot_hflip, u8 *io_last_hit_idx) {
    u8 last_hit = (io_last_hit_idx != (u8 *)0) ? *io_last_hit_idx : 0xFFu;
    u8 has_radar = (u8)(hunt_xp_get_level(UPG_RADAR) > 0u);
    s16 rx = (s16)hit_rad;
    s16 ry = (s16)(hit_rad + 6u);
    s16 fy_sample = (s16)(by + 10);
    u8 i;

    if (last_hit != (u8)BOSS_TARGET_IDX &&
        director_hit_boss_bullet(bx, by, dmg, is_reveal) != 0u) {
        if (io_last_hit_idx != (u8 *)0) *io_last_hit_idx = (u8)BOSS_TARGET_IDX;
        return 1u;
    }

    i = g_enemy_spatial_head[ENEMY_SPATIAL_IDX(bx, fy_sample)];
    while (i != ENEMY_SPATIAL_NONE) {
        const enemy_slot_t *e = &g_enemy_pool[i];
        u8 next_i = e->next_spatial;
        if (e->active != 0u && e->state != ENEMY_DYING_BLEED && i != last_hit &&
            !(e->kind == ENEMY_PREDATOR_SCOUT && e->decloak_timer == 0u &&
              is_reveal == 0u && has_radar == 0u)) {
            if (iabs16((s16)(bx - FP_TO_PX(e->x_fp))) <= rx &&
                iabs16((s16)(by - (FP_TO_PX(e->y_fp) - 12))) <= ry) {
                if (io_last_hit_idx != (u8 *)0) *io_last_hit_idx = i;
                enemy_apply_damage_ex(i, dmg, is_reveal, 0u, 0u, shot_hflip);
                return 1u;
            }
        }
        i = next_i;
    }
    return 0u;
}

u8 enemies_hit_point(s16 bx, s16 by, u8 dmg, u8 is_reveal, u8 *io_last_hit_idx) {
    return enemies_hit_point_ex(bx, by, 13u, dmg, is_reveal, 0u, io_last_hit_idx);
}

void enemies_aoe_blast_gore(s16 cx, s16 cy, s16 radius_m, u8 dmg, u16 decloak_frames, u8 heavy_gore) {
    u8 i;
    (void)director_damage_boss_aoe(cx, cy, radius_m, dmg, decloak_frames);
    for (i = 0u; i < MAX_ENEMIES; i++) {
        enemy_slot_t *e = &g_enemy_pool[i];
        s16 ex;
        if (e->active == 0u || e->state == ENEMY_DYING_BLEED) continue;
        ex = FP_TO_PX(e->x_fp);
        if (manhattan16((s16)(ex - cx), (s16)(FP_TO_PX(e->y_fp) - cy)) <= radius_m) {
            if (e->kind == ENEMY_PREDATOR_SCOUT && e->decloak_timer < decloak_frames) {
                e->decloak_timer = decloak_frames;
            }
            if (dmg > 0u) enemy_apply_damage_ex(i, dmg, 1u, 0u, heavy_gore, (u8)(ex < cx));
        }
    }
}

void enemies_aoe_blast(s16 cx, s16 cy, s16 radius_m, u8 dmg, u16 decloak_frames) {
    enemies_aoe_blast_gore(cx, cy, radius_m, dmg, decloak_frames, 0u);
}

u8 enemies_melee_cleave(s16 cx, s16 cy, s16 radius_m, u8 dmg, u8 decloak) {
    u8 i;
    u8 hit = director_damage_boss_aoe(cx, cy, radius_m, dmg, (decloak != 0u) ? PRED_DECLOAK_FRAMES : 0u);
    for (i = 0u; i < MAX_ENEMIES; i++) {
        const enemy_slot_t *e = &g_enemy_pool[i];
        if (e->active != 0u && e->state != ENEMY_DYING_BLEED &&
            manhattan16((s16)(FP_TO_PX(e->x_fp) - cx), (s16)(FP_TO_PX(e->y_fp) - cy)) <= radius_m) {
            enemy_apply_damage_ex(i, dmg, decloak, 0u, 1u, (u8)(FP_TO_PX(e->x_fp) < cx));
            hit = 1u;
        }
    }
    return hit;
}

u8 enemies_trap_kill_box(s16 cx, s16 cy, s16 half_w, s16 half_h, u8 dmg, u8 stun_f, u8 decloak) {
    u8 i, kills = 0u;
    for (i = 0u; i < MAX_ENEMIES; i++) {
        enemy_slot_t *e = &g_enemy_pool[i];
        if (e->active == 0u || e->state == ENEMY_DYING_BLEED) continue;
        if (iabs16((s16)(FP_TO_PX(e->x_fp) - cx)) <= half_w &&
            iabs16((s16)(FP_TO_PX(e->y_fp) - cy)) <= half_h) {
            if (stun_f > e->stun_timer) e->stun_timer = stun_f;
            enemy_apply_damage_ex(i, dmg, decloak, 1u, 1u, (u8)(FP_TO_PX(e->x_fp) < cx));
            if (e->state == ENEMY_DYING_BLEED) kills++;
        }
    }
    return kills;
}

u8 enemies_any_near(s16 cx, s16 cy, s16 radius_m) {
    u8 i = g_enemy_spatial_head[ENEMY_SPATIAL_IDX(cx, cy)];
    while (i != ENEMY_SPATIAL_NONE) {
        const enemy_slot_t *e = &g_enemy_pool[i];
        if (e->active != 0u && e->state != ENEMY_DYING_BLEED &&
            manhattan16((s16)(FP_TO_PX(e->x_fp) - cx), (s16)(FP_TO_PX(e->y_fp) - cy)) <= radius_m) {
            return 1u;
        }
        i = e->next_spatial;
    }
    return 0u;
}

void enemies_repel_radius(s16 cx, s16 cy, s16 radius_m, u8 stun_frames) {
    u8 i;
    for (i = 0u; i < MAX_ENEMIES; i++) {
        enemy_slot_t *e = &g_enemy_pool[i];
        s16 ex, ey, dx, dy;
        if (e->active == 0u || e->state == ENEMY_DYING_BLEED) continue;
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
        if (e->active == 0u || e->state == ENEMY_DYING_BLEED) continue;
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

u8 enemies_find_nearest_predator(s16 px, s16 py, s16 *out_wx, s16 *out_wy) {
    u8 i, found = 0u;
    s16 best_d = 30000, bx, by;
    if (director_get_boss_pos(&bx, &by) != 0u) { *out_wx = bx; *out_wy = by; return 1u; }
    for (i = 0u; i < MAX_ENEMIES; i++) {
        if (g_enemy_pool[i].active != 0u && g_enemy_pool[i].state != ENEMY_DYING_BLEED &&
            g_enemy_pool[i].kind == ENEMY_PREDATOR_SCOUT) {
            s16 ex = FP_TO_PX(g_enemy_pool[i].x_fp), ey = FP_TO_PX(g_enemy_pool[i].y_fp);
            s16 d = manhattan16((s16)(ex - px), (s16)(ey - py));
            if (d < best_d) { best_d = d; *out_wx = ex; *out_wy = ey; found = 1u; }
        }
    }
    return found;
}

void enemies_render_shadows(s16 cam_x, s16 cam_y) {
    u8 i; s16 bx, by;
    for (i = 0u; i < MAX_ENEMIES; i++) {
        const enemy_slot_t *e = &g_enemy_pool[i];
        if (e->active == 0u || e->state == ENEMY_DYING_BLEED) continue;
        (void)video_draw_asset(CROM_ID_FX_SHADOW_OVAL,
            (s16)(FP_TO_PX(e->x_fp) - cam_x - 8), (s16)(FP_TO_PX(e->y_fp) - cam_y - 8), 0u);
    }
    if (director_get_boss_pos(&bx, &by) != 0u) {
        (void)video_draw_asset(CROM_ID_FX_SHADOW_OVAL, (s16)(bx - cam_x - 8), (s16)(by - cam_y - 8), 0u);
    }
}
