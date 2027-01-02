/*
 * bg_scroll.h — Moteur Matériel de Scrolling Continu LSPC2 en 21 x 16 Tuiles (Slots 1..21, 50-60 FPS)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_BG_SCROLL_H
#define HUNTER_BG_SCROLL_H

#include "neogeo_hw.h"

#define BG_SCROLL_FIRST_SLOT    1u
#define BG_SCROLL_COLS          21u
#define BG_SCROLL_MAX_SLOT      21u
#define BG_SCROLL_TILES_TALL    16u
#define BG_SCROLL_CROP_TALL     11u

void bg_scroll_load_biome(u8 biome_0_2);
void bg_scroll_invalidate(void);
void bg_scroll_clear_frame(void);
void bg_scroll_set_hud_crop(u8 crop_active);
u8   bg_scroll_stage(s16 cam_x, s16 cam_y);
u8   bg_scroll_commit_vblank(u8 bg_enabled);

#endif /* HUNTER_BG_SCROLL_H */
