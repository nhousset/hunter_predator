/*
 * enemies.c — Grille Spatiale O(1), Ombres Ovales 18x7, Rotation Progressive 8-Way & Zéro Clignotement
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "enemies_priv.h"
#include "director.h"
#include "player.h"
#include "physics.h"
#include "render_sort.h"
#include "squad.h"
#include "proc_map.h"
#include "palm_grid.h"
#include "hunt_xp.h"
#include "heli_extract.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "video.h"
#include "crom_assets.h"

typedef struct {
    s32 x_fp, y_fp, vx_fp, vy_fp;
    u8  ttl, dmg, is_plasma, active;
} enemy_bullet_t;

enemy_slot_t          g_enemy_pool[MAX_ENEMIES];
u8                    g_enemy_spatial_head[ENEMY_SPATIAL_CELLS];
static enemy_bullet_t enemy_bullets[MAX_ENEMY_BULLETS];

u8 g_enemy_slowmo_timer, g_enemy_slowmo_sub, g_enemy_frame_tick;
static u8 g_spawn_timer, g_active_enemies, g_laser_locking, g_laser_urgent;

static const u8 k_e_dir5[8]  = { 0u, 1u, 2u, 3u, 4u, 3u, 2u, 1u };
static const u8 k_e_hflip[8] = { 0u, 0u, 0u, 0u, 0u, 1u, 1u, 1u };

static void rebuild_enemy_spatial_grid(void) {
    u8 i;
    for (i = 0u; i < MAX_ENEMIES; i++) g_enemy_spatial_head[g_enemy_pool[i].spatial_cell & 511u] = ENEMY_SPATIAL_NONE;
    for (i = 0u; i < MAX_ENEMIES; i++) {
        enemy_slot_t *e = &g_enemy_pool[i];
        u16 cell;
        if (e->active == 0u) continue;
        cell = ENEMY_SPATIAL_IDX(FP_TO_PX(e->x_fp), FP_TO_PX(e->y_fp));
        e->spatial_cell = cell; e->next_spatial = g_enemy_spatial_head[cell];
        g_enemy_spatial_head[cell] = i;
    }
}

static void step_octant_progressive(u8 *io_cur, u8 target, u8 *io_tick) {
    u8 cur = (u8)((*io_cur) & 7u), tgt = (u8)(target & 7u), cw;
    (void)io_tick;
    if (cur == tgt) return;
    cw = (u8)((tgt - cur) & 7u);
    *io_cur = (cw <= 4u) ? (u8)((cur + 1u) & 7u) : (u8)((cur + 7u) & 7u);
}

static void spawn_enemy_at(u8 kind, s16 wx, s16 wy, u8 is_elite) {
    u8 i, loop = rpg_get_run()->current_loop, skulls = hunt_xp_get_threat_skulls();
    u8 bonus_hp = (u8)(((loop > 1u) ? ((loop - 1u) << 1) : 0u) + ((skulls > 1u) ? (skulls - 1u) : 0u));
    if (bonus_hp > 12u) bonus_hp = 12u;
    if (map_blocks_move_px(wx, wy) != 0u) return;
    for (i = 0u; i < MAX_ENEMIES; i++) {
        if (g_enemy_pool[i].active == 0u) {
            enemy_slot_t *e = &g_enemy_pool[i];
            u16 cell = ENEMY_SPATIAL_IDX(wx, wy);
            e->x_fp = PX_TO_FP(wx); e->y_fp = PX_TO_FP(wy); e->push_vx_fp = 0; e->push_vy_fp = 0;
            e->kind = kind; e->state = STATE_CHASE; e->is_elite = is_elite;
            e->hp = (is_elite != 0u) ? (u8)(20u + bonus_hp) :
                    ((kind == ENEMY_PREDATOR_SCOUT) ? (u8)(9u + bonus_hp) :
                     ((kind == ENEMY_GUERRILLA) ? (u8)(4u + (bonus_hp >> 1)) : 3u));
            e->attack_cd = (u8)(18u + (rng_u8() & 23u));
            e->lock_timer = 0u; e->hit_flash = 0u; e->stun_timer = 0u; e->shoot_flash = 0u;
            e->anim_phase = (u8)(i << 4); e->prof_frame = (u8)(i & 3u);
            e->move_octant = OCT_S; e->target_octant = OCT_S; e->turn_tick = 0u; e->facing_x = 1;
            e->decloak_timer = (is_elite != 0u) ? 160u : 75u;
            e->wander_dx = 0; e->wander_dy = 1; e->wander_timer = 1u;
            e->spatial_cell = cell; e->next_spatial = g_enemy_spatial_head[cell];
            g_enemy_spatial_head[cell] = i; e->active = 1u;
            if (kind == ENEMY_PREDATOR_SCOUT) sound_play_sfx(SND_SFX_PREDATOR_CLICK);
            return;
        }
    }
}

void enemies_spawn_elite_predator(s16 wx, s16 wy) {
    if (wx < 64) wx = 64; else if (wx > (WORLD_WIDTH_PX - 64)) wx = (s16)(WORLD_WIDTH_PX - 64);
    if (wy < 64) wy = 64; else if (wy > (WORLD_HEIGHT_PX - 64)) wy = (s16)(WORLD_HEIGHT_PX - 64);
    if (map_blocks_move_px(wx, wy) != 0u) wy = (s16)(wy + 32);
    spawn_enemy_at(ENEMY_PREDATOR_SCOUT, wx, wy, 1u);
}

void enemies_spawn_enemy_shot(s16 sx, s16 sy, s16 dx, s16 dy, u8 is_plasma) {
    u8 i; s32 ux, uy;
    for (i = 0u; i < MAX_ENEMY_BULLETS; i++) {
        if (enemy_bullets[i].active == 0u) {
            s32 mul = (is_plasma != 0u) ? 27 : 18;
            math_unit_vec_fp(dx, dy, &ux, &uy);
            enemy_bullets[i].x_fp = PX_TO_FP(sx); enemy_bullets[i].y_fp = PX_TO_FP(sy - 10);
            enemy_bullets[i].vx_fp = (ux * mul) >> 2; enemy_bullets[i].vy_fp = (uy * mul) >> 2;
            enemy_bullets[i].ttl = (is_plasma != 0u) ? 54u : 58u;
            enemy_bullets[i].dmg = (is_plasma != 0u) ? 2u : 1u;
            enemy_bullets[i].is_plasma = is_plasma; enemy_bullets[i].active = 1u;
            return;
        }
    }
}

void enemies_init(s16 start_px, s16 start_py) {
    u16 c; u8 i;
    for (c = 0u; c < ENEMY_SPATIAL_CELLS; c++) g_enemy_spatial_head[c] = ENEMY_SPATIAL_NONE;
    for (i = 0u; i < MAX_ENEMIES; i++) { g_enemy_pool[i].active = 0u; g_enemy_pool[i].spatial_cell = 0u; }
    for (i = 0u; i < MAX_ENEMY_BULLETS; i++) enemy_bullets[i].active = 0u;
    g_spawn_timer = 28u; g_enemy_slowmo_timer = 0u; g_enemy_slowmo_sub = 0u; g_enemy_frame_tick = 0u;
    g_active_enemies = 0u; g_laser_locking = 0u; g_laser_urgent = 0u;
    spawn_enemy_at(ENEMY_GUERRILLA,      (s16)(start_px - 96), (s16)(start_py + 68), 0u);
    spawn_enemy_at(ENEMY_GUERRILLA,      (s16)(start_px + 92), (s16)(start_py + 64), 0u);
    spawn_enemy_at(ENEMY_HOUND,          (s16)(start_px - 96), (s16)(start_py - 68), 0u);
    spawn_enemy_at(ENEMY_PREDATOR_SCOUT, (s16)(start_px + 96), (s16)(start_py - 64), 0u);
}

static void director_try_threat_spawn(const player_t *pl) {
    u8 r = rng_u8(), side = (u8)(r & 3u), kind, roll, is_elite = 0u;
    u8 skulls = hunt_xp_get_threat_skulls(), pred_thresh = (u8)(205u - (u8)(skulls * 26u));
    s16 jit = (s16)((r >> 2) << 2), sx, sy;
    if (side == 0u)      { sx = (s16)(pl->cam_x + jit); sy = (s16)(pl->cam_y - 24); }
    else if (side == 1u) { sx = (s16)(pl->cam_x + jit); sy = (s16)(pl->cam_y + SCREEN_H + 24); }
    else if (side == 2u) { sx = (s16)(pl->cam_x - 24);  sy = (s16)(pl->cam_y + jit); }
    else                 { sx = (s16)(pl->cam_x + SCREEN_W + 24); sy = (s16)(pl->cam_y + jit); }
    if (sx < 40) sx = 40; else if (sx > (WORLD_WIDTH_PX - 40))  sx = (s16)(WORLD_WIDTH_PX - 40);
    if (sy < 40) sy = 40; else if (sy > (WORLD_HEIGHT_PX - 40)) sy = (s16)(WORLD_HEIGHT_PX - 40);
    roll = rng_u8();
    if (roll >= pred_thresh) {
        kind = ENEMY_PREDATOR_SCOUT;
        if (skulls >= 3u && (rng_u8() < (u8)(skulls * 18u))) is_elite = 1u;
    } else kind = (roll < (u8)(50u + skulls * 10u)) ? ENEMY_HOUND : ENEMY_GUERRILLA;
    spawn_enemy_at(kind, sx, sy, is_elite);
}

static void pick_lfsr_wander_dir(enemy_slot_t *e) {
    static const s8 dirs_x[8] = {  0,  1,  1,  1,  0, -1, -1, -1 };
    static const s8 dirs_y[8] = { -1, -1,  0,  1,  1,  1,  0, -1 };
    u8 r = rng_u8(), d = (u8)(r & 7u);
    e->wander_dx = dirs_x[d]; e->wander_dy = dirs_y[d]; e->wander_timer = (u8)(28u + ((r >> 3) & 31u));
}

static void repel_neighbors_spatial(u8 idx, enemy_slot_t *e, s16 ex, s16 ey) {
    s16 cx0 = (s16)((ex - 12) >> 5), cx1 = (s16)((ex + 12) >> 5);
    s16 cy0 = (s16)((ey - 12) >> 5), cy1 = (s16)((ey + 12) >> 5);
    s16 cy, cx;
    for (cy = cy0; cy <= cy1; cy++) {
        u16 row = (u16)(((u16)cy & 15u) << 5);
        for (cx = cx0; cx <= cx1; cx++) {
            u8 j = g_enemy_spatial_head[row | ((u16)cx & 31u)];
            while (j != ENEMY_SPATIAL_NONE) {
                enemy_slot_t *o = &g_enemy_pool[j];
                if (j > idx && o->active != 0u) {
                    s16 odx = (s16)(ex - FP_TO_PX(o->x_fp)), ody = (s16)(ey - FP_TO_PX(o->y_fp));
                    if (iabs16(odx) < 12 && iabs16(ody) < 12 && (odx * odx + ody * ody) < 144) {
                        physics_add_soft_repel_24_8(&e->push_vx_fp, &e->push_vy_fp, odx, ody, 72);
                        physics_add_soft_repel_24_8(&o->push_vx_fp, &o->push_vy_fp, (s16)-odx, (s16)-ody, 72);
                    }
                }
                j = o->next_spatial;
            }
        }
    }
}

void enemies_update(void) {
    const player_t *pl = player_get();
    u8 loop = rpg_get_run()->current_loop, skulls = hunt_xp_get_threat_skulls();
    u8 max_locks = (skulls >= 3u || loop >= 2u) ? 2u : 1u;
    u8 max_cap = (director_get_phase() == DIR_PHASE_BOSS_CRATER) ? 14u : (u8)(MAX_ENEMIES - 2u);
    u8 i, live = 0u, lock_cnt = 0u, urgent = 0u, freeze_step = 0u;
    u8 base_period = (u8)(62u - (u8)(skulls * 7u));
    u8 cut = (u8)((pl->heat >> 2) + ((loop > 1u) ? ((loop - 1u) * 5u) : 0u));
    u8 spawn_period = (base_period > (u8)(cut + 15u)) ? (u8)(base_period - cut) : 15u;

    g_enemy_frame_tick++;
    if (squad_get()->alive_count == 0u || director_is_run_ended() != 0u) return;

    if (g_enemy_slowmo_timer > 0u) {
        g_enemy_slowmo_timer--; g_enemy_slowmo_sub++;
        if (g_enemy_slowmo_sub >= 3u) g_enemy_slowmo_sub = 0u; else freeze_step = 1u;
    }
    if (g_spawn_timer > 0u) g_spawn_timer--;
    else { g_spawn_timer = spawn_period; if (g_active_enemies < max_cap) director_try_threat_spawn(pl); }

    for (i = 0u; i < MAX_ENEMIES; i++) {
        enemy_slot_t *e = &g_enemy_pool[i];
        s16 ex, ey, dx, dy, dist_m;
        s32 vx_fp = 0, vy_fp = 0, spd;
        u8 blk = 0u, prev_step;

        if (e->active == 0u) continue;
        live++;
        if (e->hit_flash > 0u)     e->hit_flash--;
        if (e->shoot_flash > 0u)   e->shoot_flash--;
        if (e->decloak_timer > 0u) e->decloak_timer--;
        if (freeze_step != 0u) {
            if (e->state == STATE_LASER_LOCK) { lock_cnt++; if (e->lock_timer <= PRED_PERFECT_WINDOW_F) urgent = 1u; }
            continue;
        }
        if (e->stun_timer > 0u) {
            e->stun_timer--;
            physics_move_enemy_24_8(&e->x_fp, &e->y_fp, e->push_vx_fp, e->push_vy_fp, &blk);
            physics_damp_pushback_24_8(&e->push_vx_fp, &e->push_vy_fp);
            continue;
        }
        if (e->attack_cd > 0u) e->attack_cd--;
        prev_step = (u8)(e->anim_phase >> 4);
        e->anim_phase = (u8)(e->anim_phase + 5u);
        if ((u8)(e->anim_phase >> 4) != prev_step) {
            e->prof_frame = (u8)((e->prof_frame + 1u >= 6u) ? 0u : (e->prof_frame + 1u));
        }

        ex = FP_TO_PX(e->x_fp); ey = FP_TO_PX(e->y_fp);
        dx = (s16)(pl->px - ex); dy = (s16)(pl->py - ey);
        dist_m = manhattan16(dx, dy);

        if (pl->in_cover != 0u && dist_m >= 24) { e->state = STATE_WANDER; e->lock_timer = 0u; }
        else if (e->state == STATE_WANDER && pl->in_cover == 0u) e->state = STATE_CHASE;

        if (e->state == STATE_LASER_LOCK) {
            lock_cnt++;
            e->facing_x = (dx < 0) ? -1 : 1;
            e->target_octant = player_vec_to_octant(dx, dy);
            if (e->lock_timer <= PRED_PERFECT_WINDOW_F) {
                urgent = 1u;
                if (e->lock_timer == PRED_PERFECT_WINDOW_F) sound_play_sfx(SND_SFX_LASER_LOCK);
            }
            if (e->lock_timer > 0u) e->lock_timer--;
            else {
                enemies_spawn_enemy_shot(ex, ey, dx, dy, 1u);
                e->shoot_flash = 10u; e->state = STATE_CHASE;
                e->attack_cd = (e->is_elite != 0u) ? 54u : 76u;
            }
        } else if (e->state == STATE_WANDER) {
            s32 wspd = (e->wander_dx != 0 && e->wander_dy != 0) ? ((300 * 181) >> 8) : 300;
            if (e->wander_timer <= 1u) pick_lfsr_wander_dir(e); else e->wander_timer--;
            vx_fp = (s32)e->wander_dx * wspd; vy_fp = (s32)e->wander_dy * wspd;
        } else {
            s32 ux, uy;
            math_unit_vec_fp(dx, dy, &ux, &uy);
            if (e->kind == ENEMY_HOUND) {
                spd = 560 + ((s32)pl->heat << 1);
            } else if (e->kind == ENEMY_PREDATOR_SCOUT) {
                spd = (dist_m > 110) ? (460 + ((s32)pl->heat << 1)) : 180;
                if (pl->in_cover == 0u && dist_m <= 230 && e->attack_cd == 0u && lock_cnt < max_locks) {
                    e->state = STATE_LASER_LOCK;
                    e->lock_timer = (u8)(rpg_get_laser_lock_frames() + hunt_xp_get_level(UPG_RADAR) * 6u);
                    e->decloak_timer = 90u; sound_play_sfx(SND_SFX_LASER_LOCK); lock_cnt++;
                }
            } else {
                spd = 384 + ((s32)pl->heat << 1);
                if (pl->in_cover == 0u && dist_m <= 190 && e->attack_cd == 0u) {
                    enemies_spawn_enemy_shot(ex, ey, dx, dy, 0u);
                    e->shoot_flash = 10u; e->attack_cd = 82u;
                }
            }
            if (loop >= 2u) spd += (spd >> 2);
            vx_fp = (ux * spd) >> 8; vy_fp = (uy * spd) >> 8;
        }

        if (vx_fp != 0 || vy_fp != 0) {
            e->target_octant = player_vec_to_octant((s16)(vx_fp >> 4), (s16)(vy_fp >> 4));
        }
        step_octant_progressive(&e->move_octant, e->target_octant, &e->turn_tick);
        if (vx_fp < -24) e->facing_x = -1; else if (vx_fp > 24) e->facing_x = 1;

        repel_neighbors_spatial(i, e, ex, ey);
        if (iabs16(dx) < 13 && iabs16(dy) < 13 && (dx * dx + dy * dy) < 169) {
            physics_add_soft_repel_24_8(&e->push_vx_fp, &e->push_vy_fp, (s16)-dx, (s16)-dy, 160);
            player_add_soft_push(dx, dy, 110);
            player_try_damage(1u);
        }

        physics_move_enemy_24_8(&e->x_fp, &e->y_fp, vx_fp + e->push_vx_fp, vy_fp + e->push_vy_fp, &blk);
        physics_damp_pushback_24_8(&e->push_vx_fp, &e->push_vy_fp);
        if (blk != 0u) e->wander_timer = 1u;
    }

    rebuild_enemy_spatial_grid();

    if (freeze_step == 0u) {
        for (i = 0u; i < MAX_ENEMY_BULLETS; i++) {
            enemy_bullet_t *b = &enemy_bullets[i];
            s16 bx, by;
            if (b->active == 0u) continue;
            b->x_fp += b->vx_fp; b->y_fp += b->vy_fp;
            bx = FP_TO_PX(b->x_fp); by = FP_TO_PX(b->y_fp);
            if (b->ttl == 0u || map_blocks_bullet_px(bx, by) != 0u ||
                (b->is_plasma != 0u && palm_grid_hit_bullet(bx, by, 2u) != 0u)) {
                b->active = 0u; continue;
            }
            b->ttl--;
            if (manhattan16((s16)(bx - pl->px), (s16)(by - (pl->py - 8))) <= 14) {
                b->active = 0u; player_try_damage(b->dmg);
            }
        }
    }
    g_active_enemies = live; g_laser_locking = (u8)(lock_cnt > 0u); g_laser_urgent = urgent;
}

u8 enemies_find_nearest_predator(s16 px, s16 py, s16 *out_wx, s16 *out_wy) {
    u8 i, found = 0u;
    s16 best_d = 30000, bx, by;
    if (director_get_boss_pos(&bx, &by) != 0u) { *out_wx = bx; *out_wy = by; return 1u; }
    for (i = 0u; i < MAX_ENEMIES; i++) {
        if (g_enemy_pool[i].active != 0u && g_enemy_pool[i].kind == ENEMY_PREDATOR_SCOUT) {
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
        if (e->active == 0u) continue;
        (void)video_draw_asset(CROM_ID_FX_SHADOW_OVAL,
            (s16)(FP_TO_PX(e->x_fp) - cam_x - 16), (s16)(FP_TO_PX(e->y_fp) - cam_y - 9), 0u);
    }
    if (director_get_boss_pos(&bx, &by) != 0u) {
        (void)video_draw_asset(CROM_ID_FX_SHADOW_OVAL, (s16)(bx - cam_x - 16), (s16)(by - cam_y - 9), 0u);
    }
}

void enemies_render(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < MAX_ENEMIES; i++) {
        const enemy_slot_t *e = &g_enemy_pool[i];
        s16 ex, ey, sx, sy, y_feet;
        u16 sprite_id;
        u8 pal = 0u, dir5, hflip, step4;
        if (e->active == 0u) continue;
        ex = FP_TO_PX(e->x_fp); ey = FP_TO_PX(e->y_fp); y_feet = (s16)(ey - cam_y);
        step4 = (u8)((e->anim_phase >> 4) & 3u);
        dir5 = k_e_dir5[e->move_octant & 7u]; hflip = k_e_hflip[e->move_octant & 7u];

        if (e->kind == ENEMY_HOUND) {
            sx = (s16)(ex - cam_x - 24); sy = (s16)(y_feet - 30);
            sprite_id = (u16)(CROM_ID_HOUND_0 + step4); hflip = (u8)(e->facing_x < 0);
        } else if (e->kind == ENEMY_PREDATOR_SCOUT) {
            sx = (s16)(ex - cam_x - 24); sy = (s16)(y_feet - 46);
            if (e->decloak_timer == 0u && e->shoot_flash == 0u) {
                sprite_id = ((step4 & 1u) != 0u) ? CROM_ID_PREDATOR_CLOAK1 : CROM_ID_PREDATOR_CLOAK0;
                hflip = (u8)(e->facing_x < 0);
            } else {
                if (e->hit_flash > 0u) sprite_id = CROM_ID_PREDATOR_HIT;
                else if (e->shoot_flash > 0u) { sprite_id = CROM_ID_PREDATOR_SHOOT1; hflip = (u8)(e->facing_x < 0); }
                else if (e->state == STATE_LASER_LOCK && e->lock_timer <= 28u) { sprite_id = CROM_ID_PREDATOR_SHOOT0; hflip = (u8)(e->facing_x < 0); }
                else if (dir5 == 2u) sprite_id = (u16)(CROM_ID_D8_PRED_E_0 + e->prof_frame);
                else if (dir5 == 3u) sprite_id = (u16)(CROM_ID_D8_PRED_SE_0 + step4);
                else if (dir5 <= 1u) sprite_id = (u16)(CROM_ID_D8_PRED_N_0 + step4);
                else                 sprite_id = (u16)(CROM_ID_D8_PRED_S_0 + step4);
                if (e->is_elite != 0u) pal = 38u;
            }
        } else {
            sx = (s16)(ex - cam_x - 24); sy = (s16)(y_feet - 46);
            if (e->hit_flash > 0u) { sprite_id = CROM_ID_GUERRILLA_HIT; hflip = (u8)(e->facing_x < 0); }
            else if ((i & 3u) == 2u && e->shoot_flash > 0u) { sprite_id = CROM_ID_VIET_RPG; hflip = (u8)(e->facing_x < 0); }
            else if (e->shoot_flash > 0u && dir5 == 2u) { sprite_id = CROM_ID_GUERRILLA_SHOOT; hflip = (u8)(e->facing_x < 0); }
            else if (dir5 == 2u) sprite_id = (u16)(CROM_ID_D8_NONLA_E_0 + e->prof_frame);
            else if (dir5 == 3u) sprite_id = (u16)(CROM_ID_D8_NONLA_SE_0 + step4);
            else if (dir5 <= 1u) sprite_id = (u16)(CROM_ID_D8_NONLA_N_0 + step4);
            else                 sprite_id = (u16)(CROM_ID_D8_NONLA_S_0 + step4);
        }
        if (e->hit_flash > 0u) pal = PAL_HIT_FLASH_WHITE;
        render_sort_add(sprite_id, sx, sy, y_feet, pal, hflip);
    }
}

void enemies_render_fx(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < MAX_ENEMIES; i++)
        if (g_enemy_pool[i].active != 0u && g_enemy_pool[i].state == STATE_LASER_LOCK)
            laser_fx_draw_predator_triangle(g_enemy_pool[i].lock_timer, cam_x, cam_y);
    for (i = 0u; i < MAX_ENEMY_BULLETS; i++) {
        if (enemy_bullets[i].active != 0u) {
            const enemy_bullet_t *b = &enemy_bullets[i];
            u16 spr = (b->is_plasma != 0u) ? (((b->ttl & 2u) != 0u) ? CROM_ID_FX_PLASMA_1 : CROM_ID_FX_PLASMA) : CROM_ID_FX_LASER_DOT;
            (void)video_draw_asset_ex(spr, (s16)(FP_TO_PX(b->x_fp) - cam_x - 8),
                                      (s16)(FP_TO_PX(b->y_fp) - cam_y - 8), 0u, (u8)(b->vx_fp > 0));
        }
    }
}

u8 enemies_is_laser_locking(u8 *out_urgent) { if (out_urgent != (u8 *)0) *out_urgent = g_laser_urgent; return g_laser_locking; }
u8 enemies_get_slowmo(void)       { return g_enemy_slowmo_timer; }
u8 enemies_get_active_count(void) { return g_active_enemies; }
