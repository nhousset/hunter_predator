/*
 * camera.h — Caméra Lissée en Virgule Fixe 24.8 avec Look-Ahead Doux (+16 px)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_CAMERA_H
#define HUNTER_CAMERA_H

#include "neogeo_hw.h"

typedef struct {
    s32 x_fp;
    s32 y_fp;
    s32 look_x_fp;
    s32 look_y_fp;
    s16 px;
    s16 py;
} camera_state_t;

void camera_snap(s32 player_x_fp, s32 player_y_fp);
void camera_update(s32 player_x_fp, s32 player_y_fp, s8 move_dx, s8 move_dy);
void camera_get_render_px(s16 *out_cam_x, s16 *out_cam_y);
const camera_state_t *camera_get(void);

#endif /* HUNTER_CAMERA_H */
