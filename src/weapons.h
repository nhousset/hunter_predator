/*
 * weapons.h — 5-Hero Auto-Weapons, Grenades/Flares & Dog Tag Auto-Magnet
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#ifndef HUNTER_WEAPONS_H
#define HUNTER_WEAPONS_H

#include <ngdevkit/types.h>

#define MAX_PLAYER_BULLETS      24u
#define MAX_LOOT_ITEMS          32u

#define MAGNET_RADIUS_BASE      180     /* Wide pull radius when Button A is held */
#define MAGNET_RADIUS_PICKUP    14      /* Passive contact pickup radius */

void weapons_init(void);
void weapons_update(void);
void weapons_render(s16 cam_x, s16 cam_y);

/* Spawn helpers used by squad Overdrives, Anna auto-flare, and enemy drops */
void weapons_fire_angle32(s16 px, s16 py, u8 angle32, u8 dmg, u8 pierce, u8 is_explosive);
void weapons_spawn_anna_flare(s16 px, s16 py);
void weapons_drop_dog_tag(s16 wx, s16 wy, s8 offset_x);

u8   weapons_get_active_bullets(void);
u8   weapons_get_active_loot(void);

#endif /* HUNTER_WEAPONS_H */
