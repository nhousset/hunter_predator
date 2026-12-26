/*
 * palm_grid.h — Grille O(1) (128x64) de 350+ Palmiers Destructibles & Couvert Tramé
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_PALM_GRID_H
#define HUNTER_PALM_GRID_H

#include "neogeo_hw.h"

#define PALM_COLS           128u    /* 4096 / 32 px */
#define PALM_ROWS           64u     /* 2048 / 32 px */
#define PALM_CELL_SHIFT     5u

#define PALM_ST_NONE        0u
#define PALM_ST_INTACT_4    1u      /* 4 PV : Couronne intacte (COUVERT tramé possible) */
#define PALM_ST_INTACT_3    2u      /* 3 PV : Couronne intacte */
#define PALM_ST_RIDDLED_2   3u      /* 2 PV : Tronc criblé fumant */
#define PALM_ST_RIDDLED_1   4u      /* 1 PV : Tronc criblé critique */
#define PALM_ST_FALLING     5u      /* Chute animée en 4 frames */
#define PALM_ST_STUMP       6u      /* Souche éclatée permanente */

void palm_grid_generate(void);
void palm_grid_update(void);
void palm_grid_render(s16 cam_x, s16 cam_y, s16 pl_x, s16 pl_y);

u8   palm_grid_is_under_intact(s16 px, s16 py);
u8   palm_grid_aabb_hits_trunk(s16 left, s16 top, s16 right, s16 bottom);
void palm_grid_push_circle(s32 *io_fx_fp, s32 *io_fy_fp, s16 rad_px);
u8   palm_grid_hit_bullet(s16 bx, s16 by, u8 dmg);
void palm_grid_blast_aoe(s16 cx, s16 cy, s16 radius_m);
u16  palm_grid_get_total_spawned(void);

#endif /* HUNTER_PALM_GRID_H */
