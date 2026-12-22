/*
 * proc_map.h — Donjon de Jungle Procédural 4096x2048 (256x128), Crevasse, Pont & Zéro Cul-de-Sac
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_PROC_MAP_H
#define HUNTER_PROC_MAP_H

#include "neogeo_hw.h"

#define WORLD_MAP_COLS      256u
#define WORLD_MAP_ROWS      128u
#define METATILE_PX         16
#define METATILE_SHIFT      4u

#define WORLD_WIDTH_PX      4096
#define WORLD_HEIGHT_PX     2048

#define CAM_MAX_X           3776    /* 4096 - 320 */
#define CAM_MAX_Y           1824    /* 2048 - 224 */

/* Meta-block grid: 16x8 blocks of 16x16 tiles (256x256 px per block) */
#define MB_COLS             16u
#define MB_ROWS             8u
#define ARENA_COUNT         5u

/* Collision & terrain attributes */
#define TILE_GROUND         0u
#define TILE_SOLID          1u      /* Montagnes : bloque marche ET balles */
#define TILE_MUD            2u      /* Boue      : camouflage thermique    */
#define TILE_WATER          3u      /* Ruisseau  : lave la boue            */
#define TILE_RAVINE         4u      /* Crevasse  : bloque marche, balles traversent ! */
#define TILE_BRIDGE         5u      /* Pont      : franchit la crevasse    */

/* Metatile visual IDs (0..20) mapped to multi-palette CROM assets */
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
extern u16       g_metatile_crom_tile[MT_COUNT];
extern u16       g_metatile_scb1_pal[MT_COUNT];

void proc_map_init_tables(void);
void proc_map_generate(u16 seed_mix);
const dungeon_info_t *proc_map_get_info(void);

u8   map_get_attr_tile(s16 tx, s16 ty);
u8   map_get_attr_px(s16 wx, s16 wy);
u8   map_blocks_move_px(s16 wx, s16 wy);
u8   map_blocks_bullet_px(s16 wx, s16 wy);
u8   map_aabb_hits_solid(s16 left, s16 top, s16 right, s16 bottom);
u8   map_sample_foot_terrain(s16 center_x, s16 foot_y);

void proc_map_render_landmarks(s16 cam_x, s16 cam_y);

#endif /* HUNTER_PROC_MAP_H */
