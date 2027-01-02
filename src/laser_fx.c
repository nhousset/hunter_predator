/*
 * laser_fx.c — Collisions Spatiales O(1), Mort Instantanée Sans Cadavre & Geysers/Mares de Sang
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "enemies_priv.h"
#include "anim.h"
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

void enemy_apply_damage_ex(u8 idx, u8 dmg, u8 is_reveal, u8 is_trap, u8 heavy_gore, u8 shot_hflip) {
    enemy_slot_t *e = &g_enemy_pool[idx];
    s16 ex, ey;
    u8 kind, sc, is_pred, is_alien, is_elite, is_flamer;
    if (!enemy_is_active(e)) return;

    ex = FP_TO_PX(e->x_fp);
    ey = FP_TO_PX(e->y_fp);
    kind = enemy_kind(e);
    sc = e->sub_class;
    is_pred = (u8)(kind == ENEMY_PREDATOR_SCOUT);
    is_alien = (u8)(is_pred != 0u || (kind == ENEMY_HOUND && sc != 0u));
    is_elite = enemy_is_elite(e);
    is_flamer = (u8)(kind == ENEMY_GUERRILLA && sc == EN_CLASS_FLAMER);

    if (is_pred != 0u) {
        u8 want2 = (is_reveal != 0u) ? (u8)(PRED_DECLOAK_FRAMES >> 1) : 60u;
        if (e->decloak2 == 0u && is_reveal != 0u) sound_play_sfx(SND_SFX_PREDATOR_CLICK);
        if (e->decloak2 < want2) e->decloak2 = want2;
    }
    /* L'Artilleur Blindé en garde accroupie encaisse -1 dégât sur les tirs standards */
    if (kind == ENEMY_GUERRILLA && sc == EN_CLASS_HEAVY &&
        enemy_move_mode(e) == EMOVE_BRACE_WINDUP && is_trap == 0u && dmg > 1u) {
        dmg = (u8)(dmg - 1u);
    }
    e->flags = (u8)((e->flags & ~EF_HIT_MASK) | (2u << EF_HIT_SHIFT));

    if (e->hp > dmg) {
        e->hp = (u8)(e->hp - dmg);
        gore_fx_on_hit(ex, ey, shot_hflip, is_alien);
        player_add_score(15u);
        return;
    }

    {
        u16 base_pts = (is_trap != 0u) ? 2500u
                     : ((is_elite != 0u) ? 4000u
                     : ((is_pred != 0u) ? 650u
                     : ((kind == ENEMY_HOUND || sc >= EN_CLASS_OFFICER) ? 240u : 120u)));
        if (pl_mud_ambush_bonus() != 0u) base_pts = (u16)(base_pts + 500u);
        if (is_pred != 0u || is_trap != 0u || is_flamer != 0u) {
            destructibles_spawn_explosion(ex, (s16)(ey - 10));
        }

        /* 1. Geyser Rouge (ou Vert Fluo Predator/Xéno-Molosse) + Mare de Sang 16x16 instantanés ! */
        gore_fx_on_kill(ex, ey, is_alien, (u8)(heavy_gore != 0u || is_trap != 0u || is_flamer != 0u));

        /* 2. Plaque Militaire + Trophée Tête de Predator (quota max 2 en Diff 0..2, 0 en Extrême) */
        weapons_drop_dog_tag_ex(ex, ey, is_pred);
        if (is_pred != 0u) {
            hunt_xp_on_predator_killed(is_elite, 0u, (s16)(ex + 10), (s16)(ey - 4));
            timed_bombs_try_drop(ex, (s16)(ey + 6), (is_elite != 0u) ? 255u : 96u, 1u);
            if (is_elite != 0u) player_add_dog_tags_bulk(12u);
        } else {
            timed_bombs_try_drop(ex, (s16)(ey + 5), is_flamer ? 96u : 31u, (u8)(idx & 1u));
        }

        /* 3. Libération SUR-LE-CHAMP du slot ennemi (et déflagration de la cuve du Sapeur Pyromane !) */
        enemy_kill_slot(idx);
        squad_register_kill_ex(base_pts, 0u, is_trap);
        if (is_flamer != 0u && heavy_gore == 0u) {
            sound_play_sfx(SND_SFX_LOG_EXPLODE);
            enemies_repel_radius(ex, ey, 52, 10u);
            enemies_aoe_blast_gore(ex, ey, 44, 3u, 60u, 1u);
        }
    }
}

void enemies_find_auto_targets(s16 px, s16 py, s16 max_range_m, s8 *out_idx1, s8 *out_idx2) {
    u8 k;
    s8 prev1 = *out_idx1;
    s16 d1 = (s16)(max_range_m + 1), d2 = (s16)(max_range_m + 1);
    s8 b1 = -1, b2 = -1;
    s16 bx, by;

    for (k = 0u; k < g_active_enemies; k++) {
        u8 idx = active_enemy_ids[k];
        const enemy_slot_t *e = &g_enemy_pool[idx];
        s16 dist_m, score_d;
        dist_m = manhattan16((s16)(FP_TO_PX(e->x_fp) - px), (s16)(FP_TO_PX(e->y_fp) - py));
        if (dist_m > max_range_m) continue;
        if (enemy_kind(e) == ENEMY_PREDATOR_SCOUT && e->decloak2 == 0u && dist_m > 116) continue;

        score_d = ((s8)idx == prev1 && dist_m > 24) ? (s16)(dist_m - 24) : dist_m;
        if (score_d < d1)      { d2 = d1; b2 = b1; d1 = score_d; b1 = (s8)idx; }
        else if (score_d < d2) { d2 = score_d; b2 = (s8)idx; }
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
    if (idx >= MAX_ENEMIES || !enemy_is_active(&g_enemy_pool[idx])) return 0u;
    *out_x = FP_TO_PX(g_enemy_pool[idx].x_fp);
    *out_y = FP_TO_PX(g_enemy_pool[idx].y_fp);
    return 1u;
}

u8 enemies_is_valid_auto_target(u8 idx, s16 px, s16 py, s16 max_range_m) {
    s16 tx = 0, ty = 0, dist_m;
    if (idx == (u8)BOSS_TARGET_IDX) {
        if (director_get_boss_auto_target(&tx, &ty) == 0u) return 0u;
        return (u8)(manhattan16((s16)(tx - px), (s16)(ty - py)) <= max_range_m);
    }
    if (idx >= MAX_ENEMIES || !enemy_is_active(&g_enemy_pool[idx])) return 0u;
    tx = FP_TO_PX(g_enemy_pool[idx].x_fp);
    ty = FP_TO_PX(g_enemy_pool[idx].y_fp);
    dist_m = manhattan16((s16)(tx - px), (s16)(ty - py));
    if (enemy_kind(&g_enemy_pool[idx]) == ENEMY_PREDATOR_SCOUT &&
        g_enemy_pool[idx].decloak2 == 0u && dist_m > 116) return 0u;
    return (u8)(dist_m <= max_range_m);
}

static u8 probe_spatial_cell(u16 cell, s16 bx, s16 by, s16 rx, s16 ry,
                             u8 dmg, u8 is_reveal, u8 shot_hflip, u8 last_hit, u8 *io_last_hit_idx) {
    u8 i = g_enemy_spatial_head[cell];
    while (i != ENEMY_SPATIAL_NONE) {
        const enemy_slot_t *e = &g_enemy_pool[i];
        u8 next_i = e->next_spatial;
        if (i != last_hit && enemy_is_active(e)) {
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

/* Collision projectile -> ennemi strictement O(1) via cellule 64x64 + bordure adjacente si proche */
u8 enemies_hit_point_ex(s16 bx, s16 by, u8 hit_rad, u8 dmg, u8 is_reveal, u8 shot_hflip, u8 *io_last_hit_idx) {
    u8 last_hit = (io_last_hit_idx != (u8 *)0) ? *io_last_hit_idx : 0xFFu;
    s16 rx = (s16)hit_rad;
    s16 ry = (s16)(hit_rad + 6u);
    s16 fy = (s16)(by + 10);
    u16 c0 = ENEMY_SPATIAL_IDX(bx, fy), c1;

    if (last_hit != (u8)BOSS_TARGET_IDX &&
        director_hit_boss_bullet(bx, by, dmg, is_reveal) != 0u) {
        if (io_last_hit_idx != (u8 *)0) *io_last_hit_idx = (u8)BOSS_TARGET_IDX;
        return 1u;
    }
    if (probe_spatial_cell(c0, bx, by, rx, ry, dmg, is_reveal, shot_hflip, last_hit, io_last_hit_idx) != 0u) {
        return 1u;
    }
    if (((u16)bx & 63u) < 16u)      c1 = ENEMY_SPATIAL_IDX((s16)(bx - 16), fy);
    else if (((u16)bx & 63u) > 48u) c1 = ENEMY_SPATIAL_IDX((s16)(bx + 16), fy);
    else                            c1 = c0;
    if (c1 != c0 &&
        probe_spatial_cell(c1, bx, by, rx, ry, dmg, is_reveal, shot_hflip, last_hit, io_last_hit_idx) != 0u) {
        return 1u;
    }
    return 0u;
}

u8 enemies_hit_point(s16 bx, s16 by, u8 dmg, u8 is_reveal, u8 *io_last_hit_idx) {
    return enemies_hit_point_ex(bx, by, 13u, dmg, is_reveal, 0u, io_last_hit_idx);
}

void enemies_aoe_blast_gore(s16 cx, s16 cy, s16 radius_m, u8 dmg, u16 decloak_frames, u8 heavy_gore) {
    u8 k, d2 = (u8)(decloak_frames >> 1);
    (void)director_damage_boss_aoe(cx, cy, radius_m, dmg, decloak_frames);
    for (k = g_active_enemies; k > 0u; ) {
        u8 idx;
        enemy_slot_t *e;
        s16 ex;
        k--;
        idx = active_enemy_ids[k];
        e = &g_enemy_pool[idx];
        ex = FP_TO_PX(e->x_fp);
        if (manhattan16((s16)(ex - cx), (s16)(FP_TO_PX(e->y_fp) - cy)) <= radius_m) {
            if (enemy_kind(e) == ENEMY_PREDATOR_SCOUT && e->decloak2 < d2) e->decloak2 = d2;
            if (dmg > 0u) enemy_apply_damage_ex(idx, dmg, 1u, 0u, heavy_gore, (u8)(ex < cx));
        }
    }
}

void enemies_aoe_blast(s16 cx, s16 cy, s16 radius_m, u8 dmg, u16 decloak_frames) {
    enemies_aoe_blast_gore(cx, cy, radius_m, dmg, decloak_frames, 0u);
}

u8 enemies_melee_cleave(s16 cx, s16 cy, s16 radius_m, u8 dmg, u8 decloak) {
    u8 k;
    u8 hit = director_damage_boss_aoe(cx, cy, radius_m, dmg, (decloak != 0u) ? PRED_DECLOAK_FRAMES : 0u);
    for (k = g_active_enemies; k > 0u; ) {
        u8 idx;
        const enemy_slot_t *e;
        s16 ex;
        k--;
        idx = active_enemy_ids[k];
        e = &g_enemy_pool[idx];
        ex = FP_TO_PX(e->x_fp);
        if (manhattan16((s16)(ex - cx), (s16)(FP_TO_PX(e->y_fp) - cy)) <= radius_m) {
            enemy_apply_damage_ex(idx, dmg, decloak, 0u, 1u, (u8)(ex < cx));
            hit = 1u;
        }
    }
    return hit;
}

u8 enemies_trap_kill_box(s16 cx, s16 cy, s16 half_w, s16 half_h, u8 dmg, u8 stun_f, u8 decloak) {
    u8 k, kills = 0u;
    for (k = g_active_enemies; k > 0u; ) {
        u8 idx;
        enemy_slot_t *e;
        s16 ex;
        k--;
        idx = active_enemy_ids[k];
        e = &g_enemy_pool[idx];
        ex = FP_TO_PX(e->x_fp);
        if (iabs16((s16)(ex - cx)) <= half_w &&
            iabs16((s16)(FP_TO_PX(e->y_fp) - cy)) <= half_h) {
            if (stun_f > e->stun_timer) e->stun_timer = stun_f;
            enemy_apply_damage_ex(idx, dmg, decloak, 1u, 1u, (u8)(ex < cx));
            if (!enemy_is_active(e)) kills++;
        }
    }
    return kills;
}

u8 enemies_any_near(s16 cx, s16 cy, s16 radius_m) {
    u8 i = g_enemy_spatial_head[ENEMY_SPATIAL_IDX(cx, cy)];
    while (i != ENEMY_SPATIAL_NONE) {
        const enemy_slot_t *e = &g_enemy_pool[i];
        if (enemy_is_active(e) &&
            manhattan16((s16)(FP_TO_PX(e->x_fp) - cx), (s16)(FP_TO_PX(e->y_fp) - cy)) <= radius_m) {
            return 1u;
        }
        i = e->next_spatial;
    }
    return 0u;
}

void enemies_repel_radius(s16 cx, s16 cy, s16 radius_m, u8 stun_frames) {
    u8 k;
    for (k = 0u; k < g_active_enemies; k++) {
        enemy_slot_t *e = &g_enemy_pool[active_enemy_ids[k]];
        s16 dx = (s16)(FP_TO_PX(e->x_fp) - cx);
        s16 dy = (s16)(FP_TO_PX(e->y_fp) - cy);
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
    u8 k, d2 = (u8)(decloak_frames >> 1);
    director_reveal_boss(decloak_frames, stun_frames);
    for (k = 0u; k < g_active_enemies; k++) {
        enemy_slot_t *e = &g_enemy_pool[active_enemy_ids[k]];
        s16 ex = FP_TO_PX(e->x_fp), ey = FP_TO_PX(e->y_fp);
        if (ex >= pl->cam_x - 24 && ex <= pl->cam_x + SCREEN_W + 24 &&
            ey >= pl->cam_y - 24 && ey <= pl->cam_y + SCREEN_H + 24) {
            if (enemy_kind(e) == ENEMY_PREDATOR_SCOUT && e->decloak2 < d2) e->decloak2 = d2;
            if (stun_frames > e->stun_timer) e->stun_timer = stun_frames;
        }
    }
}


void enemies_render_shadows(s16 cam_x, s16 cam_y) {
    u8 k; s16 bx, by;
    for (k = 0u; k < g_active_enemies; k++) {
        const enemy_slot_t *e = &g_enemy_pool[active_enemy_ids[k]];
        s16 sx = (s16)(FP_TO_PX(e->x_fp) - cam_x - 8);
        s16 sy = (s16)(FP_TO_PX(e->y_fp) - cam_y - 8);
        if (sx <= -16 || sx >= SCREEN_W || sy <= -16 || sy >= SCREEN_H) continue;
        (void)video_draw_shadow(sx, sy);
    }
    if (director_get_boss_pos(&bx, &by) != 0u) {
        (void)video_draw_shadow((s16)(bx - cam_x - 8), (s16)(by - cam_y - 8));
    }
}
