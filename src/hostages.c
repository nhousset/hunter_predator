/*
 * hostages.c — Otages Alliés POW (3/5/7/9), Cages 8 PV, Salut, Corde, Radar 56x36 & Barricade Pont
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "hostages.h"
#include "proc_map.h"
#include "squad.h"
#include "player.h"
#include "destructibles.h"
#include "math_rng.h"
#include "sound.h"
#include "video.h"
#include "render_sort.h"
#include "crom_assets.h"

static hostage_t g_hostages[MAX_HOSTAGES];
static u16 g_cage_bits[32][3];
static u8  g_required;
static u8  g_rescued;
static u8  g_bridge_open_banner;
static u16 g_blink_tick;

static void mark_cage_cells(s16 wx, s16 wy) {
    s16 c0 = (s16)((wx - 28) >> 6), c1 = (s16)((wx + 28) >> 6);
    s16 r0 = (s16)((wy - 28) >> 6), r1 = (s16)((wy + 28) >> 6), r, c;
    for (r = r0; r <= r1; r++) {
        if ((u16)r >= 32u) continue;
        for (c = c0; c <= c1; c++) {
            if ((u16)c < 48u) g_cage_bits[r][(u16)c >> 4] |= (u16)(1u << ((u16)c & 15u));
        }
    }
}

void hostages_init(u8 hero_idx) {
    static const u8 k_quota[HERO_COUNT] = { 3u, 5u, 7u, 9u, 5u };
    const dungeon_info_t *di = proc_map_get_info();
    u8 i, tries;

    g_required = (hero_idx < HERO_COUNT) ? k_quota[hero_idx] : 5u;
    g_rescued = 0u;
    g_bridge_open_banner = 0u;
    g_blink_tick = 0u;
    for (i = 0u; i < 32u; i++) { g_cage_bits[i][0] = 0u; g_cage_bits[i][1] = 0u; g_cage_bits[i][2] = 0u; }

    for (i = 0u; i < MAX_HOSTAGES; i++) {
        g_hostages[i].state = HOST_STATE_RESCUED;
        g_hostages[i].hp = 0u;
    }

    for (i = 0u; i < g_required; i++) {
        u8 gl = (u8)((i + 1u) & 3u);
        s16 hx = (s16)(di->arena_cx[gl] + ((i & 1u) != 0u ? 148 : -148));
        s16 hy = (s16)(di->arena_cy[gl] + ((i & 2u) != 0u ? 112 : -112));
        for (tries = 0u; tries < 40u; tries++) {
            s16 ox = (s16)((s16)(rng_u16() & 511u) - 256);
            s16 oy = (s16)((s16)(rng_u16() & 383u) - 192);
            s16 cx = (s16)(di->arena_cx[gl] + ox);
            s16 cy = (s16)(di->arena_cy[gl] + oy);
            if (manhattan16((s16)(cx - di->spawn_x), (s16)(cy - di->spawn_y)) > 160 &&
                cx < (s16)(di->bridge_x - 128) &&
                map_aabb_hits_solid((s16)(cx - 32), (s16)(cy - 32), (s16)(cx + 32), (s16)(cy + 32)) == 0u) {
                hx = cx; hy = cy;
                break;
            }
        }
        g_hostages[i].wx = hx;
        g_hostages[i].wy = hy;
        g_hostages[i].hp = HOSTAGE_CAGE_HP;
        g_hostages[i].state = HOST_STATE_CAGED;
        g_hostages[i].timer = 0u;
        mark_cage_cells(hx, hy);
    }
}

void hostages_update(void) {
    u8 i;
    g_blink_tick++;
    if (g_bridge_open_banner > 0u) g_bridge_open_banner--;

    for (i = 0u; i < g_required; i++) {
        hostage_t *h = &g_hostages[i];
        if (h->state == HOST_STATE_SALUTE) {
            h->timer++;
            if (h->timer >= 36u) {
                h->state = HOST_STATE_CLIMB;
                h->timer = 0u;
            }
        } else if (h->state == HOST_STATE_CLIMB) {
            h->timer++;
            h->wy = (s16)(h->wy - 2);
            if (h->timer >= 48u) {
                h->state = HOST_STATE_RESCUED;
            }
        }
    }
}

u8 hostages_damage_at(s16 wx, s16 wy, u8 dmg) {
    u16 bc = (u16)wx >> 6, br = (u16)wy >> 6;
    u8 i;
    if (g_rescued >= g_required || br >= 32u || bc >= 48u ||
        (g_cage_bits[br][bc >> 4] & (u16)(1u << (bc & 15u))) == 0u) return 0u;
    for (i = 0u; i < g_required; i++) {
        hostage_t *h = &g_hostages[i];
        s16 dx, dy;
        if (h->state != HOST_STATE_CAGED) continue;
        dx = (s16)(wx - h->wx); if (dx < 0) dx = (s16)-dx;
        dy = (s16)(wy - h->wy); if (dy < 0) dy = (s16)-dy;
        if (dx <= 26 && dy <= 26) {
            if (h->hp > dmg) {
                h->hp = (u8)(h->hp - dmg);
            } else {
                const dungeon_info_t *di = proc_map_get_info();
                h->hp = 0u;
                h->state = HOST_STATE_SALUTE;
                h->timer = 0u;
                g_rescued++;
                destructibles_spawn_explosion(h->wx, h->wy);
                squad_heal_all_living(2u);
                player_add_dog_tags_bulk(10u);
                player_add_score(500u);
                sound_play_sfx(SND_SFX_MUD_SWITCH);
                if (g_rescued >= g_required) {
                    g_bridge_open_banner = 150u;
                    destructibles_spawn_explosion((s16)(di->bridge_x - 36), di->bridge_y);
                    sound_play_sfx(SND_SFX_LOG_EXPLODE);
                }
            }
            return 1u;
        }
    }
    return 0u;
}

u8 hostages_aabb_hits_cages(s16 left, s16 top, s16 right, s16 bottom) {
    u8 i;
    if (g_rescued >= g_required) return 0u;
    for (i = 0u; i < g_required; i++) {
        const hostage_t *h = &g_hostages[i];
        if (h->state != HOST_STATE_CAGED) continue;
        if (right >= (s16)(h->wx - 11) && left <= (s16)(h->wx + 10) &&
            bottom >= (s16)(h->wy - 12) && top <= (s16)(h->wy - 2)) {
            return 1u;
        }
    }
    return 0u;
}

void hostages_push_circle(s32 *io_fx_fp, s32 *io_fy_fp, s16 rad_px) {
    u16 bc = (u16)FP_TO_PX(*io_fx_fp) >> 6, br = (u16)FP_TO_PX(*io_fy_fp) >> 6;
    s16 r_sum, r_q4;
    s32 r2;
    u8 i;
    if (g_rescued >= g_required || br >= 32u || bc >= 48u ||
        (g_cage_bits[br][bc >> 4] & (u16)(1u << (bc & 15u))) == 0u) return;
    r_sum = (s16)(rad_px + 7);
    r_q4 = (s16)(r_sum << 4);
    r2 = muls16(r_q4, r_q4);
    for (i = 0u; i < g_required; i++) {
        const hostage_t *h = &g_hostages[i];
        s32 cx_fp, cy_fp;
        s16 dx_q4, dy_q4;
        if (h->state != HOST_STATE_CAGED) continue;
        cx_fp = (s32)h->wx << 8;
        cy_fp = (s32)(h->wy - 7) << 8;
        dx_q4 = (s16)((*io_fx_fp - cx_fp) >> 4);
        dy_q4 = (s16)((*io_fy_fp - cy_fp) >> 4);
        if (iabs16(dx_q4) < r_q4 && iabs16(dy_q4) < r_q4 &&
            (muls16(dx_q4, dx_q4) + muls16(dy_q4, dy_q4)) < r2) {
            s32 ux, uy;
            if (dx_q4 == 0 && dy_q4 == 0) dy_q4 = 1;
            math_unit_vec_fp(dx_q4, dy_q4, &ux, &uy);
            *io_fx_fp = cx_fp + muls16((s16)ux, r_sum);
            *io_fy_fp = cy_fp + muls16((s16)uy, r_sum);
        }
    }
}

void hostages_render(s16 cam_x, s16 cam_y) {
    const dungeon_info_t *di = proc_map_get_info();
    u8 i;
    s16 bsx = (s16)(di->bridge_x - cam_x - 56);
    s16 bsy = (s16)(di->bridge_y - cam_y - 32);

    (void)video_draw_prop((g_rescued < g_required) ? CROM_ID_BARRICADE_LOCKED : CROM_ID_BARRICADE_OPEN, bsx, bsy, 0u, 0u);

    for (i = 0u; i < g_required; i++) {
        const hostage_t *h = &g_hostages[i];
        s16 sx = (s16)(h->wx - cam_x);
        s16 sy = (s16)(h->wy - cam_y);
        if (h->state == HOST_STATE_RESCUED) continue;
        if (sx < -32 || sx > (SCREEN_W + 32) || sy < -48 || sy > (SCREEN_H + 32)) continue;

        if (h->state == HOST_STATE_CAGED) {
            u16 tied = ((g_blink_tick & 16u) != 0u) ? CROM_ID_HOSTAGE_TIED_1 : CROM_ID_HOSTAGE_TIED_0;
            u16 sos  = ((g_blink_tick & 8u) != 0u)  ? CROM_ID_SOS_BEACON_1   : CROM_ID_SOS_BEACON_0;
            s16 bob  = ((g_blink_tick & 16u) != 0u) ? -2 : 0;
            (void)video_draw_prop(tied, (s16)(sx - 16), (s16)(sy - 30), 0u, 0u);
            (void)video_draw_prop(CROM_ID_CAGE_INTACT, (s16)(sx - 16), (s16)(sy - 30), 0u, 0u);
            (void)video_draw_prop(sos, (s16)(sx - 8), (s16)(sy - 45 + bob), 0u, 0u);
        } else if (h->state == HOST_STATE_SALUTE) {
            u8 sf = (u8)(h->timer >> 3);
            if (sf > 2u) sf = 2u;
            (void)video_draw_prop(CROM_ID_CAGE_BROKEN, (s16)(sx - 16), (s16)(sy - 30), 0u, 0u);
            (void)video_draw_prop((u16)(CROM_ID_HOSTAGE_SALUTE_0 + sf), (s16)(sx - 16), (s16)(sy - 30), 0u, 0u);
        } else if (h->state == HOST_STATE_CLIMB) {
            u16 cl = ((h->timer & 8u) != 0u) ? CROM_ID_HOSTAGE_CLIMB_1 : CROM_ID_HOSTAGE_CLIMB_0;
            (void)video_draw_prop(cl, (s16)(sx - 16), (s16)(sy - 30), 0u, 0u);
        }
    }
}

u8 hostages_is_bridge_locked(void) { return (u8)(g_rescued < g_required); }
u8 hostages_get_rescued(void) { return g_rescued; }
u8 hostages_get_required(void) { return g_required; }
u8 hostages_get_open_banner_timer(void) { return g_bridge_open_banner; }

u8 hostages_get_caged_pos(u8 idx, s16 *out_x, s16 *out_y) {
    if (idx >= g_required || g_hostages[idx].state != HOST_STATE_CAGED) return 0u;
    *out_x = g_hostages[idx].wx;
    *out_y = g_hostages[idx].wy;
    return 1u;
}

u8 hostages_find_nearest(s16 px, s16 py, s16 *out_x, s16 *out_y) {
    u8 i, found = 0u;
    s16 best_d = 30000;
    for (i = 0u; i < g_required; i++) {
        s16 d;
        if (g_hostages[i].state != HOST_STATE_CAGED) continue;
        d = manhattan16((s16)(g_hostages[i].wx - px), (s16)(g_hostages[i].wy - py));
        if (d < best_d) {
            best_d = d;
            *out_x = g_hostages[i].wx;
            *out_y = g_hostages[i].wy;
            found = 1u;
        }
    }
    return found;
}

void hostages_render_radar(s16 rx, s16 ry) {
    const player_t *pl = player_get();
    const dungeon_info_t *di = proc_map_get_info();
    u8 i;
    (void)video_draw_hud_asset(CROM_ID_RADAR_FRAME, rx, ry, 0u, 0u);

    (void)video_draw_hud_asset(
        (g_rescued < g_required) ? CROM_ID_RADAR_PIP_BR_RED : CROM_ID_RADAR_PIP_BR_GRN,
        (s16)(rx + 4 + (di->bridge_x >> 6)),
        (s16)(ry + 7 + (s16)(muls16(di->bridge_y, 30) >> 11)), 0u, 0u);

    if (g_rescued >= g_required) {
        (void)video_draw_hud_asset(CROM_ID_RADAR_PIP_BOSS,
            (s16)(rx + 4 + (di->boss_x >> 6)),
            (s16)(ry + 7 + (s16)(muls16(di->boss_y, 30) >> 11)), 0u, 0u);
        (void)video_draw_hud_asset(CROM_ID_RADAR_PIP_LZ,
            (s16)(rx + 4 + (di->heli_lz_x >> 6)),
            (s16)(ry + 7 + (s16)(muls16(di->heli_lz_y, 30) >> 11)), 0u, 0u);
    }

    /* Ping joueur dessiné AVANT les pings otages clignotants pour zéro décalage de slot HUD */
    (void)video_draw_hud_asset(CROM_ID_RADAR_PING_0,
        (s16)(rx + 5 + (pl->px >> 6)),
        (s16)(ry + 7 + (s16)(muls16(pl->py, 30) >> 11)), 0u, 0u);

    if ((g_blink_tick & 16u) < 13u) {
        for (i = 0u; i < g_required; i++) {
            if (g_hostages[i].state == HOST_STATE_CAGED) {
                s16 hx = (s16)(rx + 5 + (g_hostages[i].wx >> 6));
                s16 hy = (s16)(ry + 7 + (s16)(muls16(g_hostages[i].wy, 30) >> 11));
                (void)video_draw_hud_asset(CROM_ID_RADAR_PING_1, hx, hy, 0u, 0u);
            }
        }
    }
}
