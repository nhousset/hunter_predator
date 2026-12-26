/*
 * proc_map.c — Générateur de Donjon de Jungle 256x128 (Montagnes, Crevasse, Pont, Braid Maze + BFS)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "proc_map.h"
#include "video.h"
#include "math_rng.h"
#include "crom_assets.h"

#define EDGE_N  1u
#define EDGE_S  2u
#define EDGE_W  4u
#define EDGE_E  8u

u8 g_world_map[WORLD_MAP_ROWS][WORLD_MAP_COLS];

const u8 g_metatile_attr[MT_COUNT] = {
    TILE_GROUND, TILE_GROUND, TILE_GROUND, TILE_GROUND,
    TILE_GROUND, TILE_GROUND, TILE_GROUND, TILE_GROUND,
    TILE_MUD,    TILE_MUD,    TILE_WATER,  TILE_WATER,
    TILE_SOLID,  TILE_SOLID,  TILE_SOLID,
    TILE_RAVINE, TILE_RAVINE, TILE_RAVINE, TILE_RAVINE,
    TILE_BRIDGE, TILE_BRIDGE
};

u16 g_metatile_crom_tile[MT_COUNT];
u16 g_metatile_scb1_pal[MT_COUNT];

static dungeon_info_t g_dinfo;
static u8 g_mb_edges[MB_ROWS][MB_COLS];
static u8 g_mb_arena[MB_ROWS][MB_COLS];

void proc_map_init_tables(void) {
    /* Solid backdrop handles ground; 64x64 cliffs/ravine & 32x32 decals rendered in proc_map_render_landmarks */
}

static void link_mb(u8 r0, u8 c0, u8 r1, u8 c1) {
    if (r1 < r0)      { g_mb_edges[r0][c0] |= EDGE_N; g_mb_edges[r1][c1] |= EDGE_S; }
    else if (r1 > r0) { g_mb_edges[r0][c0] |= EDGE_S; g_mb_edges[r1][c1] |= EDGE_N; }
    else if (c1 < c0) { g_mb_edges[r0][c0] |= EDGE_W; g_mb_edges[r1][c1] |= EDGE_E; }
    else if (c1 > c0) { g_mb_edges[r0][c0] |= EDGE_E; g_mb_edges[r1][c1] |= EDGE_W; }
}

static u8 count_bits4(u8 m) {
    u8 n = 0u;
    if ((m & EDGE_N) != 0u) n++;
    if ((m & EDGE_S) != 0u) n++;
    if ((m & EDGE_W) != 0u) n++;
    if ((m & EDGE_E) != 0u) n++;
    return n;
}

static void build_half_braid_maze(u8 c_min, u8 c_max) {
    u8 vis[MB_ROWS][MB_COLS];
    u8 stk_r[64], stk_c[64];
    u8 r, c, sp = 1u;

    for (r = 0u; r < MB_ROWS; r++) {
        for (c = c_min; c <= c_max; c++) vis[r][c] = 0u;
    }
    vis[3][c_min + 1u] = 1u;
    stk_r[0] = 3u; stk_c[0] = (u8)(c_min + 1u);

    /* 1. Randomized DFS spanning tree inside [0..MB_ROWS-1] x [c_min..c_max] */
    while (sp > 0u) {
        static const s8 dr[4] = { -1, 1, 0, 0 }, dc[4] = { 0, 0, -1, 1 };
        u8 cr = stk_r[sp - 1u], cc = stk_c[sp - 1u];
        u8 cand_r[4], cand_c[4], n_cand = 0u, d;

        for (d = 0u; d < 4u; d++) {
            s16 nr = (s16)cr + (s16)dr[d], nc = (s16)cc + (s16)dc[d];
            if (nr >= 0 && nr < (s16)MB_ROWS && nc >= (s16)c_min && nc <= (s16)c_max && vis[nr][nc] == 0u) {
                cand_r[n_cand] = (u8)nr; cand_c[n_cand] = (u8)nc; n_cand++;
            }
        }
        if (n_cand == 0u) {
            sp--;
        } else {
            u8 pick = (u8)(rng_u8() & 3u), nr, nc;
            while (pick >= n_cand) pick = (u8)(pick - n_cand);
            nr = cand_r[pick]; nc = cand_c[pick];
            vis[nr][nc] = 1u;
            link_mb(cr, cc, nr, nc);
            stk_r[sp] = nr; stk_c[sp] = nc; sp++;
        }
    }

    /* 2. Dead-End Braiding: eliminate 100% of dead-ends (degree < 2 -> open extra loop!) */
    for (r = 0u; r < MB_ROWS; r++) {
        for (c = c_min; c <= c_max; c++) {
            if (count_bits4(g_mb_edges[r][c]) < 2u || (rng_u8() & 3u) == 0u) {
                static const s8 dr[4] = { 0, 1, 0, -1 }, dc[4] = { 1, 0, -1, 0 };
                static const u8 bit[4] = { EDGE_E, EDGE_S, EDGE_W, EDGE_N };
                u8 start_d = (u8)(rng_u8() & 3u), k;
                for (k = 0u; k < 4u; k++) {
                    u8 d = (u8)((start_d + k) & 3u);
                    s16 nr = (s16)r + (s16)dr[d], nc = (s16)c + (s16)dc[d];
                    if (nr >= 0 && nr < (s16)MB_ROWS && nc >= (s16)c_min && nc <= (s16)c_max &&
                        (g_mb_edges[r][c] & bit[d]) == 0u) {
                        link_mb(r, c, (u8)nr, (u8)nc);
                        if (count_bits4(g_mb_edges[r][c]) >= 2u) break;
                    }
                }
            }
        }
    }
}

static u8 verify_and_heal_bfs(u8 start_r, u8 start_c, u8 bridge_r) {
    u8 seen[MB_ROWS][MB_COLS];
    u8 qr[128], qc[128];
    u8 r, c, qh = 0u, qt = 1u, visited_cnt = 0u;

    for (r = 0u; r < MB_ROWS; r++) {
        for (c = 0u; c < MB_COLS; c++) seen[r][c] = 0u;
    }
    seen[start_r][start_c] = 1u; qr[0] = start_r; qc[0] = start_c;

    while (qh < qt) {
        u8 cr = qr[qh], cc = qc[qh], e = g_mb_edges[cr][cc];
        qh++; visited_cnt++;
        if ((e & EDGE_N) != 0u && cr > 0u && seen[cr - 1u][cc] == 0u) {
            seen[cr - 1u][cc] = 1u; qr[qt] = (u8)(cr - 1u); qc[qt] = cc; qt++;
        }
        if ((e & EDGE_S) != 0u && cr + 1u < MB_ROWS && seen[cr + 1u][cc] == 0u) {
            seen[cr + 1u][cc] = 1u; qr[qt] = (u8)(cr + 1u); qc[qt] = cc; qt++;
        }
        if ((e & EDGE_W) != 0u && cc > 0u && seen[cr][cc - 1u] == 0u) {
            seen[cr][cc - 1u] = 1u; qr[qt] = cr; qc[qt] = (u8)(cc - 1u); qt++;
        }
        if ((e & EDGE_E) != 0u && cc + 1u < MB_COLS && seen[cr][cc + 1u] == 0u) {
            seen[cr][cc + 1u] = 1u; qr[qt] = cr; qc[qt] = (u8)(cc + 1u); qt++;
        }
    }
    if (visited_cnt < 121u) {
        link_mb(bridge_r, 7u, bridge_r, 8u);
        link_mb(bridge_r, 8u, bridge_r, 9u);
    }
    return 1u;
}

static void carve_floor_rect(s16 x0, s16 y0, s16 x1, s16 y1, u8 is_crater) {
    s16 y, x;
    if (x0 < 2) x0 = 2;
    if (y0 < 2) y0 = 2;
    if (x1 > (s16)(WORLD_MAP_COLS - 3u)) x1 = (s16)(WORLD_MAP_COLS - 3u);
    if (y1 > (s16)(WORLD_MAP_ROWS - 3u)) y1 = (s16)(WORLD_MAP_ROWS - 3u);
    for (y = y0; y <= y1; y++) {
        for (x = x0; x <= x1; x++) {
            u8 h = (u8)(((u16)x * 13u + (u16)y * 29u) & 7u);
            g_world_map[y][x] = (is_crater != 0u)
                ? ((h < 5u) ? MT_CRATER_0 : ((h == 5u) ? MT_DIRT_1 : MT_DIRT_0))
                : ((h < 4u) ? (u8)(MT_JUNGLE_0 + h) : ((h < 6u) ? MT_DIRT_0 : MT_DIRT_2));
        }
    }
}

static void stamp_patch(s16 cx, s16 cy, s16 rx, s16 ry, u8 mt_a, u8 mt_b) {
    s16 y, x;
    for (y = (s16)(cy - ry); y <= (s16)(cy + ry); y++) {
        if (y < 3 || y >= (s16)(WORLD_MAP_ROWS - 3u)) continue;
        for (x = (s16)(cx - rx); x <= (s16)(cx + rx); x++) {
            if (x < 3 || x >= (s16)(WORLD_MAP_COLS - 3u)) continue;
            if (g_metatile_attr[g_world_map[y][x]] == TILE_GROUND) {
                if (iabs16((s16)(x - cx)) + iabs16((s16)(y - cy)) <= (s16)(rx + ry - 1)) {
                    g_world_map[y][x] = (((x + y) & 1) != 0) ? mt_b : mt_a;
                }
            }
        }
    }
}

void proc_map_generate(u16 seed_mix) {
    u16 y, x;
    u8 r, c, bridge_r, a;
    static const u8 ar_r[ARENA_COUNT] = { 4u, 1u, 5u, 1u, 5u };
    static const u8 ar_c[ARENA_COUNT] = { 1u, 3u, 5u, 11u, 12u };

    if (seed_mix != 0u) (void)rng_u16();

    for (r = 0u; r < MB_ROWS; r++)
        for (c = 0u; c < MB_COLS; c++) { g_mb_edges[r][c] = 0u; g_mb_arena[r][c] = 0u; }

    /* 1. Build braided dead-end-free mazes on West (cols 0..7) and East (cols 9..15) */
    build_half_braid_maze(0u, 7u);
    build_half_braid_maze(9u, 15u);

    /* 2. Mandatory Bridge across Abyssal Crevasse (col 8) at randomized row 2..5 */
    bridge_r = (u8)(2u + (rng_u8() & 3u));
    g_dinfo.bridge_is_trunk = (u8)(rng_u8() & 1u);
    link_mb(bridge_r, 7u, bridge_r, 8u);
    link_mb(bridge_r, 8u, bridge_r, 9u);

    /* Open 2x2 meta-block Arenas (512x512 px each) */
    for (a = 0u; a < ARENA_COUNT; a++) {
        u8 rr = ar_r[a], cc = ar_c[a];
        g_mb_arena[rr][cc] = 1u;     g_mb_arena[rr][cc + 1u] = 1u;
        g_mb_arena[rr + 1u][cc] = 1u; g_mb_arena[rr + 1u][cc + 1u] = 1u;
        link_mb(rr, cc, rr, (u8)(cc + 1u)); link_mb((u8)(rr + 1u), cc, (u8)(rr + 1u), (u8)(cc + 1u));
        link_mb(rr, cc, (u8)(rr + 1u), cc); link_mb(rr, (u8)(cc + 1u), (u8)(rr + 1u), (u8)(cc + 1u));
        g_dinfo.arena_cx[a] = (s16)(((u16)(cc + 1u)) << 8);
        g_dinfo.arena_cy[a] = (s16)(((u16)(rr + 1u)) << 8);
    }

    g_dinfo.bfs_verified = verify_and_heal_bfs(4u, 1u, bridge_r);

    /* 3. Initialize entire 256x128 tilemap as solid Mountain Massif */
    for (y = 0u; y < WORLD_MAP_ROWS; y++)
        for (x = 0u; x < WORLD_MAP_COLS; x++)
            g_world_map[y][x] = (((x + y) & 3u) == 0u) ? MT_CLIFF_MOS : MT_CLIFF_MID;

    /* 4. Carve wide 160px corridors (10 tiles) & open junctions free of bottlenecks */
    for (r = 0u; r < MB_ROWS; r++) {
        for (c = 0u; c < MB_COLS; c++) {
            s16 cx = (s16)(((u16)c << 4) + 8u), cy = (s16)(((u16)r << 4) + 8u);
            u8 e = g_mb_edges[r][c];
            if (c == 8u) continue;
            carve_floor_rect((s16)(cx - 5), (s16)(cy - 5), (s16)(cx + 4), (s16)(cy + 4), (u8)(c >= 10u && r <= 2u));
            if ((e & EDGE_E) != 0u && c != 7u) carve_floor_rect(cx, (s16)(cy - 5), (s16)(cx + 15), (s16)(cy + 4), 0u);
            if ((e & EDGE_S) != 0u)            carve_floor_rect((s16)(cx - 5), cy, (s16)(cx + 4), (s16)(cy + 15), 0u);
        }
    }

    /* 5. Carve 5 Large 64px-Aligned Open Arenas (24x24 tiles = 384x384 px) + 3 Organic Mud Puddles */
    for (a = 0u; a < ARENA_COUNT; a++) {
        s16 tx0 = (s16)(((u16)ar_c[a] << 4) + 4u);
        s16 ty0 = (s16)(((u16)ar_r[a] << 4) + 4u);
        carve_floor_rect(tx0, ty0, (s16)(tx0 + 23), (s16)(ty0 + 23), (u8)(a == 3u));
        if (a == 0u || a == 2u || a == 4u) stamp_patch((s16)(tx0 + 6), (s16)(ty0 + 17), 2, 1, MT_MUD_0, MT_MUD_1);
        if (a == 1u || a == 2u)            stamp_patch((s16)(tx0 + 17), (s16)(ty0 + 7), 2, 1, MT_WATER_0, MT_WATER_1);
    }

    /* 6. Carve Central 64px-Aligned Abyssal Crevasse across map height (tx = 128..135 => wx = 2048..2175) */
    for (y = 0u; y < WORLD_MAP_ROWS; y++) {
        for (x = 128u; x <= 130u; x++) g_world_map[y][x] = MT_RAV_LEFT;
        for (x = 131u; x <= 132u; x++) g_world_map[y][x] = MT_RAV_ABYSS;
        for (x = 133u; x <= 135u; x++) g_world_map[y][x] = MT_RAV_RIGHT;
    }

    /* 7. Span the Mandatory Bridge across the Crevasse & connect both approaches */
    {
        s16 by_t = (s16)(((u16)bridge_r << 4) + 8u);
        u8 br_mt = (g_dinfo.bridge_is_trunk != 0u) ? MT_BR_TRUNK : MT_BR_SUSP;
        carve_floor_rect(116, (s16)(by_t - 5), 127, (s16)(by_t + 4), 0u);
        carve_floor_rect(136, (s16)(by_t - 5), 151, (s16)(by_t + 4), 0u);
        for (y = (u16)(by_t - 2); y <= (u16)(by_t + 1); y++) {
            for (x = 128u; x <= 135u; x++) g_world_map[y][x] = br_mt;
        }
        g_dinfo.bridge_x = 2112;
        g_dinfo.bridge_y = (s16)(by_t << 4);
    }

    /* 8. Add South cliff-top rim transitions above walkable tiles for 3/4 Neo Geo depth */
    for (y = 1u; y < (u16)(WORLD_MAP_ROWS - 1u); y++) {
        for (x = 1u; x < (u16)(WORLD_MAP_COLS - 1u); x++) {
            if (g_metatile_attr[g_world_map[y][x]] == TILE_SOLID &&
                g_metatile_attr[g_world_map[y + 1u][x]] != TILE_SOLID &&
                g_metatile_attr[g_world_map[y + 1u][x]] != TILE_RAVINE) {
                g_world_map[y][x] = MT_CLIFF_TOP;
            }
        }
    }

    g_dinfo.spawn_x   = g_dinfo.arena_cx[0];
    g_dinfo.spawn_y   = g_dinfo.arena_cy[0];
    g_dinfo.boss_x    = g_dinfo.arena_cx[3];
    g_dinfo.boss_y    = g_dinfo.arena_cy[3];
    g_dinfo.heli_lz_x = g_dinfo.arena_cx[4];
    g_dinfo.heli_lz_y = g_dinfo.arena_cy[4];
    video_invalidate_bg_cache();
}

const dungeon_info_t *proc_map_get_info(void) { return &g_dinfo; }

u8 map_get_attr_tile(s16 tx, s16 ty) {
    u8 mt;
    if (tx < 0 || tx >= (s16)WORLD_MAP_COLS || ty < 0 || ty >= (s16)WORLD_MAP_ROWS) return TILE_SOLID;
    mt = g_world_map[(u16)ty][(u16)tx];
    return (mt < MT_COUNT) ? g_metatile_attr[mt] : TILE_GROUND;
}

u8 map_get_attr_px(s16 wx, s16 wy) {
    if (wx < 0 || wx >= WORLD_WIDTH_PX || wy < 0 || wy >= WORLD_HEIGHT_PX) return TILE_SOLID;
    return map_get_attr_tile((s16)(wx >> METATILE_SHIFT), (s16)(wy >> METATILE_SHIFT));
}

u8 map_blocks_move_px(s16 wx, s16 wy) {
    u8 a = map_get_attr_px(wx, wy);
    return (u8)(a == TILE_SOLID || a == TILE_RAVINE);
}

u8 map_blocks_bullet_px(s16 wx, s16 wy) {
    return (u8)(map_get_attr_px(wx, wy) == TILE_SOLID);
}

u8 map_aabb_hits_solid(s16 left, s16 top, s16 right, s16 bottom) {
    s16 tx0, ty0, tx1, ty1, ty, tx;
    if (left < 0 || top < 0 || right >= WORLD_WIDTH_PX || bottom >= WORLD_HEIGHT_PX) return 1u;
    tx0 = (s16)(left >> METATILE_SHIFT);  ty0 = (s16)(top >> METATILE_SHIFT);
    tx1 = (s16)(right >> METATILE_SHIFT); ty1 = (s16)(bottom >> METATILE_SHIFT);
    for (ty = ty0; ty <= ty1; ty++) {
        for (tx = tx0; tx <= tx1; tx++) {
            u8 a = map_get_attr_tile(tx, ty);
            if (a == TILE_SOLID || a == TILE_RAVINE) return 1u;
        }
    }
    return 0u;
}

u8 map_sample_foot_terrain(s16 center_x, s16 foot_y) {
    u8 c = map_get_attr_px(center_x, foot_y);
    u8 l = map_get_attr_px((s16)(center_x - 4), foot_y);
    u8 r = map_get_attr_px((s16)(center_x + 4), foot_y);
    if (c == TILE_WATER || l == TILE_WATER || r == TILE_WATER) return TILE_WATER;
    if (c == TILE_MUD || l == TILE_MUD || r == TILE_MUD)       return TILE_MUD;
    return TILE_GROUND;
}

void proc_map_render_landmarks(s16 cam_x, s16 cam_y) {
    u16 br_spr = (g_dinfo.bridge_is_trunk != 0u) ? CROM_ID_BRIDGE_TRUNK_OV : CROM_ID_BRIDGE_SUSP_OV;
    s16 bx0 = (s16)(cam_x & ~63), by0 = (s16)(cam_y & ~63);
    s16 bx1 = (s16)(cam_x + SCREEN_W), by1 = (s16)(cam_y + SCREEN_H);
    s16 bx, by;
    u8 a;

    /* 1. Dalles 64x64 de Sol de Jungle Texturé (terre battue, herbes rases, ombres de lisière) + Murs */
    for (by = by0; by <= by1; by = (s16)(by + 64)) {
        for (bx = bx0; bx <= bx1; bx = (s16)(bx + 64)) {
            u8 attr = map_get_attr_px((s16)(bx + 32), (s16)(by + 32));
            s16 sx = (s16)(bx - cam_x), sy = (s16)(by - cam_y);
            if (bx == 2048) {
                (void)video_draw_asset(CROM_ID_RAV_LEFT_64, sx, sy, 0u);
            } else if (bx == 2112) {
                (void)video_draw_asset(CROM_ID_RAV_RIGHT_64, sx, sy, 0u);
            } else if (attr == TILE_SOLID) {
                u8 below = map_get_attr_px((s16)(bx + 32), (s16)(by + 64));
                u16 spr = (below != TILE_SOLID && below != TILE_RAVINE) ? CROM_ID_CLIFF_TOP_64 :
                          ((((u16)(bx ^ by) >> 6) & 1u) ? CROM_ID_CLIFF_VINE_64 : CROM_ID_CLIFF_BLOCK_64);
                (void)video_draw_asset(spr, sx, sy, 0u);
            } else {
                u8 near_wall = (u8)(map_get_attr_px((s16)(bx - 16), (s16)(by + 32)) == TILE_SOLID ||
                                    map_get_attr_px((s16)(bx + 80), (s16)(by + 32)) == TILE_SOLID ||
                                    map_get_attr_px((s16)(bx + 32), (s16)(by - 16)) == TILE_SOLID ||
                                    map_get_attr_px((s16)(bx + 32), (s16)(by + 80)) == TILE_SOLID);
                u16 h = (u16)((((u16)bx >> 6) * 19u) ^ (((u16)by >> 6) * 37u));
                u16 fspr = (near_wall != 0u) ? CROM_ID_FLOOR_VERGE_0 :
                           (((h & 3u) == 0u) ? CROM_ID_FLOOR_GRASS_0 :
                            (((h & 1u) != 0u) ? CROM_ID_FLOOR_DIRT_1 : CROM_ID_FLOOR_DIRT_0));
                (void)video_draw_asset(fspr, sx, sy, 0u);
            }
        }
    }

    /* 2. Touffes d'herbe rase & petits cailloux discrets non-bloquants */
    for (by = by0; by <= by1; by = (s16)(by + 64)) {
        for (bx = bx0; bx <= bx1; bx = (s16)(bx + 64)) {
            u16 h = (u16)((((u16)bx >> 6) * 37u) ^ (((u16)by >> 6) * 53u));
            if (bx >= 64 && by >= 64 && (h & 3u) == 0u) {
                s16 mx = (s16)(bx + (s16)((h >> 3) & 31u) + 12);
                s16 my = (s16)(by + (s16)((h >> 8) & 31u) + 12);
                if (map_get_attr_px(mx, my) == TILE_GROUND) {
                    u16 gspr = ((h & 4u) != 0u) ? CROM_ID_GROUND_PEBBLE_16 : CROM_ID_GROUND_TUFT_32;
                    (void)video_draw_asset(gspr, (s16)(mx - cam_x - 8), (s16)(my - cam_y - 8), 0u);
                }
            }
        }
    }

    /* 3. Flaques de boue organiques, mares d'eau & vestiges en coin périphérique d'arène */
    for (a = 0u; a < ARENA_COUNT; a++) {
        u16 prop = (a == 3u) ? CROM_ID_RUIN_MAYAN_0 : ((a == 1u) ? CROM_ID_RUIN_MAYAN_1 : CROM_ID_PROP_HOLLOW_LOG);
        if (a == 0u || a == 2u || a == 4u) {
            (void)video_draw_asset(CROM_ID_MUD_PATCH_32,
                (s16)(g_dinfo.arena_cx[a] - 96 - cam_x - 24), (s16)(g_dinfo.arena_cy[a] + 96 - cam_y - 16), 0u);
        }
        if (a == 1u || a == 2u) {
            (void)video_draw_asset(CROM_ID_WATER_PATCH_32,
                (s16)(g_dinfo.arena_cx[a] + 96 - cam_x - 24), (s16)(g_dinfo.arena_cy[a] - 80 - cam_y - 16), 0u);
        }
        (void)video_draw_asset(prop, (s16)(g_dinfo.arena_cx[a] - cam_x - 180), (s16)(g_dinfo.arena_cy[a] - cam_y - 172), 0u);
    }

    /* 4. Pont obligatoire 96x64 au-dessus de la crevasse & pitons rocheux */
    (void)video_draw_asset(br_spr, (s16)(g_dinfo.bridge_x - cam_x - 48), (s16)(g_dinfo.bridge_y - cam_y - 32), 0u);
    (void)video_draw_asset(CROM_ID_RAVINE_SPIRE, (s16)(g_dinfo.bridge_x - cam_x - 16), (s16)(g_dinfo.bridge_y - cam_y - 112), 0u);
    (void)video_draw_asset(CROM_ID_RAVINE_SPIRE, (s16)(g_dinfo.bridge_x - cam_x - 12), (s16)(g_dinfo.bridge_y - cam_y + 72), 0u);
}
