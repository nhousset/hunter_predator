/*
 * director.h — 10-Minute Loop Timeline, Elder Predator Crater Boss & 20s Chopper Sprint
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#ifndef HUNTER_DIRECTOR_H
#define HUNTER_DIRECTOR_H

#include <ngdevkit/types.h>

/* Escalation phases across the 36000-frame (10:00 @ 60 Hz) Loop */
#define DIR_PHASE_CAMP          0u  /* 00:00..02:30 (10:00..07:30 rem): Guerrilla Camp */
#define DIR_PHASE_CONTACT       1u  /* 02:30..05:00 (07:30..05:00 rem): Predator Scouts + Crate */
#define DIR_PHASE_NIGHTFALL     2u  /* 05:00..07:30 (05:00..02:30 rem): Night palette + Hounds */
#define DIR_PHASE_MAX_HUNT      3u  /* 07:30..09:00 (02:30..01:00 rem): Double Laser Lock */
#define DIR_PHASE_BOSS_CRATER   4u  /* 09:00 (or early Crater trigger): ELDER PREDATOR */
#define DIR_PHASE_CHOPPER       5u  /* 00:20 Self-Destruct Sprint: GET TO THE CHOPPER! */
#define DIR_PHASE_VICTORY       6u  /* Extracted in time (+1500 pts / sec remaining) */
#define DIR_PHASE_FAILED        7u  /* 00:00 nuclear whiteout detonation */

#define ELDER_BOSS_MAX_HP       240u
#define BOSS_TARGET_IDX         64  /* Virtual auto-aim target index for Elder Predator */

typedef struct {
    u16 loop_frames;        /* 36000 -> 0 */
    u8  rem_min;            /* 10 -> 0 (division-free!) */
    u8  rem_sec;            /* 59 -> 0 (division-free!) */
    u8  fps_tick;           /* 60 -> 1 */
    u8  phase;              /* DIR_PHASE_* */
    u8  boss_active;        /* 1 while Elder Predator is alive */
    u8  boss_unmasked;      /* 0: Phase 1 Cloaked/Plasma, 1: Phase 2 Enraged Blades */
    u8  boss_hp;            /* 0..240 */
    u8  boss_hp_pct;        /* 0..100 cached for division-free HUD bar */
    u16 extraction_bonus;   /* Seconds left at Chopper extraction */
} director_state_t;

void director_init(void);
void director_update(u8 chopper_extracted);
void director_render(s16 cam_x, s16 cam_y);

const director_state_t *director_get(void);
u8   director_get_phase(void);
u8   director_is_run_ended(void);
u8   director_get_bg_pal_mode(u8 thermal_flash_active);

/* Elder Predator Boss combat & trap interaction hooks */
u8   director_get_boss_pos(s16 *out_x, s16 *out_y);
u8   director_get_boss_auto_target(s16 *out_x, s16 *out_y);
u8   director_is_boss_near(s16 cx, s16 cy, s16 radius_m);

/* Firearm hit: reduced to 25% in Phase 1 (ignored if cloaked unless is_reveal) */
u8   director_hit_boss_bullet(s16 bx, s16 by, u8 dmg, u8 is_reveal);
/* Overdrive / M203 AoE / Billy Machete cleave: full damage + decloak */
u8   director_damage_boss_aoe(s16 cx, s16 cy, s16 radius_m, u8 dmg, u16 decloak_f);
/* Crater Traps (Deadfall Log / Punji / Barrel): massive unreduced damage + stun! */
u8   director_damage_boss_box(s16 cx, s16 cy, s16 half_w, s16 half_h, u8 trap_dmg, u8 stun_f);
void director_reveal_boss(u16 decloak_f, u8 stun_f);

#endif /* HUNTER_DIRECTOR_H */
