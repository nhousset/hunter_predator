/*
 * tilemap_bg.h — Fenêtre Matérielle Glissante LSPC2 [slots 1..80] & Collisions 2-Bits O(1)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_TILEMAP_BG_H
#define HUNTER_TILEMAP_BG_H

#include "neogeo_hw.h"

/* Dimensions maximales couvrant Zone 1 (1024x1792), Zone 2 (1792x1792) & Zone 3 (1280x1536) */
#define BG_MAX_COLS             28u     /* 28 * 64 = 1792 px */
#define BG_MAX_ROWS             28u     /* 28 * 64 = 1792 px */
#define COLL_MAX_COLS           112u    /* 112 * 16 = 1792 px */
#define COLL_MAX_ROWS           112u    /* 112 * 16 = 1792 px */

#define BG_CELL_HFLIP_BIT       0x8000u
#define BG_CELL_ASSET_MASK      0x7FFFu
#define BG_CELL_EMPTY           0x0000u

/*
 * Table de collision solide 2-bits en O(1) (tile_collision_map[y][x] & 3u) :
 *   0 = Sol praticable / Route / Pont
 *   1 = Vide / Gouffre / Rivière profonde (infranchissable hors Pont ; les balles passent !)
 *   2 = Mur solide (Falaise, Cabane, Sacs de sable, Muraille d'arbres, Statue)
 * Bits 2..3 optionnels : nature du sol praticable (0 = sec/route/pont, 4 = boue, 8 = gué/eau)
 */
#define COLL_GROUND             0u
#define COLL_VOID               1u
#define COLL_WALL               2u
#define COLL_SOLID_MASK         0x03u

#define COLL_SURF_MUD           0x04u
#define COLL_SURF_WATER         0x08u

extern u8  tile_collision_map[COLL_MAX_ROWS][COLL_MAX_COLS];
extern u16 g_bg_visual_map[BG_MAX_ROWS][BG_MAX_COLS];

extern s16 g_zone_width_px;
extern s16 g_zone_height_px;
extern s16 g_zone_cam_max_x;
extern s16 g_zone_cam_max_y;
extern u8  g_zone_bg_cols;
extern u8  g_zone_bg_rows;
extern u8  g_zone_coll_cols;
extern u8  g_zone_coll_rows;

void tilemap_bg_reset(u8 bg_cols, u8 bg_rows, u16 backdrop_ng);
void tilemap_bg_invalidate_window(void);

void tilemap_bg_set_cell(u8 cx, u8 cy, u16 asset_id, u8 hflip, u8 coll_2bit);
void tilemap_bg_set_visual_only(u8 cx, u8 cy, u16 asset_id, u8 hflip);
void tilemap_bg_fill_coll_rect_16(u8 tx0, u8 ty0, u8 tw, u8 th, u8 coll_val);
void tilemap_bg_set_hut_footprint(u8 cx, u8 cy, u16 hut_asset_id);

void tilemap_bg_render(s16 cam_x, s16 cam_y);

static inline u8 tilemap_get_coll_px(s16 wx, s16 wy) {
    u16 tx = (u16)wx >> 4, ty = (u16)wy >> 4;
    if (wx < 0 || wy < 0 || tx >= (u16)g_zone_coll_cols || ty >= (u16)g_zone_coll_rows) return COLL_WALL;
    return (u8)(tile_collision_map[ty][tx] & COLL_SOLID_MASK);
}

static inline u8 tilemap_blocks_move_px(s16 wx, s16 wy) {
    return (u8)(tilemap_get_coll_px(wx, wy) != COLL_GROUND);
}

static inline u8 tilemap_blocks_bullet_px(s16 wx, s16 wy) {
    return (u8)(tilemap_get_coll_px(wx, wy) == COLL_WALL);
}

#endif /* HUNTER_TILEMAP_BG_H */
