/*
 * proc_map.c — 6 Grandes Clairières (768x640) & Murs de Palmiers en Slots Fixes [1..64] Sans Réécriture SCB1
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "proc_map.h"
#include "video.h"
#include "math_rng.h"
#include "crom_assets.h"

#define BGRID_COLS          48u     /* 3072 / 64 px */
#define BGRID_ROWS          32u     /* 2048 / 64 px */

#define WCELL_OPEN          0u
#define WCELL_H_N           1u
#define WCELL_H_S           2u
#define WCELL_H_DEEP        3u
#define WCELL_V_W           4u
#define WCELL_V_E           5u
#define WCELL_C_TL          6u
#define WCELL_C_TR          7u
#define WCELL_C_BL          8u
#define WCELL_C_BR          9u
#define WCELL_ARCH_L        10u
#define WCELL_ARCH_R        11u
#define WCELL_RAV_L         12u
#define WCELL_RAV_R         13u

u8 g_world_map[WORLD_MAP_ROWS][WORLD_MAP_COLS];

const u8 g_metatile_attr[MT_COUNT] = {
    TILE_GROUND, TILE_GROUND, TILE_GROUND, TILE_GROUND,
    TILE_GROUND, TILE_GROUND, TILE_GROUND, TILE_GROUND,
    TILE_MUD,    TILE_MUD,    TILE_WATER,  TILE_WATER,
    TILE_SOLID,  TILE_SOLID,  TILE_SOLID,
    TILE_RAVINE, TILE_RAVINE, TILE_RAVINE, TILE_RAVINE,
    TILE_BRIDGE, TILE_BRIDGE
};

static dungeon_info_t g_dinfo;
static u8  g_bopen[BGRID_ROWS][BGRID_COLS];
static u8  g_wcell[BGRID_ROWS][BGRID_COLS];

/* Attribution persistante de 16 buckets de 4 colonnes dans slots [1..64] : SCB1 invariant au scroll ! */
static u8  g_cell_bkt[BGRID_ROWS][BGRID_COLS];
static u16 g_bkt_owner[NEO_WALL_BUCKETS];
static u8  __attribute__((aligned(4))) g_bkt_seen[16];

void proc_map_init_tables(void) {}

static void open_block_rect(u8 c0, u8 r0, u8 c1, u8 r1) {
    u8 r, c;
    for (r = r0; r <= r1 && r < BGRID_ROWS; r++) {
        for (c = c0; c <= c1 && c < BGRID_COLS; c++) {
            g_bopen[r][c] = 1u;
        }
    }
}

static void stamp_terrain_patch(s16 cx_px, s16 cy_px, s16 rx_t, s16 ry_t, u8 mt_a, u8 mt_b) {
    s16 tx_c = (s16)(cx_px >> 4), ty_c = (s16)(cy_px >> 4), y, x;
    for (y = (s16)(ty_c - ry_t); y <= (s16)(ty_c + ry_t); y++) {
        if (y < 2 || y >= (s16)(WORLD_MAP_ROWS - 2u)) continue;
        for (x = (s16)(tx_c - rx_t); x <= (s16)(tx_c + rx_t); x++) {
            if (x < 2 || x >= (s16)(WORLD_MAP_COLS - 2u)) continue;
            if (g_metatile_attr[g_world_map[y][x]] == TILE_GROUND &&
                (iabs16((s16)(x - tx_c)) + iabs16((s16)(y - ty_c))) <= (s16)(rx_t + ry_t - 1)) {
                g_world_map[y][x] = (((x + y) & 1) != 0) ? mt_b : mt_a;
            }
        }
    }
}

static u8 is_blk_open(s16 c, s16 r) {
    if ((u16)c >= BGRID_COLS || (u16)r >= BGRID_ROWS) return 0u;
    return g_bopen[r][c];
}

void proc_map_generate(u16 seed_mix) {
    static const u8 k_gl_c0[ARENA_COUNT] = {  1u,  1u, 15u, 15u, 32u, 32u };
    static const u8 k_gl_r0[ARENA_COUNT] = { 18u,  2u, 18u,  2u,  2u, 18u };
    u8 r, c, a, pw_c, pc_c, pe_c, pn_r, ps_r, br_r;
    u16 ty, tx;

    if (seed_mix != 0u) (void)rng_u16();
    g_dinfo.bridge_is_trunk = (u8)(rng_u8() & 1u);
    g_dinfo.bfs_verified = 1u;

    for (a = 0u; a < NEO_WALL_BUCKETS; a++) g_bkt_owner[a] = 0xFFFFu;
    for (r = 0u; r < BGRID_ROWS; r++) {
        for (c = 0u; c < BGRID_COLS; c++) {
            g_bopen[r][c] = 0u;
            g_wcell[r][c] = WCELL_H_DEEP;
            g_cell_bkt[r][c] = 0xFFu;
        }
    }

    for (a = 0u; a < ARENA_COUNT; a++) {
        u8 c0 = k_gl_c0[a], r0 = k_gl_r0[a];
        open_block_rect(c0, r0, (u8)(c0 + 11u), (u8)(r0 + 9u));
        g_dinfo.arena_cx[a] = (s16)(((u16)(c0 + 6u)) << 6);
        g_dinfo.arena_cy[a] = (s16)(((u16)(r0 + 5u)) << 6);
    }

    pw_c = (u8)(5u + (rng_u8() & 1u));
    pc_c = (u8)(19u + (rng_u8() & 1u));
    pe_c = 36u;
    pn_r = (u8)(5u + (rng_u8() & 1u));
    ps_r = (u8)(21u + (rng_u8() & 1u));
    br_r = 6u;

    open_block_rect(pw_c, 12u, (u8)(pw_c + 2u), 17u);
    open_block_rect(pc_c, 12u, (u8)(pc_c + 2u), 17u);
    open_block_rect(pe_c, 12u, (u8)(pe_c + 2u), 17u);
    open_block_rect(13u, pn_r, 14u, (u8)(pn_r + 2u));
    open_block_rect(13u, ps_r, 14u, (u8)(ps_r + 2u));

    open_block_rect(27u, (u8)(br_r - 1u), 27u, (u8)(br_r + 1u));
    open_block_rect(30u, (u8)(br_r - 1u), 31u, (u8)(br_r + 1u));
    g_bopen[br_r][28u] = 2u;
    g_bopen[br_r][29u] = 2u;
    g_dinfo.bridge_x = 1856;
    g_dinfo.bridge_y = (s16)(((u16)br_r << 6) + 32u);

    for (r = 0u; r < BGRID_ROWS; r++) {
        for (c = 0u; c < BGRID_COLS; c++) {
            u8 mt = MT_CLIFF_MID;
            if (g_bopen[r][c] == 2u) {
                mt = (g_dinfo.bridge_is_trunk != 0u) ? MT_BR_TRUNK : MT_BR_SUSP;
            } else if (c == 28u) {
                mt = MT_RAV_LEFT;
            } else if (c == 29u) {
                mt = MT_RAV_RIGHT;
            } else if (g_bopen[r][c] != 0u) {
                mt = (r < 14u) ? MT_JUNGLE_0 : MT_DIRT_0;
            }
            for (ty = (u16)r << 2; ty < ((u16)(r + 1u) << 2); ty++) {
                for (tx = (u16)c << 2; tx < ((u16)(c + 1u) << 2); tx++) {
                    g_world_map[ty][tx] = mt;
                }
            }
        }
    }

    stamp_terrain_patch((s16)(g_dinfo.arena_cx[0] - 240), (s16)(g_dinfo.arena_cy[0] + 192), 2, 1, MT_MUD_0, MT_MUD_1);
    stamp_terrain_patch((s16)(g_dinfo.arena_cx[1] + 240), (s16)(g_dinfo.arena_cy[1] - 192), 2, 1, MT_WATER_0, MT_WATER_1);
    stamp_terrain_patch((s16)(g_dinfo.arena_cx[2] + 240), (s16)(g_dinfo.arena_cy[2] + 192), 2, 1, MT_MUD_0, MT_MUD_1);
    stamp_terrain_patch((s16)(g_dinfo.arena_cx[5] - 240), (s16)(g_dinfo.arena_cy[5] + 192), 2, 1, MT_MUD_0, MT_MUD_1);

    for (r = 0u; r < BGRID_ROWS; r++) {
        for (c = 0u; c < BGRID_COLS; c++) {
            u8 on, os, ow, oe;
            if (g_bopen[r][c] != 0u) { g_wcell[r][c] = WCELL_OPEN; continue; }
            if (c == 28u) { g_wcell[r][c] = WCELL_RAV_L; continue; }
            if (c == 29u) { g_wcell[r][c] = WCELL_RAV_R; continue; }
            on = is_blk_open((s16)c, (s16)r - 1);
            os = is_blk_open((s16)c, (s16)r + 1);
            ow = is_blk_open((s16)c - 1, (s16)r);
            oe = is_blk_open((s16)c + 1, (s16)r);

            if ((os != 0u && oe != 0u) || (os == 0u && oe == 0u && is_blk_open((s16)c + 1, (s16)r + 1) != 0u))
                g_wcell[r][c] = WCELL_C_TL;
            else if ((os != 0u && ow != 0u) || (os == 0u && ow == 0u && is_blk_open((s16)c - 1, (s16)r + 1) != 0u))
                g_wcell[r][c] = WCELL_C_TR;
            else if ((on != 0u && oe != 0u) || (on == 0u && oe == 0u && is_blk_open((s16)c + 1, (s16)r - 1) != 0u))
                g_wcell[r][c] = WCELL_C_BL;
            else if ((on != 0u && ow != 0u) || (on == 0u && ow == 0u && is_blk_open((s16)c - 1, (s16)r - 1) != 0u))
                g_wcell[r][c] = WCELL_C_BR;
            else if (os != 0u) g_wcell[r][c] = WCELL_H_N;
            else if (on != 0u) g_wcell[r][c] = WCELL_H_S;
            else if (oe != 0u) g_wcell[r][c] = WCELL_V_W;
            else if (ow != 0u) g_wcell[r][c] = WCELL_V_E;
            else               g_wcell[r][c] = WCELL_H_DEEP;
        }
    }

    g_wcell[12u][pw_c - 1u] = WCELL_ARCH_L; g_wcell[12u][pw_c + 3u] = WCELL_ARCH_R;
    g_wcell[17u][pw_c - 1u] = WCELL_ARCH_L; g_wcell[17u][pw_c + 3u] = WCELL_ARCH_R;
    g_wcell[12u][pc_c - 1u] = WCELL_ARCH_L; g_wcell[12u][pc_c + 3u] = WCELL_ARCH_R;
    g_wcell[17u][pc_c - 1u] = WCELL_ARCH_L; g_wcell[17u][pc_c + 3u] = WCELL_ARCH_R;
    g_wcell[12u][pe_c - 1u] = WCELL_ARCH_L; g_wcell[12u][pe_c + 3u] = WCELL_ARCH_R;
    g_wcell[17u][pe_c - 1u] = WCELL_ARCH_L; g_wcell[17u][pe_c + 3u] = WCELL_ARCH_R;
    g_wcell[pn_r - 1u][13u] = WCELL_ARCH_L; g_wcell[pn_r - 1u][14u] = WCELL_ARCH_R;
    g_wcell[ps_r - 1u][13u] = WCELL_ARCH_L; g_wcell[ps_r - 1u][14u] = WCELL_ARCH_R;
    g_wcell[br_r - 2u][27u] = WCELL_ARCH_L; g_wcell[br_r - 2u][30u] = WCELL_ARCH_R;

    g_dinfo.spawn_x   = g_dinfo.arena_cx[0];
    g_dinfo.spawn_y   = g_dinfo.arena_cy[0];
    g_dinfo.boss_x    = g_dinfo.arena_cx[4];
    g_dinfo.boss_y    = g_dinfo.arena_cy[4];
    g_dinfo.heli_lz_x = g_dinfo.arena_cx[5];
    g_dinfo.heli_lz_y = g_dinfo.arena_cy[5];
    video_invalidate_bg_cache();
}

const dungeon_info_t *proc_map_get_info(void) { return &g_dinfo; }

u8 map_aabb_hits_solid(s16 left, s16 top, s16 right, s16 bottom) {
    s16 tx0, ty0, tx1, ty1, ty, tx;
    if (left < 0 || top < 0 || right >= WORLD_WIDTH_PX || bottom >= WORLD_HEIGHT_PX) return 1u;
    tx0 = (s16)(left >> 4);  ty0 = (s16)(top >> 4);
    tx1 = (s16)(right >> 4); ty1 = (s16)(bottom >> 4);
    for (ty = ty0; ty <= ty1; ty++) {
        for (tx = tx0; tx <= tx1; tx++) {
            u8 mt = g_world_map[(u16)ty][(u16)tx];
            if ((u8)(mt - MT_CLIFF_TOP) <= (u8)(MT_RAV_ABYSS - MT_CLIFF_TOP)) return 1u;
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

void proc_map_render_ground(s16 cam_x, s16 cam_y) {
    static const u16 k_decals[4] = {
        CROM_ID_DECAL_DIRT, CROM_ID_DECAL_FERN, CROM_ID_DECAL_ROCK, CROM_ID_DECAL_LEAF
    };
    u16 br_spr = (g_dinfo.bridge_is_trunk != 0u) ? CROM_ID_BRIDGE_TRUNK_OV : CROM_ID_BRIDGE_SUSP_OV;
    s16 gx0 = (s16)(cam_x & ~127), gy0 = (s16)(cam_y & ~127);
    s16 gx1 = (s16)(cam_x + SCREEN_W + 16), gy1 = (s16)(cam_y + SCREEN_H + 16);
    s16 gx, gy, bx, by;

    bx = (s16)(g_dinfo.bridge_x - cam_x - 48); by = (s16)(g_dinfo.bridge_y - cam_y - 32);
    if (bx > -96 && bx < SCREEN_W && by > -64 && by < SCREEN_H) (void)video_draw_ground(br_spr, bx, by);
    (void)video_draw_ground(CROM_ID_MUD_PATCH_32, (s16)(g_dinfo.arena_cx[0] - 240 - cam_x - 24), (s16)(g_dinfo.arena_cy[0] + 192 - cam_y - 16));
    (void)video_draw_ground(CROM_ID_WATER_PATCH_32, (s16)(g_dinfo.arena_cx[1] + 240 - cam_x - 24), (s16)(g_dinfo.arena_cy[1] - 192 - cam_y - 16));
    (void)video_draw_ground(CROM_ID_MUD_PATCH_32, (s16)(g_dinfo.arena_cx[2] + 240 - cam_x - 24), (s16)(g_dinfo.arena_cy[2] + 192 - cam_y - 16));
    (void)video_draw_ground(CROM_ID_MUD_PATCH_32, (s16)(g_dinfo.arena_cx[5] - 240 - cam_x - 24), (s16)(g_dinfo.arena_cy[5] + 192 - cam_y - 16));

    for (gy = gy0; gy <= gy1; gy = (s16)(gy + 128)) {
        for (gx = gx0; gx <= gx1; gx = (s16)(gx + 128)) {
            u16 h = (u16)((((u16)gx >> 7) * 37u) ^ (((u16)gy >> 7) * 59u));
            s16 wx = (s16)(gx + 24 + (s16)((h >> 2) & 63u));
            s16 wy = (s16)(gy + 24 + (s16)((h >> 7) & 63u));
            s16 sx = (s16)(wx - cam_x - 8), sy = (s16)(wy - cam_y - 8);
            if (sx > -32 && sx < SCREEN_W && sy > -16 && sy < SCREEN_H && map_get_attr_px(wx, wy) == TILE_GROUND) {
                (void)video_draw_ground(k_decals[h & 3u], sx, sy);
            }
        }
    }
}

static void resolve_wall_draw(u8 wc, s16 c, s16 r, s16 sx, s16 sy,
                              u16 *out_spr, s16 *out_dx, s16 *out_dy) {
    static const u16 k_h_mod[4] = { CROM_ID_PWALL_H_0, CROM_ID_PWALL_H_1, CROM_ID_PWALL_H_2, CROM_ID_PWALL_H_1 };
    u16 hv = (u16)(((u16)c * 3u + (u16)r * 5u) & 3u);
    *out_dx = sx; *out_dy = sy;
    switch (wc) {
        case WCELL_RAV_L:  *out_spr = CROM_ID_RAV_LEFT_64; break;
        case WCELL_RAV_R:  *out_spr = CROM_ID_RAV_RIGHT_64; break;
        case WCELL_H_N:    *out_spr = k_h_mod[hv]; *out_dy = (s16)(sy + 16); break;
        case WCELL_H_S:    *out_spr = k_h_mod[hv]; break;
        case WCELL_H_DEEP: *out_spr = k_h_mod[hv]; *out_dy = (s16)(sy + 8); break;
        case WCELL_V_W:    *out_spr = ((r & 1) != 0) ? CROM_ID_PWALL_V_1 : CROM_ID_PWALL_V_0; *out_dx = (s16)(sx + 16); break;
        case WCELL_V_E:    *out_spr = ((r & 1) != 0) ? CROM_ID_PWALL_V_0 : CROM_ID_PWALL_V_1; break;
        case WCELL_C_TL:   *out_spr = CROM_ID_PWALL_C_TL; *out_dx = (s16)(sx + 16); *out_dy = (s16)(sy + 16); break;
        case WCELL_C_TR:   *out_spr = CROM_ID_PWALL_C_TR; *out_dy = (s16)(sy + 16); break;
        case WCELL_C_BL:   *out_spr = CROM_ID_PWALL_C_BL; *out_dx = (s16)(sx + 16); break;
        case WCELL_C_BR:   *out_spr = CROM_ID_PWALL_C_BR; break;
        case WCELL_ARCH_L: *out_spr = CROM_ID_PWALL_ARCH_L; *out_dx = (s16)(sx + 16); break;
        default:           *out_spr = CROM_ID_PWALL_ARCH_R; break;
    }
}

/* Murs de Palmiers dans les slots fixes [1..64] (16 buckets persistants : 0 réécriture SCB1 au scroll !) */
void proc_map_render_walls(s16 cam_x, s16 cam_y) {
    u32 *s32p = (u32 *)g_bkt_seen;
    s16 c0 = (s16)(cam_x >> 6), r0 = (s16)(cam_y >> 6);
    s16 c1 = (s16)((cam_x + SCREEN_W - 1) >> 6), r1 = (s16)((cam_y + SCREEN_H - 1) >> 6);
    s16 r, c;
    u8 b, free_scan = 0u;

    if (c0 < 0) c0 = 0;
    if (r0 < 0) r0 = 0;
    if (c1 >= (s16)BGRID_COLS) c1 = (s16)(BGRID_COLS - 1u);
    if (r1 >= (s16)BGRID_ROWS) r1 = (s16)(BGRID_ROWS - 1u);

    s32p[0] = 0u; s32p[1] = 0u; s32p[2] = 0u; s32p[3] = 0u;

    for (r = r0; r <= r1; r++) {
        s16 sy = (s16)(((s16)r << 6) - cam_y);
        for (c = c0; c <= c1; c++) {
            u8 wc = g_wcell[r][c], bk = g_cell_bkt[r][c];
            if (wc != WCELL_OPEN && bk < NEO_WALL_BUCKETS) {
                u16 spr; s16 dx, dy;
                resolve_wall_draw(wc, c, r, (s16)(((s16)c << 6) - cam_x), sy, &spr, &dx, &dy);
                if (dx + (s16)g_crom_assets[spr].logical_w > 0 && dx < SCREEN_W &&
                    dy + (s16)g_crom_assets[spr].logical_h > 0 && dy < SCREEN_H) {
                    g_bkt_seen[bk] = 1u;
                }
            }
        }
    }
    for (b = 0u; b < NEO_WALL_BUCKETS; b++) {
        if (g_bkt_seen[b] == 0u && g_bkt_owner[b] != 0xFFFFu) {
            u16 rc = g_bkt_owner[b];
            g_cell_bkt[(rc >> 6) & 31u][rc & 63u] = 0xFFu;
            g_bkt_owner[b] = 0xFFFFu;
        }
    }

    for (r = r0; r <= r1; r++) {
        s16 sy = (s16)(((s16)r << 6) - cam_y);
        for (c = c0; c <= c1; c++) {
            u8 wc = g_wcell[r][c], bk;
            u16 spr; s16 dx, dy;
            if (wc == WCELL_OPEN) continue;
            resolve_wall_draw(wc, c, r, (s16)(((s16)c << 6) - cam_x), sy, &spr, &dx, &dy);
            if (dx + (s16)g_crom_assets[spr].logical_w <= 0 || dx >= SCREEN_W ||
                dy + (s16)g_crom_assets[spr].logical_h <= 0 || dy >= SCREEN_H) continue;
            bk = g_cell_bkt[r][c];
            if (bk >= NEO_WALL_BUCKETS) {
                while (free_scan < NEO_WALL_BUCKETS && g_bkt_owner[free_scan] != 0xFFFFu) free_scan++;
                if (free_scan < NEO_WALL_BUCKETS) {
                    bk = free_scan++;
                    g_cell_bkt[r][c] = bk;
                    g_bkt_owner[bk] = (u16)(((u16)r << 6) | (u16)c);
                }
            }
            if (bk < NEO_WALL_BUCKETS) {
                video_stage_fixed_wall((u16)(NEO_WALL_FIRST_SLOT + ((u16)bk << 2)), spr, dx, dy);
            } else {
                (void)video_draw_asset(spr, dx, dy, 0u);
            }
        }
    }
}
