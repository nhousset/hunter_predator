/*
 * camera.c — Deadzone Centrale 16x12 px Synchrone 24.8 Zéro-Jitter façon Shock Troopers
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 *
 * Quand le joueur pousse le bord de la deadzone 16x12 px (+-8 px X, +-6 px Y),
 * la caméra avance exactement du même delta sous-pixel 24.8 (dx, dy) que le joueur :
 * en course continue, la distance écran joueur-caméra ne vibre jamais d'1 seul pixel !
 */

#include "camera.h"
#include "player.h"
#include "proc_map.h"
#include "destructibles.h"
#include "video.h"

#define CAM_HALF_W_FP           ((SCREEN_W >> 1) * FP_ONE)
#define CAM_HALF_H_FP           (((VP_PLAY_Y0 + VP_PLAY_Y1) >> 1) * FP_ONE)
#define CAM_DEADZONE_HALF_X_FP  (8 * FP_ONE)   /* 16 px de largeur totale */
#define CAM_DEADZONE_HALF_Y_FP  (6 * FP_ONE)   /* 12 px de hauteur totale */
#define CAM_MAX_X_FP            ((s32)CAM_MAX_X << FP_SHIFT)
#define CAM_MAX_Y_FP            ((s32)CAM_MAX_Y << FP_SHIFT)

static camera_state_t g_cam;

static s32 clamp_fp(s32 v, s32 hi) {
    if (v < 0) return 0;
    if (v > hi) return hi;
    return v;
}

void camera_snap(s32 player_x_fp, s32 player_y_fp) {
    g_cam.look_x_fp = 0;
    g_cam.look_y_fp = 0;
    g_cam.x_fp = clamp_fp(player_x_fp - CAM_HALF_W_FP, CAM_MAX_X_FP);
    g_cam.y_fp = clamp_fp(player_y_fp - CAM_HALF_H_FP, CAM_MAX_Y_FP);
    g_cam.px = FP_TO_PX(g_cam.x_fp);
    g_cam.py = FP_TO_PX(g_cam.y_fp);
}

void camera_update(s32 player_x_fp, s32 player_y_fp, s8 move_dx, s8 move_dy) {
    s32 center_x_fp = g_cam.x_fp + CAM_HALF_W_FP;
    s32 center_y_fp = g_cam.y_fp + CAM_HALF_H_FP;
    s32 rel_x = player_x_fp - center_x_fp;
    s32 rel_y = player_y_fp - center_y_fp;
    (void)move_dx;
    (void)move_dy;

    /* Verrouillage sous-pixel exact sur le bord poussé de la deadzone 16x12 px */
    if (rel_x > CAM_DEADZONE_HALF_X_FP) {
        g_cam.x_fp = player_x_fp - (CAM_HALF_W_FP + CAM_DEADZONE_HALF_X_FP);
    } else if (rel_x < -CAM_DEADZONE_HALF_X_FP) {
        g_cam.x_fp = player_x_fp - (CAM_HALF_W_FP - CAM_DEADZONE_HALF_X_FP);
    }

    if (rel_y > CAM_DEADZONE_HALF_Y_FP) {
        g_cam.y_fp = player_y_fp - (CAM_HALF_H_FP + CAM_DEADZONE_HALF_Y_FP);
    } else if (rel_y < -CAM_DEADZONE_HALF_Y_FP) {
        g_cam.y_fp = player_y_fp - (CAM_HALF_H_FP - CAM_DEADZONE_HALF_Y_FP);
    }

    g_cam.x_fp = clamp_fp(g_cam.x_fp, CAM_MAX_X_FP);
    g_cam.y_fp = clamp_fp(g_cam.y_fp, CAM_MAX_Y_FP);
    g_cam.px = FP_TO_PX(g_cam.x_fp);
    g_cam.py = FP_TO_PX(g_cam.y_fp);
}

void camera_get_render_px(s16 *out_cam_x, s16 *out_cam_y) {
    s16 shx = 0, shy = 0, rx, ry;
    traps_get_camera_shake(&shx, &shy);
    rx = (s16)(g_cam.px + shx);
    ry = (s16)(g_cam.py + shy);
    if (rx < 0) rx = 0; else if (rx > CAM_MAX_X) rx = CAM_MAX_X;
    if (ry < 0) ry = 0; else if (ry > CAM_MAX_Y) ry = CAM_MAX_Y;
    *out_cam_x = rx;
    *out_cam_y = ry;
}

const camera_state_t *camera_get(void) {
    return &g_cam;
}
