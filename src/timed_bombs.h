/*
 * timed_bombs.h — Bombes C4 & Grenades Ramassables à Déclenchement Différé Automatique (120f)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_TIMED_BOMBS_H
#define HUNTER_TIMED_BOMBS_H

#include "neogeo_hw.h"

#define MAX_BOMB_PICKUPS        8u
#define MAX_ARMED_BOMBS         6u
#define MAX_C4_MEGA_BLASTS      4u
#define C4_COUNTDOWN_FRAMES     120u
#define C4_BLAST_RADIUS_PX      88

void timed_bombs_init(void);
void timed_bombs_try_drop(s16 wx, s16 wy, u8 chance_256, u8 is_c4_pack);
void timed_bombs_spawn_c4_rain(u8 count);
void timed_bombs_update(void);
void timed_bombs_render(s16 cam_x, s16 cam_y);
void timed_bombs_render_fx(s16 cam_x, s16 cam_y);

#endif /* HUNTER_TIMED_BOMBS_H */
