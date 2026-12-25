/*
 * enemies_priv.h — Structures internes 24.8 & 8-Directions partagées entre enemies.c et laser_fx.c
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#ifndef HUNTER_ENEMIES_PRIV_H
#define HUNTER_ENEMIES_PRIV_H

#include "enemies.h"

typedef struct {
    s32 x_fp, y_fp;
    s32 push_vx_fp, push_vy_fp;
    s8  wander_dx, wander_dy;
    s8  facing_x;
    u8  move_octant, oct_hold, prof_frame;
    u8  wander_timer, shoot_flash, anim_phase;
    u8  kind, state, hp, is_elite, active;
    u8  attack_cd, lock_timer, hit_flash, stun_timer;
    u16 decloak_timer;
} enemy_slot_t;

extern enemy_slot_t g_enemy_pool[MAX_ENEMIES];
extern u8           g_enemy_slowmo_timer;
extern u8           g_enemy_slowmo_sub;
extern u8           g_enemy_frame_tick;

void enemy_apply_damage_ex(u8 idx, u8 dmg, u8 is_reveal, u8 is_trap);
void laser_fx_draw_predator_triangle(u8 lock_timer, s16 cam_x, s16 cam_y);

#endif /* HUNTER_ENEMIES_PRIV_H */
