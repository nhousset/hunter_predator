/*
 * tilemap_bg.c — Fenêtre Matérielle Glissante LSPC2 [slots 1..80] & Cache Différentiel SCB1 60 FPS
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 *
 * Tant que la caméra scrolle sans changer les cellules 64x64 visibles, chaque cellule conserve son
 * bucket matériel fixe bk in [0..19] -> base_slot = 1 + (bk << 2) : ZÉRO écriture SCB1 au VBlank,
 * seule 1 écriture SCB3/SCB4 sur la colonne de tête déplace les 4 colonnes chaînées (Sticky Bit) !
 */

#include "tilemap_bg.h"
#include "video.h"
#include "crom_assets.h"

u8  tile_collision_map[COLL_MAX_ROWS][COLL_MAX_COLS];
u16 g_bg_visual_map[BG_MAX_ROWS][BG_MAX_COLS];

s16 g_zone_width_px  = 1024;
s16 g_zone_height_px = 1792;
s16 g_zone_cam_max_x = 704;
s16 g_zone_cam_max_y = 1568;
u8  g_zone_bg_cols   = 16u;
u8  g_zone_bg_rows   = 28u;
u8  g_zone_coll_cols = 64u;
u8  g_zone_coll_rows = 112u;

static u8  g_cell_bkt[BG_MAX_ROWS][BG_MAX_COLS];
static u16 g_bkt_owner[NEO_BG_BUCKETS];
static u8  __attribute__((aligned(4))) g_bkt_seen[20];

void tilemap_bg_invalidate_window(void) {
    u8 r, c, b;
    for (b = 0u; b < NEO_BG_BUCKETS; b++) g_bkt_owner[b] = 0xFFFFu;
    for (r = 0u; r < BG_MAX_ROWS; r++) {
        for (c = 0u; c < BG_MAX_COLS; c++) {
            g_cell_bkt[r][c] = 0xFFu;
        }
    }
}

void tilemap_bg_reset(u8 bg_cols, u8 bg_rows, u16 backdrop_ng) {
    u8 r, c;
    if (bg_cols > BG_MAX_COLS) bg_cols = BG_MAX_COLS;
    if (bg_rows > BG_MAX_ROWS) bg_rows = BG_MAX_ROWS;

    g_zone_bg_cols   = bg_cols;
    g_zone_bg_rows   = bg_rows;
    g_zone_coll_cols = (u8)(bg_cols << 2);
    g_zone_coll_rows = (u8)(bg_rows << 2);
    g_zone_width_px  = (s16)((u16)bg_cols << 6);
    g_zone_height_px = (s16)((u16)bg_rows << 6);
    g_zone_cam_max_x = (g_zone_width_px > SCREEN_W) ? (s16)(g_zone_width_px - SCREEN_W) : 0;
    g_zone_cam_max_y = (g_zone_height_px > SCREEN_H) ? (s16)(g_zone_height_px - SCREEN_H) : 0;

    for (r = 0u; r < BG_MAX_ROWS; r++) {
        for (c = 0u; c < BG_MAX_COLS; c++) {
            g_bg_visual_map[r][c] = BG_CELL_EMPTY;
        }
    }
    for (r = 0u; r < COLL_MAX_ROWS; r++) {
        for (c = 0u; c < COLL_MAX_COLS; c++) {
            tile_collision_map[r][c] = COLL_GROUND;
        }
    }
    tilemap_bg_invalidate_window();
    video_set_biome_backdrop(backdrop_ng);
}

void tilemap_bg_fill_coll_rect_16(u8 tx0, u8 ty0, u8 tw, u8 th, u8 coll_val) {
    u8 y, x, y1 = (u8)(ty0 + th), x1 = (u8)(tx0 + tw);
    if (y1 > g_zone_coll_rows) y1 = g_zone_coll_rows;
    if (x1 > g_zone_coll_cols) x1 = g_zone_coll_cols;
    for (y = ty0; y < y1; y++) {
        for (x = tx0; x < x1; x++) {
            tile_collision_map[y][x] = coll_val;
        }
    }
}

void tilemap_bg_set_visual_only(u8 cx, u8 cy, u16 asset_id, u8 hflip) {
    if (cx < g_zone_bg_cols && cy < g_zone_bg_rows) {
        if (asset_id == BG_CELL_EMPTY) {
            g_bg_visual_map[cy][cx] = BG_CELL_EMPTY;
        } else {
            g_bg_visual_map[cy][cx] = (u16)((asset_id & BG_CELL_ASSET_MASK) | ((hflip != 0u) ? BG_CELL_HFLIP_BIT : 0u));
        }
    }
}

void tilemap_bg_set_cell(u8 cx, u8 cy, u16 asset_id, u8 hflip, u8 coll_2bit) {
    if (cx < g_zone_bg_cols && cy < g_zone_bg_rows) {
        tilemap_bg_set_visual_only(cx, cy, asset_id, hflip);
        tilemap_bg_fill_coll_rect_16((u8)(cx << 2), (u8)(cy << 2), 4u, 4u, coll_2bit);
    }
}

/* Cabane 64x64 : toit franchissable en bordure haute/latérale (16px) pour glisser naturellement en ruelle ! */
void tilemap_bg_set_hut_footprint(u8 cx, u8 cy, u16 hut_asset_id) {
    if (cx < g_zone_bg_cols && cy < g_zone_bg_rows) {
        u8 tx = (u8)(cx << 2), ty = (u8)(cy << 2);
        tilemap_bg_set_visual_only(cx, cy, hut_asset_id, 0u);
        tilemap_bg_fill_coll_rect_16(tx, ty, 4u, 4u, COLL_GROUND);
        tilemap_bg_fill_coll_rect_16(tx, (u8)(ty + 1u), 4u, 3u, COLL_WALL);
    }
}

static void calc_cell_screen_pos(u16 asset_id, s16 cell_sx, s16 cell_sy,
                                 s16 *out_dx, s16 *out_dy, s16 *out_w, s16 *out_h) {
    const crom_asset_t *a = &g_crom_assets[asset_id];
    s16 lw = (s16)a->logical_w, lh = (s16)a->logical_h;
    *out_dx = (lw < 64) ? (s16)(cell_sx + ((64 - lw) >> 1)) : cell_sx;
    *out_dy = (lh < 64) ? (s16)(cell_sy + ((64 - lh) >> 1)) : cell_sy;
    *out_w  = lw;
    *out_h  = lh;
}

void tilemap_bg_render(s16 cam_x, s16 cam_y) {
    u32 *s32 = (u32 *)g_bkt_seen;
    s16 c0 = (s16)(cam_x >> 6), r0 = (s16)(cam_y >> 6);
    s16 c1 = (s16)((cam_x + SCREEN_W - 1) >> 6), r1 = (s16)((cam_y + SCREEN_H - 1) >> 6);
    s16 r, c;
    u8 b, free_scan = 0u;

    if (c0 < 0) c0 = 0;
    if (r0 < 0) r0 = 0;
    if (c1 >= (s16)g_zone_bg_cols) c1 = (s16)(g_zone_bg_cols - 1u);
    if (r1 >= (s16)g_zone_bg_rows) r1 = (s16)(g_zone_bg_rows - 1u);

    s32[0] = 0u; s32[1] = 0u; s32[2] = 0u; s32[3] = 0u; s32[4] = 0u;

    /* Passe 1 : Conserve 100 % des buckets dont la cellule 64x64 est encore visible à l'écran */
    for (r = r0; r <= r1; r++) {
        s16 cell_sy = (s16)(((s16)r << 6) - cam_y);
        for (c = c0; c <= c1; c++) {
            u16 raw = g_bg_visual_map[r][c];
            u8 bk = g_cell_bkt[r][c];
            if (raw != BG_CELL_EMPTY && bk < NEO_BG_BUCKETS) {
                u16 aid = (u16)(raw & BG_CELL_ASSET_MASK);
                s16 dx, dy, lw, lh;
                if (aid < CROM_ASSET_COUNT) {
                    calc_cell_screen_pos(aid, (s16)(((s16)c << 6) - cam_x), cell_sy, &dx, &dy, &lw, &lh);
                    if (dx + lw > 0 && dx < SCREEN_W && dy + lh > 0 && dy < SCREEN_H) {
                        g_bkt_seen[bk] = 1u;
                    }
                }
            }
        }
    }

    for (b = 0u; b < NEO_BG_BUCKETS; b++) {
        if (g_bkt_seen[b] == 0u && g_bkt_owner[b] != 0xFFFFu) {
            u16 rc = g_bkt_owner[b];
            u8 orow = (u8)((rc >> 6) & 31u), ocol = (u8)(rc & 31u);
            if (orow < BG_MAX_ROWS && ocol < BG_MAX_COLS) g_cell_bkt[orow][ocol] = 0xFFu;
            g_bkt_owner[b] = 0xFFFFu;
        }
    }

    /* Passe 2 : Affiche toutes les cellules visibles sans aucune réécriture SCB1 sur les buckets conservés */
    for (r = r0; r <= r1; r++) {
        s16 cell_sy = (s16)(((s16)r << 6) - cam_y);
        for (c = c0; c <= c1; c++) {
            u16 raw = g_bg_visual_map[r][c], aid;
            u8 hf, bk;
            s16 dx, dy, lw, lh;
            if (raw == BG_CELL_EMPTY) continue;
            aid = (u16)(raw & BG_CELL_ASSET_MASK);
            if (aid >= CROM_ASSET_COUNT) continue;
            hf = (u8)((raw & BG_CELL_HFLIP_BIT) != 0u);
            calc_cell_screen_pos(aid, (s16)(((s16)c << 6) - cam_x), cell_sy, &dx, &dy, &lw, &lh);
            if (dx + lw <= 0 || dx >= SCREEN_W || dy + lh <= 0 || dy >= SCREEN_H) continue;

            bk = g_cell_bkt[r][c];
            if (bk >= NEO_BG_BUCKETS) {
                while (free_scan < NEO_BG_BUCKETS && g_bkt_owner[free_scan] != 0xFFFFu) free_scan++;
                if (free_scan < NEO_BG_BUCKETS) {
                    bk = free_scan++;
                    g_cell_bkt[r][c] = bk;
                    g_bkt_owner[bk] = (u16)(((u16)r << 6) | (u16)c);
                }
            }
            if (bk < NEO_BG_BUCKETS) {
                video_stage_bg_bucket(bk, aid, dx, dy, hf);
            } else if (hf == 0u) {
                (void)video_draw_ground(aid, dx, dy);
            } else {
                (void)video_draw_prop(aid, dx, dy, 0u, hf);
            }
        }
    }
}
