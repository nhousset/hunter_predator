/*
 * spawner.c — Équilibrage par Biome @ 60 FPS (Z1: 8-12 Éclaireurs, Z2: 10-15 Soldats, Z3: 8-12 100% Predators)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "spawner.h"
#include "enemies_priv.h"
#include "director.h"
#include "proc_map.h"
#include "biomes.h"
#include "hunt_xp.h"
#include "save_carryover.h"
#include "math_rng.h"

static u8 g_wave_timer;
static u8 g_wave_side;
static u8 g_recycle_tick;

static u8 y_band_is_safe(s16 wy) {
    u8 k, same_band = 0u;
    for (k = 0u; k < g_active_enemies; k++) {
        const enemy_slot_t *e = &g_enemy_pool[active_enemy_ids[k]];
        if (iabs16((s16)(FP_TO_PX(e->y_fp) - wy)) < 18) {
            same_band++;
            if (same_band >= 6u) return 0u;
        }
    }
    return 1u;
}

static void recycle_stragglers(const player_t *pl) {
    u8 zone = biomes_get_current_zone(), k;
    for (k = g_active_enemies; k > 0u; ) {
        u8 idx;
        const enemy_slot_t *e;
        k--;
        idx = active_enemy_ids[k];
        e = &g_enemy_pool[idx];
        if (zone != BIOME_ZONE3_SANCTUARY && enemy_is_elite(e)) continue;
        if (iabs16((s16)(FP_TO_PX(e->x_fp) - pl->px)) > 304 ||
            iabs16((s16)(FP_TO_PX(e->y_fp) - pl->py)) > 240) {
            enemy_kill_slot(idx);
        }
    }
}

void spawner_init(s16 start_px, s16 start_py) {
    static const s16 k_init_off[8][2] = {
        { -104, -124 }, {  104, -124 }, { -128, -68 }, {  128, -68 },
        {  -64, -164 }, {   64, -164 }, { -144,  18 }, {  144,  18 }
    };
    u8 zone = biomes_get_current_zone();
    u8 init_n = (zone == BIOME_ZONE2_VILLAGE) ? 8u : 6u;
    u8 k;

    g_wave_timer = 18u;
    g_wave_side = 0u;
    g_recycle_tick = 0u;

    for (k = 0u; k < init_n; k++) {
        s16 sx = (s16)(start_px + k_init_off[k][0]);
        s16 sy = (s16)(start_py + k_init_off[k][1]);
        u8 kind = (zone == BIOME_ZONE3_SANCTUARY)
                ? (((k & 3u) == 3u) ? ENEMY_HOUND : ENEMY_PREDATOR_SCOUT)
                : (((k == 5u) ? ENEMY_HOUND : ENEMY_GUERRILLA));
        u8 elite = (zone == BIOME_ZONE3_SANCTUARY) ? 1u : 0u;
        if (sx < 64) sx = 64; else if (sx > (WORLD_WIDTH_PX - 64)) sx = (s16)(WORLD_WIDTH_PX - 64);
        if (sy < 64) sy = 64; else if (sy > (WORLD_HEIGHT_PX - 64)) sy = (s16)(WORLD_HEIGHT_PX - 64);
        enemy_spawn_at(kind, sx, sy, elite);
    }
}

static void spawn_platoon(const player_t *pl, u8 avail_slots, u8 skulls) {
    static const s16 k_v_spread[5] = { -72, -36, 0, 36, 72 };
    static const s16 k_h_spread[5] = { -96, -48, 0, 48, 96 };
    u8 zone = biomes_get_current_zone();
    u8 squad_sz = (zone == BIOME_ZONE2_VILLAGE) ? 4u : 3u;
    u8 side = (u8)((g_wave_side + (rng_u8() & 1u)) & 3u);
    u8 k;

    if (squad_sz > avail_slots) squad_sz = avail_slots;
    g_wave_side = (u8)((side + 1u) & 3u);

    for (k = 0u; k < squad_sz; k++) {
        u8 r = rng_u8();
        s16 dist = (s16)(176 + (s16)(r & 31u));
        s16 sx, sy;
        u8 kind = ENEMY_GUERRILLA, is_elite = 0u;

        if (side == 0u) {
            sx = (s16)(pl->px + k_h_spread[k]);
            sy = (s16)(pl->py - dist + (s16)((k & 1u) * 14u));
        } else if (side == 1u) {
            sx = (s16)(pl->px + k_h_spread[k]);
            sy = (s16)(pl->py + dist - (s16)((k & 1u) * 14u));
        } else if (side == 2u) {
            sx = (s16)(pl->px - dist);
            sy = (s16)(pl->py + k_v_spread[k]);
        } else {
            sx = (s16)(pl->px + dist);
            sy = (s16)(pl->py + k_v_spread[k]);
        }

        if (sx < 64) sx = 64; else if (sx > (WORLD_WIDTH_PX - 64))  sx = (s16)(WORLD_WIDTH_PX - 64);
        if (sy < 64) sy = 64; else if (sy > (WORLD_HEIGHT_PX - 64)) sy = (s16)(WORLD_HEIGHT_PX - 64);

        if (y_band_is_safe(sy) == 0u) {
            sy = (sy > pl->py) ? (s16)(sy - 36) : (s16)(sy + 36);
            if (sy < 64 || sy > (WORLD_HEIGHT_PX - 64) || y_band_is_safe(sy) == 0u) continue;
        }

        if (zone == BIOME_ZONE3_SANCTUARY) {
            /* Zone 3 : 0 humain — 4 Castes de Predators d'Élite + Meutes de Xéno-Molosses Alpha ! */
            kind = (k == 2u && ((r & 3u) == 0u)) ? ENEMY_HOUND : ENEMY_PREDATOR_SCOUT;
            is_elite = 1u;
        } else if (zone == BIOME_ZONE2_VILLAGE) {
            if (k == 1u && (r < (u8)(44u + skulls * 16u))) {
                kind = ENEMY_PREDATOR_SCOUT;
                is_elite = (u8)(skulls >= 3u && ((r & 3u) == 0u));
            } else if (k == 2u && ((r & 3u) == 1u)) {
                kind = ENEMY_HOUND;
            }
        } else {
            /* Zone 1 Canyon : Éclaireurs, Commandos Ghillie, Machettes & Meutes de Molosses */
            if (k == 2u && ((r & 3u) == 0u)) {
                kind = ENEMY_HOUND;
            } else if (k == 1u && skulls >= 3u && (r < 36u)) {
                kind = ENEMY_PREDATOR_SCOUT;
            }
        }
        enemy_spawn_at(kind, sx, sy, is_elite);
    }
}

void spawner_tick(const player_t *pl, u8 active_count) {
    const director_state_t *dir = director_get();
    u8 skulls = hunt_xp_get_threat_skulls();
    u8 diff_bonus = (save_carryover_get_active_diff() >= 2u) ? 2u : 0u;
    u8 target_cap = (u8)(biomes_get_enemy_cap() + diff_bonus);
    u8 period = (biomes_get_current_zone() == BIOME_ZONE1_CANYON) ? 38u : 30u;

    /* Respect strict des budgets par biome : Z1 8..12, Z2 10..15, Z3 8..12 (fluide 50-60 FPS) */
    if (dir->phase == DIR_PHASE_BOSS_CRATER && target_cap > 8u) target_cap = 8u;

    g_recycle_tick++;
    if ((g_recycle_tick & 15u) == 0u) {
        recycle_stragglers(pl);
    }

    if (g_wave_timer > 0u) {
        g_wave_timer--;
        return;
    }
    g_wave_timer = period;
    if (active_count < target_cap) {
        spawn_platoon(pl, (u8)(target_cap - active_count), skulls);
    }
}
