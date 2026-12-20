/*
 * enemies_priv.h — Shared internal pool structs between enemies.c and laser_fx.c
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#ifndef HUNTER_ENEMIES_PRIV_H
#define HUNTER_ENEMIES_PRIV_H

#include "enemies.h"

typedef struct {
    s32 x_fp, y_fp;
    s8  wander_dx, wander_dy;
    u8  wander_timer;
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
