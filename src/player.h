/*
 * player.h — Physique 24.8, Course-Tir 8-Directions Sans Snap, Hystérésis 8f & Roulade 6 Frames
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_PLAYER_H
#define HUNTER_PLAYER_H

#include "neogeo_hw.h"
#include "input.h"

#define FP_SHIFT                8
#define FP_ONE                  256
#define PX_TO_FP(px)            ((s32)(px) << FP_SHIFT)
static inline s16 fp_to_px_m68k(s32 fp) {
    __asm__("" : "+d"(fp));
    return (s16)(fp >> FP_SHIFT);
}
#define FP_TO_PX(fp)            fp_to_px_m68k((s32)(fp))

#define PLAYER_SPEED_FOCUS      608
#define MUD_DASH_COOLDOWN       10u
#define AIM_HYSTERESIS_FRAMES   6u
#define HEAT_MAX                100u

/* Octants 8-directions : 0=N, 1=NE, 2=E, 3=SE, 4=S, 5=SW, 6=W, 7=NW */
#define OCT_N                   0u
#define OCT_NE                  1u
#define OCT_E                   2u
#define OCT_SE                  3u
#define OCT_S                   4u
#define OCT_SW                  5u
#define OCT_W                   6u
#define OCT_NW                  7u

typedef struct {
    s32 x_fp;
    s32 y_fp;
    s32 vx_fp;
    s32 vy_fp;
    s32 push_vx_fp;
    s32 push_vy_fp;
    s16 px;
    s16 py;
    s16 cam_x;
    s16 cam_y;
    s8  facing_dx;
    s8  facing_dy;
    s8  dash_dx;
    s8  dash_dy;
    u8  move_octant;
    u8  aim_octant;
    u8  display_octant;
    u8  turn_tick;
    u8  aim_hyst_timer;
    u8  aim_active_timer;
    u8  is_moving;
    u8  anim_tick;
    u8  prof_frame;
    u8  shoot_anim_timer;
    u8  melee_anim_timer;
    s8  shoot_dir_x;
    u8  shoot_alt;
    u8  recoil_timer;
    u8  ambush_boost_timer;
    u8  dash_timer;
    u8  dash_cooldown;
    u8  invuln_timer;
    u8  is_muddy;
    u8  under_palm;
    u8  in_cover;
    u8  cover_charge;
    u16 mud_timer;
    u8  terrain_under_feet;
    u8  silent_magnet_mode;
    u8  heat;
    u8  cool_tick;
    u8  water_wash_tick;
    u32 score;
    u16 dog_tags;
} player_t;

u8   player_vec_to_octant(s16 dx, s16 dy);
void player_init(s16 spawn_px, s16 spawn_py);
void player_redeploy_next_loop(s16 spawn_px, s16 spawn_py);
void player_update(const arcade_input_t *in);
void player_notify_aim_vec(s16 aim_dx, s16 aim_dy);
void player_notify_shot(s8 target_dir_x);
void player_notify_melee(s8 dir_x);
void player_add_soft_push(s16 away_dx, s16 away_dy, s16 impulse_fp);
void player_add_heat(u8 amount);
void player_add_score(u16 pts);
void player_add_score32(u32 pts);
void player_add_dog_tag(void);
void player_add_dog_tags_bulk(u16 count);
void player_grant_invuln(u8 frames);
void player_try_damage(u8 dmg);
u8   pl_mud_ambush_bonus(void);
void player_render_shadow(s16 cam_x, s16 cam_y);
void player_render(s16 cam_x, s16 cam_y);

u16  player_get_hero_run_asset(u8 hero, u8 octant, u8 step4, u8 step6, u8 *out_hflip);
u16  player_get_hero_roll_asset(u8 hero, u8 roll_frame_0_5, u8 *out_pal_override);

const player_t *player_get(void);

#endif /* HUNTER_PLAYER_H */
