/*
 * proc_map.h — Grandes Clairières Ouvertes 3072x2048 (192x128), Murs Palmiers Fixes [1..64] & Collisions Inline O(1)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_PROC_MAP_H
#define HUNTER_PROC_MAP_H

#include "neogeo_hw.h"

#define WORLD_MAP_COLS      192u
#define WORLD_MAP_ROWS      128u
#define METATILE_PX         16
#define METATILE_SHIFT      4u

#define WORLD_WIDTH_PX      3072
#define WORLD_HEIGHT_PX     2048

#define CAM_MAX_X           2752    /* 3072 - 320 */
#define CAM_MAX_Y           1824    /* 2048 - 224 */

#define ARENA_COUNT         6u

#define TILE_GROUND         0u
#define TILE_SOLID          1u
#define TILE_MUD            2u
#define TILE_WATER          3u
#define TILE_RAVINE         4u
#define TILE_BRIDGE         5u

#define MT_JUNGLE_0         0u
#define MT_JUNGLE_1         1u
#define MT_JUNGLE_2         2u
#define MT_JUNGLE_3         3u
#define MT_DIRT_0           4u
#define MT_DIRT_1           5u
#define MT_DIRT_2           6u
#define MT_CRATER_0         7u
#define MT_MUD_0            8u
#define MT_MUD_1            9u
#define MT_WATER_0          10u
#define MT_WATER_1          11u
#define MT_CLIFF_TOP        12u
#define MT_CLIFF_MID        13u
#define MT_CLIFF_MOS        14u
#define MT_RAV_LEFT         15u
#define MT_RAV_RIGHT        16u
#define MT_RAV_TOP          17u
#define MT_RAV_ABYSS        18u
#define MT_BR_SUSP          19u
#define MT_BR_TRUNK         20u
#define MT_COUNT            21u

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

extern u8        g_world_map[WORLD_MAP_ROWS][WORLD_MAP_COLS];
extern const u8  g_metatile_attr[MT_COUNT];

void proc_map_init_tables(void);
void proc_map_generate(u16 seed_mix);
const dungeon_info_t *proc_map_get_info(void);

static inline u8 map_get_attr_tile(s16 tx, s16 ty) {
    u8 mt;
    if ((u16)tx >= WORLD_MAP_COLS || (u16)ty >= WORLD_MAP_ROWS) return TILE_SOLID;
    mt = g_world_map[(u16)ty][(u16)tx];
    return (mt < MT_COUNT) ? g_metatile_attr[mt] : TILE_GROUND;
}

static inline u8 map_get_attr_px(s16 wx, s16 wy) {
    if ((u16)wx >= (u16)WORLD_WIDTH_PX || (u16)wy >= (u16)WORLD_HEIGHT_PX) return TILE_SOLID;
    return g_metatile_attr[g_world_map[(u16)wy >> 4][(u16)wx >> 4]];
}

static inline u8 map_blocks_move_px(s16 wx, s16 wy) {
    u8 mt;
    if ((u16)wx >= (u16)WORLD_WIDTH_PX || (u16)wy >= (u16)WORLD_HEIGHT_PX) return 1u;
    mt = g_world_map[(u16)wy >> 4][(u16)wx >> 4];
    return (u8)((u8)(mt - MT_CLIFF_TOP) <= (u8)(MT_RAV_ABYSS - MT_CLIFF_TOP));
}

static inline u8 map_blocks_bullet_px(s16 wx, s16 wy) {
    u8 mt;
    if ((u16)wx >= (u16)WORLD_WIDTH_PX || (u16)wy >= (u16)WORLD_HEIGHT_PX) return 1u;
    mt = g_world_map[(u16)wy >> 4][(u16)wx >> 4];
    return (u8)((u8)(mt - MT_CLIFF_TOP) <= (u8)(MT_CLIFF_MOS - MT_CLIFF_TOP));
}

u8   map_aabb_hits_solid(s16 left, s16 top, s16 right, s16 bottom);
u8   map_sample_foot_terrain(s16 center_x, s16 foot_y);

void proc_map_render_ground(s16 cam_x, s16 cam_y);
void proc_map_render_walls(s16 cam_x, s16 cam_y);

#endif /* HUNTER_PROC_MAP_H */
