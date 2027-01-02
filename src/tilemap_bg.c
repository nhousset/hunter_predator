/*
 * tilemap_bg.c — Grille de Collision 16x16 & Délégation vers bg_scroll [1..21] + Props [22..75]
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "tilemap_bg.h"
#include "bg_scroll.h"
#include "biomes.h"
#include "video.h"

u8  tile_collision_map[COLL_MAX_ROWS][COLL_MAX_COLS];

s16 g_zone_width_px  = 640;
s16 g_zone_height_px = 960;
s16 g_zone_cam_max_x = 320;
s16 g_zone_cam_max_y = 736;
u8  g_zone_coll_cols = 40u;
u8  g_zone_coll_rows = 60u;

void tilemap_bg_invalidate_window(void) {
    bg_scroll_invalidate();
}

void tilemap_bg_init_dims(u8 coll_cols, u8 coll_rows, u16 backdrop_ng) {
    u8 r, c;
    if (coll_cols > COLL_MAX_COLS) coll_cols = COLL_MAX_COLS;
    if (coll_rows > COLL_MAX_ROWS) coll_rows = COLL_MAX_ROWS;

    g_zone_coll_cols = coll_cols;
    g_zone_coll_rows = coll_rows;
    g_zone_width_px  = (s16)((u16)coll_cols << 4);
    g_zone_height_px = (s16)((u16)coll_rows << 4);
    g_zone_cam_max_x = (g_zone_width_px > SCREEN_W) ? (s16)(g_zone_width_px - SCREEN_W) : 0;
    g_zone_cam_max_y = (g_zone_height_px > VP_PLAY_Y1) ? (s16)(g_zone_height_px - VP_PLAY_Y1) : 0;

    for (r = 0u; r < COLL_MAX_ROWS; r++) {
        for (c = 0u; c < COLL_MAX_COLS; c++) {
            tile_collision_map[r][c] = COLL_GROUND;
        }
    }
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

void tilemap_bg_render(s16 cam_x, s16 cam_y) {
    /* 1. Slots [1..21]  : Grande carte peinte 100% continue (21 colonnes x 16 tuiles, cache SCB1) */
    (void)bg_scroll_stage(cam_x, cam_y);
    /* 2. Slots [22..75] : Props de décor en sprites posés par-dessus (cabanes, palissades, palmiers) */
    biomes_render_decor_props(cam_x, cam_y);
}
