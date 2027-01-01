/*
 * proc_map.c — Façade Campagne 3 Zones Fixes sur Moteur Tuilé LSPC2 (src/tilemap_bg.c + src/biomes.c)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "proc_map.h"
#include "biomes.h"
#include "tilemap_bg.h"
#include "math_rng.h"

static dungeon_info_t g_dinfo;

void proc_map_init_tables(void) {}

void proc_map_load_zone(u8 zone_0_2, u16 seed_mix) {
    if (seed_mix != 0u) (void)rng_u16();
    biomes_build_zone(zone_0_2, (u8)(seed_mix & 1u), &g_dinfo);
}

void proc_map_generate(u16 seed_mix) {
    proc_map_load_zone(BIOME_ZONE1_CANYON, seed_mix);
}

const dungeon_info_t *proc_map_get_info(void) { return &g_dinfo; }

u8 map_aabb_hits_solid(s16 left, s16 top, s16 right, s16 bottom) {
    s16 tx0, ty0, tx1, ty1, ty, tx;
    if (left < 0 || top < 0 || right >= g_zone_width_px || bottom >= g_zone_height_px) return 1u;
    tx0 = (s16)((u16)left >> 4);  ty0 = (s16)((u16)top >> 4);
    tx1 = (s16)((u16)right >> 4); ty1 = (s16)((u16)bottom >> 4);
    for (ty = ty0; ty <= ty1; ty++) {
        for (tx = tx0; tx <= tx1; tx++) {
            if ((tile_collision_map[(u16)ty][(u16)tx] & COLL_SOLID_MASK) != COLL_GROUND) return 1u;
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

void proc_map_render_walls(s16 cam_x, s16 cam_y) {
    /* Rendu différentiel 60 FPS dans slots [1..80] via la Fenêtre Matérielle Glissante LSPC2 ! */
    tilemap_bg_render(cam_x, cam_y);
}

void proc_map_render_ground(s16 cam_x, s16 cam_y) {
    /* Zéro seconde couche de décor opaque superposée (< 80 sprites/scanline garantis !) */
    (void)cam_x;
    (void)cam_y;
}
