/*
 * biomes.h — Campagne Structurée en 3 Zones Fixes (Canyon -> Village -> Sanctuaire Predator)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_BIOMES_H
#define HUNTER_BIOMES_H

#include "neogeo_hw.h"
#include "proc_map.h"

#define BIOME_ZONE1_CANYON      0u  /* 1024x1792 : Canyon, 2 ponts suspendus, Arche Tunnel Nord */
#define BIOME_ZONE2_VILLAGE     1u  /* 1792x1792 : Village pavé, rivière + 2 ponts, cabanes, SOS*/
#define BIOME_ZONE3_SANCTUARY   2u  /* 1280x1536 : Sanctuaire 100% Predators + Tête Monumentale */
#define BIOME_COUNT             3u

void biomes_build_zone(u8 zone_0_2, u8 preset_seed, dungeon_info_t *out_info);

u8   biomes_get_current_zone(void);
u8   biomes_get_preset(void);
u8   biomes_get_enemy_cap(void);
u8   biomes_is_pure_predator_zone(void);
u8   biomes_zone_has_hostages(void);

u8   biomes_check_zone_exit(s16 pl_x, s16 pl_y);
void biomes_get_hostage_pos(u8 idx, u8 total_req, s16 *out_wx, s16 *out_wy);
void biomes_project_radar_xy(s16 wx, s16 wy, s16 *out_dx_0_48, s16 *out_dy_0_30);

#endif /* HUNTER_BIOMES_H */
