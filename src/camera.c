/*
 * camera.c — Suivi Amorti 24.8 ((target - cam) >> 3), Look-Ahead +16 px & Conversion Unique
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "camera.h"
#include "player.h"
#include "proc_map.h"
#include "destructibles.h"
#include "video.h"

/* +16 px look-ahead en marche cardinale, normalisé par 181/256 (~11.31 px) en diagonale */
#define CAM_LOOKAHEAD_FP        (16 * FP_ONE)
#define CAM_LOOKAHEAD_DIAG_FP   ((CAM_LOOKAHEAD_FP * 181) >> 8)
#define CAM_HALF_W_FP           ((SCREEN_W >> 1) * FP_ONE)
#define CAM_HALF_H_FP           ((SCREEN_H >> 1) * FP_ONE)
#define CAM_MAX_X_FP            ((s32)CAM_MAX_X << FP_SHIFT)
#define CAM_MAX_Y_FP            ((s32)CAM_MAX_Y << FP_SHIFT)

static camera_state_t g_cam;

static s32 clamp_fp(s32 v, s32 hi) {
    if (v < 0) return 0;
    if (v > hi) return hi;
    return v;
}

static s32 damp_step_shr3(s32 cur, s32 target) {
    s32 diff = target - cur;
    if (diff >= -3 && diff <= 3) return target;
    if (diff > 0) {
        s32 step = diff >> 3;
        return cur + ((step > 0) ? step : 1);
    } else {
        s32 step = (-diff) >> 3;
        return cur - ((step > 0) ? step : 1);
    }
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
    s32 mag_fp = (move_dx != 0 && move_dy != 0) ? CAM_LOOKAHEAD_DIAG_FP : CAM_LOOKAHEAD_FP;
    s32 want_lx = (s32)move_dx * mag_fp;
    s32 want_ly = (s32)move_dy * mag_fp;
    s32 target_x, target_y;

    /* Amorti doux de l'offset de look-ahead (+16 px dans la direction de marche) */
    g_cam.look_x_fp += (want_lx - g_cam.look_x_fp) >> 2;
    g_cam.look_y_fp += (want_ly - g_cam.look_y_fp) >> 2;

    target_x = clamp_fp(player_x_fp - CAM_HALF_W_FP + g_cam.look_x_fp, CAM_MAX_X_FP);
    target_y = clamp_fp(player_y_fp - CAM_HALF_H_FP + g_cam.look_y_fp, CAM_MAX_Y_FP);

    /* Suivi amorti en virgule fixe 24.8 : cam += (target - cam) >> 3 */
    g_cam.x_fp = clamp_fp(damp_step_shr3(g_cam.x_fp, target_x), CAM_MAX_X_FP);
    g_cam.y_fp = clamp_fp(damp_step_shr3(g_cam.y_fp, target_y), CAM_MAX_Y_FP);

    /* Conversion unique 24.8 -> entier écran pour synchronisation 100 % sans tremblement */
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
