/*
 * enemies.h — Hordes Compactes 32x32 (40..55 Actifs), Grille Spatiale 64x64 O(1) & Cadavres 90f
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_ENEMIES_H
#define HUNTER_ENEMIES_H

#include "neogeo_hw.h"

#define MAX_ENEMIES             56u
#define MAX_ENEMY_BULLETS       24u

#define ENEMY_GUERRILLA         0u
#define ENEMY_HOUND             1u
#define ENEMY_PREDATOR_SCOUT    2u

#define STATE_CHASE             0u
#define STATE_WANDER            1u
#define STATE_LASER_LOCK        2u
#define ENEMY_DYING_BLEED       3u

#define ENEMY_BLEED_FRAMES      90u
#define PRED_LASER_LOCK_FRAMES  72u
#define PRED_PERFECT_WINDOW_F   18u
#define PRED_DECLOAK_FRAMES     300u
#define PERFECT_SLOWMO_FRAMES   30u

void enemies_init(s16 start_px, s16 start_py);
void enemies_update(void);
void enemies_render_shadows(s16 cam_x, s16 cam_y);
void enemies_render(s16 cam_x, s16 cam_y);
void enemies_render_fx(s16 cam_x, s16 cam_y);

void enemies_spawn_elite_predator(s16 wx, s16 wy);
void enemies_spawn_enemy_shot(s16 sx, s16 sy, s16 dx, s16 dy, u8 is_plasma);

void enemies_find_auto_targets(s16 px, s16 py, s16 max_range_m, s8 *out_idx1, s8 *out_idx2);
u8   enemies_is_valid_auto_target(u8 idx, s16 px, s16 py, s16 max_range_m);
u8   enemies_find_nearest_predator(s16 px, s16 py, s16 *out_wx, s16 *out_wy);
u8   enemies_get_pos(u8 idx, s16 *out_x, s16 *out_y);

u8   enemies_hit_point_ex(s16 bx, s16 by, u8 hit_rad, u8 dmg, u8 is_reveal, u8 shot_hflip, u8 *io_last_hit_idx);
u8   enemies_hit_point(s16 bx, s16 by, u8 dmg, u8 is_reveal, u8 *io_last_hit_idx);
void enemies_aoe_blast_gore(s16 cx, s16 cy, s16 radius_m, u8 dmg, u16 decloak_frames, u8 heavy_gore);
void enemies_aoe_blast(s16 cx, s16 cy, s16 radius_m, u8 dmg, u16 decloak_frames);
u8   enemies_melee_cleave(s16 cx, s16 cy, s16 radius_m, u8 dmg, u8 decloak);
u8   enemies_trap_kill_box(s16 cx, s16 cy, s16 half_w, s16 half_h, u8 dmg, u8 stun_f, u8 decloak);
u8   enemies_any_near(s16 cx, s16 cy, s16 radius_m);

void enemies_repel_radius(s16 cx, s16 cy, s16 radius_m, u8 stun_frames);
void enemies_reveal_all_onscreen(u16 decloak_frames, u8 stun_frames);
u8   enemies_try_perfect_dodge(void);

u8   enemies_is_laser_locking(u8 *out_urgent);
u8   enemies_get_slowmo(void);
u8   enemies_get_active_count(void);

#endif /* HUNTER_ENEMIES_H */
