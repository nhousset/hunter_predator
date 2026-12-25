/*
 * physics.c — Physique 24.8 Soyeuse, Normalisation 181>>8, Inertie 3f, Corner-Sliding & Pushback Doux
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "physics.h"
#include "player.h"
#include "proc_map.h"
#include "palm_grid.h"
#include "destructibles.h"
#include "hostages.h"
#include "math_rng.h"

/* Courbe sous-pixel 24.8 sur 18 ticks (6 frames x 3 ticks) : impulsion vive -> amorti final soyeux */
static const u16 k_roll_curve_fp[ROLL_TOTAL_FRAMES] = {
    1220u, 1340u, 1380u,   /* Frame 0 : impulsion initiale rapide */
    1340u, 1280u, 1200u,   /* Frame 1 : plongeon tendu            */
    1120u, 1040u,  950u,   /* Frame 2 : enroulement épaule        */
     860u,  760u,  660u,   /* Frame 3 : bascule dorsale           */
     550u,  440u,  340u,   /* Frame 4 : réception genou amortie   */
     260u,  200u,  160u    /* Frame 5 : reprise d'appui fluide    */
};

u8 physics_foot_hits_world(s16 px, s16 py, u8 check_props) {
    s16 l = (s16)(px - FOOT_BOX_LEFT_OFF);
    s16 r = (s16)(px + FOOT_BOX_RIGHT_OFF);
    s16 t = (s16)(py - FOOT_BOX_TOP_OFF);
    s16 b = (s16)(py - FOOT_BOX_BOT_OFF);

    if (map_aabb_hits_solid(l, t, r, b) != 0u) return 1u;
    if (hostages_is_bridge_locked() != 0u && r >= (s16)(proc_map_get_info()->bridge_x - 56)) {
        return 1u;
    }
    if (check_props != 0u) {
        if (palm_grid_aabb_hits_trunk(l, t, r, b) != 0u)     return 1u;
        if (destructibles_aabb_hits_solid(l, t, r, b) != 0u) return 1u;
        if (hostages_aabb_hits_cages(l, t, r, b) != 0u)      return 1u;
    }
    return 0u;
}

static s32 ramp_axis_3f(s32 cur_fp, s32 target_fp, s32 step_fp) {
    s32 diff = target_fp - cur_fp;
    s32 eff_step = step_fp;
    if (diff == 0) return target_fp;
    /* Demi-tour vif en 3 frames si l'axe change de signe */
    if ((cur_fp > 0 && target_fp < 0) || (cur_fp < 0 && target_fp > 0)) {
        eff_step = step_fp << 1;
    }
    if (diff > 0) {
        return (diff <= eff_step) ? target_fp : (cur_fp + eff_step);
    }
    return (-diff <= eff_step) ? target_fp : (cur_fp - eff_step);
}

void physics_step_inertia_24_8(s32 *io_vx_fp, s32 *io_vy_fp,
                               s8 move_dx, s8 move_dy, s32 max_speed_fp) {
    /* Normalisation diagonale stricte : * 181 >> 8 (~0.70703) */
    s32 axis_max = (move_dx != 0 && move_dy != 0)
                   ? ((max_speed_fp * 181) >> 8)
                   : max_speed_fp;
    s32 tvx = (s32)move_dx * axis_max;
    s32 tvy = (s32)move_dy * axis_max;
    s32 ref_x = (axis_max > 0) ? axis_max : max_speed_fp;
    s32 step_fp = ((ref_x * 86) >> 8) + 1; /* 86/256 ~= 1/3 -> 3 frames d'amorce & 3 frames de freinage */

    *io_vx_fp = ramp_axis_3f(*io_vx_fp, tvx, step_fp);
    *io_vy_fp = ramp_axis_3f(*io_vy_fp, tvy, step_fp);
}

void physics_calc_roll_vel_24_8(u8 rem_frames, s8 dash_dx, s8 dash_dy,
                                u8 lv_roll, s32 *out_vx_fp, s32 *out_vy_fp) {
    u8 idx = (rem_frames > 0u && rem_frames <= ROLL_TOTAL_FRAMES)
             ? (u8)(ROLL_TOTAL_FRAMES - rem_frames)
             : (u8)(ROLL_TOTAL_FRAMES - 1u);
    s32 spd = (s32)k_roll_curve_fp[idx];
    if (lv_roll > 0u) {
        spd += (spd * (s32)lv_roll) >> 4;
    }
    if (dash_dx != 0 && dash_dy != 0) {
        spd = (spd * 181) >> 8;
    }
    *out_vx_fp = (s32)dash_dx * spd;
    *out_vy_fp = (s32)dash_dy * spd;
}

void physics_move_with_corner_slide(s32 *io_x_fp, s32 *io_y_fp,
                                    s32 vx_fp, s32 vy_fp) {
    s16 cur_px = FP_TO_PX(*io_x_fp);
    s16 cur_py = FP_TO_PX(*io_y_fp);
    /* Si jamais superposé à un décor au spawn, autorise la sortie sans blocage */
    u8 check_props = (u8)(physics_foot_hits_world(cur_px, cur_py, 1u) == 0u);

    /* 1. Résolution séparée de l'axe X + Corner-Sliding vertical (<= 6 px -> 1.0 px/frame) */
    if (vx_fp != 0) {
        s32 cand_x = *io_x_fp + vx_fp;
        s16 cpx = FP_TO_PX(cand_x);
        s16 cpy = FP_TO_PX(*io_y_fp);
        if (physics_foot_hits_world(cpx, cpy, check_props) == 0u) {
            *io_x_fp = cand_x;
        } else {
            s32 half_x = *io_x_fp + (vx_fp >> 1);
            if (physics_foot_hits_world(FP_TO_PX(half_x), cpy, check_props) == 0u) {
                *io_x_fp = half_x;
            }
            if (vy_fp >= -64 && vy_fp <= 64) {
                s16 d, best_up = 99, best_dn = 99;
                s16 px_now = FP_TO_PX(*io_x_fp);
                for (d = 1; d <= CORNER_SLIDE_MAX_PX; d++) {
                    if (best_up == 99 &&
                        physics_foot_hits_world(cpx, (s16)(cpy - d), check_props) == 0u &&
                        physics_foot_hits_world(px_now, (s16)(cpy - 1), check_props) == 0u) {
                        best_up = d;
                    }
                    if (best_dn == 99 &&
                        physics_foot_hits_world(cpx, (s16)(cpy + d), check_props) == 0u &&
                        physics_foot_hits_world(px_now, (s16)(cpy + 1), check_props) == 0u) {
                        best_dn = d;
                    }
                }
                if (best_up <= CORNER_SLIDE_MAX_PX || best_dn <= CORNER_SLIDE_MAX_PX) {
                    *io_y_fp += (best_up <= best_dn) ? -CORNER_SLIDE_STEP_FP : CORNER_SLIDE_STEP_FP;
                }
            }
        }
    }

    /* 2. Résolution séparée de l'axe Y + Corner-Sliding horizontal (<= 6 px -> 1.0 px/frame) */
    if (vy_fp != 0) {
        s32 cand_y = *io_y_fp + vy_fp;
        s16 cpx = FP_TO_PX(*io_x_fp);
        s16 cpy = FP_TO_PX(cand_y);
        if (physics_foot_hits_world(cpx, cpy, check_props) == 0u) {
            *io_y_fp = cand_y;
        } else {
            s32 half_y = *io_y_fp + (vy_fp >> 1);
            if (physics_foot_hits_world(cpx, FP_TO_PX(half_y), check_props) == 0u) {
                *io_y_fp = half_y;
            }
            if (vx_fp >= -64 && vx_fp <= 64) {
                s16 d, best_lt = 99, best_rt = 99;
                s16 py_now = FP_TO_PX(*io_y_fp);
                for (d = 1; d <= CORNER_SLIDE_MAX_PX; d++) {
                    if (best_lt == 99 &&
                        physics_foot_hits_world((s16)(cpx - d), cpy, check_props) == 0u &&
                        physics_foot_hits_world((s16)(cpx - 1), py_now, check_props) == 0u) {
                        best_lt = d;
                    }
                    if (best_rt == 99 &&
                        physics_foot_hits_world((s16)(cpx + d), cpy, check_props) == 0u &&
                        physics_foot_hits_world((s16)(cpx + 1), py_now, check_props) == 0u) {
                        best_rt = d;
                    }
                }
                if (best_lt <= CORNER_SLIDE_MAX_PX || best_rt <= CORNER_SLIDE_MAX_PX) {
                    *io_x_fp += (best_lt <= best_rt) ? -CORNER_SLIDE_STEP_FP : CORNER_SLIDE_STEP_FP;
                }
            }
        }
    }
}

void physics_damp_pushback_24_8(s32 *io_push_vx, s32 *io_push_vy) {
    if (*io_push_vx > 0) {
        s32 d = (*io_push_vx >> 2) + 8;
        *io_push_vx = (*io_push_vx > d) ? (*io_push_vx - d) : 0;
    } else if (*io_push_vx < 0) {
        s32 d = ((-*io_push_vx) >> 2) + 8;
        *io_push_vx = (-*io_push_vx > d) ? (*io_push_vx + d) : 0;
    }
    if (*io_push_vy > 0) {
        s32 d = (*io_push_vy >> 2) + 8;
        *io_push_vy = (*io_push_vy > d) ? (*io_push_vy - d) : 0;
    } else if (*io_push_vy < 0) {
        s32 d = ((-*io_push_vy) >> 2) + 8;
        *io_push_vy = (-*io_push_vy > d) ? (*io_push_vy + d) : 0;
    }
}

void physics_add_soft_repel_24_8(s32 *io_push_vx, s32 *io_push_vy,
                                 s16 away_dx, s16 away_dy, s16 impulse_fp) {
    s32 ux, uy;
    s32 nvx, nvy;
    if (away_dx == 0 && away_dy == 0) away_dy = 1;
    math_unit_vec_fp(away_dx, away_dy, &ux, &uy);
    nvx = *io_push_vx + ((ux * (s32)impulse_fp) >> 8);
    nvy = *io_push_vy + ((uy * (s32)impulse_fp) >> 8);
    if (nvx > 768) nvx = 768; else if (nvx < -768) nvx = -768;
    if (nvy > 768) nvy = 768; else if (nvy < -768) nvy = -768;
    *io_push_vx = nvx;
    *io_push_vy = nvy;
}

void physics_move_enemy_24_8(s32 *io_x_fp, s32 *io_y_fp,
                             s32 vx_fp, s32 vy_fp, u8 *out_blocked) {
    u8 blk = 0u;
    if (vx_fp != 0) {
        s32 cx = *io_x_fp + vx_fp;
        s16 nx = FP_TO_PX(cx), ey = FP_TO_PX(*io_y_fp);
        if (nx > 24 && nx < (WORLD_WIDTH_PX - 24) &&
            map_aabb_hits_solid((s16)(nx - 6), (s16)(ey - 9), (s16)(nx + 5), (s16)(ey - 1)) == 0u) {
            *io_x_fp = cx;
        } else {
            blk = 1u;
        }
    }
    if (vy_fp != 0) {
        s32 cy = *io_y_fp + vy_fp;
        s16 ex = FP_TO_PX(*io_x_fp), ny = FP_TO_PX(cy);
        if (ny > 24 && ny < (WORLD_HEIGHT_PX - 24) &&
            map_aabb_hits_solid((s16)(ex - 6), (s16)(ny - 9), (s16)(ex + 5), (s16)(ny - 1)) == 0u) {
            *io_y_fp = cy;
        } else {
            blk = 1u;
        }
    }
    if (out_blocked != (u8 *)0) *out_blocked = blk;
}
