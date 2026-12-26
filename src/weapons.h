/*
 * weapons.h — Arsenal Automatique Cumulatif Haute Cadence (6 Armes Simultanées LV.1..5)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_WEAPONS_H
#define HUNTER_WEAPONS_H

#include "neogeo_hw.h"

#define MAX_PLAYER_BULLETS      40u
#define MAX_LOOT_ITEMS          48u

#define MAGNET_RADIUS_COMFORT   52
#define MAGNET_RADIUS_UNLOCKED  136
#define MAGNET_RADIUS_PICKUP    28

void weapons_init(void);
void weapons_update(void);
void weapons_render_ground(s16 cam_x, s16 cam_y);
void weapons_render(s16 cam_x, s16 cam_y);
void weapons_render_fx(s16 cam_x, s16 cam_y);

void weapons_fire_angle32(s16 px, s16 py, u8 angle32, u8 dmg, u8 pierce, u8 is_explosive);
void weapons_spawn_anna_flare(s16 px, s16 py);
void weapons_drop_dog_tag(s16 wx, s16 wy, s8 offset_x);
void weapons_drop_dog_tag_ex(s16 wx, s16 wy, u8 is_gold);
void weapons_spawn_plasma_spark(s16 wx, s16 wy);

/* Sous-système d'arsenal secondaire (Taillade Machette, Couteaux Orbitaux, Mortier Ciblé) */
void arsenal_fx_init(void);
void arsenal_fx_update(s8 primary_target);
void arsenal_fx_render_ground(s16 cam_x, s16 cam_y);
void arsenal_fx_render_sorted(s16 cam_x, s16 cam_y);
void arsenal_fx_render_air(s16 cam_x, s16 cam_y);
u8   weapons_get_rack_level(u8 slot_0_5);

u8   weapons_get_active_bullets(void);
u8   weapons_get_active_loot(void);

#endif /* HUNTER_WEAPONS_H */
