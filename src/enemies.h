/*
 * enemies.h — Heat-Driven Horde Pool, Predator Cloak, 3-Dot Laser & Perfect Dodge
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#ifndef HUNTER_ENEMIES_H
#define HUNTER_ENEMIES_H

#include <ngdevkit/types.h>

#define MAX_ENEMIES             32u
#define MAX_ENEMY_BULLETS       24u

/* Enemy archetypes */
#define ENEMY_GUERRILLA         0u
#define ENEMY_HOUND             1u
#define ENEMY_PREDATOR_SCOUT    2u

/* AI state machine */
#define STATE_CHASE             0u
#define STATE_WANDER            1u
#define STATE_LASER_LOCK        2u

/* Predator laser & decloak timing (60 FPS) */
#define PRED_LASER_LOCK_FRAMES  72u     /* 1.2 s triangle laser lock */
#define PRED_PERFECT_WINDOW_F   18u     /* Last 18 frames => Perfect Dodge window */
#define PRED_DECLOAK_FRAMES     300u    /* 5.0 s cloak short-circuit duration */
#define PERFECT_SLOWMO_FRAMES   30u     /* 0.5 s global enemy slow-motion */

void enemies_init(s16 start_px, s16 start_py);
void enemies_update(void);
void enemies_render(s16 cam_x, s16 cam_y);

/* Jalon 4: Elite Predator spawn (Green Blood POI) & Boss shared projectile pool */
void enemies_spawn_elite_predator(s16 wx, s16 wy);
void enemies_spawn_enemy_shot(s16 sx, s16 sy, s16 dx, s16 dy, u8 is_plasma);

/*
 * Find up to 2 nearest auto-targetable enemies (or uncloaked Elder Boss) within range.
 * Cloaked Predators (decloak_timer == 0) are strictly ignored by auto-fire!
 */
void enemies_find_auto_targets(s16 px, s16 py, s16 max_range_m, s8 *out_idx1, s8 *out_idx2);
u8   enemies_get_pos(u8 idx, s16 *out_x, s16 *out_y);

/* Bullet / AoE / Melee / Trap hit queries */
u8   enemies_hit_point(s16 bx, s16 by, u8 dmg, u8 is_reveal, u8 *io_last_hit_idx);
void enemies_aoe_blast(s16 cx, s16 cy, s16 radius_m, u8 dmg, u16 decloak_frames);
u8   enemies_melee_cleave(s16 cx, s16 cy, s16 radius_m, u8 dmg, u8 decloak);
u8   enemies_trap_kill_box(s16 cx, s16 cy, s16 half_w, s16 half_h, u8 dmg, u8 stun_f, u8 decloak);
u8   enemies_any_near(s16 cx, s16 cy, s16 radius_m);

void enemies_repel_radius(s16 cx, s16 cy, s16 radius_m, u8 stun_frames);
void enemies_reveal_all_onscreen(u16 decloak_frames, u8 stun_frames);

/* Called when player activates Mud Dash outside mud: triggers Perfect Dodge if in last 18f */
u8   enemies_try_perfect_dodge(void);

u8   enemies_is_laser_locking(u8 *out_urgent);
u8   enemies_get_slowmo(void);
u8   enemies_get_active_count(void);

#endif /* HUNTER_ENEMIES_H */
