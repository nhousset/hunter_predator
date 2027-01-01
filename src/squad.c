/*
 * squad.c — Escouade de 5 Commandos, Animations Multi-Frames, Relais Boue & Surcharges
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#include "squad.h"
#include "deck.h"
#include "player.h"
#include "weapons.h"
#include "enemies.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "crom_assets.h"

const hero_def_t g_hero_defs[HERO_COUNT] = {
    {
        "BLAIN ", 'B', 15u, 584u,  3u, 5u, 180u, 210, 2u,
        CROM_ID_ST_BLAIN_IDLE_0, CROM_ID_ST_BLAIN_IDLE_1, CROM_ID_ST_BLAIN_RUN_0, CROM_ID_ST_BLAIN_RUN_1,
        CROM_ID_ST_BLAIN_RUN_2, CROM_ID_ST_BLAIN_RUN_3, CROM_ID_ST_BLAIN_FIRE_1, CROM_ID_ST_BLAIN_FIRE_3,
        CROM_ID_BLAIN_PORT, CROM_ID_BLAIN_PORT_MUD, PAL_HERO_MUD_BLAIN
    },
    {
        "BILLY ", 'L', 10u, 700u, 13u, 3u, 180u, 175, 2u,
        CROM_ID_ST_BILLY_IDLE_0, CROM_ID_ST_BILLY_IDLE_1, CROM_ID_ST_BILLY_RUN_0, CROM_ID_ST_BILLY_RUN_1,
        CROM_ID_ST_BILLY_RUN_2, CROM_ID_ST_BILLY_RUN_3, CROM_ID_ST_BILLY_FIRE_1, CROM_ID_ST_BILLY_FIRE_2,
        CROM_ID_BILLY_PORT, CROM_ID_BILLY_PORT_MUD, PAL_HERO_MUD_BILLY
    },
    {
        "DILLON", 'I',  8u, 664u,  6u, 3u, 180u, 220, 2u,
        CROM_ID_ST_DILLON_IDLE_0, CROM_ID_ST_DILLON_IDLE_1, CROM_ID_ST_DILLON_RUN_0, CROM_ID_ST_DILLON_RUN_1,
        CROM_ID_ST_DILLON_RUN_2, CROM_ID_ST_DILLON_RUN_3, CROM_ID_ST_DILLON_FIRE_1, CROM_ID_ST_DILLON_FIRE_3,
        CROM_ID_DILLON_PORT, CROM_ID_DILLON_PORT_MUD, PAL_HERO_MUD_DILLON
    },
    {
        "DUTCH ", 'D',  6u, 680u,  7u, 3u, 180u, 220, 2u,
        CROM_ID_ST_DUTCH_IDLE_0, CROM_ID_ST_DUTCH_IDLE_1, CROM_ID_ST_DUTCH_RUN_0, CROM_ID_ST_DUTCH_RUN_1,
        CROM_ID_ST_DUTCH_RUN_2, CROM_ID_ST_DUTCH_RUN_3, CROM_ID_ST_DUTCH_FIRE_1, CROM_ID_ST_DUTCH_FIRE_3,
        CROM_ID_DUTCH_PORT, CROM_ID_DUTCH_PORT_MUD, PAL_HERO_MUD_DUTCH
    },
    {
        "ANNA  ", 'A',  8u, 688u,  7u, 2u, 180u, 230, 2u,
        CROM_ID_ANNA_DOWN_0, CROM_ID_ANNA_DOWN_1, CROM_ID_ANNA_UP_0, CROM_ID_ANNA_UP_1,
        CROM_ID_ANNA_SIDE, CROM_ID_ANNA_SIDE_1, CROM_ID_ANNA_SHOOT_0, CROM_ID_ANNA_SHOOT_1,
        CROM_ID_ANNA_PORT, CROM_ID_ANNA_PORT_MUD, PAL_HERO_MUD_ANNA
    },
};

static squad_state_t g_squad;
static u16           g_total_kills;
static u8            g_selected_hero = HERO_BILLY;

void squad_select_hero(u8 hero_idx) {
    if (hero_idx < HERO_COUNT) g_selected_hero = hero_idx;
}

void squad_init(void) {
    u8 i;
    g_squad.active_idx = g_selected_hero;
    for (i = 0u; i < HERO_COUNT; i++) g_squad.hp[i] = 0u;
    g_squad.hp[g_selected_hero] = g_hero_defs[g_selected_hero].max_hp;
    g_squad.alive_count = 1u;
    g_squad.overdrive = 50u;
    g_squad.ovr_timer = 0u;
    g_squad.ovr_angle32 = 0u;
    g_squad.thermal_flash_timer = 0u;
    g_squad.switch_cooldown = 0u;
    g_squad.mud_wave_timer = 0u;
    g_squad.regen_tick = 0u;
    g_squad.post_mud_timer = 0u;
    g_squad.dutch_burst_cnt = 0u;
    g_squad.anna_flare_timer = 0u;
    g_squad.machete_cd = 0u;
    g_squad.combo = 1u;
    g_squad.combo_timer = 0u;
    g_squad.banner_timer = 0u;
    g_squad.banner_kind = 0u;
    g_total_kills = 0u;
}

void squad_prepare_next_loop(void) {
    squad_heal_all_living(2u);
    g_squad.ovr_timer = 0u;
    g_squad.thermal_flash_timer = 0u;
    g_squad.switch_cooldown = 0u;
    g_squad.mud_wave_timer = 0u;
    g_squad.post_mud_timer = 0u;
    g_squad.banner_timer = 0u;
    g_squad.banner_kind = 0u;
    g_total_kills = 0u;
}

void squad_set_banner(u8 kind, u8 duration) {
    g_squad.banner_kind = kind;
    g_squad.banner_timer = duration;
}

void squad_trigger_warm_flash(u8 duration) {
    if (duration > g_squad.thermal_flash_timer) g_squad.thermal_flash_timer = duration;
}

u8 squad_try_mud_switch(s16 px, s16 py) {
    /* Zéro switch d'escouade en jeu : Bouton B = toujours Roulade / Esquive ! */
    (void)px; (void)py;
    return 0u;
}

static void execute_hero_overdrive_step(s16 px, s16 py) {
    u8 hero = g_squad.active_idx;
    if (hero == HERO_BLAIN) {
        if ((g_squad.ovr_timer & 1u) == 0u) {
            weapons_fire_angle32(px, py, g_squad.ovr_angle32, 3u, 2u, 0u);
            weapons_fire_angle32(px, py, (u8)((g_squad.ovr_angle32 + 16u) & 31u), 3u, 2u, 0u);
            g_squad.ovr_angle32 = (u8)((g_squad.ovr_angle32 + 1u) & 31u);
        }
    } else if (hero == HERO_BILLY) {
        if ((g_squad.ovr_timer & 3u) == 0u) enemies_melee_cleave(px, py, 42, 8u, 1u);
    } else if (hero == HERO_DILLON) {
        if ((g_squad.ovr_timer & 1u) == 0u) {
            weapons_fire_angle32(px, py, g_squad.ovr_angle32, 3u, 1u, 0u);
            weapons_fire_angle32(px, py, (u8)((g_squad.ovr_angle32 + 8u) & 31u), 3u, 1u, 0u);
            weapons_fire_angle32(px, py, (u8)((g_squad.ovr_angle32 + 16u) & 31u), 3u, 1u, 0u);
            weapons_fire_angle32(px, py, (u8)((g_squad.ovr_angle32 + 24u) & 31u), 3u, 1u, 0u);
            g_squad.ovr_angle32 = (u8)((g_squad.ovr_angle32 + 1u) & 31u);
        }
    }
}

u8 squad_try_overdrive(s16 px, s16 py) {
    u8 k, hero;
    if (g_squad.overdrive < OVERDRIVE_MAX || g_squad.alive_count == 0u) return 0u;

    g_squad.overdrive = 0u;
    g_squad.thermal_flash_timer = 0u;
    g_squad.ovr_angle32 = 0u;
    squad_set_banner(4u, 65u);
    sound_play_sfx(SND_SFX_LOG_EXPLODE);
    enemies_reveal_all_onscreen(300u, 15u);

    hero = g_squad.active_idx;
    if (hero == HERO_DUTCH) {
        static const u8 hex_angles[6] = { 0u, 5u, 11u, 16u, 21u, 27u };
        for (k = 0u; k < 6u; k++) weapons_fire_angle32(px, py, hex_angles[k], 7u, 1u, 1u);
    } else if (hero == HERO_BLAIN) {
        g_squad.ovr_timer = 90u;
    } else if (hero == HERO_BILLY) {
        g_squad.ovr_timer = 48u;
        player_grant_invuln(50u);
    } else if (hero == HERO_DILLON) {
        static const u8 quad_angles[4] = { 4u, 12u, 20u, 28u };
        g_squad.ovr_timer = 60u;
        for (k = 0u; k < 4u; k++) weapons_fire_angle32(px, py, quad_angles[k], 6u, 1u, 1u);
    } else {
        enemies_reveal_all_onscreen(360u, 90u);
        enemies_melee_cleave(px, py, 160, 5u, 1u);
        g_squad.mud_wave_timer = 18u;
    }
    return 1u;
}

void squad_tick(u8 is_muddy, u8 was_muddy, s16 px, s16 py) {
    u8 i;
    if (g_squad.switch_cooldown > 0u)     g_squad.switch_cooldown--;
    if (g_squad.mud_wave_timer > 0u)      g_squad.mud_wave_timer--;
    if (g_squad.thermal_flash_timer > 0u) g_squad.thermal_flash_timer--;
    if (g_squad.banner_timer > 0u)        g_squad.banner_timer--;
    if (g_squad.machete_cd > 0u)          g_squad.machete_cd--;

    if (is_muddy == 0u && was_muddy != 0u) g_squad.post_mud_timer = BILLY_AMBUSH_F;
    else if (is_muddy != 0u)               g_squad.post_mud_timer = BILLY_AMBUSH_F;
    else if (g_squad.post_mud_timer > 0u)  g_squad.post_mud_timer--;

    g_squad.regen_tick++;
    if (g_squad.regen_tick >= REGEN_PERIOD_F) {
        g_squad.regen_tick = 0u;
        for (i = 0u; i < HERO_COUNT; i++) {
            if (i != g_squad.active_idx && g_squad.hp[i] > 0u && g_squad.hp[i] < g_hero_defs[i].max_hp) {
                g_squad.hp[i]++;
            }
        }
    }

    if (g_squad.combo > 1u) {
        if (g_squad.combo_timer > 0u) g_squad.combo_timer--;
        else                          g_squad.combo = 1u;
    }

    if (g_squad.active_idx == HERO_BILLY && g_squad.machete_cd == 0u) {
        u8 mult = squad_get_damage_mult(is_muddy);
        if (enemies_melee_cleave(px, py, 34, (u8)(3u * mult), 1u) != 0u) {
            g_squad.machete_cd = 15u;
            player_notify_melee(0);
        }
    }

    if (g_squad.active_idx == HERO_ANNA) {
        g_squad.anna_flare_timer++;
        if (g_squad.anna_flare_timer >= ANNA_FLARE_PERIOD_F) {
            g_squad.anna_flare_timer = 0u;
            weapons_spawn_anna_flare(px, py);
        }
    }

    if (g_squad.ovr_timer > 0u) {
        g_squad.ovr_timer--;
        execute_hero_overdrive_step(px, py);
    }
}

u8 squad_take_damage(u8 dmg, s16 px, s16 py) {
    u8 cur = g_squad.active_idx;
    if (g_squad.alive_count == 0u || g_squad.hp[cur] == 0u) return 0u;
    if (g_squad.hp[cur] > dmg) {
        g_squad.hp[cur] = (u8)(g_squad.hp[cur] - dmg);
        player_grant_invuln(30u);
        return 1u;
    }

    g_squad.hp[cur] = 0u;
    g_squad.ovr_timer = 0u;
    if (g_squad.alive_count > 0u) g_squad.alive_count--;
    (void)px; (void)py;
    return 1u;
}

void squad_add_overdrive(u8 amount) {
    u16 next = (u16)(g_squad.overdrive + amount);
    g_squad.overdrive = (next > OVERDRIVE_MAX) ? OVERDRIVE_MAX : (u8)next;
}

u8 squad_get_active_max_hp(void) {
    u8 m = (u8)(g_hero_defs[g_squad.active_idx].max_hp + deck_get()->bonus_max_hp);
    return (m > 30u) ? 30u : m;
}

void squad_heal_all_living(u8 hp_amount) {
    u8 i;
    for (i = 0u; i < HERO_COUNT; i++) {
        if (g_squad.hp[i] > 0u) {
            u8 cap = (i == g_squad.active_idx) ? squad_get_active_max_hp() : g_hero_defs[i].max_hp;
            u8 nhp = (u8)(g_squad.hp[i] + hp_amount);
            g_squad.hp[i] = (nhp > cap) ? cap : nhp;
        }
    }
}

void squad_revive_or_heal_medevac(u8 hp_amount) {
    u8 i, revived = 0u;
    squad_heal_all_living(hp_amount);
    for (i = 0u; i < HERO_COUNT; i++) {
        if (g_squad.hp[i] == 0u && revived == 0u) {
            g_squad.hp[i] = (u8)(g_hero_defs[i].max_hp >> 1);
            g_squad.alive_count++;
            revived = 1u;
        }
    }
}

void squad_register_kill_ex(u16 base_pts, u8 is_counter_kill, u8 is_trap) {
    u32 pts = (u32)base_pts;
    if (g_total_kills < 60000u) g_total_kills++;
    if (is_counter_kill != 0u) {
        if (g_squad.active_idx == HERO_DILLON) pts += (pts >> 1);
        squad_set_banner(3u, 65u);
    }
    if (g_squad.combo < 8u) g_squad.combo++;
    g_squad.combo_timer = 270u;
    player_add_score32(rpg_calc_score(pts, g_squad.combo, is_trap));
    squad_add_overdrive((is_counter_kill != 0u || is_trap != 0u) ? 20u : 9u);
}

void squad_register_kill(u16 base_pts, u8 is_counter_kill) {
    squad_register_kill_ex(base_pts, is_counter_kill, 0u);
}

u16 squad_get_total_kills(void) { return g_total_kills; }

void squad_on_perfect_dodge(void) {
    squad_add_overdrive(25u);
    if (g_squad.combo < 8u) g_squad.combo++;
    g_squad.combo_timer = 270u;
    player_add_score32(rpg_calc_score(500u, g_squad.combo, 0u));
    sound_play_sfx(SND_SFX_MUD_SWITCH);
    squad_set_banner(2u, 60u);
}

u8 squad_get_damage_mult(u8 is_muddy) {
    if (g_squad.active_idx == HERO_BILLY && (is_muddy != 0u || g_squad.post_mud_timer > 0u)) {
        return 3u;
    }
    return 1u;
}

const hero_def_t    *squad_active_def(void) { return &g_hero_defs[g_squad.active_idx]; }
const squad_state_t *squad_get(void)        { return &g_squad; }
