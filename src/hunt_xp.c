/*
 * hunt_xp.c — Trophées Predator, Jauge de Palier, Escalade 1..5 Crânes, Roulette & Capsules
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "hunt_xp.h"
#include "player.h"
#include "squad.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "crom_assets.h"
#include "video.h"

#define MAX_HUNT_DROPS      24u
#define MAX_GOLD_PER_MAP    6u

typedef struct {
    s32 x_fp, y_fp;
    u16 ttl;
    u8  kind, active;
} hunt_drop_t;

static hunt_state_t g_hunt;
static hunt_drop_t  g_drops[MAX_HUNT_DROPS];
static s8           g_modal_prev_dx;

static const char *const k_upg_titles[UPG_COUNT] = {
    "FUSIL AUTO",       "TAILLADE MACHETTE","PLASMA RICOCHET",  "MORTIER AUTO",
    "BOTTES DE MARAIS", "ROULADE ESQUIVE",  "ARMURE DE BOUE",   "TROUSSE MEDICALE",
    "AIMANT A PLAQUES", "COUTEAUX ORBITAUX","BOULES DE FEU",    "AIMANT PERMANENT"
};

static const char *const k_upg_descs[UPG_COUNT] = {
    "RAFALE RAPIDE X2..X5 + DOS",
    "GRAND ARC G/D PERFORANT",
    "RAYON CYAN 2..6 REBONDS",
    "1..4 OBUS EN CLOCHE AUTO",
    "VITESSE +15% EAU & BOUE",
    "ROULADE 18F + CONTRE-TIR",
    "COUVERT +3S & EMBUSCADE +50%",
    "SOIGNE L'ESCOUADE (+40 PV)",
    "+40% RAYON COLLECTE",
    "1..5 LAMES TOURNANTES AUTO",
    "EVENTAIL 3..5 FEUX EXPLOSIFS",
    "AIMANT LARGE & XP CHASSE +25%"
};

static const u8  k_rack_wpns[6] = { UPG_MACHETE, UPG_SALVO, UPG_FIREBALL, UPG_PLASMA, UPG_KNIVES, UPG_MORTAR };
static const u16 k_trophy_xp[5] = { 12u, 30u, 130u, 190u, 400u };

static void count_active_upgrades(void) {
    u8 i, cnt = 0u;
    for (i = 0u; i < UPG_COUNT; i++) {
        if (g_hunt.levels[i] > 0u) cnt++;
    }
    g_hunt.active_upg_count = cnt;
}

static void apply_upgrade_grant(u8 upg_id) {
    if (upg_id >= UPG_COUNT) upg_id = 0u;
    if (g_hunt.levels[upg_id] < UPG_MAX_LV) {
        g_hunt.levels[upg_id]++;
    }
    count_active_upgrades();
    if (upg_id == UPG_MEDKIT) {
        squad_revive_or_heal_medevac(4u);
    }
    player_add_score32(rpg_calc_score(1000u, 1u, 0u));
}

static u8 pick_available_upgrade(u8 avoid_a, u8 avoid_b) {
    u8 start = (u8)(rng_u8() & 15u), k;
    /* Favorise à 65 % le déblocage/cumul des 6 armes automatiques du Rack Survivor */
    if ((rng_u8() & 3u) != 0u) {
        u8 ws = (u8)(rng_u8() & 7u);
        while (ws >= 6u) ws = (u8)(ws - 6u);
        for (k = 0u; k < 6u; k++) {
            u8 wi = (u8)(ws + k);
            u8 id;
            if (wi >= 6u) wi = (u8)(wi - 6u);
            id = k_rack_wpns[wi];
            if (id != avoid_a && id != avoid_b && g_hunt.levels[id] < UPG_MAX_LV) return id;
        }
    }
    while (start >= UPG_COUNT) start = (u8)(start - UPG_COUNT);
    for (k = 0u; k < UPG_COUNT; k++) {
        u8 id = (u8)(start + k);
        if (id >= UPG_COUNT) id = (u8)(id - UPG_COUNT);
        if (id != avoid_a && id != avoid_b && g_hunt.levels[id] < UPG_MAX_LV) return id;
    }
    for (k = 0u; k < UPG_COUNT; k++) {
        u8 id = (u8)(start + k);
        if (id >= UPG_COUNT) id = (u8)(id - UPG_COUNT);
        if (id != avoid_a && id != avoid_b) return id;
    }
    return 0u;
}

void hunt_xp_reset_map_caches(void) {
    u8 i;
    for (i = 0u; i < MAX_HUNT_DROPS; i++) g_drops[i].active = 0u;
    g_hunt.gold_spawned = 0u;
    g_hunt.modal_mode = MODAL_NONE;
}

void hunt_xp_init_run(void) {
    u8 i;
    for (i = 0u; i < UPG_COUNT; i++) g_hunt.levels[i] = 0u;
    g_hunt.levels[UPG_SALVO] = 1u; /* Arme de Base du Commando LV.1 dès 00:00 */
    g_hunt.active_upg_count = 1u;
    g_hunt.threat_skulls = 1u;
    g_hunt.predator_kills = 0u;
    g_hunt.xp_cur = 0u;
    g_hunt.xp_next = 84u;
    g_hunt.tier_num = 0u;
    g_hunt.roul_timer = 0u;
    g_hunt.roul_cur_icon = 0u;
    g_hunt.roul_winner = 0u;
    g_hunt.roul_steps_left = 0u;
    g_hunt.roul_slide_px = 0u;
    g_hunt.cap_sel = 0u;
    g_modal_prev_dx = 0;
    hunt_xp_reset_map_caches();
}

static void spawn_drop_internal(u8 kind, s16 wx, s16 wy, u16 ttl) {
    u8 i;
    for (i = 0u; i < MAX_HUNT_DROPS; i++) {
        if (g_drops[i].active == 0u) {
            g_drops[i].x_fp = PX_TO_FP(wx);
            g_drops[i].y_fp = PX_TO_FP(wy);
            g_drops[i].ttl = ttl;
            g_drops[i].kind = kind;
            g_drops[i].active = 1u;
            return;
        }
    }
}

void hunt_xp_spawn_trophy(u8 kind, s16 wx, s16 wy) {
    if (kind > TROPHY_SKULL) kind = TROPHY_SHARD;
    spawn_drop_internal(kind, wx, wy, 1800u);
}

void hunt_xp_spawn_golden_capsule(s16 wx, s16 wy) {
    if (g_hunt.gold_spawned >= MAX_GOLD_PER_MAP) {
        hunt_xp_spawn_med_capsule(wx, wy);
        return;
    }
    g_hunt.gold_spawned++;
    spawn_drop_internal(DROP_CAP_GOLD, wx, wy, 0xFFFFu);
}

void hunt_xp_spawn_med_capsule(s16 wx, s16 wy) {
    spawn_drop_internal(DROP_CAP_MED, wx, wy, 1800u);
}

void hunt_xp_on_predator_killed(u8 is_elite, u8 is_boss, s16 wx, s16 wy) {
    if (g_hunt.predator_kills < 9999u) g_hunt.predator_kills++;
    if (is_boss != 0u) {
        hunt_xp_spawn_trophy(TROPHY_SKULL, wx, wy);
    } else if (is_elite != 0u) {
        hunt_xp_spawn_trophy(TROPHY_BLADES, wx, wy);
    } else {
        u8 tk = ((rng_u8() & 3u) == 0u) ? TROPHY_MASK : TROPHY_CORE;
        hunt_xp_spawn_trophy(tk, wx, wy);
    }
}

static void start_roulette_tier_up(void) {
    u8 start_icon;
    g_hunt.tier_num++;
    if (g_hunt.threat_skulls < 5u) g_hunt.threat_skulls++;
    g_hunt.xp_next = (u16)(84u + (u16)g_hunt.tier_num * 64u);
    g_hunt.roul_winner = pick_available_upgrade(0xFFu, 0xFFu);
    /* 16 crans exacts avant arrêt : (roul_winner + 12 - (16 mod 12)) mod 12 = (roul_winner + 8) mod 12 */
    start_icon = (u8)(g_hunt.roul_winner + 8u);
    if (start_icon >= UPG_COUNT) start_icon = (u8)(start_icon - UPG_COUNT);
    g_hunt.roul_cur_icon = start_icon;
    g_hunt.roul_steps_left = 16u;
    g_hunt.roul_slide_px = 0u;
    g_hunt.roul_timer = 0u;
    g_hunt.modal_mode = MODAL_ROULETTE;
    sound_push_overlay_bgm(BGM_ROULETTE);
    sound_play_sfx(SND_SFX_UI_BLIP);
}

static void start_golden_capsule_modal(void) {
    g_hunt.cap_choices[0] = pick_available_upgrade(0xFFu, 0xFFu);
    g_hunt.cap_choices[1] = pick_available_upgrade(g_hunt.cap_choices[0], 0xFFu);
    g_hunt.cap_choices[2] = pick_available_upgrade(g_hunt.cap_choices[0], g_hunt.cap_choices[1]);
    g_hunt.cap_sel = 0u;
    g_hunt.roul_timer = 0u;
    g_hunt.modal_mode = MODAL_CAPSULE_3;
    g_modal_prev_dx = 0;
    sound_push_overlay_bgm(BGM_ROULETTE);
    sound_play_sfx(SND_SFX_UI_BLIP);
}

static void add_hunt_xp(u16 pts) {
    if (g_hunt.levels[UPG_MAGNET] > 0u) {
        pts = (u16)(pts + (pts >> 2));
    }
    g_hunt.xp_cur = (u16)(g_hunt.xp_cur + pts);
    player_add_score32(rpg_calc_score((u32)pts << 2, 1u, 0u));
    if (g_hunt.xp_cur >= g_hunt.xp_next && g_hunt.modal_mode == MODAL_NONE) {
        g_hunt.xp_cur = (u16)(g_hunt.xp_cur - g_hunt.xp_next);
        start_roulette_tier_up();
    }
}

void hunt_xp_grant_dogtag(void) {
    add_hunt_xp(14u);
}

void hunt_xp_update_drops(s16 pl_x, s16 pl_y, u8 magnet_held) {
    u8 i, mag_lv = g_hunt.levels[UPG_MAGNET], tag_lv = g_hunt.levels[UPG_TAG_MAGNET];
    s16 bonus_q8  = (s16)mulu16((u16)tag_lv, 102u);
    s16 base_pick = (s16)(28 + (s16)(mag_lv << 2));
    s16 base_mag  = (mag_lv > 0u) ? (s16)(136 + (s16)mulu16((u16)(mag_lv - 1u), 42u)) : 56;
    s16 pickup_r  = (s16)(base_pick + (muls16(base_pick, bonus_q8) >> 8));
    s16 magnet_r  = (s16)(base_mag  + (muls16(base_mag,  bonus_q8) >> 8));
    s16 pull_spd  = (s16)((mag_lv > 0u || tag_lv > 0u) ? (12u + mag_lv + tag_lv) : 7u);
    (void)magnet_held;

    for (i = 0u; i < MAX_HUNT_DROPS; i++) {
        hunt_drop_t *d = &g_drops[i];
        s16 dx, dy, dist;
        if (d->active == 0u) continue;
        if (d->ttl != 0xFFFFu) {
            if (d->ttl == 0u) { d->active = 0u; continue; }
            d->ttl--;
        }
        dx = (s16)(pl_x - FP_TO_PX(d->x_fp)); dy = (s16)(pl_y - FP_TO_PX(d->y_fp));
        if (dx > magnet_r || dx < -magnet_r || dy > magnet_r || dy < -magnet_r) continue;
        dist = manhattan16(dx, dy);

        if (dist <= pickup_r) {
            u8 kind = d->kind;
            d->active = 0u; sound_play_sfx(SND_SFX_UI_BLIP);
            if (kind <= TROPHY_SKULL) add_hunt_xp(k_trophy_xp[kind]);
            else if (kind == DROP_CAP_MED) { squad_heal_all_living(3u); squad_set_banner(6u, 60u); }
            else if (kind == DROP_CAP_GOLD && g_hunt.modal_mode == MODAL_NONE) start_golden_capsule_modal();
            continue;
        }
        if (d->kind != DROP_CAP_GOLD && dist <= magnet_r) {
            s32 ux, uy;
            math_unit_vec_fp(dx, dy, &ux, &uy);
            d->x_fp += muls16((s16)ux, pull_spd); d->y_fp += muls16((s16)uy, pull_spd);
        }
    }
}

void hunt_xp_render_drops(s16 cam_x, s16 cam_y) {
    static const u16 k_spr[7] = {
        CROM_ID_DOGTAG_SILVER_0, CROM_ID_TROPHY_CORE, CROM_ID_TROPHY_MASK,
        CROM_ID_TROPHY_BLADES,   CROM_ID_TROPHY_SKULL,
        CROM_ID_LOOT_CAP_GOLD,   CROM_ID_LOOT_CAP_MED
    };
    u8 i;

    for (i = 0u; i < MAX_HUNT_DROPS; i++) {
        const hunt_drop_t *d = &g_drops[i];
        u8 k;
        s16 ox, sx, sy;
        if (d->active == 0u) continue;
        k = (d->kind < 7u) ? d->kind : 0u;
        ox = (k >= TROPHY_MASK && k <= TROPHY_SKULL) ? 16 : 8;
        sx = (s16)(FP_TO_PX(d->x_fp) - cam_x - ox); sy = (s16)(FP_TO_PX(d->y_fp) - cam_y - ox);
        if (sx > -32 && sx < SCREEN_W && sy > -32 && sy < SCREEN_H)
            (void)video_draw_loot(k_spr[k], sx, sy);
    }
}

u8 hunt_xp_is_modal_active(void) {
    return (u8)(g_hunt.modal_mode != MODAL_NONE);
}

u8 hunt_xp_update_modal(const arcade_input_t *in) {
    if (g_hunt.modal_mode == MODAL_ROULETTE) {
        g_hunt.roul_timer++;
        if (g_hunt.roul_steps_left > 0u) {
            u8 st = g_hunt.roul_steps_left;
            u8 spd = (st >= 11u) ? 12u : ((st >= 7u) ? 8u : ((st >= 4u) ? 5u : ((st >= 2u) ? 3u : 2u)));
            g_hunt.roul_slide_px = (u8)(g_hunt.roul_slide_px + spd);
            if (g_hunt.roul_slide_px >= 48u) {
                g_hunt.roul_slide_px = (u8)(g_hunt.roul_slide_px - 48u);
                g_hunt.roul_cur_icon++;
                if (g_hunt.roul_cur_icon >= UPG_COUNT) g_hunt.roul_cur_icon = 0u;
                g_hunt.roul_steps_left--;
                if (g_hunt.roul_steps_left == 0u) {
                    g_hunt.roul_cur_icon = g_hunt.roul_winner;
                    g_hunt.roul_slide_px = 0u;
                    g_hunt.roul_timer = 1u;
                    apply_upgrade_grant(g_hunt.roul_winner);
                    sound_play_sfx(SND_SFX_SHOT_HEAVY);
                } else {
                    sound_play_sfx(SND_SFX_UI_BLIP);
                }
            } else if (g_hunt.roul_timer > 18u &&
                       (((in->pressed & INPUT_BTN_ROLL) != 0u) || ((in->sys_pressed & SYS_BTN_START) != 0u))) {
                g_hunt.roul_steps_left = 0u;
                g_hunt.roul_slide_px = 0u;
                g_hunt.roul_cur_icon = g_hunt.roul_winner;
                g_hunt.roul_timer = 1u;
                apply_upgrade_grant(g_hunt.roul_winner);
                sound_play_sfx(SND_SFX_SHOT_HEAVY);
            }
        } else {
            /* Bonus remporté affiché clairement (icône + nom + niveau) avant reprise propre */
            if ((g_hunt.roul_timer > 18u &&
                 (((in->pressed & INPUT_BTN_ROLL) != 0u) || ((in->sys_pressed & SYS_BTN_START) != 0u))) ||
                g_hunt.roul_timer >= 180u) {
                g_hunt.modal_mode = MODAL_NONE;
                sound_pop_overlay_bgm();
                return 1u;
            }
        }
        return 0u;
    }

    if (g_hunt.modal_mode == MODAL_CAPSULE_3) {
        u8 edge_x = (u8)(in->dx != 0 && in->dx != g_modal_prev_dx);
        g_modal_prev_dx = in->dx;
        g_hunt.roul_timer++;
        if (edge_x != 0u) {
            if (in->dx < 0) g_hunt.cap_sel = (g_hunt.cap_sel == 0u) ? 2u : (u8)(g_hunt.cap_sel - 1u);
            else            g_hunt.cap_sel = (g_hunt.cap_sel >= 2u) ? 0u : (u8)(g_hunt.cap_sel + 1u);
            sound_play_sfx(SND_SFX_UI_BLIP);
        }
        if (g_hunt.roul_timer > 10u &&
            (((in->pressed & INPUT_BTN_ROLL) != 0u) || ((in->sys_pressed & SYS_BTN_START) != 0u))) {
            apply_upgrade_grant(g_hunt.cap_choices[g_hunt.cap_sel]);
            g_hunt.modal_mode = MODAL_NONE;
            sound_play_sfx(SND_SFX_SHOT_HEAVY);
            sound_pop_overlay_bgm();
            return 1u;
        }
    }
    return 0u;
}

u8 hunt_xp_get_level(u8 upg_id)       { return (upg_id < UPG_COUNT) ? g_hunt.levels[upg_id] : 0u; }
u8 hunt_xp_get_threat_skulls(void)    { return g_hunt.threat_skulls; }

u8 hunt_xp_get_gauge_pct(void) {
    /* Division-free percentage approximation for xp_next in 100..800 */
    u32 num = (u32)g_hunt.xp_cur * 100u;
    u16 step = g_hunt.xp_next;
    u8 pct = 0u;
    if (step == 0u) return 0u;
    while (num >= (u32)(step * 10u) && pct <= 90u) { num -= (u32)(step * 10u); pct = (u8)(pct + 10u); }
    while (num >= (u32)step && pct < 100u)         { num -= (u32)step;        pct++; }
    return pct;
}

u8 hunt_xp_find_nearest_loot(s16 px, s16 py, s16 *out_wx, s16 *out_wy) {
    u8 i, found = 0u;
    s16 best_d = 30000;
    for (i = 0u; i < MAX_HUNT_DROPS; i++) {
        if (g_drops[i].active != 0u && g_drops[i].kind >= TROPHY_CORE) {
            s16 wx = FP_TO_PX(g_drops[i].x_fp), wy = FP_TO_PX(g_drops[i].y_fp);
            s16 d = manhattan16((s16)(wx - px), (s16)(wy - py));
            if (g_drops[i].kind == DROP_CAP_GOLD) d >>= 1;
            if (d < best_d) { best_d = d; *out_wx = wx; *out_wy = wy; found = 1u; }
        }
    }
    return found;
}

const hunt_state_t *hunt_xp_get(void)          { return &g_hunt; }
const char *hunt_xp_get_title(u8 upg_id)       { return (upg_id < UPG_COUNT) ? k_upg_titles[upg_id] : ""; }
const char *hunt_xp_get_desc(u8 upg_id)        { return (upg_id < UPG_COUNT) ? k_upg_descs[upg_id]  : ""; }
