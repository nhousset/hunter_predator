/*
 * enemies.c — 7 Troupes, Xéno-Molosses & 4 Castes Predator @ 60 FPS (8-Voies, Roulades, Bonds & Flancs)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français, Zéro Boulette Rouge)
 */

#include "enemies_priv.h"
#include "spawner.h"
#include "director.h"
#include "player.h"
#include "physics.h"
#include "squad.h"
#include "proc_map.h"
#include "biomes.h"
#include "anim.h"
#include "hunt_xp.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "video.h"
#include "crom_assets.h"

enemy_slot_t g_enemy_pool[MAX_ENEMIES];
u8           active_enemy_ids[MAX_ENEMIES];
u8           g_active_enemies;
u8           g_enemy_spatial_head[ENEMY_SPATIAL_CELLS];
u8           g_enemy_frame_tick;

static u8  free_enemy_ids[MAX_ENEMIES];
static u8  g_free_enemy_top;
static u16 dirty_cells[MAX_ENEMIES];
static u8  g_dirty_cell_count;

static const s8 k_wdirs_x[8] = {  0,  1,  1,  1,  0, -1, -1, -1 };
static const s8 k_wdirs_y[8] = { -1, -1,  0,  1,  1,  1,  0, -1 };

static void add_enemy_repel(enemy_slot_t *e, s16 dx, s16 dy, s16 imp) {
    s32 pvx = (s32)e->push_vx_fp, pvy = (s32)e->push_vy_fp;
    if (enemy_kind(e) == ENEMY_GUERRILLA && e->sub_class == EN_CLASS_HEAVY &&
        enemy_move_mode(e) == EMOVE_BRACE_WINDUP) {
        imp = (s16)(imp >> 1);
    }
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
    u8 pos, last_slot; u16 cell;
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
    static const u8 k_z1_classes[8] = {
        EN_CLASS_GUERRILLA, EN_CLASS_GUERRILLA, EN_CLASS_MACHETE, EN_CLASS_GUERRILLA,
        EN_CLASS_COMMANDO,  EN_CLASS_GUERRILLA, EN_CLASS_MACHETE, EN_CLASS_SOLDIER
    };
    static const u8 k_z2_classes[8] = {
        EN_CLASS_SOLDIER,  EN_CLASS_OFFICER, EN_CLASS_MACHETE, EN_CLASS_HEAVY,
        EN_CLASS_COMMANDO, EN_CLASS_FLAMER,  EN_CLASS_SOLDIER, EN_CLASS_HEAVY
    };
    static const u8 k_human_base_hp[EN_HUMAN_CLASS_COUNT] = { 3u, 3u, 4u, 5u, 7u, 4u, 6u };
    u8 zone = biomes_get_current_zone();
    u8 loop = rpg_get_run()->current_loop, skulls = hunt_xp_get_threat_skulls();
    u8 bonus_hp = (u8)(((loop > 1u) ? ((loop - 1u) << 1) : 0u) + ((skulls > 1u) ? (skulls - 1u) : 0u));
    u8 slot, sub_c = 0u, rnd = rng_u8();
    enemy_slot_t *e; u16 cell;

    if (g_free_enemy_top == 0u || map_blocks_move_px(wx, wy) != 0u) return;
    if (bonus_hp > 10u) bonus_hp = 10u;

    /* Zone 3 Sanctuaire : 0 soldat humain — uniquement les 4 Castes Predator & Xéno-Molosses Alpha ! */
    if (zone == BIOME_ZONE3_SANCTUARY) {
        if (kind == ENEMY_GUERRILLA) kind = ENEMY_PREDATOR_SCOUT;
        is_elite = 1u;
    }

    slot = free_enemy_ids[--g_free_enemy_top];
    e = &g_enemy_pool[slot];
    cell = ENEMY_SPATIAL_IDX(wx, wy);
    e->x_fp = PX_TO_FP(wx); e->y_fp = PX_TO_FP(wy);
    e->vx_fp = 0; e->vy_fp = 0; e->push_vx_fp = 0; e->push_vy_fp = 0;

    if (kind == ENEMY_PREDATOR_SCOUT) {
        if (zone == BIOME_ZONE3_SANCTUARY) {
            sub_c = (u8)((slot + rnd) & 3u); /* 4 Castes : Hunter, Berserker, Lancier Royal, Fantôme */
            e->hp = (u8)(19u + (bonus_hp << 1) + ((sub_c == PR_CASTE_SPEAR) ? 4u : 0u));
        } else if (is_elite != 0u) {
            sub_c = (u8)(1u + ((slot + rnd) & 1u) + (((rnd & 4u) != 0u && skulls >= 3u) ? 1u : 0u));
            if (sub_c >= PR_CASTE_COUNT) sub_c = PR_CASTE_SHADOW;
            e->hp = (u8)(15u + bonus_hp + ((sub_c == PR_CASTE_SPEAR) ? 3u : 0u));
        } else {
            sub_c = ((rnd & 3u) == 3u) ? PR_CASTE_SHADOW : PR_CASTE_HUNTER;
            e->hp = (u8)(8u + bonus_hp);
        }
    } else if (kind == ENEMY_HOUND) {
        sub_c = (zone == BIOME_ZONE3_SANCTUARY) ? 1u : 0u;
        e->hp = (zone == BIOME_ZONE3_SANCTUARY) ? (u8)(10u + bonus_hp) : (u8)(4u + (bonus_hp >> 1));
    } else {
        u8 pick = (u8)((slot + rnd) & 7u);
        sub_c = (zone == BIOME_ZONE1_CANYON) ? k_z1_classes[pick] : k_z2_classes[pick];
        e->hp = (u8)(k_human_base_hp[sub_c] + (bonus_hp >> 1));
    }

    e->sub_class = sub_c;
    e->attack_cd = (u8)(10u + (slot & 15u)); e->stun_timer = 0u;
    e->anim_phase = (u8)(slot << 4); e->prof_frame = (u8)(slot & 3u);
    e->octants = (u8)((OCT_S << 4) | OCT_S); e->facing_x = 1;
    e->decloak2 = (kind == ENEMY_PREDATOR_SCOUT && (sub_c == PR_CASTE_HUNTER || sub_c == PR_CASTE_SHADOW)) ? 26u : 90u;
    e->wander_dir = ((slot & 1u) != 0u) ? EMOVE_FLANK_L : EMOVE_FLANK_R;
    e->wander_timer = (u8)(14u + (rnd & 15u));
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

void enemies_init(s16 start_px, s16 start_py) {
    u16 c; u8 i;
    for (c = 0u; c < ENEMY_SPATIAL_CELLS; c++) g_enemy_spatial_head[c] = ENEMY_SPATIAL_NONE;
    g_active_enemies = 0u; g_free_enemy_top = 0u; g_dirty_cell_count = 0u;
    for (i = MAX_ENEMIES; i > 0u; ) {
        i--;
        g_enemy_pool[i].flags = 0u; g_enemy_pool[i].spatial_cell = 0u;
        free_enemy_ids[g_free_enemy_top++] = i;
    }
    g_enemy_frame_tick = 0u;
    spawner_init(start_px, start_py);
}

static void repel_cell_neighbors(u8 idx, enemy_slot_t *e, s16 ex, s16 ey) {
    u8 j = g_enemy_spatial_head[ENEMY_SPATIAL_IDX(ex, ey)];
    while (j != ENEMY_SPATIAL_NONE) {
        enemy_slot_t *o = &g_enemy_pool[j];
        if (j > idx && enemy_is_active(o)) {
            s16 odx = (s16)(ex - FP_TO_PX(o->x_fp)), ody = (s16)(ey - FP_TO_PX(o->y_fp));
            if (iabs16(odx) < 12 && iabs16(ody) < 12) {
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
        s16 ex, ey, dx, dy, dist_m, hit_r;
        u8 blk = 0u, prev_step, kind, cur_oct, tgt_oct;

        if ((e->flags & EF_HIT_MASK) != 0u) e->flags = (u8)(e->flags - (1u << EF_HIT_SHIFT));
        if ((g_enemy_frame_tick & 63u) == 0u) e->flags &= (u8)~EF_RALLIED;
        if (even_frame != 0u && e->decloak2 > 0u) e->decloak2--;
        if (e->attack_cd > 0u) e->attack_cd--;

        if (e->stun_timer > 0u) {
            e->stun_timer--;
            if ((e->push_vx_fp | e->push_vy_fp) != 0) {
                physics_move_enemy_24_8(&e->x_fp, &e->y_fp, (s32)e->push_vx_fp, (s32)e->push_vy_fp, &blk);
                damp_enemy_push_fast(e);
            }
            continue;
        }
        prev_step = (u8)(e->anim_phase >> 4);
        e->anim_phase = (u8)(e->anim_phase + ((enemy_move_mode(e) == EMOVE_ROLL_DODGE || enemy_move_mode(e) == EMOVE_LEAP_LUNGE) ? 6u : 4u));
        if ((u8)(e->anim_phase >> 4) != prev_step)
            e->prof_frame = (u8)((e->prof_frame + 1u >= 6u) ? 0u : (e->prof_frame + 1u));

        ex = FP_TO_PX(e->x_fp); ey = FP_TO_PX(e->y_fp);
        dx = (s16)(pl->px - ex); dy = (s16)(pl->py - ey);
        dist_m = manhattan16(dx, dy);

        if ((e->flags & EF_WANDER) == 0u && dist_m > 116 && ((idx & 3u) != tick3) && ((e->vx_fp | e->vy_fp) != 0)) {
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

        if (pl->in_cover != 0u && dist_m >= 24) {
            if ((e->flags & EF_WANDER) == 0u) { e->flags |= EF_WANDER; e->wander_timer = 1u; }
        } else if (pl->in_cover == 0u && (e->flags & EF_WANDER) != 0u) {
            e->flags &= (u8)~EF_WANDER; e->wander_dir = EMOVE_CHASE; e->wander_timer = 16u;
        }

        kind = enemy_kind(e);
        if ((e->flags & EF_WANDER) != 0u) {
            u8 wd; s16 wspd; s8 wx_d, wy_d;
            if (e->wander_timer <= 1u) {
                u8 r = rng_u8();
                e->wander_dir = (u8)(r & 7u); e->wander_timer = (u8)(28u + ((r >> 3) & 31u));
            } else e->wander_timer--;
            wd = (u8)(e->wander_dir & 7u);
            wspd = ((wd & 1u) != 0u) ? (s16)((290 * 181) >> 8) : 290;
            wx_d = k_wdirs_x[wd]; wy_d = k_wdirs_y[wd];
            e->vx_fp = (wx_d < 0) ? (s16)-wspd : ((wx_d > 0) ? wspd : 0);
            e->vy_fp = (wy_d < 0) ? (s16)-wspd : ((wy_d > 0) ? wspd : 0);
        } else {
            enemy_steer_tactical_ai(idx, e, kind, ex, ey, dx, dy, dist_m, loop);
        }

        cur_oct = (u8)(e->octants & 7u);
        tgt_oct = ((e->vx_fp | e->vy_fp) != 0)
                  ? player_vec_to_octant((s16)(e->vx_fp >> 4), (s16)(e->vy_fp >> 4))
                  : player_vec_to_octant(dx, dy);
        if (cur_oct != tgt_oct)
            cur_oct = (((u8)((tgt_oct - cur_oct) & 7u)) <= 4u) ? (u8)((cur_oct + 1u) & 7u) : (u8)((cur_oct + 7u) & 7u);
        e->octants = (u8)((tgt_oct << 4) | cur_oct);
        if (e->vx_fp < -20) e->facing_x = -1;
        else if (e->vx_fp > 20) e->facing_x = 1;
        else if (dx < -8) e->facing_x = -1;
        else if (dx > 8) e->facing_x = 1;

        if (((idx + tick3) & 3u) == 0u) repel_cell_neighbors(idx, e, ex, ey);
        hit_r = (kind == ENEMY_PREDATOR_SCOUT && e->sub_class == PR_CASTE_SPEAR) ? 16 : 13;
        if (iabs16(dx) < hit_r && iabs16(dy) < 14) {
            add_enemy_repel(e, (s16)-dx, (s16)-dy, 160);
            player_add_soft_push(dx, dy, 110);
            player_try_damage((enemy_is_elite(e) || (kind == ENEMY_GUERRILLA && e->sub_class == EN_CLASS_FLAMER)) ? 2u : 1u);
        }

        physics_move_enemy_24_8(&e->x_fp, &e->y_fp, (s32)e->vx_fp + (s32)e->push_vx_fp,
                                (s32)e->vy_fp + (s32)e->push_vy_fp, &blk);
        damp_enemy_push_fast(e);
        if (blk != 0u) e->wander_timer = 1u;
    }

    rebuild_enemy_spatial_grid();
}

void enemies_render(s16 cam_x, s16 cam_y) {
    const player_t *pl = player_get();
    u8 k;
    for (k = 0u; k < g_active_enemies; k++) {
        u8 idx = active_enemy_ids[k];
        const enemy_slot_t *e = &g_enemy_pool[idx];
        s16 ex = FP_TO_PX(e->x_fp), ey = FP_TO_PX(e->y_fp);
        s16 foot_sx = (s16)(ex - cam_x), foot_sy = (s16)(ey - cam_y), sx, sy, dm;
        u16 spr;
        u8 pal = 0u, hflip = (u8)(e->facing_x < 0), step4, kind, hf_timer, mode, oct;

        if (foot_sx <= (VP_PLAY_X0 - 28) || foot_sx >= (VP_PLAY_X1 + 28) ||
            foot_sy <= VP_PLAY_Y0 || foot_sy >= (VP_PLAY_Y1 + 48)) continue;
        step4 = (u8)((e->anim_phase >> 4) & 3u);
        kind = enemy_kind(e); hf_timer = enemy_hit_flash(e);
        mode = enemy_move_mode(e); oct = (u8)(e->octants & 7u);
        dm = manhattan16((s16)(pl->px - ex), (s16)(pl->py - ey));

        if (kind == ENEMY_HOUND) {
            u8 hst = (hf_timer > 0u) ? HOUND_ANIM_HIT
                   : (((e->flags & EF_WANDER) != 0u || mode == EMOVE_BRACE_WINDUP) ? HOUND_ANIM_IDLE
                   : ((mode == EMOVE_LEAP_LUNGE || dm <= 40) ? HOUND_ANIM_POUNCE : HOUND_ANIM_RUN));
            spr = anim_get_hound_frame(hst, step4);
        } else if (kind == ENEMY_PREDATOR_SCOUT) {
            u8 sc = (u8)(e->sub_class & 3u);
            if (hf_timer > 0u) {
                spr = anim_get_predator_frame(sc, PRED_ANIM_HIT, (u8)(hf_timer & 1u));
            } else if ((sc == PR_CASTE_HUNTER || sc == PR_CASTE_SHADOW) && e->decloak2 <= 12u && mode != EMOVE_ROLL_DODGE) {
                u8 cf = (e->decloak2 == 0u) ? step4 : (u8)(e->decloak2 >> 2);
                spr = anim_get_predator_frame(PR_CASTE_HUNTER, PRED_ANIM_CLOAK, cf);
            } else if (mode == EMOVE_LEAP_LUNGE || mode == EMOVE_ROLL_DODGE) {
                spr = anim_get_predator_frame(sc, PRED_ANIM_LEAP, step4);
            } else if (dm <= ((sc == PR_CASTE_SPEAR) ? 54 : 44)) {
                spr = anim_get_predator_frame(sc, PRED_ANIM_SLASH, step4);
            } else if ((e->flags & EF_WANDER) != 0u) {
                spr = anim_get_predator_frame(sc, PRED_ANIM_IDLE, (u8)(step4 & 1u));
            } else {
                spr = anim_get_predator_dir_frame(sc, PRED_ANIM_RUN, oct, e->prof_frame, &hflip);
            }
        } else {
            u8 st;
            if (hf_timer > 0u) st = EN_ANIM_HIT;
            else if ((e->flags & EF_WANDER) != 0u) st = EN_ANIM_PATROL;
            else if (mode == EMOVE_ROLL_DODGE || mode == EMOVE_BRACE_WINDUP || mode == EMOVE_RALLY_CMD) st = EN_ANIM_SPECIAL;
            else if (dm <= ((e->sub_class == EN_CLASS_FLAMER) ? 50 : 42)) st = EN_ANIM_MELEE_CHARGE;
            else st = EN_ANIM_RUN;
            spr = anim_get_human_enemy_dir_frame(e->sub_class, st, oct, (st == EN_ANIM_RUN) ? e->prof_frame : step4, &hflip);
        }

        if (hf_timer > 0u) pal = PAL_HIT_FLASH_WHITE;
        anim_calc_foot_xy(spr, foot_sx, foot_sy, &sx, &sy);
        (void)video_stage_enemy_slot(idx, spr, sx, sy, pal, hflip);
    }
}

u8 enemies_get_active_count(void) { return g_active_enemies; }
