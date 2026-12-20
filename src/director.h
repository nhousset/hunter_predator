/*
 * director.h — Timeline 10 Minutes, Chef Predator Cratère & Sprint Hélico 20s
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#ifndef HUNTER_DIRECTOR_H
#define HUNTER_DIRECTOR_H

#include "neogeo_hw.h"

#define DIR_PHASE_CAMP          0u
#define DIR_PHASE_CONTACT       1u
#define DIR_PHASE_NIGHTFALL     2u
#define DIR_PHASE_MAX_HUNT      3u
#define DIR_PHASE_BOSS_CRATER   4u
#define DIR_PHASE_CHOPPER       5u
#define DIR_PHASE_VICTORY       6u
#define DIR_PHASE_FAILED        7u

#define ELDER_BOSS_MAX_HP       240u
#define BOSS_TARGET_IDX         64

typedef struct {
    u16 loop_frames;
    u8  rem_min;
    u8  rem_sec;
    u8  fps_tick;
    u8  phase;
    u8  boss_active;
    u8  boss_unmasked;
    u8  boss_hp;
    u8  boss_hp_pct;
    u16 extraction_bonus;
} director_state_t;

void director_init(void);
void director_update(u8 chopper_extracted);
void director_render(s16 cam_x, s16 cam_y);

const director_state_t *director_get(void);
u8   director_get_phase(void);
u8   director_is_run_ended(void);
u8   director_get_bg_pal_mode(u8 thermal_flash_active);

u8   director_get_boss_pos(s16 *out_x, s16 *out_y);
u8   director_get_boss_auto_target(s16 *out_x, s16 *out_y);
u8   director_is_boss_near(s16 cx, s16 cy, s16 radius_m);

u8   director_hit_boss_bullet(s16 bx, s16 by, u8 dmg, u8 is_reveal);
u8   director_damage_boss_aoe(s16 cx, s16 cy, s16 radius_m, u8 dmg, u16 decloak_f);
u8   director_damage_boss_box(s16 cx, s16 cy, s16 half_w, s16 half_h, u8 trap_dmg, u8 stun_f, u8 is_log);
void director_reveal_boss(u16 decloak_f, u8 stun_f);

#endif /* HUNTER_DIRECTOR_H */
