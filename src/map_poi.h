/*
 * map_poi.h — 4-Biome 1024x1024 World Map, Points of Interest (pois[8]) & HUD Arrows
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#ifndef HUNTER_MAP_POI_H
#define HUNTER_MAP_POI_H

#include <ngdevkit/types.h>

#define WORLD_MAP_COLS      64u
#define WORLD_MAP_ROWS      64u
#define METATILE_PX         16
#define METATILE_SHIFT      4u

#define WORLD_WIDTH_PX      1024
#define WORLD_HEIGHT_PX     1024

#define CAM_MAX_X           800     /* 1024 - 224 */
#define CAM_MAX_Y           704     /* 1024 - 320 */

/* Terrain collision attributes */
#define TILE_GROUND         0u
#define TILE_SOLID          1u
#define TILE_MUD            2u
#define TILE_WATER          3u

/* Visual metatile IDs stored in world_map[64][64] */
#define MT_JUNGLE           0u
#define MT_DIRT             1u
#define MT_BRIDGE           2u
#define MT_TREE             3u
#define MT_ROCK             4u
#define MT_MUD              5u
#define MT_WATER            6u
#define MT_COUNT            7u

/* Point of Interest (POI) pool & types */
#define MAX_POIS            8u
#define POI_HOSTAGE         0u  /* Contact rescue: +5000 pts, +50 Overdrive */
#define POI_SUPPLY_DROP     1u  /* Radio drop (25s TTL, hold 5s=300f): buff + heal + tags */
#define POI_GREEN_BLOOD     2u  /* Alien blood clue -> spawns Elite Predator (+50 tags) */
#define POI_CHOPPER_LZ      3u  /* Extraction Huey helicopter (active during 09:40 sprint) */

typedef struct {
    s16 wx, wy;
    u16 ttl;            /* Remaining active frames (0xFFFF = permanent until claimed) */
    u16 hold_progress;  /* Frames player held zone (0..300 for POI_SUPPLY_DROP) */
    u8  kind;
    u8  active;
} PointOfInterest;

extern const u16 world_map[WORLD_MAP_ROWS][WORLD_MAP_COLS];
extern const u8  g_metatile_attr[MT_COUNT];
extern const u16 g_metatile_crom_tile[MT_COUNT];
extern const u16 g_metatile_scb1_pal[MT_COUNT];

u8 map_get_attr_tile(s16 tx, s16 ty);
u8 map_get_attr_px(s16 wx, s16 wy);
u8 map_aabb_hits_solid(s16 left, s16 top, s16 right, s16 bottom);
u8 map_sample_foot_terrain(s16 center_x, s16 foot_y);

/* POI Exploration lifecycle */
void map_poi_init(void);
void map_poi_spawn(u8 kind, s16 wx, s16 wy, u16 ttl);
void map_poi_activate_chopper(s16 wx, s16 wy);
u8   map_poi_update(s16 px, s16 py, u8 *out_chopper_extracted);
void map_poi_render(s16 cam_x, s16 cam_y);
void map_poi_draw_hud_arrows(s16 cam_x, s16 cam_y, u8 blink_tick);

/* Active temporary weapon buff timer granted by Supply Drop / Minigun Crate */
u16  map_poi_get_weapon_buff_timer(void);

#endif /* HUNTER_MAP_POI_H */
