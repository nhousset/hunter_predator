/*
 * enemies_priv.h — Structures internes 24.8, Rotation 8-Directions & Grille Spatiale O(1)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_ENEMIES_PRIV_H
#define HUNTER_ENEMIES_PRIV_H

#include "enemies.h"

/* Grille spatiale torique O(1) 32x16 cellules de 32x32 px (512 octets RAM, zéro N_bullets * N_enemies) */
#define ENEMY_SPATIAL_COLS      32u
#define ENEMY_SPATIAL_ROWS      16u
#define ENEMY_SPATIAL_CELLS     512u
#define ENEMY_SPATIAL_NONE      0xFFu
#define ENEMY_SPATIAL_IDX(wx, wy) \
    ((u16)(((((u16)(wy) >> 5) & 15u) << 5) | (((u16)(wx) >> 5) & 31u)))

typedef struct {
    s32 x_fp, y_fp;
    s16 push_vx_fp, push_vy_fp;
    u16 spatial_cell;
    u16 decloak_timer;
    s8  wander_dx, wander_dy;
    s8  facing_x;
    u8  next_spatial;
    u8  move_octant, target_octant, turn_tick, prof_frame;
    u8  wander_timer, shoot_flash, anim_phase;
    u8  kind, state, hp, is_elite, active;
    u8  attack_cd, lock_timer, hit_flash, stun_timer;
} enemy_slot_t;

extern enemy_slot_t g_enemy_pool[MAX_ENEMIES];
extern u8           g_enemy_spatial_head[ENEMY_SPATIAL_CELLS];
extern u8           g_enemy_slowmo_timer;
extern u8           g_enemy_slowmo_sub;
extern u8           g_enemy_frame_tick;

void enemy_spawn_at(u8 kind, s16 wx, s16 wy, u8 is_elite);
void enemy_apply_damage_ex(u8 idx, u8 dmg, u8 is_reveal, u8 is_trap);
void laser_fx_draw_predator_triangle(u8 lock_timer, s16 cam_x, s16 cam_y);

#endif /* HUNTER_ENEMIES_PRIV_H */
