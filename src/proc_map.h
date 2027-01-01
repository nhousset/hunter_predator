/*
 * proc_map.h — Façade Campagne 3 Zones sur Moteur LSPC2 tilemap_bg & Collisions 2-Bits O(1)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_PROC_MAP_H
#define HUNTER_PROC_MAP_H

#include "neogeo_hw.h"
#include "tilemap_bg.h"

#define WORLD_MAP_COLS      g_zone_coll_cols
#define WORLD_MAP_ROWS      g_zone_coll_rows
#define METATILE_PX         16
#define METATILE_SHIFT      4u

#define WORLD_WIDTH_PX      g_zone_width_px
#define WORLD_HEIGHT_PX     g_zone_height_px

#define CAM_MAX_X           g_zone_cam_max_x
#define CAM_MAX_Y           g_zone_cam_max_y

#define ARENA_COUNT         6u

#define TILE_GROUND         0u
#define TILE_SOLID          1u
#define TILE_MUD            2u
#define TILE_WATER          3u
#define TILE_RAVINE         4u
#define TILE_BRIDGE         5u

typedef struct {
    s16 spawn_x, spawn_y;
    s16 bridge_x, bridge_y;
    s16 boss_x, boss_y;
    s16 heli_lz_x, heli_lz_y;
    s16 arena_cx[ARENA_COUNT];
    s16 arena_cy[ARENA_COUNT];
    u8  bridge_is_trunk;
    u8  bfs_verified;
} dungeon_info_t;

void proc_map_init_tables(void);
void proc_map_generate(u16 seed_mix);
void proc_map_load_zone(u8 zone_0_2, u16 seed_mix);
const dungeon_info_t *proc_map_get_info(void);

static inline u8 map_get_attr_tile(s16 tx, s16 ty) {
    u8 raw, c2;
    if (tx < 0 || ty < 0 || (u16)tx >= (u16)g_zone_coll_cols || (u16)ty >= (u16)g_zone_coll_rows) return TILE_SOLID;
    raw = tile_collision_map[(u16)ty][(u16)tx];
    c2 = (u8)(raw & COLL_SOLID_MASK);
    if (c2 == COLL_WALL) return TILE_SOLID;
    if (c2 == COLL_VOID) return TILE_RAVINE;
    if ((raw & COLL_SURF_WATER) != 0u) return TILE_WATER;
    if ((raw & COLL_SURF_MUD) != 0u)   return TILE_MUD;
    return TILE_GROUND;
}

static inline u8 map_get_attr_px(s16 wx, s16 wy) {
    if (wx < 0 || wy < 0 || wx >= g_zone_width_px || wy >= g_zone_height_px) return TILE_SOLID;
    return map_get_attr_tile((s16)((u16)wx >> 4), (s16)((u16)wy >> 4));
}

static inline u8 map_blocks_move_px(s16 wx, s16 wy) {
    return tilemap_blocks_move_px(wx, wy);
}

static inline u8 map_blocks_bullet_px(s16 wx, s16 wy) {
    return tilemap_blocks_bullet_px(wx, wy);
}

u8   map_aabb_hits_solid(s16 left, s16 top, s16 right, s16 bottom);
u8   map_sample_foot_terrain(s16 center_x, s16 foot_y);

void proc_map_render_ground(s16 cam_x, s16 cam_y);
void proc_map_render_walls(s16 cam_x, s16 cam_y);

#endif /* HUNTER_PROC_MAP_H */
