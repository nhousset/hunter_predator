/*
 * palm_grid.c — Lisière de Palmiers Délimitant les Murs Virtuels (Zéro Palmier/Souche sur le Chemin Jouable)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "palm_grid.h"
#include "player.h"
#include "proc_map.h"
#include "math_rng.h"
#include "video.h"
#include "render_sort.h"
#include "crom_assets.h"

#define PALM_STATE(b)       ((u8)((b) & 0x07u))
#define PALM_VAR(b)         ((u8)(((b) >> 3) & 0x03u))

static u8  g_palm_grid[PALM_ROWS][PALM_COLS];
static u16 g_palms_spawned;

static u8 is_walkable_floor(s16 wx, s16 wy) {
    u8 a = map_get_attr_px(wx, wy);
    return (u8)(a == TILE_GROUND || a == TILE_MUD || a == TILE_WATER);
}

void palm_grid_generate(void) {
    const dungeon_info_t *di = proc_map_get_info();
    u8 gy, gx;

    g_palms_spawned = 0u;

    for (gy = 0u; gy < PALM_ROWS; gy++) {
        for (gx = 0u; gx < PALM_COLS; gx++) {
            s16 wx = (s16)(((u16)gx << PALM_CELL_SHIFT) + 16u);
            s16 wy = (s16)(((u16)gy << PALM_CELL_SHIFT) + 16u);
            u8 attr, adj_w, adj_e, adj_n, adj_s;

            g_palm_grid[gy][gx] = 0u;
            if (gx < 1u || gx >= (PALM_COLS - 1u) || gy < 1u || gy >= (PALM_ROWS - 1u)) continue;

            /* ZÉRO palmier et ZÉRO souche à l'intérieur du chemin jouable ! */
            attr = map_get_attr_px(wx, wy);
            if (attr != TILE_SOLID) continue;

            /* Garde l'accès au pont obligatoire parfaitement dégagé */
            if (manhattan16((s16)(wx - di->bridge_x), (s16)(wy - di->bridge_y)) < 88) continue;

            /* Place uniquement les palmiers le long de la bordure directe de la zone jouable */
            adj_w = is_walkable_floor((s16)(wx - 24), wy);
            adj_e = is_walkable_floor((s16)(wx + 24), wy);
            adj_n = is_walkable_floor(wx, (s16)(wy - 24));
            adj_s = is_walkable_floor(wx, (s16)(wy + 24));

            if (adj_w == 0u && adj_e == 0u && adj_n == 0u && adj_s == 0u) {
                /* Coin diagonal externe pour fermer visuellement les angles de l'arène */
                if (is_walkable_floor((s16)(wx - 24), (s16)(wy - 24)) == 0u &&
                    is_walkable_floor((s16)(wx + 24), (s16)(wy - 24)) == 0u &&
                    is_walkable_floor((s16)(wx - 24), (s16)(wy + 24)) == 0u &&
                    is_walkable_floor((s16)(wx + 24), (s16)(wy + 24)) == 0u) {
                    continue;
                }
            }

            /* Sur les murs Nord/Sud horizontaux, quinconce régulier pour rester < 95 sprites/scanline */
            if ((adj_n != 0u || adj_s != 0u) && adj_w == 0u && adj_e == 0u) {
                if (((gx + (gy & 1u)) & 1u) != 0u) continue;
            }

            {
                u8 var = (u8)((gx * 3u + gy * 5u + rng_u8()) & 3u);
                g_palm_grid[gy][gx] = (u8)((var << 3) | PALM_ST_INTACT_4);
                g_palms_spawned++;
            }
        }
    }
}

void palm_grid_update(void) {
    /* Palmiers de bordure permanents : aucune chute ni souche sur la zone de combat */
}

u8 palm_grid_is_under_intact(s16 px, s16 py) {
    s16 gx0 = (s16)((px - 28) >> PALM_CELL_SHIFT);
    s16 gx1 = (s16)((px + 28) >> PALM_CELL_SHIFT);
    s16 gy0 = (s16)((py - 28) >> PALM_CELL_SHIFT);
    s16 gy1 = (s16)((py + 28) >> PALM_CELL_SHIFT);
    s16 gy, gx;

    for (gy = gy0; gy <= gy1; gy++) {
        if (gy < 0 || gy >= (s16)PALM_ROWS) continue;
        for (gx = gx0; gx <= gx1; gx++) {
            if (gx < 0 || gx >= (s16)PALM_COLS) continue;
            if (PALM_STATE(g_palm_grid[gy][gx]) != PALM_ST_NONE) {
                s16 cx = (s16)(((u16)gx << PALM_CELL_SHIFT) + 16u);
                s16 cy = (s16)(((u16)gy << PALM_CELL_SHIFT) + 16u);
                if (iabs16((s16)(px - cx)) <= 26 && iabs16((s16)(py - cy)) <= 28) {
                    return 1u;
                }
            }
        }
    }
    return 0u;
}

u8 palm_grid_hit_bullet(s16 bx, s16 by, u8 dmg) {
    (void)bx; (void)by; (void)dmg;
    return 0u;
}

void palm_grid_blast_aoe(s16 cx, s16 cy, s16 radius_m) {
    (void)cx; (void)cy; (void)radius_m;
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
            if (gx < 0 || gx >= (s16)PALM_COLS) continue;
            if (PALM_STATE(g_palm_grid[gy][gx]) != PALM_ST_NONE) {
                s16 wx = (s16)(((u16)gx << PALM_CELL_SHIFT) + 16u);
                s16 wy = (s16)(((u16)gy << PALM_CELL_SHIFT) + 22u);
                if (right >= (s16)(wx - 6) && left <= (s16)(wx + 5) &&
                    bottom >= (s16)(wy - 6) && top <= (s16)(wy + 2)) {
                    return 1u;
                }
            }
        }
    }
    return 0u;
}

void palm_grid_push_circle(s32 *io_fx_fp, s32 *io_fy_fp, s16 rad_px) {
    s16 fx = FP_TO_PX(*io_fx_fp), fy = FP_TO_PX(*io_fy_fp);
    s16 gx0 = (s16)((fx - 16) >> PALM_CELL_SHIFT), gx1 = (s16)((fx + 16) >> PALM_CELL_SHIFT);
    s16 gy0 = (s16)((fy - 16) >> PALM_CELL_SHIFT), gy1 = (s16)((fy + 16) >> PALM_CELL_SHIFT);
    s16 r_sum = (s16)(rad_px + 6), r_q4 = (s16)(r_sum << 4), gy, gx;
    s32 r2 = (s32)r_q4 * (s32)r_q4;

    for (gy = gy0; gy <= gy1; gy++) {
        if (gy < 0 || gy >= (s16)PALM_ROWS) continue;
        for (gx = gx0; gx <= gx1; gx++) {
            if (gx < 0 || gx >= (s16)PALM_COLS) continue;
            if (PALM_STATE(g_palm_grid[gy][gx]) != PALM_ST_NONE) {
                s32 cx_fp = (s32)(((u16)gx << PALM_CELL_SHIFT) + 16u) << 8;
                s32 cy_fp = (s32)(((u16)gy << PALM_CELL_SHIFT) + 20u) << 8;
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
        u8 row_drawn = 0u;
        for (gx = gx0; gx <= gx1; gx++) {
            u8 cell = g_palm_grid[gy][gx];
            s16 wx, wy, sx, sy;
            u8 var, under;
            u16 spr;

            if (PALM_STATE(cell) == PALM_ST_NONE) continue;
            if (row_drawn >= 6u) continue;
            if (drawn >= 16u) return;

            wx = (s16)(((u16)gx << PALM_CELL_SHIFT) + 16u);
            wy = (s16)(((u16)gy << PALM_CELL_SHIFT) + 24u);
            sx = (s16)(wx - cam_x);
            sy = (s16)(wy - cam_y);
            var = PALM_VAR(cell);
            under = (u8)(iabs16((s16)(pl_x - wx)) <= 24 && pl_y >= (s16)(wy - 34) && pl_y <= (s16)(wy + 4));
            spr = (under != 0u) ? CROM_ID_PALM_DITHER : (u16)(CROM_ID_PALM_INTACT_0 + var);
            render_sort_add(spr, (s16)(sx - 24), (s16)(sy - 56), (s16)(sy + 2), 0u, (u8)((gx ^ gy) & 1u));
            row_drawn++;
            drawn++;
        }
    }
}

u16 palm_grid_get_total_spawned(void) { return g_palms_spawned; }
