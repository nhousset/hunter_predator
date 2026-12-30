/*
 * enemies.c — Hordes 32x32 @ 60 FPS : Pool Compact Actif O(1), Zéro Cadavre, Zéro Visée Laser
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "enemies_priv.h"
#include "spawner.h"
#include "director.h"
#include "player.h"
#include "physics.h"
#include "squad.h"
#include "proc_map.h"
#include "hunt_xp.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "video.h"
#include "crom_assets.h"

typedef struct {
    s32 x_fp, y_fp;
    s16 vx_fp, vy_fp;
    u8  ttl, dmg, is_plasma, active;
} enemy_bullet_t;

enemy_slot_t g_enemy_pool[MAX_ENEMIES];
u8           active_enemy_ids[MAX_ENEMIES];
u8           g_active_enemies;
u8           g_enemy_spatial_head[ENEMY_SPATIAL_CELLS];
u8           g_enemy_frame_tick;

static u8  free_enemy_ids[MAX_ENEMIES];
static u8  g_free_enemy_top;
static u16 dirty_cells[MAX_ENEMIES];
static u8  g_dirty_cell_count;

static enemy_bullet_t enemy_bullets[MAX_ENEMY_BULLETS];
static u8             active_ebullet_ids[MAX_ENEMY_BULLETS];
static u8             g_active_ebullets;

static const u8 k_e_dir5[8]  = { 0u, 1u, 2u, 3u, 4u, 3u, 2u, 1u };
static const u8 k_e_hflip[8] = { 0u, 0u, 0u, 0u, 0u, 1u, 1u, 1u };
static const s8 k_wdirs_x[8] = {  0,  1,  1,  1,  0, -1, -1, -1 };
static const s8 k_wdirs_y[8] = { -1, -1,  0,  1,  1,  1,  0, -1 };

static void add_enemy_repel(enemy_slot_t *e, s16 dx, s16 dy, s16 imp) {
    s32 pvx = (s32)e->push_vx_fp, pvy = (s32)e->push_vy_fp;
    physics_add_soft_repel_24_8(&pvx, &pvy, dx, dy, imp);
    e->push_vx_fp = (s16)pvx; e->push_vy_fp = (s16)pvy;
}

static inline void damp_enemy_push_fast(enemy_slot_t *e) {
    if ((e->push_vx_fp | e->push_vy_fp) != 0) {
        s32 pvx = (s32)e->push_vx_fp, pvy = (s32)e->push_vy_fp;
        physics_damp_pushback_24_8(&pvx, &pvy);
        e->push_vx_fp = (s16)pvx; e->push_vy_fp = (s16)pvy;
    }
}

static void rebuild_enemy_spatial_grid(void) {
    u8 k;
    for (k = 0u; k < g_dirty_cell_count; k++) g_enemy_spatial_head[dirty_cells[k]] = ENEMY_SPATIAL_NONE;
    g_dirty_cell_count = 0u;
    for (k = 0u; k < g_active_enemies; k++) {
        u8 idx = active_enemy_ids[k];
        enemy_slot_t *e = &g_enemy_pool[idx];
        u16 cell = ENEMY_SPATIAL_IDX(FP_TO_PX(e->x_fp), FP_TO_PX(e->y_fp));
        if (g_enemy_spatial_head[cell] == ENEMY_SPATIAL_NONE) dirty_cells[g_dirty_cell_count++] = cell;
        e->spatial_cell = cell; e->next_spatial = g_enemy_spatial_head[cell]; g_enemy_spatial_head[cell] = idx;
    }
}

void enemy_kill_slot(u8 idx) {
    enemy_slot_t *e = &g_enemy_pool[idx];
    u8 pos, last_slot;
    u16 cell;
    if (!enemy_is_active(e)) return;

    cell = (u16)(e->spatial_cell & 2047u);
    if (g_enemy_spatial_head[cell] == idx) {
        g_enemy_spatial_head[cell] = e->next_spatial;
    } else {
        u8 cur = g_enemy_spatial_head[cell];
        while (cur != ENEMY_SPATIAL_NONE) {
            if (g_enemy_pool[cur].next_spatial == idx) { g_enemy_pool[cur].next_spatial = e->next_spatial; break; }
            cur = g_enemy_pool[cur].next_spatial;
        }
    }

    /* Désactivation immédiate sur la même frame + compaction active_enemy_ids en O(1) ! */
    pos = e->active_pos;
    e->hp = 0u; e->flags = 0u;
    free_enemy_ids[g_free_enemy_top++] = idx;
    g_active_enemies--;
    last_slot = active_enemy_ids[g_active_enemies];
    if (pos < g_active_enemies) {
        active_enemy_ids[pos] = last_slot;
        g_enemy_pool[last_slot].active_pos = pos;
    }
}

void enemy_spawn_at(u8 kind, s16 wx, s16 wy, u8 is_elite) {
    u8 slot, loop = rpg_get_run()->current_loop, skulls = hunt_xp_get_threat_skulls();
    u8 bonus_hp = (u8)(((loop > 1u) ? ((loop - 1u) << 1) : 0u) + ((skulls > 1u) ? (skulls - 1u) : 0u));
    enemy_slot_t *e; u16 cell;
    if (g_free_enemy_top == 0u || map_blocks_move_px(wx, wy) != 0u) return;
    if (bonus_hp > 10u) bonus_hp = 10u;

    slot = free_enemy_ids[--g_free_enemy_top];
    e = &g_enemy_pool[slot];
    cell = ENEMY_SPATIAL_IDX(wx, wy);
    e->x_fp = PX_TO_FP(wx); e->y_fp = PX_TO_FP(wy);
    e->vx_fp = 0; e->vy_fp = 0; e->push_vx_fp = 0; e->push_vy_fp = 0;
    e->hp = (is_elite != 0u) ? (u8)(16u + bonus_hp)
          : ((kind == ENEMY_PREDATOR_SCOUT) ? (u8)(7u + bonus_hp)
          : ((kind == ENEMY_GUERRILLA) ? (u8)(3u + (bonus_hp >> 1)) : 2u));
    e->attack_cd = (u8)(22u + (rng_u8() & 31u));
    e->stun_timer = 0u; e->shoot_flash = 0u;
    e->anim_phase = (u8)(slot << 4); e->prof_frame = (u8)(slot & 3u);
    e->octants = (u8)((OCT_S << 4) | OCT_S); e->facing_x = 1;
    e->decloak2 = (is_elite != 0u) ? 80u : 44u;
    e->wander_dir = 4u; e->wander_timer = 1u;
    e->flags = (u8)(EF_ACTIVE | (kind & EF_KIND_MASK) | ((is_elite != 0u) ? EF_ELITE : 0u));
    e->active_pos = g_active_enemies;
    active_enemy_ids[g_active_enemies++] = slot;

    if (g_enemy_spatial_head[cell] == ENEMY_SPATIAL_NONE && g_dirty_cell_count < MAX_ENEMIES)
        dirty_cells[g_dirty_cell_count++] = cell;
    e->spatial_cell = cell; e->next_spatial = g_enemy_spatial_head[cell];
    g_enemy_spatial_head[cell] = slot;
    if (kind == ENEMY_PREDATOR_SCOUT) sound_play_sfx(SND_SFX_PREDATOR_CLICK);
}

void enemies_spawn_elite_predator(s16 wx, s16 wy) {
    if (wx < 64) wx = 64; else if (wx > (WORLD_WIDTH_PX - 64)) wx = (s16)(WORLD_WIDTH_PX - 64);
    if (wy < 64) wy = 64; else if (wy > (WORLD_HEIGHT_PX - 64)) wy = (s16)(WORLD_HEIGHT_PX - 64);
    if (map_blocks_move_px(wx, wy) != 0u) wy = (s16)(wy + 32);
    enemy_spawn_at(ENEMY_PREDATOR_SCOUT, wx, wy, 1u);
}

void enemies_spawn_enemy_shot(s16 sx, s16 sy, s16 dx, s16 dy, u8 is_plasma) {
    u8 i; s32 ux32, uy32;
    if (g_active_ebullets >= MAX_ENEMY_BULLETS) return;
    for (i = 0u; i < MAX_ENEMY_BULLETS; i++) {
        if (enemy_bullets[i].active == 0u) {
            s16 mul = (is_plasma != 0u) ? 26 : 18;
            math_unit_vec_fp(dx, dy, &ux32, &uy32);
            enemy_bullets[i].x_fp = PX_TO_FP(sx); enemy_bullets[i].y_fp = PX_TO_FP(sy - 10);
            enemy_bullets[i].vx_fp = (s16)(((s32)(s16)ux32 * (s32)mul) >> 2);
            enemy_bullets[i].vy_fp = (s16)(((s32)(s16)uy32 * (s32)mul) >> 2);
            enemy_bullets[i].ttl = (is_plasma != 0u) ? 54u : 58u;
            enemy_bullets[i].dmg = (is_plasma != 0u) ? 2u : 1u;
            enemy_bullets[i].is_plasma = is_plasma; enemy_bullets[i].active = 1u;
            active_ebullet_ids[g_active_ebullets++] = i;
            return;
        }
    }
}

void enemies_init(s16 start_px, s16 start_py) {
    u16 c; u8 i;
    for (c = 0u; c < ENEMY_SPATIAL_CELLS; c++) g_enemy_spatial_head[c] = ENEMY_SPATIAL_NONE;
    g_active_enemies = 0u; g_free_enemy_top = 0u; g_dirty_cell_count = 0u;
    for (i = MAX_ENEMIES; i > 0u; ) {
        i--;
        g_enemy_pool[i].flags = 0u; g_enemy_pool[i].spatial_cell = 0u;
        free_enemy_ids[g_free_enemy_top++] = i;
    }
    for (i = 0u; i < MAX_ENEMY_BULLETS; i++) enemy_bullets[i].active = 0u;
    g_active_ebullets = 0u; g_enemy_frame_tick = 0u;
    spawner_init(start_px, start_py);
}

static void repel_cell_neighbors(u8 idx, enemy_slot_t *e, s16 ex, s16 ey) {
    u8 j = g_enemy_spatial_head[ENEMY_SPATIAL_IDX(ex, ey)];
    while (j != ENEMY_SPATIAL_NONE) {
        enemy_slot_t *o = &g_enemy_pool[j];
        if (j > idx && enemy_is_active(o)) {
            s16 odx = (s16)(ex - FP_TO_PX(o->x_fp)), ody = (s16)(ey - FP_TO_PX(o->y_fp));
            if (iabs16(odx) < 11 && iabs16(ody) < 11) {
                add_enemy_repel(e, odx, ody, 68);
                add_enemy_repel(o, (s16)-odx, (s16)-ody, 68);
            }
        }
        j = o->next_spatial;
    }
}

void enemies_update(void) {
    const player_t *pl = player_get();
    u8 loop = rpg_get_run()->current_loop, k, tick3, even_frame;

    g_enemy_frame_tick++;
    tick3 = (u8)(g_enemy_frame_tick & 3u);
    even_frame = (u8)((g_enemy_frame_tick & 1u) == 0u);
    if (squad_get()->alive_count == 0u || director_is_run_ended() != 0u) return;

    spawner_tick(pl, g_active_enemies);

    for (k = 0u; k < g_active_enemies; k++) {
        u8 idx = active_enemy_ids[k];
        enemy_slot_t *e = &g_enemy_pool[idx];
        s16 ex, ey, dx, dy, dist_m;
        u8 blk = 0u, prev_step, kind, cur_oct, tgt_oct;

        if ((e->flags & EF_HIT_MASK) != 0u) e->flags = (u8)(e->flags - (1u << EF_HIT_SHIFT));
        if (e->shoot_flash > 0u) e->shoot_flash--;
        if (even_frame != 0u && e->decloak2 > 0u) e->decloak2--;

        if (e->stun_timer > 0u) {
            e->stun_timer--;
            if ((e->push_vx_fp | e->push_vy_fp) != 0) {
                physics_move_enemy_24_8(&e->x_fp, &e->y_fp, (s32)e->push_vx_fp, (s32)e->push_vy_fp, &blk);
                damp_enemy_push_fast(e);
            }
            continue;
        }
        if (e->attack_cd > 0u) e->attack_cd--;
        prev_step = (u8)(e->anim_phase >> 4);
        e->anim_phase = (u8)(e->anim_phase + 5u);
        if ((u8)(e->anim_phase >> 4) != prev_step)
            e->prof_frame = (u8)((e->prof_frame + 1u >= 6u) ? 0u : (e->prof_frame + 1u));

        ex = FP_TO_PX(e->x_fp); ey = FP_TO_PX(e->y_fp);
        dx = (s16)(pl->px - ex); dy = (s16)(pl->py - ey);
        dist_m = manhattan16(dx, dy);

        if ((e->flags & EF_WANDER) == 0u && dist_m > 88 && ((idx & 3u) != tick3) && ((e->vx_fp | e->vy_fp) != 0)) {
            s32 nx = e->x_fp + (s32)e->vx_fp + (s32)e->push_vx_fp;
            s32 ny = e->y_fp + (s32)e->vy_fp + (s32)e->push_vy_fp;
            if (map_blocks_move_px(FP_TO_PX(nx), (s16)(FP_TO_PX(ny) - FOOT_CENTER_Y_OFF)) == 0u) {
                e->x_fp = nx; e->y_fp = ny;
            } else {
                physics_move_enemy_24_8(&e->x_fp, &e->y_fp, (s32)e->vx_fp, (s32)e->vy_fp, &blk);
            }
            damp_enemy_push_fast(e);
            continue;
        }

        if (pl->in_cover != 0u && dist_m >= 24) e->flags |= EF_WANDER;
        else if (pl->in_cover == 0u)            e->flags &= (u8)~EF_WANDER;

        kind = enemy_kind(e);
        if ((e->flags & EF_WANDER) != 0u) {
            u8 wd; s16 wspd;
            if (e->wander_timer <= 1u) {
                u8 r = rng_u8();
                e->wander_dir = (u8)(r & 7u); e->wander_timer = (u8)(28u + ((r >> 3) & 31u));
            } else e->wander_timer--;
            wd = (u8)(e->wander_dir & 7u);
            wspd = ((wd & 1u) != 0u) ? (s16)((300 * 181) >> 8) : 300;
            e->vx_fp = (s16)((s16)k_wdirs_x[wd] * wspd);
            e->vy_fp = (s16)((s16)k_wdirs_y[wd] * wspd);
        } else {
            s32 ux32, uy32; s16 spd;
            math_unit_vec_fp(dx, dy, &ux32, &uy32);
            if (kind == ENEMY_HOUND) {
                spd = 590;
            } else if (kind == ENEMY_PREDATOR_SCOUT) {
                spd = (dist_m > 96) ? 490 : 230;
                if (pl->in_cover == 0u && dist_m <= 210 && e->attack_cd == 0u) {
                    enemies_spawn_enemy_shot(ex, ey, dx, dy, 1u);
                    e->shoot_flash = 10u; e->decloak2 = 42u;
                    e->attack_cd = enemy_is_elite(e) ? 52u : 74u;
                    sound_play_sfx(SND_SFX_PREDATOR_CLICK);
                }
            } else {
                spd = 420;
                if (pl->in_cover == 0u && dist_m <= 185 && e->attack_cd == 0u) {
                    enemies_spawn_enemy_shot(ex, ey, dx, dy, 0u);
                    e->shoot_flash = 10u; e->attack_cd = 84u;
                }
            }
            if (loop >= 2u) spd = (s16)(spd + (spd >> 2));
            e->vx_fp = (s16)(((s32)(s16)ux32 * (s32)spd) >> 8);
            e->vy_fp = (s16)(((s32)(s16)uy32 * (s32)spd) >> 8);
        }

        cur_oct = (u8)(e->octants & 7u);
        tgt_oct = ((e->vx_fp | e->vy_fp) != 0)
                  ? player_vec_to_octant((s16)(e->vx_fp >> 4), (s16)(e->vy_fp >> 4))
                  : (u8)((e->octants >> 4) & 7u);
        if (cur_oct != tgt_oct)
            cur_oct = (((u8)((tgt_oct - cur_oct) & 7u)) <= 4u) ? (u8)((cur_oct + 1u) & 7u) : (u8)((cur_oct + 7u) & 7u);
        e->octants = (u8)((tgt_oct << 4) | cur_oct);
        if (e->vx_fp < -24) e->facing_x = -1; else if (e->vx_fp > 24) e->facing_x = 1;

        if (((idx + tick3) & 3u) == 0u) repel_cell_neighbors(idx, e, ex, ey);
        if (iabs16(dx) < 12 && iabs16(dy) < 12) {
            add_enemy_repel(e, (s16)-dx, (s16)-dy, 160);
            player_add_soft_push(dx, dy, 110);
            player_try_damage(1u);
        }

        physics_move_enemy_24_8(&e->x_fp, &e->y_fp, (s32)e->vx_fp + (s32)e->push_vx_fp,
                                (s32)e->vy_fp + (s32)e->push_vy_fp, &blk);
        damp_enemy_push_fast(e);
        if (blk != 0u) e->wander_timer = 1u;
    }

    rebuild_enemy_spatial_grid();

    for (k = g_active_ebullets; k > 0u; ) {
        u8 bi; enemy_bullet_t *b; s16 bx, by;
        k--;
        bi = active_ebullet_ids[k]; b = &enemy_bullets[bi];
        b->x_fp += (s32)b->vx_fp; b->y_fp += (s32)b->vy_fp;
        bx = FP_TO_PX(b->x_fp); by = FP_TO_PX(b->y_fp);
        if (b->ttl == 0u || map_blocks_bullet_px(bx, by) != 0u) {
            b->active = 0u; g_active_ebullets--; active_ebullet_ids[k] = active_ebullet_ids[g_active_ebullets];
            continue;
        }
        b->ttl--;
        if (manhattan16((s16)(bx - pl->px), (s16)(by - (pl->py - 8))) <= 12) {
            b->active = 0u; g_active_ebullets--; active_ebullet_ids[k] = active_ebullet_ids[g_active_ebullets];
            player_try_damage(b->dmg);
        }
    }
}

void enemies_render(s16 cam_x, s16 cam_y) {
    u8 k;
    for (k = 0u; k < g_active_enemies; k++) {
        u8 idx = active_enemy_ids[k];
        const enemy_slot_t *e = &g_enemy_pool[idx];
        s16 sx = (s16)(FP_TO_PX(e->x_fp) - cam_x - 16), sy = (s16)(FP_TO_PX(e->y_fp) - cam_y - 30);
        u16 spr;
        u8 pal = 0u, oct, dir5, hflip, step4, kind, hf_timer;

        if (sx <= -32 || sx >= SCREEN_W || sy <= -32 || sy >= SCREEN_H) continue;
        step4 = (u8)((e->anim_phase >> 4) & 3u);
        oct = (u8)(e->octants & 7u); dir5 = k_e_dir5[oct]; hflip = k_e_hflip[oct];
        kind = enemy_kind(e); hf_timer = enemy_hit_flash(e);

        if (kind == ENEMY_HOUND) {
            spr = (u16)(CROM_ID_HOUND_0 + step4); hflip = (u8)(e->facing_x < 0);
        } else if (kind == ENEMY_PREDATOR_SCOUT) {
            if (e->decloak2 == 0u && e->shoot_flash == 0u && hf_timer == 0u) {
                spr = ((step4 & 1u) != 0u) ? CROM_ID_PREDATOR_CLOAK1 : CROM_ID_PREDATOR_CLOAK0;
                hflip = (u8)(e->facing_x < 0);
            } else {
                if (hf_timer > 0u) spr = CROM_ID_PREDATOR_HIT;
                else if (e->shoot_flash > 0u) { spr = CROM_ID_PREDATOR_SHOOT1; hflip = (u8)(e->facing_x < 0); }
                else if (dir5 == 2u) spr = (u16)(CROM_ID_D8_PRED_E_0 + e->prof_frame);
                else if (dir5 == 3u) spr = (u16)(CROM_ID_D8_PRED_SE_0 + step4);
                else if (dir5 <= 1u) spr = (u16)(CROM_ID_D8_PRED_N_0 + step4);
                else                 spr = (u16)(CROM_ID_D8_PRED_S_0 + step4);
                if (enemy_is_elite(e)) pal = 38u;
            }
        } else {
            if (hf_timer > 0u) { spr = CROM_ID_GUERRILLA_HIT; hflip = (u8)(e->facing_x < 0); }
            else if ((idx & 7u) == 5u) { spr = ((step4 & 1u) != 0u) ? CROM_ID_VIET_REG_1 : CROM_ID_VIET_REG_0; hflip = (u8)(e->facing_x < 0); }
            else if ((idx & 7u) == 7u && e->shoot_flash > 0u) { spr = CROM_ID_VIET_GREN; hflip = (u8)(e->facing_x < 0); }
            else if ((idx & 3u) == 2u && e->shoot_flash > 0u) { spr = CROM_ID_VIET_RPG; hflip = (u8)(e->facing_x < 0); }
            else if (e->shoot_flash > 0u && dir5 == 2u) { spr = CROM_ID_GUERRILLA_SHOOT; hflip = (u8)(e->facing_x < 0); }
            else if (dir5 == 2u) spr = (u16)(CROM_ID_D8_NONLA_E_0 + e->prof_frame);
            else if (dir5 == 3u) spr = (u16)(CROM_ID_D8_NONLA_SE_0 + step4);
            else if (dir5 <= 1u) spr = (u16)(CROM_ID_D8_NONLA_N_0 + step4);
            else                 spr = (u16)(CROM_ID_D8_NONLA_S_0 + step4);
        }
        if (hf_timer > 0u) pal = PAL_HIT_FLASH_WHITE;
        (void)video_draw_asset_ex(spr, sx, sy, pal, hflip);
    }
}

void enemies_render_fx(s16 cam_x, s16 cam_y) {
    u8 k;
    for (k = 0u; k < g_active_ebullets; k++) {
        const enemy_bullet_t *b = &enemy_bullets[active_ebullet_ids[k]];
        s16 sx = (s16)(FP_TO_PX(b->x_fp) - cam_x - 8), sy = (s16)(FP_TO_PX(b->y_fp) - cam_y - 8);
        u16 spr;
        if (sx <= -16 || sx >= SCREEN_W || sy <= -16 || sy >= SCREEN_H) continue;
        spr = (b->is_plasma != 0u) ? (((b->ttl & 2u) != 0u) ? CROM_ID_FX_PLASMA_1 : CROM_ID_FX_PLASMA) : CROM_ID_FX_LASER_DOT;
        (void)video_draw_asset_ex(spr, sx, sy, 0u, (u8)(b->vx_fp > 0));
    }
}

u8 enemies_get_active_count(void) { return g_active_enemies; }
