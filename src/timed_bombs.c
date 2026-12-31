/*
 * timed_bombs.c — Sacoches C4 Auto-Lancées vers la Meute, Compte à Rebours 120f & Méga-Explosion
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "timed_bombs.h"
#include "enemies_priv.h"
#include "director.h"
#include "player.h"
#include "squad.h"
#include "weapons.h"
#include "proc_map.h"
#include "destructibles.h"
#include "heli_extract.h"
#include "math_rng.h"
#include "sound.h"
#include "video.h"
#include "crom_assets.h"

typedef struct {
    s16 wx, wy;
    u16 ttl;
    u8  is_pack, active;
} bomb_pickup_t;

typedef struct {
    s32 x_fp, y_fp;
    s16 vx_fp, vy_fp;
    u8  flight, timer, active;
} armed_bomb_t;

typedef struct {
    s16 wx, wy;
    u8  tick, active;
} c4_blast_fx_t;

static bomb_pickup_t g_pickups[MAX_BOMB_PICKUPS];
static armed_bomb_t  g_armed[MAX_ARMED_BOMBS];
static c4_blast_fx_t g_blasts[MAX_C4_MEGA_BLASTS];
static u16           g_supply_tick;

void timed_bombs_init(void) {
    u8 i;
    for (i = 0u; i < MAX_BOMB_PICKUPS; i++)   g_pickups[i].active = 0u;
    for (i = 0u; i < MAX_ARMED_BOMBS; i++)    g_armed[i].active = 0u;
    for (i = 0u; i < MAX_C4_MEGA_BLASTS; i++) g_blasts[i].active = 0u;
    g_supply_tick = 240u;
}

void timed_bombs_try_drop(s16 wx, s16 wy, u8 chance_256, u8 is_c4_pack) {
    u8 i;
    if (chance_256 < 255u && rng_u8() >= chance_256) return;
    if (wx < 48 || wx > (WORLD_WIDTH_PX - 48) || wy < 48 || wy > (WORLD_HEIGHT_PX - 48)) return;
    for (i = 0u; i < MAX_BOMB_PICKUPS; i++) {
        if (g_pickups[i].active == 0u) {
            g_pickups[i].wx = wx;
            g_pickups[i].wy = wy;
            g_pickups[i].ttl = 1500u;
            g_pickups[i].is_pack = is_c4_pack;
            g_pickups[i].active = 1u;
            return;
        }
    }
}

/* Trouve le barycentre du groupe d'ennemis le plus proche (ou pose devant le joueur si isolé) */
static void compute_c4_target(const player_t *pl, s16 *out_tx, s16 *out_ty) {
    u8 k, anchor = 0xFFu, cnt = 0u;
    s16 best_d = 175, ax = 0, ay = 0, bx, by;
    s32 sum_x = 0, sum_y = 0;

    for (k = 0u; k < g_active_enemies; k++) {
        u8 idx = active_enemy_ids[k];
        const enemy_slot_t *e = &g_enemy_pool[idx];
        s16 ex = FP_TO_PX(e->x_fp), ey = FP_TO_PX(e->y_fp);
        s16 d = manhattan16((s16)(ex - pl->px), (s16)(ey - pl->py));
        if (d < best_d) { best_d = d; anchor = idx; ax = ex; ay = ey; }
    }
    if (anchor == 0xFFu && director_get_boss_pos(&bx, &by) != 0u &&
        manhattan16((s16)(bx - pl->px), (s16)(by - pl->py)) <= 185) {
        *out_tx = bx; *out_ty = by;
        return;
    }
    if (anchor != 0xFFu) {
        for (k = 0u; k < g_active_enemies && cnt < 4u; k++) {
            const enemy_slot_t *e = &g_enemy_pool[active_enemy_ids[k]];
            s16 ex = FP_TO_PX(e->x_fp), ey = FP_TO_PX(e->y_fp);
            if (manhattan16((s16)(ex - ax), (s16)(ey - ay)) <= 56) {
                sum_x += (s32)ex; sum_y += (s32)ey; cnt++;
            }
        }
        if (cnt == 2u)      { ax = (s16)(sum_x >> 1); ay = (s16)(sum_y >> 1); }
        else if (cnt == 4u) { ax = (s16)(sum_x >> 2); ay = (s16)(sum_y >> 2); }
        *out_tx = ax; *out_ty = ay;
        return;
    }

    ax = (s16)(pl->px + (s16)pl->facing_dx * 38);
    ay = (s16)(pl->py + (s16)pl->facing_dy * 34);
    if (ax == pl->px && ay == pl->py) ay = (s16)(pl->py + 34);
    if (map_blocks_move_px(ax, ay) != 0u) { ax = pl->px; ay = pl->py; }
    *out_tx = ax; *out_ty = ay;
}

static void launch_armed_c4(const player_t *pl) {
    u8 i;
    s16 tx, ty;
    compute_c4_target(pl, &tx, &ty);
    for (i = 0u; i < MAX_ARMED_BOMBS; i++) {
        if (g_armed[i].active == 0u) {
            armed_bomb_t *b = &g_armed[i];
            b->x_fp = PX_TO_FP(pl->px);
            b->y_fp = PX_TO_FP(pl->py);
            b->vx_fp = (s16)((PX_TO_FP(tx) - b->x_fp) >> 3);
            b->vy_fp = (s16)((PX_TO_FP(ty) - b->y_fp) >> 3);
            b->flight = 8u;
            b->timer = C4_COUNTDOWN_FRAMES;
            b->active = 1u;
            sound_play_sfx(SND_SFX_UI_BLIP);
            squad_set_banner(4u, 45u);
            return;
        }
    }
}

void timed_bombs_spawn_c4_rain(u8 count) {
    static const s8 k_rx[4] = { -48,  48,   0, -32 };
    static const s8 k_ry[4] = { -24, -24,  44,  32 };
    const player_t *pl = player_get();
    u8 n = 0u, i;
    for (i = 0u; i < MAX_ARMED_BOMBS && n < count; i++) {
        if (g_armed[i].active == 0u) {
            armed_bomb_t *b = &g_armed[i];
            s16 tx = (s16)(pl->px + (s16)k_rx[n & 3u]);
            s16 ty = (s16)(pl->py + (s16)k_ry[n & 3u]);
            if (map_blocks_move_px(tx, ty) != 0u) { tx = pl->px; ty = pl->py; }
            b->x_fp = PX_TO_FP(pl->px);
            b->y_fp = PX_TO_FP(pl->py);
            b->vx_fp = (s16)((PX_TO_FP(tx) - b->x_fp) >> 3);
            b->vy_fp = (s16)((PX_TO_FP(ty) - b->y_fp) >> 3);
            b->flight = 8u;
            b->timer = (u8)(C4_COUNTDOWN_FRAMES - (u8)(n << 3));
            b->active = 1u;
            n++;
        }
    }
    squad_set_banner(4u, 65u);
}

static void detonate_c4_charge(s16 bx, s16 by) {
    static const s8 k_tag_ox[5] = { -18, -9, 0, 9, 18 };
    u8 i;
    for (i = 0u; i < MAX_C4_MEGA_BLASTS; i++) {
        if (g_blasts[i].active == 0u) {
            g_blasts[i].wx = bx; g_blasts[i].wy = by;
            g_blasts[i].tick = 0u; g_blasts[i].active = 1u;
            break;
        }
    }
    traps_trigger_impact(1u, 10u);
    sound_play_sfx(SND_SFX_LOG_EXPLODE);

    destructibles_blast_aoe(bx, by, 76, 26u);
    enemies_aoe_blast_gore(bx, by, 128, 0u, PRED_DECLOAK_FRAMES, 0u);
    enemies_aoe_blast_gore(bx, by, C4_BLAST_RADIUS_PX, 44u, PRED_DECLOAK_FRAMES, 1u);
    enemies_repel_radius(bx, by, 104, 18u);
    for (i = 0u; i < 5u; i++) {
        weapons_drop_dog_tag(bx, (s16)(by + ((i & 1u) != 0u ? 8 : -6)), k_tag_ox[i]);
    }
}

void timed_bombs_update(void) {
    const player_t *pl = player_get();
    u8 i, any_pickup = 0u;

    if (squad_get()->alive_count == 0u || heli_extract_is_player_boarded() != 0u) return;

    for (i = 0u; i < MAX_BOMB_PICKUPS; i++) {
        bomb_pickup_t *p = &g_pickups[i];
        s16 dx, dy, dist;
        if (p->active == 0u) continue;
        if (p->ttl == 0u) { p->active = 0u; continue; }
        p->ttl--;
        any_pickup = 1u;
        dx = (s16)(pl->px - p->wx);
        dy = (s16)(pl->py - p->wy);
        dist = manhattan16(dx, dy);
        if (dist <= 22) {
            p->active = 0u;
            launch_armed_c4(pl);
            continue;
        }
        if (dist <= 48) {
            p->wx = (s16)(p->wx + ((dx > 0) ? 2 : ((dx < 0) ? -2 : 0)));
            p->wy = (s16)(p->wy + ((dy > 0) ? 2 : ((dy < 0) ? -2 : 0)));
        }
    }

    if (any_pickup == 0u) {
        if (g_supply_tick > 0u) g_supply_tick--;
        else {
            s16 ox = ((rng_u8() & 1u) != 0u) ? 84 : -84;
            s16 oy = ((rng_u8() & 2u) != 0u) ? 58 : -58;
            s16 sx = (s16)(pl->px + ox), sy = (s16)(pl->py + oy);
            g_supply_tick = 320u;
            if (map_blocks_move_px(sx, sy) == 0u) {
                timed_bombs_try_drop(sx, sy, 255u, (u8)(rng_u8() & 1u));
            }
        }
    }

    for (i = 0u; i < MAX_ARMED_BOMBS; i++) {
        armed_bomb_t *b = &g_armed[i];
        if (b->active == 0u) continue;
        if (b->flight > 0u) {
            b->x_fp += (s32)b->vx_fp;
            b->y_fp += (s32)b->vy_fp;
            b->flight--;
            continue;
        }
        if (b->timer > 0u) {
            b->timer--;
            if (b->timer == 60u || b->timer == 30u) {
                sound_play_sfx(SND_SFX_UI_BLIP);
            } else if (b->timer == 15u || b->timer == 5u) {
                sound_play_sfx(SND_SFX_LASER_LOCK);
            }
            if (b->timer == 0u) {
                b->active = 0u;
                detonate_c4_charge(FP_TO_PX(b->x_fp), FP_TO_PX(b->y_fp));
            }
        }
    }

    for (i = 0u; i < MAX_C4_MEGA_BLASTS; i++) {
        if (g_blasts[i].active != 0u) {
            g_blasts[i].tick++;
            if (g_blasts[i].tick >= 20u) g_blasts[i].active = 0u;
        }
    }
}

void timed_bombs_render(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < MAX_BOMB_PICKUPS; i++) {
        const bomb_pickup_t *p = &g_pickups[i];
        s16 bob;
        u16 spr;
        if (p->active == 0u) continue;
        if (p->ttl < 120u && ((p->ttl & 4u) != 0u)) continue;
        bob = ((p->ttl & 16u) != 0u) ? -2 : 0;
        spr = (p->is_pack != 0u) ? CROM_ID_C4_LOOT_PACK : CROM_ID_C4_LOOT_GREN;
        (void)video_draw_loot(spr, (s16)(p->wx - cam_x - 8), (s16)(p->wy - cam_y - 10 + bob));
    }

    for (i = 0u; i < MAX_ARMED_BOMBS; i++) {
        const armed_bomb_t *b = &g_armed[i];
        s16 wx, wy, arc_y = 0;
        u16 spr;
        if (b->active == 0u) continue;
        wx = FP_TO_PX(b->x_fp);
        wy = FP_TO_PX(b->y_fp);
        if (b->flight > 0u) {
            u8 d = (b->flight > 4u) ? (u8)(b->flight - 4u) : (u8)(4u - b->flight);
            arc_y = (s16)(14 - (s16)(d * d));
        }
        if (b->timer > 90u)      spr = CROM_ID_C4_ARMED_0;
        else if (b->timer > 60u) spr = CROM_ID_C4_ARMED_1;
        else if (b->timer > 30u) spr = CROM_ID_C4_ARMED_2;
        else if (b->timer > 12u) spr = CROM_ID_C4_ARMED_3;
        else                     spr = ((b->timer & 2u) != 0u) ? CROM_ID_C4_ARMED_4 : CROM_ID_C4_ARMED_3;

        (void)video_draw_prop(spr, (s16)(wx - cam_x - 8), (s16)(wy - cam_y - 10 - arc_y), 0u, 0u);
    }
}

void timed_bombs_render_fx(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < MAX_C4_MEGA_BLASTS; i++) {
        const c4_blast_fx_t *fx = &g_blasts[i];
        u8 f;
        if (fx->active == 0u) continue;
        f = (fx->tick >= 15u) ? 3u : ((fx->tick >= 10u) ? 2u : ((fx->tick >= 5u) ? 1u : 0u));
        (void)video_draw_asset((u16)(CROM_ID_C4_EXPL_0 + f),
                               (s16)(fx->wx - cam_x - 32), (s16)(fx->wy - cam_y - 30), 0u);
    }
}
