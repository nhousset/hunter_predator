/*
 * player.h — 8.8 Fixed-Point Player Physics, Camera, Mud/Water, Dash & Squad Link
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#ifndef HUNTER_PLAYER_H
#define HUNTER_PLAYER_H

#include <ngdevkit/types.h>
#include "input.h"

#define FP_SHIFT                8
#define FP_ONE                  256
#define PX_TO_FP(px)            ((s32)(px) << FP_SHIFT)
#define FP_TO_PX(fp)            ((s16)((fp) >> FP_SHIFT))

#define PLAYER_SPEED_FOCUS      384     /* 1.50 px/frame (Button A silent/magnet mode) */
#define PLAYER_SPEED_DASH       1152    /* 4.50 px/frame (Button B Mud Dash roll) */

#define MUD_DASH_FRAMES         15u     /* 15 invincibility + burst frames */
#define MUD_DASH_COOLDOWN       22u     /* Post-dash recovery frames */
#define HEAT_MAX                100u

typedef struct {
    s32 x_fp;
    s32 y_fp;
    s16 px;
    s16 py;
    s16 cam_x;
    s16 cam_y;
    s8  facing_dx;
    s8  facing_dy;
    s8  dash_dx;
    s8  dash_dy;
    u8  dash_timer;         /* >0 while Mud Dash roll is active */
    u8  dash_cooldown;
    u8  invuln_timer;       /* Post-hit / KO relay / Overdrive invulnerability frames */
    u8  is_muddy;           /* 1 while covered in mud (thermal signature = 0) */
    u16 mud_timer;          /* Remaining mud frames (900 for Dutch, 600 others) */
    u8  terrain_under_feet;
    u8  silent_magnet_mode; /* 1 while Button A is held */
    u8  heat;               /* Thermal Signature 0..100% */
    u8  cool_tick;
    u8  water_wash_tick;    /* Sang Froid skill: 0..120 frames in water before mud washes */
    u32 score;
    u16 dog_tags;
} player_t;

void player_init(s16 spawn_px, s16 spawn_py);
void player_redeploy_next_loop(s16 spawn_px, s16 spawn_py);
void player_update(const arcade_input_t *in);
void player_add_heat(u8 amount);
void player_add_score(u16 pts);
void player_add_score32(u32 pts);
void player_add_dog_tag(void);
void player_add_dog_tags_bulk(u16 count);
void player_grant_invuln(u8 frames);
void player_try_damage(u8 dmg);
u8   pl_mud_ambush_bonus(void);
void player_render(s16 cam_x, s16 cam_y);

const player_t *player_get(void);

#endif /* HUNTER_PLAYER_H */
