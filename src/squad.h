/*
 * squad.h — Escouade de 5 Commandos, Animations Multi-Frames, Relais Boue & Surcharges
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#ifndef HUNTER_SQUAD_H
#define HUNTER_SQUAD_H

#include "neogeo_hw.h"

#define HERO_BLAIN          0u
#define HERO_BILLY          1u
#define HERO_DILLON         2u
#define HERO_DUTCH          3u
#define HERO_ANNA           4u
#define HERO_COUNT          5u

#define OVERDRIVE_MAX       100u
#define SWITCH_COOLDOWN_F   20u
#define REGEN_PERIOD_F      90u
#define BILLY_AMBUSH_F      120u
#define ANNA_FLARE_PERIOD_F 240u

typedef struct {
    const char *name;
    char        initial;
    u8          max_hp;
    u16         speed_fp;
    u8          fire_cd;
    u8          heat_shot;
    u16         mud_frames;
    s16         range_m;
    u8          base_dmg;
    u16         spr_down_0;
    u16         spr_down_1;
    u16         spr_up_0;
    u16         spr_up_1;
    u16         spr_side;
    u16         spr_side_1;
    u16         spr_shoot_0;
    u16         spr_shoot_1;
    u16         spr_port;
    u16         spr_port_mud;
    u8          pal_mud;
} hero_def_t;

typedef struct {
    u8  active_idx;
    u8  hp[HERO_COUNT];
    u8  alive_count;
    u8  overdrive;
    u8  ovr_timer;
    u8  ovr_angle32;
    u8  thermal_flash_timer;
    u8  switch_cooldown;
    u8  mud_wave_timer;
    u8  regen_tick;
    u8  post_mud_timer;
    u8  dutch_burst_cnt;
    u8  anna_flare_timer;
    u8  machete_cd;
    u8  combo;
    u16 combo_timer;
    u8  banner_timer;
    u8  banner_kind;
} squad_state_t;

extern const hero_def_t g_hero_defs[HERO_COUNT];

void squad_init(void);
void squad_select_hero(u8 hero_idx);
void squad_prepare_next_loop(void);
void squad_tick(u8 is_muddy, u8 was_muddy, s16 px, s16 py);
u8   squad_try_mud_switch(s16 px, s16 py);
u8   squad_try_overdrive(s16 px, s16 py);
u8   squad_take_damage(u8 dmg, s16 px, s16 py);
void squad_add_overdrive(u8 amount);
void squad_heal_all_living(u8 hp_amount);
void squad_revive_or_heal_medevac(u8 hp_amount);
void squad_register_kill(u16 base_pts, u8 is_counter_kill);
void squad_register_kill_ex(u16 base_pts, u8 is_counter_kill, u8 is_trap);
u16  squad_get_total_kills(void);
void squad_on_perfect_dodge(void);
void squad_set_banner(u8 kind, u8 duration);
void squad_trigger_warm_flash(u8 duration);
u8   squad_get_damage_mult(u8 is_muddy);
u8   squad_get_active_max_hp(void);
const hero_def_t    *squad_active_def(void);
const squad_state_t *squad_get(void);

#endif /* HUNTER_SQUAD_H */
