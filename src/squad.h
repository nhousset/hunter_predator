/*
 * squad.h — 5-Hero Playable Roster, Mud Tag-Team Switch, Reserve Regen & Overdrives
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#ifndef HUNTER_SQUAD_H
#define HUNTER_SQUAD_H

#include <ngdevkit/types.h>

#define HERO_DUTCH          0u  /* M16 + periodic M203 | Mud duration +50% (900f) */
#define HERO_BLAIN          1u  /* M134 Minigun pierce | x2 Heat magnet */
#define HERO_BILLY          2u  /* Shotgun + Machete   | x3 Damage in/post-mud (120f) */
#define HERO_DILLON         3u  /* Dual MP5 dual-lock  | +50% Counter-Kill score */
#define HERO_ANNA           4u  /* Carbine + Flare     | x2 Magnet radius + EMP */
#define HERO_COUNT          5u

#define OVERDRIVE_MAX       100u
#define SWITCH_COOLDOWN_F   20u
#define REGEN_PERIOD_F      90u
#define BILLY_AMBUSH_F      120u
#define ANNA_FLARE_PERIOD_F 240u

typedef struct {
    const char *name;       /* 6-char padded HUD name */
    char        initial;    /* Single letter for [D][B][L][I][A] roster bar */
    u8          max_hp;
    u16         speed_fp;   /* Base walk speed in .8 fixed-point */
    u8          fire_cd;    /* Frames between auto-fire bursts */
    u8          heat_shot;  /* Heat added per burst */
    u16         mud_frames; /* Base mud stealth duration (900 for Dutch, 600 others) */
    s16         range_m;    /* Manhattan auto-fire range in pixels */
    u8          base_dmg;   /* Base projectile damage */
    u8          asset_norm; /* Normal CROM sprite ID */
    u8          asset_mud;  /* Mud-covered CROM sprite ID */
} hero_def_t;

typedef struct {
    u8  active_idx;             /* Currently deployed hero 0..4 */
    u8  hp[HERO_COUNT];         /* Current HP (0 == KO for current Loop) */
    u8  alive_count;            /* Number of non-KO heroes (0 == Game Over) */
    u8  overdrive;              /* Overdrive gauge 0..100 */
    u8  ovr_timer;              /* Active continuous Overdrive timer (Blain/Billy/Dillon) */
    u8  ovr_angle32;            /* Current 0..31 sweep angle during Overdrive */
    u8  thermal_flash_timer;    /* 8-frame thermal flash on Overdrive activation */
    u8  switch_cooldown;        /* 20-frame cooldown after Mud Switch */
    u8  mud_wave_timer;         /* Visual repulsive mud ring frames */
    u8  regen_tick;             /* Counts 0..89 for +1 HP reserve regeneration */
    u8  post_mud_timer;         /* 120-frame ambush window after leaving mud (Billy x3) */
    u8  dutch_burst_cnt;        /* Counts Dutch M16 shots toward periodic M203 grenade */
    u8  anna_flare_timer;       /* Counts 0..239 toward Anna's auto reveal flare */
    u8  machete_cd;             /* Cooldown for Billy's auto point-blank machete slash */
    u8  combo;                  /* Arcade combo multiplier 1..8 */
    u16 combo_timer;            /* Frames before combo decays (270f = 4.5 s) */
    u8  banner_timer;           /* Short HUD callout timer */
    u8  banner_kind;            /* 0:none, 1:MUD TAG, 2:PERFECT DODGE, 3:COUNTER-KILL, 4:OVERDRIVE */
} squad_state_t;

extern const hero_def_t g_hero_defs[HERO_COUNT];

void squad_init(void);
void squad_prepare_next_loop(void);
void squad_tick(u8 is_muddy, u8 was_muddy, s16 px, s16 py);

/* Attempt Mud Tag-Team Switch (returns 1 if switched to next living survivor) */
u8   squad_try_mud_switch(s16 px, s16 py);

/* Trigger Button C Overdrive if gauge == 100 (returns 1 if activated) */
u8   squad_try_overdrive(s16 px, s16 py);

/* Apply damage to active hero; handles KO evacuation & next survivor 60f invuln */
u8   squad_take_damage(u8 dmg, s16 px, s16 py);

void squad_add_overdrive(u8 amount);
void squad_heal_all_living(u8 hp_amount);
void squad_revive_or_heal_medevac(u8 hp_amount);
void squad_register_kill(u16 base_pts, u8 is_counter_kill);
void squad_register_kill_ex(u16 base_pts, u8 is_counter_kill, u8 is_trap);
u16  squad_get_total_kills(void);
void squad_on_perfect_dodge(void);
void squad_set_banner(u8 kind, u8 duration);

/* Returns current damage multiplier (3 for Billy in mud or post-mud ambush, else 1) */
u8   squad_get_damage_mult(u8 is_muddy);

const hero_def_t    *squad_active_def(void);
const squad_state_t *squad_get(void);

#endif /* HUNTER_SQUAD_H */
