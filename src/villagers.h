/*
 * villagers.h — Villageois Vietnamiens en Fuite (Lâchent Plaques de Soldat)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_VILLAGERS_H
#define HUNTER_VILLAGERS_H

#include "neogeo_hw.h"

#define MAX_VILLAGERS 6u

void villagers_init(void);
void villagers_update(void);
void villagers_render(s16 cam_x, s16 cam_y);
u8   villagers_hit_point(s16 wx, s16 wy, s16 rad, u8 dmg);

#endif /* HUNTER_VILLAGERS_H */
