/*
 * map_poi.h — Carte 1024x1024 à 4 Biomes, Objectifs (pois[8]) & Flèches HUD Françaises
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#ifndef HUNTER_MAP_POI_H
#define HUNTER_MAP_POI_H

#include "neogeo_hw.h"

#define WORLD_MAP_COLS      64u
#define WORLD_MAP_ROWS      64u
#define METATILE_PX         16
#define METATILE_SHIFT      4u

#define WORLD_WIDTH_PX      1024
#define WORLD_HEIGHT_PX     1024

#define CAM_MAX_X           704     /* 1024 - 320 */
#define CAM_MAX_Y           800     /* 1024 - 224 */

#define TILE_GROUND         0u
#define TILE_SOLID          1u
#define TILE_MUD            2u
#define TILE_WATER          3u

#define MT_JUNGLE           0u
#define MT_DIRT             1u
#define MT_BRIDGE           2u
#define MT_TREE             3u
#define MT_ROCK             4u
#define MT_MUD              5u
#define MT_WATER            6u
#define MT_COUNT            7u

#define MAX_POIS            8u
#define POI_HOSTAGE         0u
#define POI_SUPPLY_DROP     1u
#define POI_GREEN_BLOOD     2u
#define POI_CHOPPER_LZ      3u

typedef struct {
    s16 wx, wy;
    u16 ttl;
    u16 hold_progress;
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

void map_poi_init(void);
void map_poi_spawn(u8 kind, s16 wx, s16 wy, u16 ttl);
void map_poi_activate_chopper(s16 wx, s16 wy);
u8   map_poi_update(s16 px, s16 py, u8 *out_chopper_extracted);
void map_poi_render(s16 cam_x, s16 cam_y);
void map_poi_draw_hud_arrows(s16 cam_x, s16 cam_y, u8 blink_tick);
u16  map_poi_get_weapon_buff_timer(void);

#endif /* HUNTER_MAP_POI_H */
