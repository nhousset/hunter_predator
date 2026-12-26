/*
 * gore_fx.h — Système de Sang Massif façon Metal Slug 3 (Gerbes, Geysers & Mares Ring-Buffer O(1))
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_GORE_FX_H
#define HUNTER_GORE_FX_H

#include "neogeo_hw.h"

#define GORE_MAX_PUDDLES    24u
#define GORE_MAX_BURSTS     20u

/* 90 frames sous le cadavre (1.5 s) + 240 frames supplémentaires au sol (4.0 s) = 330 frames */
#define GORE_PUDDLE_TTL     330u

void gore_fx_init(void);
void gore_fx_update(void);

/* Impact non-létal : gerbe directionnelle 16x16 (5 frames rouge vif ou 4 frames vert fluo Predator) */
void gore_fx_on_hit(s16 wx, s16 wy, u8 hflip, u8 is_alien);

/* Coup fatal : Geyser vertical 32x32 + 2 gerbes latérales décalées (0f & 10f) + Mare au sol */
void gore_fx_on_kill(s16 wx, s16 wy, u8 is_alien, u8 is_heavy_gore);

/* Couche 1 (Sol, SOUS les ombres, personnages et Plaques Militaires !) */
void gore_fx_render_puddles(s16 cam_x, s16 cam_y);

/* Couche 5 (Aérien, PAR-DESSUS les ennemis !) */
void gore_fx_render_bursts(s16 cam_x, s16 cam_y);

#endif /* HUNTER_GORE_FX_H */
