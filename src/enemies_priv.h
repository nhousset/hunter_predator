/*
 * enemies_priv.h — Structures 24.8, Cadavres ENEMY_DYING_BLEED & Grille Spatiale 64x64 O(1)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_ENEMIES_PRIV_H
#define HUNTER_ENEMIES_PRIV_H

#include "enemies.h"

/* Grille spatiale O(1) de cellules 64x64 px (64x32 = 2048 cellules couvrant 3072x2048 sans collision) */
#define ENEMY_SPATIAL_COLS      64u
#define ENEMY_SPATIAL_ROWS      32u
#define ENEMY_SPATIAL_CELLS     2048u
#define ENEMY_SPATIAL_NONE      0xFFu
#define ENEMY_SPATIAL_IDX(wx, wy) \
    ((u16)(((((u16)(wy) >> 6) & 31u) << 6) | (((u16)(wx) >> 6) & 63u)))

typedef struct {
    s32 x_fp, y_fp;
    s16 vx_fp, vy_fp;
    s16 push_vx_fp, push_vy_fp;
    u16 spatial_cell;
    u16 decloak_timer;
    s8  wander_dx, wander_dy;
    s8  facing_x;
    u8  next_spatial;
    u8  move_octant, target_octant, turn_tick, prof_frame;
    u8  wander_timer, shoot_flash, anim_phase;
    u8  kind, state, hp, is_elite, active;
    u8  attack_cd, lock_timer, hit_flash, stun_timer, bleed_timer;
} enemy_slot_t;

extern enemy_slot_t g_enemy_pool[MAX_ENEMIES];
extern u8           g_enemy_spatial_head[ENEMY_SPATIAL_CELLS];
extern u8           g_enemy_slowmo_timer;
extern u8           g_enemy_slowmo_sub;
extern u8           g_enemy_frame_tick;

void enemy_spawn_at(u8 kind, s16 wx, s16 wy, u8 is_elite);
void enemy_apply_damage_ex(u8 idx, u8 dmg, u8 is_reveal, u8 is_trap, u8 heavy_gore, u8 shot_hflip);
void laser_fx_draw_predator_triangle(u8 lock_timer, s16 cam_x, s16 cam_y);

#endif /* HUNTER_ENEMIES_PRIV_H */
