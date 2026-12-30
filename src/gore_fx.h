/*
 * gore_fx.h — Système de Sang Instantané @ 60 FPS (Gerbes, Geysers & 16 Mares 16x16 O(1))
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_GORE_FX_H
#define HUNTER_GORE_FX_H

#include "neogeo_hw.h"

#define GORE_MAX_PUDDLES    16u
#define GORE_MAX_BURSTS     16u
#define GORE_PUDDLE_TTL     240u

void gore_fx_init(void);
void gore_fx_update(void);

/* Impact non-létal : gerbe directionnelle 16x16 (5 frames rouge vif ou 4 frames vert fluo Predator) */
void gore_fx_on_hit(s16 wx, s16 wy, u8 hflip, u8 is_alien);

/* Coup fatal : Geyser vertical 32x32 + gerbes latérales + Mare 16x16 (1 colonne LSPC2 fixe) */
void gore_fx_on_kill(s16 wx, s16 wy, u8 is_alien, u8 is_heavy_gore);

/* Slots fixes 65..80 (1 colonne LSPC2 chacun, SOUS les ombres, personnages et Plaques Militaires !) */
void gore_fx_render_puddles(s16 cam_x, s16 cam_y);

/* Couche aérienne (PAR-DESSUS les ennemis, remplace instantanément la silhouette abattue !) */
void gore_fx_render_bursts(s16 cam_x, s16 cam_y);

#endif /* HUNTER_GORE_FX_H */
