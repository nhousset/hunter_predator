/*
 * palm_grid.c — Grille O(1) (128x64) de 350+ Palmiers Destructibles, Frondaison Tramée & Souches
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "palm_grid.h"
#include "player.h"
#include "proc_map.h"
#include "hunt_xp.h"
#include "sound.h"
#include "math_rng.h"
#include "video.h"
#include "render_sort.h"
#include "crom_assets.h"

/*
 * Packed byte in g_palm_grid[64][128] (8 KiB total RAM, O(1) lookup via wx>>5, wy>>5):
 *   bits 0..2 : state (0=none, 1=4PV, 2=3PV, 3=2PV, 4=1PV, 5=falling, 6=stump)
 *   bits 3..4 : palm visual variant (0..3)
 *   bit  5    : secret Golden Capsule cache (1 on strictly 2 palms per dungeon!)
 *   bits 6..7 : falling animation frame (0..3)
 */
#define PALM_STATE(b)       ((u8)((b) & 0x07u))
#define PALM_VAR(b)         ((u8)(((b) >> 3) & 0x03u))
#define PALM_HAS_GOLD(b)    ((u8)(((b) >> 5) & 0x01u))
#define PALM_FFRAME(b)      ((u8)(((b) >> 6) & 0x03u))

#define MAX_FALLING_PALMS   16u

typedef struct {
    u8 gx, gy, timer, active;
} palm_fall_anim_t;

static u8               g_palm_grid[PALM_ROWS][PALM_COLS];
static palm_fall_anim_t g_falling[MAX_FALLING_PALMS];
static u16              g_palms_spawned;

static void start_palm_fall(u8 gx, u8 gy, u8 cell) {
    u8 i;
    u8 has_gold = PALM_HAS_GOLD(cell);
    s16 wx = (s16)(((u16)gx << PALM_CELL_SHIFT) + 16u);
    s16 wy = (s16)(((u16)gy << PALM_CELL_SHIFT) + 16u);

    sound_play_sfx(SND_SFX_MUD_SWITCH);
    if (has_gold != 0u) {
        hunt_xp_spawn_golden_capsule(wx, wy);
    }

    for (i = 0u; i < MAX_FALLING_PALMS; i++) {
        if (g_falling[i].active == 0u) {
            g_falling[i].gx = gx;
            g_falling[i].gy = gy;
            g_falling[i].timer = 23u;
            g_falling[i].active = 1u;
            g_palm_grid[gy][gx] = (u8)((cell & 0x18u) | PALM_ST_FALLING);
            return;
        }
    }
    g_palm_grid[gy][gx] = (u8)((cell & 0x18u) | PALM_ST_STUMP);
}

void palm_grid_generate(void) {
    const dungeon_info_t *di = proc_map_get_info();
    u8 gy, gx, i;
    u8 gold_assigned = 0u;
    u8 gold_gx[2] = { 0u, 0u }, gold_gy[2] = { 0u, 0u };

    for (i = 0u; i < MAX_FALLING_PALMS; i++) g_falling[i].active = 0u;
    g_palms_spawned = 0u;

    for (gy = 0u; gy < PALM_ROWS; gy++) {
        for (gx = 0u; gx < PALM_COLS; gx++) {
            s16 wx = (s16)(((u16)gx << PALM_CELL_SHIFT) + 16u);
            s16 wy = (s16)(((u16)gy << PALM_CELL_SHIFT) + 16u);
            u8 attr;

            g_palm_grid[gy][gx] = 0u;
            if (gx < 2u || gx >= (PALM_COLS - 2u) || gy < 2u || gy >= (PALM_ROWS - 2u)) continue;

            attr = map_get_attr_px(wx, wy);
            if (attr != TILE_GROUND) continue;
            if (map_get_attr_px((s16)(wx - 12), wy) != TILE_GROUND ||
                map_get_attr_px((s16)(wx + 12), wy) != TILE_GROUND) {
                continue;
            }

            /* Keep Spawn pad, Bridge deck, Boss center, and Huey LZ landing zone clear */
            if (manhattan16((s16)(wx - di->spawn_x),   (s16)(wy - di->spawn_y))   < 72) continue;
            if (manhattan16((s16)(wx - di->bridge_x),  (s16)(wy - di->bridge_y))  < 96) continue;
            if (manhattan16((s16)(wx - di->boss_x),    (s16)(wy - di->boss_y))    < 84) continue;
            if (manhattan16((s16)(wx - di->heli_lz_x), (s16)(wy - di->heli_lz_y)) < 96) continue;

            /* Deterministic organic grove clustering (~28% density -> 380..440 palms!) */
            if (((gx + gy) & 1u) == 0u && (rng_u8() < 118u)) {
                u8 var = (u8)(rng_u8() & 3u);
                g_palm_grid[gy][gx] = (u8)((var << 3) | PALM_ST_INTACT_4);
                g_palms_spawned++;
                if (gold_assigned == 0u && gx >= 20u && gx <= 56u && gy >= 12u) {
                    gold_gx[0] = gx; gold_gy[0] = gy; gold_assigned = 1u;
                } else if (gold_assigned == 1u && gx >= 76u && gy >= 18u) {
                    gold_gx[1] = gx; gold_gy[1] = gy; gold_assigned = 2u;
                }
            }
        }
    }

    /* Guarantee >= 360 destructible palms across the 4096x2048 jungle */
    for (gy = 3u; gy < (PALM_ROWS - 3u) && g_palms_spawned < 365u; gy = (u8)(gy + 2u)) {
        for (gx = 3u; gx < (PALM_COLS - 3u) && g_palms_spawned < 365u; gx = (u8)(gx + 2u)) {
            s16 wx = (s16)(((u16)gx << PALM_CELL_SHIFT) + 16u);
            s16 wy = (s16)(((u16)gy << PALM_CELL_SHIFT) + 16u);
            if (g_palm_grid[gy][gx] == 0u && map_get_attr_px(wx, wy) == TILE_GROUND &&
                manhattan16((s16)(wx - di->heli_lz_x), (s16)(wy - di->heli_lz_y)) >= 96 &&
                manhattan16((s16)(wx - di->bridge_x),  (s16)(wy - di->bridge_y))  >= 96) {
                g_palm_grid[gy][gx] = (u8)(((gx + gy) & 3u) << 3) | PALM_ST_INTACT_4;
                g_palms_spawned++;
                if (gold_assigned < 2u) {
                    gold_gx[gold_assigned] = gx;
                    gold_gy[gold_assigned] = gy;
                    gold_assigned++;
                }
            }
        }
    }

    /* Mark strictly 2 secret palms with hidden Golden Capsules (bit 5) */
    for (i = 0u; i < gold_assigned; i++) {
        g_palm_grid[gold_gy[i]][gold_gx[i]] |= 0x20u;
    }
}

void palm_grid_update(void) {
    u8 i;
    for (i = 0u; i < MAX_FALLING_PALMS; i++) {
        palm_fall_anim_t *f = &g_falling[i];
        u8 cell;
        if (f->active == 0u) continue;
        cell = g_palm_grid[f->gy][f->gx];
        if (f->timer > 0u) {
            u8 ff;
            f->timer--;
            ff = (f->timer >= 18u) ? 0u : ((f->timer >= 12u) ? 1u : ((f->timer >= 6u) ? 2u : 3u));
            g_palm_grid[f->gy][f->gx] = (u8)((cell & 0x3Fu) | (ff << 6));
        } else {
            g_palm_grid[f->gy][f->gx] = (u8)((cell & 0x18u) | PALM_ST_STUMP);
            f->active = 0u;
        }
    }
}

u8 palm_grid_is_under_intact(s16 px, s16 py) {
    s16 gx0 = (s16)((px - 18) >> PALM_CELL_SHIFT);
    s16 gx1 = (s16)((px + 18) >> PALM_CELL_SHIFT);
    s16 gy0 = (s16)((py - 12) >> PALM_CELL_SHIFT);
    s16 gy1 = (s16)((py + 22) >> PALM_CELL_SHIFT);
    s16 gy, gx;

    for (gy = gy0; gy <= gy1; gy++) {
        if (gy < 0 || gy >= (s16)PALM_ROWS) continue;
        for (gx = gx0; gx <= gx1; gx++) {
            u8 st;
            if (gx < 0 || gx >= (s16)PALM_COLS) continue;
            st = PALM_STATE(g_palm_grid[gy][gx]);
            if (st == PALM_ST_INTACT_4 || st == PALM_ST_INTACT_3) {
                s16 cx = (s16)(((u16)gx << PALM_CELL_SHIFT) + 16u);
                s16 cy = (s16)(((u16)gy << PALM_CELL_SHIFT) + 16u);
                if (iabs16((s16)(px - cx)) <= 18 && py >= (s16)(cy - 22) && py <= (s16)(cy + 14)) {
                    return 1u;
                }
            }
        }
    }
    return 0u;
}

u8 palm_grid_hit_bullet(s16 bx, s16 by, u8 dmg) {
    s16 gx, gy;
    u8 cell, st, hp;
    if (bx < 0 || bx >= WORLD_WIDTH_PX || by < 0 || by >= WORLD_HEIGHT_PX) return 0u;
    gx = (s16)(bx >> PALM_CELL_SHIFT);
    gy = (s16)(by >> PALM_CELL_SHIFT);
    cell = g_palm_grid[gy][gx];
    st = PALM_STATE(cell);
    if (st < PALM_ST_INTACT_4 || st > PALM_ST_RIDDLED_1) return 0u;

    /* Trunk hitbox inside the 32x32 cell */
    if (iabs16((s16)((bx & 31) - 16)) > 9 || (by & 31) < 6) return 0u;

    hp = (u8)(5u - st); /* st=1->4PV, 2->3PV, 3->2PV, 4->1PV */
    if (dmg >= hp) {
        start_palm_fall((u8)gx, (u8)gy, cell);
    } else {
        u8 new_hp = (u8)(hp - dmg);
        u8 new_st = (u8)(5u - new_hp);
        g_palm_grid[gy][gx] = (u8)((cell & 0xF8u) | new_st);
    }
    return 1u;
}

void palm_grid_blast_aoe(s16 cx, s16 cy, s16 radius_m) {
    s16 gx0 = (s16)((cx - radius_m) >> PALM_CELL_SHIFT);
    s16 gx1 = (s16)((cx + radius_m) >> PALM_CELL_SHIFT);
    s16 gy0 = (s16)((cy - radius_m) >> PALM_CELL_SHIFT);
    s16 gy1 = (s16)((cy + radius_m) >> PALM_CELL_SHIFT);
    s16 gy, gx;

    for (gy = gy0; gy <= gy1; gy++) {
        if (gy < 0 || gy >= (s16)PALM_ROWS) continue;
        for (gx = gx0; gx <= gx1; gx++) {
            u8 cell, st;
            if (gx < 0 || gx >= (s16)PALM_COLS) continue;
            cell = g_palm_grid[gy][gx];
            st = PALM_STATE(cell);
            if (st >= PALM_ST_INTACT_4 && st <= PALM_ST_RIDDLED_1) {
                s16 wx = (s16)(((u16)gx << PALM_CELL_SHIFT) + 16u);
                s16 wy = (s16)(((u16)gy << PALM_CELL_SHIFT) + 16u);
                if (manhattan16((s16)(wx - cx), (s16)(wy - cy)) <= radius_m) {
                    start_palm_fall((u8)gx, (u8)gy, cell);
                }
            }
        }
    }
}

u8 palm_grid_aabb_hits_trunk(s16 left, s16 top, s16 right, s16 bottom) {
    s16 gx0 = (s16)((left - 8) >> PALM_CELL_SHIFT);
    s16 gx1 = (s16)((right + 8) >> PALM_CELL_SHIFT);
    s16 gy0 = (s16)((top - 12) >> PALM_CELL_SHIFT);
    s16 gy1 = (s16)((bottom + 4) >> PALM_CELL_SHIFT);
    s16 gy, gx;

    for (gy = gy0; gy <= gy1; gy++) {
        if (gy < 0 || gy >= (s16)PALM_ROWS) continue;
        for (gx = gx0; gx <= gx1; gx++) {
            u8 st;
            if (gx < 0 || gx >= (s16)PALM_COLS) continue;
            st = PALM_STATE(g_palm_grid[gy][gx]);
            if (st >= PALM_ST_INTACT_4 && st <= PALM_ST_RIDDLED_1) {
                /* Boîte compacte 8x6 px à la base du tronc : laisse frôler épaules & frondaison ! */
                s16 wx = (s16)(((u16)gx << PALM_CELL_SHIFT) + 16u);
                s16 wy = (s16)(((u16)gy << PALM_CELL_SHIFT) + 24u);
                if (right >= (s16)(wx - 4) && left <= (s16)(wx + 3) &&
                    bottom >= (s16)(wy - 6) && top <= (s16)(wy - 1)) {
                    return 1u;
                }
            }
        }
    }
    return 0u;
}

void palm_grid_push_circle(s32 *io_fx_fp, s32 *io_fy_fp, s16 rad_px) {
    s16 fx = FP_TO_PX(*io_fx_fp), fy = FP_TO_PX(*io_fy_fp);
    s16 gx0 = (s16)((fx - 12) >> PALM_CELL_SHIFT), gx1 = (s16)((fx + 12) >> PALM_CELL_SHIFT);
    s16 gy0 = (s16)((fy - 14) >> PALM_CELL_SHIFT), gy1 = (s16)((fy + 10) >> PALM_CELL_SHIFT);
    s16 r_sum = (s16)(rad_px + 4), r_q4 = (s16)(r_sum << 4), gy, gx;
    s32 r2 = (s32)r_q4 * (s32)r_q4;

    for (gy = gy0; gy <= gy1; gy++) {
        if (gy < 0 || gy >= (s16)PALM_ROWS) continue;
        for (gx = gx0; gx <= gx1; gx++) {
            u8 st;
            if (gx < 0 || gx >= (s16)PALM_COLS) continue;
            st = PALM_STATE(g_palm_grid[gy][gx]);
            if (st >= PALM_ST_INTACT_4 && st <= PALM_ST_RIDDLED_1) {
                s32 cx_fp = (s32)(((u16)gx << PALM_CELL_SHIFT) + 16u) << 8;
                s32 cy_fp = (s32)(((u16)gy << PALM_CELL_SHIFT) + 21u) << 8;
                s16 dx_q4 = (s16)((*io_fx_fp - cx_fp) >> 4);
                s16 dy_q4 = (s16)((*io_fy_fp - cy_fp) >> 4);
                if (iabs16(dx_q4) < r_q4 && iabs16(dy_q4) < r_q4) {
                    s32 d2 = (s32)dx_q4 * (s32)dx_q4 + (s32)dy_q4 * (s32)dy_q4;
                    if (d2 < r2) {
                        s32 ux, uy;
                        if (dx_q4 == 0 && dy_q4 == 0) dy_q4 = 1;
                        math_unit_vec_fp(dx_q4, dy_q4, &ux, &uy);
                        *io_fx_fp = cx_fp + ux * (s32)r_sum;
                        *io_fy_fp = cy_fp + uy * (s32)r_sum;
                    }
                }
            }
        }
    }
}

void palm_grid_render(s16 cam_x, s16 cam_y, s16 pl_x, s16 pl_y) {
    s16 gx0 = (s16)((cam_x - 32) >> PALM_CELL_SHIFT);
    s16 gx1 = (s16)((cam_x + SCREEN_W + 32) >> PALM_CELL_SHIFT);
    s16 gy0 = (s16)((cam_y - 16) >> PALM_CELL_SHIFT);
    s16 gy1 = (s16)((cam_y + SCREEN_H + 56) >> PALM_CELL_SHIFT);
    s16 gy, gx;
    u8 drawn = 0u;

    if (gx0 < 0) gx0 = 0;
    if (gy0 < 0) gy0 = 0;
    if (gx1 >= (s16)PALM_COLS) gx1 = (s16)(PALM_COLS - 1u);
    if (gy1 >= (s16)PALM_ROWS) gy1 = (s16)(PALM_ROWS - 1u);

    for (gy = gy0; gy <= gy1; gy++) {
        for (gx = gx0; gx <= gx1; gx++) {
            u8 cell = g_palm_grid[gy][gx];
            u8 st = PALM_STATE(cell);
            s16 wx, wy, sx, sy, y_feet;
            u8 var;

            if (st == PALM_ST_NONE) continue;
            if (drawn >= 18u) return;

            wx = (s16)(((u16)gx << PALM_CELL_SHIFT) + 16u);
            wy = (s16)(((u16)gy << PALM_CELL_SHIFT) + 24u);
            sx = (s16)(wx - cam_x);
            sy = (s16)(wy - cam_y);
            y_feet = (s16)(sy + 2);
            var = PALM_VAR(cell);

            if (st == PALM_ST_INTACT_4 || st == PALM_ST_INTACT_3) {
                u8 under = (u8)(iabs16((s16)(pl_x - wx)) <= 20 && pl_y >= (s16)(wy - 30) && pl_y <= (s16)(wy + 3));
                u16 spr = (under != 0u) ? CROM_ID_PALM_DITHER : (u16)(CROM_ID_PALM_INTACT_0 + var);
                render_sort_add(spr, (s16)(sx - 24), (s16)(sy - 56), y_feet, 0u, 0u);
                drawn++;
            } else if (st == PALM_ST_RIDDLED_2 || st == PALM_ST_RIDDLED_1) {
                u16 spr = ((var & 1u) != 0u) ? CROM_ID_PALM_DMG_1 : CROM_ID_PALM_DMG_0;
                render_sort_add(spr, (s16)(sx - 16), (s16)(sy - 56), y_feet, 0u, 0u);
                drawn++;
            } else if (st == PALM_ST_FALLING) {
                u8 ff = PALM_FFRAME(cell);
                u16 spr = (u16)(CROM_ID_PALM_FALL_0 + ff);
                s16 ox = (ff == 0u) ? -24 : -20;
                s16 oy = (ff == 0u) ? -56 : -40;
                render_sort_add(spr, (s16)(sx + ox), (s16)(sy + oy), y_feet, 0u, 0u);
                if (ff <= 1u) render_sort_add(CROM_ID_PALM_SPLINTER, (s16)(sx - 8), (s16)(sy - 20), (s16)(y_feet + 1), 0u, 0u);
                drawn++;
            } else {
                u16 spr = (u16)(CROM_ID_PALM_STUMP_0 + var);
                render_sort_add(spr, (s16)(sx - 16), (s16)(sy - 24), y_feet, 0u, 0u);
                drawn++;
            }
        }
    }
}

u16 palm_grid_get_total_spawned(void) { return g_palms_spawned; }
