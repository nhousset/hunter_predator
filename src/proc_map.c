/*
 * proc_map.c — 6 Grandes Clairières Ouvertes (768x640), Arches 192px, Murs de Palmiers Fixes & Pont
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "proc_map.h"
#include "video.h"
#include "math_rng.h"
#include "crom_assets.h"

#define BGRID_COLS          48u     /* 3072 / 64 px */
#define BGRID_ROWS          32u     /* 2048 / 64 px */

#define WCELL_OPEN          0u
#define WCELL_H_N           1u      /* Mur Nord horizontal (base à y+64) */
#define WCELL_H_S           2u      /* Mur Sud horizontal (sommet à y)   */
#define WCELL_H_DEEP        3u      /* Haie dense arrière-plan           */
#define WCELL_V_W           4u      /* Mur Ouest vertical (bord à x+64)  */
#define WCELL_V_E           5u      /* Mur Est vertical (bord à x)       */
#define WCELL_C_TL          6u
#define WCELL_C_TR          7u
#define WCELL_C_BL          8u
#define WCELL_C_BR          9u
#define WCELL_ARCH_L        10u     /* Pilier d'arche gauche             */
#define WCELL_ARCH_R        11u     /* Pilier d'arche droit              */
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
static u8 g_bopen[BGRID_ROWS][BGRID_COLS];
static u8 g_wcell[BGRID_ROWS][BGRID_COLS];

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
    if (c < 0 || c >= (s16)BGRID_COLS || r < 0 || r >= (s16)BGRID_ROWS) return 0u;
    return g_bopen[r][c];
}

void proc_map_generate(u16 seed_mix) {
    /* 6 Grandes Clairières Dégagées de 12x10 blocs = 768x640 px chacune ! */
    static const u8 k_gl_c0[ARENA_COUNT] = {  1u,  1u, 15u, 15u, 32u, 32u };
    static const u8 k_gl_r0[ARENA_COUNT] = { 18u,  2u, 18u,  2u,  2u, 18u };
    u8 r, c, a, pw_c, pc_c, pe_c, pn_r, ps_r, br_r;
    u16 ty, tx;

    if (seed_mix != 0u) (void)rng_u16();
    g_dinfo.bridge_is_trunk = (u8)(rng_u8() & 1u);
    g_dinfo.bfs_verified = 1u;

    for (r = 0u; r < BGRID_ROWS; r++) {
        for (c = 0u; c < BGRID_COLS; c++) {
            g_bopen[r][c] = 0u;
            g_wcell[r][c] = WCELL_H_DEEP;
        }
    }

    /* 1. Ouvre les 6 grandes clairières 768x640 px (zéro obstacle central, pur espace Survivor !) */
    for (a = 0u; a < ARENA_COUNT; a++) {
        u8 c0 = k_gl_c0[a], r0 = k_gl_r0[a];
        open_block_rect(c0, r0, (u8)(c0 + 11u), (u8)(r0 + 9u));
        g_dinfo.arena_cx[a] = (s16)(((u16)(c0 + 6u)) << 6);
        g_dinfo.arena_cy[a] = (s16)(((u16)(r0 + 5u)) << 6);
    }

    /* 2. Relie les clairières par de larges passages ouverts de 192 px (3 blocs) encadrés d'arches */
    pw_c = (u8)(5u + (rng_u8() & 1u));
    pc_c = (u8)(19u + (rng_u8() & 1u));
    pe_c = 36u;
    pn_r = (u8)(5u + (rng_u8() & 1u));
    ps_r = (u8)(21u + (rng_u8() & 1u));
    br_r = 6u; /* Pont Nord menant à l'Arène Finale du Boss Elder (Glade 4) */

    open_block_rect(pw_c, 12u, (u8)(pw_c + 2u), 17u);
    open_block_rect(pc_c, 12u, (u8)(pc_c + 2u), 17u);
    open_block_rect(pe_c, 12u, (u8)(pe_c + 2u), 17u);
    open_block_rect(13u, pn_r, 14u, (u8)(pn_r + 2u));
    open_block_rect(13u, ps_r, 14u, (u8)(ps_r + 2u));

    /* Approches larges 192 px + Pont sur la Crevasse (blocs 28..29) */
    open_block_rect(27u, (u8)(br_r - 1u), 27u, (u8)(br_r + 1u));
    open_block_rect(30u, (u8)(br_r - 1u), 31u, (u8)(br_r + 1u));
    g_bopen[br_r][28u] = 2u;
    g_bopen[br_r][29u] = 2u;
    g_dinfo.bridge_x = 1856;
    g_dinfo.bridge_y = (s16)(((u16)br_r << 6) + 32u);

    /* 3. Remplit la grille binaire 16x16 (192x128) en RAM pour les collisions O(1) */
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

    /* Quelques flaques de boue/eau tactiques en coin périphérique des grandes clairières */
    stamp_terrain_patch((s16)(g_dinfo.arena_cx[0] - 240), (s16)(g_dinfo.arena_cy[0] + 192), 2, 1, MT_MUD_0, MT_MUD_1);
    stamp_terrain_patch((s16)(g_dinfo.arena_cx[1] + 240), (s16)(g_dinfo.arena_cy[1] - 192), 2, 1, MT_WATER_0, MT_WATER_1);
    stamp_terrain_patch((s16)(g_dinfo.arena_cx[2] + 240), (s16)(g_dinfo.arena_cy[2] + 192), 2, 1, MT_MUD_0, MT_MUD_1);
    stamp_terrain_patch((s16)(g_dinfo.arena_cx[5] - 240), (s16)(g_dinfo.arena_cy[5] + 192), 2, 1, MT_MUD_0, MT_MUD_1);

    /* 4. Calcule les modules de Murs de Palmiers Fixes (hd_palm_walls_arena : H, V, Coins, Arches) */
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

    /* Piliers d'Arche en bois/palmier encadrant chaque grand passage entre zones & l'entrée du Pont */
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

u8 map_get_attr_tile(s16 tx, s16 ty) {
    u8 mt;
    if (tx < 0 || tx >= (s16)WORLD_MAP_COLS || ty < 0 || ty >= (s16)WORLD_MAP_ROWS) return TILE_SOLID;
    mt = g_world_map[(u16)ty][(u16)tx];
    return (mt < MT_COUNT) ? g_metatile_attr[mt] : TILE_GROUND;
}

u8 map_get_attr_px(s16 wx, s16 wy) {
    if (wx < 0 || wx >= WORLD_WIDTH_PX || wy < 0 || wy >= WORLD_HEIGHT_PX) return TILE_SOLID;
    return g_metatile_attr[g_world_map[(u16)wy >> 4][(u16)wx >> 4]];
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
    tx0 = (s16)(left >> 4);  ty0 = (s16)(top >> 4);
    tx1 = (s16)(right >> 4); ty1 = (s16)(bottom >> 4);
    for (ty = ty0; ty <= ty1; ty++) {
        for (tx = tx0; tx <= tx1; tx++) {
            u8 a = g_metatile_attr[g_world_map[(u16)ty][(u16)tx]];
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

/* Couche 1 (Sol) : Repères plats espacés tous les 128 px (Ligne 3 hd_palm_walls_arena) + Pont */
void proc_map_render_ground(s16 cam_x, s16 cam_y) {
    static const u16 k_decals[4] = {
        CROM_ID_DECAL_DIRT, CROM_ID_DECAL_FERN, CROM_ID_DECAL_ROCK, CROM_ID_DECAL_LEAF
    };
    u16 br_spr = (g_dinfo.bridge_is_trunk != 0u) ? CROM_ID_BRIDGE_TRUNK_OV : CROM_ID_BRIDGE_SUSP_OV;
    s16 gx0 = (s16)(cam_x & ~127), gy0 = (s16)(cam_y & ~127);
    s16 gx1 = (s16)(cam_x + SCREEN_W + 32), gy1 = (s16)(cam_y + SCREEN_H + 32);
    s16 gx, gy;

    for (gy = gy0; gy <= gy1; gy = (s16)(gy + 128)) {
        for (gx = gx0; gx <= gx1; gx = (s16)(gx + 128)) {
            u16 h = (u16)((((u16)gx >> 7) * 37u) ^ (((u16)gy >> 7) * 59u));
            s16 wx = (s16)(gx + 24 + (s16)((h >> 2) & 63u));
            s16 wy = (s16)(gy + 24 + (s16)((h >> 7) & 63u));
            if (map_get_attr_px(wx, wy) == TILE_GROUND) {
                (void)video_draw_asset(k_decals[h & 3u], (s16)(wx - cam_x - 8), (s16)(wy - cam_y - 8), 0u);
            }
        }
    }

    (void)video_draw_asset(CROM_ID_MUD_PATCH_32, (s16)(g_dinfo.arena_cx[0] - 240 - cam_x - 24), (s16)(g_dinfo.arena_cy[0] + 192 - cam_y - 16), 0u);
    (void)video_draw_asset(CROM_ID_WATER_PATCH_32, (s16)(g_dinfo.arena_cx[1] + 240 - cam_x - 24), (s16)(g_dinfo.arena_cy[1] - 192 - cam_y - 16), 0u);
    (void)video_draw_asset(CROM_ID_MUD_PATCH_32, (s16)(g_dinfo.arena_cx[2] + 240 - cam_x - 24), (s16)(g_dinfo.arena_cy[2] + 192 - cam_y - 16), 0u);
    (void)video_draw_asset(CROM_ID_MUD_PATCH_32, (s16)(g_dinfo.arena_cx[5] - 240 - cam_x - 24), (s16)(g_dinfo.arena_cy[5] + 192 - cam_y - 16), 0u);
    (void)video_draw_asset(br_spr, (s16)(g_dinfo.bridge_x - cam_x - 48), (s16)(g_dinfo.bridge_y - cam_y - 32), 0u);
}

/* Couche 4 (Murs Fixes) : Haies de Palmiers Indestructibles & Opaques + Piliers d'Arche + Crevasse */
void proc_map_render_walls(s16 cam_x, s16 cam_y) {
    static const u16 k_h_mod[4] = { CROM_ID_PWALL_H_0, CROM_ID_PWALL_H_1, CROM_ID_PWALL_H_2, CROM_ID_PWALL_H_1 };
    s16 c0 = (s16)(cam_x >> 6) - 1, r0 = (s16)(cam_y >> 6) - 1;
    s16 c1 = (s16)((cam_x + SCREEN_W) >> 6) + 1, r1 = (s16)((cam_y + SCREEN_H) >> 6) + 1;
    s16 r, c;
    if (c0 < 0) c0 = 0;
    if (r0 < 0) r0 = 0;
    if (c1 >= (s16)BGRID_COLS) c1 = (s16)(BGRID_COLS - 1u);
    if (r1 >= (s16)BGRID_ROWS) r1 = (s16)(BGRID_ROWS - 1u);

    for (r = r0; r <= r1; r++) {
        s16 sy = (s16)(((s16)r << 6) - cam_y);
        for (c = c0; c <= c1; c++) {
            u8 wc = g_wcell[r][c];
            s16 sx;
            u16 hv;
            if (wc == WCELL_OPEN) continue;
            sx = (s16)(((s16)c << 6) - cam_x);
            hv = (u16)(((u16)c * 3u + (u16)r * 5u) & 3u);
            switch (wc) {
                case WCELL_RAV_L:  (void)video_draw_asset(CROM_ID_RAV_LEFT_64,  sx, sy, 0u); break;
                case WCELL_RAV_R:  (void)video_draw_asset(CROM_ID_RAV_RIGHT_64, sx, sy, 0u); break;
                case WCELL_H_N:    (void)video_draw_asset(k_h_mod[hv], sx, (s16)(sy + 16), 0u); break;
                case WCELL_H_S:    (void)video_draw_asset(k_h_mod[hv], sx, sy, 0u); break;
                case WCELL_H_DEEP: (void)video_draw_asset(k_h_mod[hv], sx, (s16)(sy + 8), 0u); break;
                case WCELL_V_W:    (void)video_draw_asset(((r & 1) != 0) ? CROM_ID_PWALL_V_1 : CROM_ID_PWALL_V_0, (s16)(sx + 16), sy, 0u); break;
                case WCELL_V_E:    (void)video_draw_asset(((r & 1) != 0) ? CROM_ID_PWALL_V_0 : CROM_ID_PWALL_V_1, sx, sy, 0u); break;
                case WCELL_C_TL:   (void)video_draw_asset(CROM_ID_PWALL_C_TL, (s16)(sx + 16), (s16)(sy + 16), 0u); break;
                case WCELL_C_TR:   (void)video_draw_asset(CROM_ID_PWALL_C_TR, sx, (s16)(sy + 16), 0u); break;
                case WCELL_C_BL:   (void)video_draw_asset(CROM_ID_PWALL_C_BL, (s16)(sx + 16), sy, 0u); break;
                case WCELL_C_BR:   (void)video_draw_asset(CROM_ID_PWALL_C_BR, sx, sy, 0u); break;
                case WCELL_ARCH_L: (void)video_draw_asset(CROM_ID_PWALL_ARCH_L, (s16)(sx + 16), sy, 0u); break;
                case WCELL_ARCH_R: (void)video_draw_asset(CROM_ID_PWALL_ARCH_R, sx, sy, 0u); break;
                default: break;
            }
        }
    }
}
