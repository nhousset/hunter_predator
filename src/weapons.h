/*
 * weapons.h — Tirs Rapides (9..12 px/f), Sprites Composites Cumulables (LV.1..5), Grenades & Mines
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_WEAPONS_H
#define HUNTER_WEAPONS_H

#include "neogeo_hw.h"

#define MAX_PLAYER_BULLETS      28u
#define MAX_LOOT_ITEMS          24u
#define MAX_AUTO_MINES          6u

#define MAGNET_RADIUS_BASE      160
#define MAGNET_RADIUS_PICKUP    16

void weapons_init(void);
void weapons_update(void);
void weapons_render_ground(s16 cam_x, s16 cam_y);
void weapons_render(s16 cam_x, s16 cam_y);
void weapons_render_fx(s16 cam_x, s16 cam_y);

void weapons_fire_angle32(s16 px, s16 py, u8 angle32, u8 dmg, u8 pierce, u8 is_explosive);
void weapons_spawn_anna_flare(s16 px, s16 py);
void weapons_drop_dog_tag(s16 wx, s16 wy, s8 offset_x);

u8   weapons_get_active_bullets(void);
u8   weapons_get_active_loot(void);

#endif /* HUNTER_WEAPONS_H */
