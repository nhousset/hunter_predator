/*
 * weapons.h — Armes Automatiques des 5 Commandos, Grenades/Fusées & Aimant à Plaques
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#ifndef HUNTER_WEAPONS_H
#define HUNTER_WEAPONS_H

#include "neogeo_hw.h"

#define MAX_PLAYER_BULLETS      24u
#define MAX_LOOT_ITEMS          32u

#define MAGNET_RADIUS_BASE      180
#define MAGNET_RADIUS_PICKUP    14

void weapons_init(void);
void weapons_update(void);
void weapons_render(s16 cam_x, s16 cam_y);

void weapons_fire_angle32(s16 px, s16 py, u8 angle32, u8 dmg, u8 pierce, u8 is_explosive);
void weapons_spawn_anna_flare(s16 px, s16 py);
void weapons_drop_dog_tag(s16 wx, s16 wy, s8 offset_x);

u8   weapons_get_active_bullets(void);
u8   weapons_get_active_loot(void);

#endif /* HUNTER_WEAPONS_H */
