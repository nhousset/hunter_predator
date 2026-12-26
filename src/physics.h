/*
 * physics.h — Physique 24.8 Shock Troopers (0x0240, Rampe 2f, Normalisation 181>>8, Cercle Pieds R=6)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_PHYSICS_H
#define HUNTER_PHYSICS_H

#include "neogeo_hw.h"

/* Collision circulaire douce aux pieds : Rayon = 6 px centré à (x, y_feet - 4) */
#define FOOT_CIRCLE_RAD_PX      6
#define FOOT_CENTER_Y_OFF       4

/* Vitesse Shock Troopers : 2.25 px/frame = 0x0240 (diagonale * 181 >> 8 = 0x0197) */
#define PLAYER_WALK_SPEED_FP    0x0240

/* Roulade tactique 6 frames x 3 ticks = 18 frames avec courbe d'impulsion/amorti sous-pixel */
#define ROLL_TOTAL_FRAMES       18u

u8   physics_foot_hits_world(s16 px, s16 py, u8 check_props);

void physics_step_inertia_24_8(s32 *io_vx_fp, s32 *io_vy_fp,
                               s8 move_dx, s8 move_dy, s32 max_speed_fp);

void physics_calc_roll_vel_24_8(u8 rem_frames, s8 dash_dx, s8 dash_dy,
                                u8 lv_roll, s32 *out_vx_fp, s32 *out_vy_fp);

void physics_move_with_corner_slide(s32 *io_x_fp, s32 *io_y_fp,
                                    s32 vx_fp, s32 vy_fp);

void physics_damp_pushback_24_8(s32 *io_push_vx, s32 *io_push_vy);

void physics_add_soft_repel_24_8(s32 *io_push_vx, s32 *io_push_vy,
                                 s16 away_dx, s16 away_dy, s16 impulse_fp);

void physics_move_enemy_24_8(s32 *io_x_fp, s32 *io_y_fp,
                             s32 vx_fp, s32 vy_fp, u8 *out_blocked);

#endif /* HUNTER_PHYSICS_H */
