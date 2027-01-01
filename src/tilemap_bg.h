/*
 * tilemap_bg.h — Grille de Collision 16x16 Calée sur les 3 Cartes Continues & Façade Rendu Fond+Props
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_TILEMAP_BG_H
#define HUNTER_TILEMAP_BG_H

#include "neogeo_hw.h"

/* Dimensions max : Biome 1 (40x60 = 640x960), Biome 2 (48x64 = 768x1024), Biome 3 (40x60 = 640x960) */
#define COLL_MAX_COLS           48u
#define COLL_MAX_ROWS           64u

/*
 * Table de collision solide 2-bits en O(1) (tile_collision_map[y][x] & 3u) :
 *   0 = Sol praticable / Route / Pont
 *   1 = Vide / Gouffre / Rivière turquoise (infranchissable hors Pont ; les balles passent !)
 *   2 = Mur solide (Falaise, Cabane, Palissade, Sacs de sable, Arbres, Tête Monumentale)
 */
#define COLL_GROUND             0u
#define COLL_VOID               1u
#define COLL_WALL               2u
#define COLL_SOLID_MASK         0x03u

#define COLL_SURF_MUD           0x04u
#define COLL_SURF_WATER         0x08u

extern u8  tile_collision_map[COLL_MAX_ROWS][COLL_MAX_COLS];

extern s16 g_zone_width_px;
extern s16 g_zone_height_px;
extern s16 g_zone_cam_max_x;
extern s16 g_zone_cam_max_y;
extern u8  g_zone_coll_cols;
extern u8  g_zone_coll_rows;

void tilemap_bg_init_dims(u8 coll_cols, u8 coll_rows, u16 backdrop_ng);
void tilemap_bg_invalidate_window(void);
void tilemap_bg_fill_coll_rect_16(u8 tx0, u8 ty0, u8 tw, u8 th, u8 coll_val);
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
