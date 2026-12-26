/*
 * spawner.c — Densification Survivor (32..44 Ennemis, Escouades 5..9 @ 25..35f, <12/Scanline)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "spawner.h"
#include "enemies_priv.h"
#include "director.h"
#include "proc_map.h"
#include "hunt_xp.h"
#include "rpg_save.h"
#include "math_rng.h"

static u8 g_wave_timer;
static u8 g_wave_side;
static u8 g_recycle_tick;

/* Vérifie qu'une bande horizontale de 32 px ne dépasse jamais 11 ennemis (< 80 sprites/scanline LSPC2 !) */
static u8 y_band_is_safe(s16 wy) {
    u8 i, same_band = 0u;
    for (i = 0u; i < MAX_ENEMIES; i++) {
        const enemy_slot_t *e = &g_enemy_pool[i];
        if (e->active == 0u || e->state == ENEMY_DYING_BLEED) continue;
        if (iabs16((s16)(FP_TO_PX(e->y_fp) - wy)) < 18) {
            same_band++;
            if (same_band >= 11u) return 0u;
        }
    }
    return 1u;
}

static void recycle_stragglers(const player_t *pl) {
    u8 i;
    for (i = 0u; i < MAX_ENEMIES; i++) {
        enemy_slot_t *e = &g_enemy_pool[i];
        if (e->active == 0u || e->is_elite != 0u || e->state == ENEMY_DYING_BLEED) continue;
        if (iabs16((s16)(FP_TO_PX(e->x_fp) - pl->px)) > 296 ||
            iabs16((s16)(FP_TO_PX(e->y_fp) - pl->py)) > 228) {
            e->active = 0u;
        }
    }
}

void spawner_init(s16 start_px, s16 start_py) {
    static const s16 k_init_off[10][2] = {
        { -136, -68 }, { -144,  18 }, { -132,  76 }, {  138, -72 }, { -96, -110 },
        {  148,  12 }, {  136,  78 }, {  -48, -118 }, {   54, 118 }, {  96,  108 }
    };
    u8 k;
    g_wave_timer = 16u;
    g_wave_side = 0u;
    g_recycle_tick = 0u;

    for (k = 0u; k < 10u; k++) {
        u8 kind = (k == 3u) ? ENEMY_PREDATOR_SCOUT : ((k == 6u) ? ENEMY_HOUND : ENEMY_GUERRILLA);
        enemy_spawn_at(kind, (s16)(start_px + k_init_off[k][0]), (s16)(start_py + k_init_off[k][1]), 0u);
    }
}

static void spawn_platoon(const player_t *pl, u8 avail_slots, u8 elapsed_min, u8 tier, u8 skulls) {
    static const s16 k_v_spread[9] = { -88, -66, -44, -22, 0, 22, 44, 66, 88 };
    static const s16 k_h_spread[9] = { -112, -84, -56, -28, 0, 28, 56, 84, 112 };
    u8 squad_sz = (u8)(6u + ((elapsed_min + tier) >> 1));
    u8 side = (u8)((g_wave_side + (rng_u8() & 1u)) & 3u);
    u8 has_pred = (u8)((rng_u8() < (u8)(88u + skulls * 26u + tier * 8u)) ? 1u : 0u);
    u8 k;

    if (squad_sz > 9u) squad_sz = 9u;
    if (squad_sz > avail_slots) squad_sz = avail_slots;
    g_wave_side = (u8)((side + 1u) & 3u);

    for (k = 0u; k < squad_sz; k++) {
        s16 dist = (s16)(182 + (s16)(rng_u8() & 31u)); /* dist = 182..213 px hors-écran */
        s16 sx, sy;
        u8 kind = ENEMY_GUERRILLA, is_elite = 0u;

        if (side == 0u) {
            sx = (s16)(pl->px + k_h_spread[k]);
            sy = (s16)(pl->py - dist + (s16)((k & 3u) * 14u));
        } else if (side == 1u) {
            sx = (s16)(pl->px + k_h_spread[k]);
            sy = (s16)(pl->py + dist - (s16)((k & 3u) * 14u));
        } else if (side == 2u) {
            sx = (s16)(pl->px - dist - (s16)((k & 1u) * 14u));
            sy = (s16)(pl->py + k_v_spread[k]);
        } else {
            sx = (s16)(pl->px + dist + (s16)((k & 1u) * 14u));
            sy = (s16)(pl->py + k_v_spread[k]);
        }

        if (sx < 44) sx = 44; else if (sx > (WORLD_WIDTH_PX - 44))  sx = (s16)(WORLD_WIDTH_PX - 44);
        if (sy < 44) sy = 44; else if (sy > (WORLD_HEIGHT_PX - 44)) sy = (s16)(WORLD_HEIGHT_PX - 44);

        if (y_band_is_safe(sy) == 0u) {
            sy = (sy > pl->py) ? (s16)(sy - 36) : (s16)(sy + 36);
            if (sy < 44 || sy > (WORLD_HEIGHT_PX - 44) || y_band_is_safe(sy) == 0u) continue;
        }

        /* Soldats Nón lá & coloniaux encadrant le Predator au coeur du peloton */
        if (has_pred != 0u && k == (u8)(squad_sz >> 1)) {
            kind = ENEMY_PREDATOR_SCOUT;
            if (skulls >= 3u && (rng_u8() < (u8)(skulls * 16u))) is_elite = 1u;
        } else if ((k == 0u || k == (u8)(squad_sz - 1u)) && (rng_u8() < (u8)(64u + skulls * 12u))) {
            kind = ENEMY_HOUND;
        }
        enemy_spawn_at(kind, sx, sy, is_elite);
    }
}

void spawner_tick(const player_t *pl, u8 active_count) {
    const director_state_t *dir = director_get();
    const hunt_state_t *ht = hunt_xp_get();
    u8 loop = rpg_get_run()->current_loop;
    u8 elapsed_min = (dir->rem_min <= 10u) ? (u8)(10u - dir->rem_min) : 0u;
    u8 tier = ht->tier_num, skulls = ht->threat_skulls;
    u8 target_cap = (u8)(40u + (elapsed_min << 1) + (tier << 1) + ((loop > 1u) ? 6u : 0u));
    u8 cut = (u8)((elapsed_min >> 1) + (tier >> 1) + ((skulls > 1u) ? (skulls - 1u) : 0u));
    u8 period = (cut < 12u) ? (u8)(32u - cut) : 20u; /* Hordes denses 40..52 ennemis compacts 32x32 */

    if (target_cap > 52u) target_cap = 52u;
    if (dir->phase == DIR_PHASE_BOSS_CRATER && target_cap > 34u) target_cap = 34u;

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
        spawn_platoon(pl, (u8)(target_cap - active_count), elapsed_min, tier, skulls);
    }
}
