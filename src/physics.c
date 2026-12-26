/*
 * physics.c — Physique 24.8 Shock Troopers, Rampe Nerveuse 2f & Collisions Circulaires Glissantes R=6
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
    s16 fy = (s16)(py - FOOT_CENTER_Y_OFF);
    s16 l = (s16)(px - FOOT_CIRCLE_RAD_PX), r = (s16)(px + FOOT_CIRCLE_RAD_PX - 1);
    s16 t = (s16)(fy - FOOT_CIRCLE_RAD_PX), b = (s16)(fy + FOOT_CIRCLE_RAD_PX - 1);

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

static s32 ramp_axis_2f(s32 cur_fp, s32 target_fp, s32 step_fp) {
    s32 diff = target_fp - cur_fp;
    s32 eff_step = step_fp;
    if (diff == 0) return target_fp;
    if ((cur_fp > 0 && target_fp < 0) || (cur_fp < 0 && target_fp > 0)) {
        eff_step = step_fp << 1;
    }
    if (diff > 0) return (diff <= eff_step) ? target_fp : (cur_fp + eff_step);
    return (-diff <= eff_step) ? target_fp : (cur_fp - eff_step);
}

void physics_step_inertia_24_8(s32 *io_vx_fp, s32 *io_vy_fp,
                               s8 move_dx, s8 move_dy, s32 max_speed_fp) {
    /* Normalisation diagonale stricte : * 181 >> 8 (~0.70703 -> 0x0240 * 181 >> 8 = 0x0197) */
    s32 axis_max = (move_dx != 0 && move_dy != 0)
                   ? ((max_speed_fp * 181) >> 8)
                   : max_speed_fp;
    s32 tvx = (s32)move_dx * axis_max;
    s32 tvy = (s32)move_dy * axis_max;
    s32 ref_x = (axis_max > 0) ? axis_max : max_speed_fp;
    /* Rampe courte et nerveuse de 2 frames au démarrage / arrêt façon Shock Troopers */
    s32 step_fp = (ref_x >> 1) + 1;

    *io_vx_fp = ramp_axis_2f(*io_vx_fp, tvx, step_fp);
    *io_vy_fp = ramp_axis_2f(*io_vy_fp, tvy, step_fp);
}

void physics_calc_roll_vel_24_8(u8 rem_frames, s8 dash_dx, s8 dash_dy,
                                u8 lv_roll, s32 *out_vx_fp, s32 *out_vy_fp) {
    u8 idx = (rem_frames > 0u && rem_frames <= ROLL_TOTAL_FRAMES)
             ? (u8)(ROLL_TOTAL_FRAMES - rem_frames)
             : (u8)(ROLL_TOTAL_FRAMES - 1u);
    s32 spd = (s32)k_roll_curve_fp[idx];
    if (lv_roll > 0u) spd += (spd * (s32)lv_roll) >> 4;
    if (dash_dx != 0 && dash_dy != 0) spd = (spd * 181) >> 8;
    *out_vx_fp = (s32)dash_dx * spd;
    *out_vy_fp = (s32)dash_dy * spd;
}

static u8 tile_blocks_foot(s16 tx, s16 ty) {
    u8 a = map_get_attr_tile(tx, ty);
    return (u8)(a == TILE_SOLID || a == TILE_RAVINE);
}

/* Résolution circulaire R=6 px (entiers 16-bit dx*dx + dy*dy < R*R) contre les tuiles 16x16 de relief */
static u8 resolve_map_circle_24_8(s32 prev_fx_fp, s32 prev_fy_fp,
                                  s32 *io_fx_fp, s32 *io_fy_fp, s16 rad_px) {
    static const s8 k_cx[4] = { -1,  1, -1,  1 };
    static const s8 k_cy[4] = { -1, -1,  1,  1 };
    s16 ptx = (s16)(prev_fx_fp >> 12), pty = (s16)(prev_fy_fp >> 12);
    s32 rad_fp = (s32)rad_px << 8;
    s16 r_q4 = (s16)(rad_px << 4);
    s32 r2 = (s32)r_q4 * (s32)r_q4;
    u8 hit = 0u, k;

    /* 1. Faces cardinales (glisse tangentielle 100 % sans couture entre tuiles adjacentes) */
    if (tile_blocks_foot((s16)(ptx - 1), pty) != 0u) {
        s32 lim = ((s32)ptx << 12) + rad_fp;
        if (*io_fx_fp < lim) { *io_fx_fp = lim; hit = 1u; }
    }
    if (tile_blocks_foot((s16)(ptx + 1), pty) != 0u) {
        s32 lim = ((s32)(ptx + 1) << 12) - rad_fp;
        if (*io_fx_fp > lim) { *io_fx_fp = lim; hit = 1u; }
    }
    if (tile_blocks_foot(ptx, (s16)(pty - 1)) != 0u) {
        s32 lim = ((s32)pty << 12) + rad_fp;
        if (*io_fy_fp < lim) { *io_fy_fp = lim; hit = 1u; }
    }
    if (tile_blocks_foot(ptx, (s16)(pty + 1)) != 0u) {
        s32 lim = ((s32)(pty + 1) << 12) - rad_fp;
        if (*io_fy_fp > lim) { *io_fy_fp = lim; hit = 1u; }
    }

    /* 2. Coins convexes de falaises/ravin : répulsion vectorielle circulaire dx^2 + dy^2 < R^2 */
    for (k = 0u; k < 4u; k++) {
        s16 tx = (s16)(ptx + (s16)k_cx[k]);
        s16 ty = (s16)(pty + (s16)k_cy[k]);
        s32 vx_fp, vy_fp;
        s16 dx_q4, dy_q4;
        if (tile_blocks_foot(tx, ty) == 0u) continue;
        vx_fp = (s32)((k_cx[k] < 0) ? ptx : (ptx + 1)) << 12;
        vy_fp = (s32)((k_cy[k] < 0) ? pty : (pty + 1)) << 12;
        dx_q4 = (s16)((*io_fx_fp - vx_fp) >> 4);
        dy_q4 = (s16)((*io_fy_fp - vy_fp) >> 4);
        if (iabs16(dx_q4) < r_q4 && iabs16(dy_q4) < r_q4 &&
            ((s32)dx_q4 * (s32)dx_q4 + (s32)dy_q4 * (s32)dy_q4) < r2) {
            s32 ux, uy;
            if (dx_q4 == 0 && dy_q4 == 0) { dx_q4 = (s16)(-k_cx[k]); dy_q4 = (s16)(-k_cy[k]); }
            math_unit_vec_fp(dx_q4, dy_q4, &ux, &uy);
            *io_fx_fp = vx_fp + ux * (s32)rad_px;
            *io_fy_fp = vy_fp + uy * (s32)rad_px;
            hit = 1u;
        }
    }

    /* Garde-fou si le centre franchissait une tuile bloquante */
    if (map_blocks_move_px(FP_TO_PX(*io_fx_fp), FP_TO_PX(*io_fy_fp)) != 0u) {
        *io_fx_fp = prev_fx_fp;
        *io_fy_fp = prev_fy_fp;
        hit = 1u;
    }
    return hit;
}

void physics_move_with_corner_slide(s32 *io_x_fp, s32 *io_y_fp,
                                    s32 vx_fp, s32 vy_fp) {
    s32 prev_fx = *io_x_fp;
    s32 prev_fy = *io_y_fp - PX_TO_FP(FOOT_CENTER_Y_OFF);
    s32 fx_fp = prev_fx + vx_fp;
    s32 fy_fp = prev_fy + vy_fp;
    s32 min_w = PX_TO_FP(20), max_wx = PX_TO_FP(WORLD_WIDTH_PX - 20), max_wy = PX_TO_FP(WORLD_HEIGHT_PX - 20);

    /* 1. Répulsion circulaire vectorielle glissante sur palmiers, caisses/cabanes et cages */
    palm_grid_push_circle(&fx_fp, &fy_fp, FOOT_CIRCLE_RAD_PX);
    destructibles_push_circle(&fx_fp, &fy_fp, FOOT_CIRCLE_RAD_PX);
    hostages_push_circle(&fx_fp, &fy_fp, FOOT_CIRCLE_RAD_PX);

    /* 2. Barricade du pont verrouillé + falaises/ravin circulaires R=6 px */
    if (hostages_is_bridge_locked() != 0u) {
        s32 br_lim = PX_TO_FP(proc_map_get_info()->bridge_x - 56 - FOOT_CIRCLE_RAD_PX);
        if (fx_fp > br_lim && prev_fx <= br_lim) fx_fp = br_lim;
    }
    (void)resolve_map_circle_24_8(prev_fx, prev_fy, &fx_fp, &fy_fp, FOOT_CIRCLE_RAD_PX);

    if (fx_fp < min_w) fx_fp = min_w; else if (fx_fp > max_wx) fx_fp = max_wx;
    if (fy_fp < min_w) fy_fp = min_w; else if (fy_fp > max_wy) fy_fp = max_wy;

    *io_x_fp = fx_fp;
    *io_y_fp = fy_fp + PX_TO_FP(FOOT_CENTER_Y_OFF);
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
    s32 ux, uy, nvx, nvy;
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
    s32 prev_fx = *io_x_fp;
    s32 prev_fy = *io_y_fp - PX_TO_FP(FOOT_CENTER_Y_OFF);
    s32 fx_fp = prev_fx + vx_fp;
    s32 fy_fp = prev_fy + vy_fp;
    u8 blk;

    palm_grid_push_circle(&fx_fp, &fy_fp, 5);
    blk = resolve_map_circle_24_8(prev_fx, prev_fy, &fx_fp, &fy_fp, 5);
    if (fx_fp < PX_TO_FP(24)) { fx_fp = PX_TO_FP(24); blk = 1u; }
    else if (fx_fp > PX_TO_FP(WORLD_WIDTH_PX - 24)) { fx_fp = PX_TO_FP(WORLD_WIDTH_PX - 24); blk = 1u; }
    if (fy_fp < PX_TO_FP(24)) { fy_fp = PX_TO_FP(24); blk = 1u; }
    else if (fy_fp > PX_TO_FP(WORLD_HEIGHT_PX - 24)) { fy_fp = PX_TO_FP(WORLD_HEIGHT_PX - 24); blk = 1u; }

    *io_x_fp = fx_fp;
    *io_y_fp = fy_fp + PX_TO_FP(FOOT_CENTER_Y_OFF);
    if (out_blocked != (u8 *)0) *out_blocked = blk;
}
