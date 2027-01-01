/*
 * biomes.h — Campagne en 3 Biomes 100% Continus + Props Sprites [slots 22..75] (Style Shock Troopers)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_BIOMES_H
#define HUNTER_BIOMES_H

#include "neogeo_hw.h"
#include "proc_map.h"

#define BIOME_ZONE1_CANYON      0u  /* 640x960  (40x60) : Canyon continu, 2 ponts obliques, Tunnel Nord */
#define BIOME_ZONE2_VILLAGE     1u  /* 768x1024 (48x64) : Rivière + 2 ponts, 3 esplanades, cabanes, SOS */
#define BIOME_ZONE3_SANCTUARY   2u  /* 640x960  (40x60) : Escalier, arène circulaire, Tête Monumentale  */
#define BIOME_COUNT             3u

void biomes_build_zone(u8 zone_0_2, u8 preset_seed, dungeon_info_t *out_info);
void biomes_render_decor_props(s16 cam_x, s16 cam_y);

u8   biomes_get_current_zone(void);
u8   biomes_get_preset(void);
u8   biomes_get_enemy_cap(void);
u8   biomes_is_pure_predator_zone(void);
u8   biomes_zone_has_hostages(void);

u8   biomes_check_zone_exit(s16 pl_x, s16 pl_y);
void biomes_get_hostage_pos(u8 idx, u8 total_req, s16 *out_wx, s16 *out_wy);
void biomes_project_radar_xy(s16 wx, s16 wy, s16 *out_dx_0_48, s16 *out_dy_0_30);

#endif /* HUNTER_BIOMES_H */
