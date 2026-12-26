/*
 * weapons_arsenal.c — Taillade Machette G/D, Couteaux Orbitaux, Mortier Ciblé & Étincelles Plasma
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "weapons.h"
#include "enemies_priv.h"
#include "director.h"
#include "player.h"
#include "squad.h"
#include "palm_grid.h"
#include "destructibles.h"
#include "hunt_xp.h"
#include "math_rng.h"
#include "sound.h"
#include "video.h"
#include "render_sort.h"
#include "crom_assets.h"

#define MAX_MORTAR_STRIKES  4u
#define MAX_PLASMA_SPARKS   6u
#define MORTAR_FLIGHT_F     22u

typedef struct {
    s16 sx, sy, tx, ty;
    u8  tick, dmg, active;
} mortar_strike_t;

typedef struct {
    s16 wx, wy;
    u8  ttl, active;
} spark_fx_t;

typedef struct {
    s32 x_fp, y_fp;
    u16 ttl;
    u8  is_gold, active;
} loot_item_t;

static mortar_strike_t g_mortars[MAX_MORTAR_STRIKES];
static spark_fx_t      g_sparks[MAX_PLASMA_SPARKS];
static loot_item_t     g_loot_items[MAX_LOOT_ITEMS];
static u8 g_slash_cd, g_slash_timer, g_slash_mask, g_slash_side;
static u8 g_mortar_cd, g_orb_angle, g_orb_hit_tick, g_active_loot_count;

void arsenal_fx_init(void) {
    u8 i;
    for (i = 0u; i < MAX_MORTAR_STRIKES; i++) g_mortars[i].active = 0u;
    for (i = 0u; i < MAX_PLASMA_SPARKS; i++)  g_sparks[i].active = 0u;
    for (i = 0u; i < MAX_LOOT_ITEMS; i++)     g_loot_items[i].active = 0u;
    g_slash_cd = 10u; g_slash_timer = 0u; g_slash_mask = 0u; g_slash_side = 0u;
    g_mortar_cd = 20u; g_orb_angle = 0u; g_orb_hit_tick = 0u; g_active_loot_count = 0u;
}

void weapons_drop_dog_tag_ex(s16 wx, s16 wy, u8 is_gold) {
    u8 i, oldest_idx = 0u;
    u16 oldest_ttl = 0xFFFFu;
    for (i = 0u; i < MAX_LOOT_ITEMS; i++) {
        if (g_loot_items[i].active == 0u) {
            g_loot_items[i].x_fp = PX_TO_FP(wx);
            g_loot_items[i].y_fp = PX_TO_FP(wy);
            g_loot_items[i].ttl = 1800u;
            g_loot_items[i].is_gold = is_gold;
            g_loot_items[i].active = 1u;
            return;
        }
        if (g_loot_items[i].ttl < oldest_ttl) {
            oldest_ttl = g_loot_items[i].ttl;
            oldest_idx = i;
        }
    }
    /* Pool plein : crédite la plus ancienne plaque sans perte d'XP et place la nouvelle au point de mort ! */
    player_add_dog_tag();
    if (g_loot_items[oldest_idx].is_gold != 0u) player_add_dog_tag();
    g_loot_items[oldest_idx].x_fp = PX_TO_FP(wx);
    g_loot_items[oldest_idx].y_fp = PX_TO_FP(wy);
    g_loot_items[oldest_idx].ttl = 1800u;
    g_loot_items[oldest_idx].is_gold = is_gold;
    g_loot_items[oldest_idx].active = 1u;
}

void weapons_drop_dog_tag(s16 wx, s16 wy, s8 offset_x) {
    weapons_drop_dog_tag_ex((s16)(wx + (s16)offset_x), wy, 0u);
}

u8 weapons_get_active_loot(void) { return g_active_loot_count; }

void weapons_spawn_plasma_spark(s16 wx, s16 wy) {
    u8 i;
    for (i = 0u; i < MAX_PLASMA_SPARKS; i++) {
        if (g_sparks[i].active == 0u) {
            g_sparks[i].wx = wx; g_sparks[i].wy = wy;
            g_sparks[i].ttl = 7u; g_sparks[i].active = 1u;
            return;
        }
    }
}

/* Niveau effectif des 6 armes du Rack HUD (1:Machette, 2:Fusil, 3:Feu, 4:Plasma, 5:Couteaux, 6:Mortier) */
u8 weapons_get_rack_level(u8 slot_0_5) {
    static const u8 k_slot_upg[6] = {
        UPG_MACHETE, UPG_SALVO, UPG_FIREBALL, UPG_PLASMA, UPG_KNIVES, UPG_MORTAR
    };
    u8 lv;
    if (slot_0_5 >= 6u) return 0u;
    lv = hunt_xp_get_level(k_slot_upg[slot_0_5]);
    if (slot_0_5 == 1u && lv == 0u) lv = 1u;
    if (slot_0_5 == 0u && squad_get()->active_idx == HERO_BILLY && lv == 0u) lv = 1u;
    if (slot_0_5 == 5u && squad_get()->active_idx == HERO_DUTCH && lv == 0u) lv = 1u;
    return lv;
}

static void cleave_machete_side(s16 px, s16 py, s8 dir_x, u8 dmg) {
    s16 cx = (s16)(px + (s16)dir_x * 32);
    s16 cy = (s16)(py - 12);
    u8 i;
    palm_grid_blast_aoe(cx, py, 26);
    destructibles_blast_aoe(cx, py, 30, dmg);
    (void)director_damage_boss_aoe(cx, py, 46, dmg, PRED_DECLOAK_FRAMES);
    for (i = 0u; i < MAX_ENEMIES; i++) {
        enemy_slot_t *e = &g_enemy_pool[i];
        if (e->active == 0u) continue;
        if (iabs16((s16)(FP_TO_PX(e->x_fp) - cx)) <= 36 &&
            iabs16((s16)((FP_TO_PX(e->y_fp) - 12) - cy)) <= 26) {
            enemy_apply_damage_ex(i, dmg, 1u, 0u);
        }
    }
}

static void launch_mortar_salvo(const player_t *pl, u8 lv, s8 primary_t) {
    u8 count = (lv >= 5u) ? 4u : ((lv >= 4u) ? 3u : ((lv >= 2u) ? 2u : 1u));
    u8 dmg = (u8)(12u + (lv << 2));
    u8 spawned = 0u, scan = (u8)(rng_u8() & 31u), k;

    for (k = 0u; k < MAX_ENEMIES && spawned < count; k++) {
        u8 ei = (u8)(scan + k);
        s16 tx = 0, ty = 0;
        u8 s;
        while (ei >= MAX_ENEMIES) ei = (u8)(ei - MAX_ENEMIES);
        if (spawned == 0u && primary_t >= 0 && enemies_get_pos((u8)primary_t, &tx, &ty)) {
            /* Cible prioritaire en premier */
        } else if (g_enemy_pool[ei].active != 0u) {
            tx = FP_TO_PX(g_enemy_pool[ei].x_fp);
            ty = FP_TO_PX(g_enemy_pool[ei].y_fp);
            if (manhattan16((s16)(tx - pl->px), (s16)(ty - pl->py)) > 230) continue;
        } else {
            continue;
        }
        for (s = 0u; s < MAX_MORTAR_STRIKES; s++) {
            if (g_mortars[s].active == 0u) {
                g_mortars[s].sx = pl->px; g_mortars[s].sy = (s16)(pl->py - 14);
                g_mortars[s].tx = tx;     g_mortars[s].ty = ty;
                g_mortars[s].tick = 0u;   g_mortars[s].dmg = dmg;
                g_mortars[s].active = 1u;
                spawned++;
                break;
            }
        }
    }
    if (spawned > 0u) sound_play_sfx(SND_SFX_SHOT_HEAVY);
}

static void update_dog_tags_magnet(const player_t *pl) {
    u8 i, live = 0u, mag_lv = hunt_xp_get_level(UPG_MAGNET);
    s16 pickup_r = (s16)(MAGNET_RADIUS_PICKUP + (s16)(mag_lv << 2));
    s16 magnet_r = (mag_lv > 0u)
                   ? (s16)(MAGNET_RADIUS_UNLOCKED + (s16)(mag_lv - 1u) * 42)
                   : MAGNET_RADIUS_COMFORT;
    s32 pull_spd = (mag_lv > 0u) ? (s32)(12u + mag_lv) : 7;

    for (i = 0u; i < MAX_LOOT_ITEMS; i++) {
        loot_item_t *it = &g_loot_items[i];
        s16 dx, dy, dist_m;
        if (it->active == 0u) continue;
        if (it->ttl == 0u) { it->active = 0u; continue; }
        it->ttl--;
        dx = (s16)(pl->px - FP_TO_PX(it->x_fp));
        dy = (s16)(pl->py - FP_TO_PX(it->y_fp));
        dist_m = manhattan16(dx, dy);
        if (dist_m <= pickup_r) {
            u8 gold = it->is_gold;
            it->active = 0u;
            sound_play_sfx(SND_SFX_UI_BLIP);
            player_add_dog_tag();
            if (gold != 0u) player_add_dog_tag();
            continue;
        }
        if (dist_m <= magnet_r) {
            s32 ux, uy;
            math_unit_vec_fp(dx, dy, &ux, &uy);
            it->x_fp += ux * pull_spd;
            it->y_fp += uy * pull_spd;
        }
        live++;
    }
    g_active_loot_count = live;
}

void arsenal_fx_update(s8 primary_target) {
    static const u8 k_slash_cds[6]  = { 36u, 36u, 31u, 26u, 21u, 16u };
    static const u8 k_mortar_cds[6] = { 48u, 48u, 42u, 36u, 30u, 24u };
    const player_t *pl = player_get();
    u8 lv_mach = weapons_get_rack_level(0u);
    u8 lv_kniv = weapons_get_rack_level(4u);
    u8 lv_mort = weapons_get_rack_level(5u);
    u8 i;

    /* 1. Taillade Machette Auto (36 -> 16 frames, Droite puis Gauche, Double G+D dès LV.3 !) */
    if (g_slash_timer > 0u) g_slash_timer--;
    if (lv_mach > 0u) {
        if (g_slash_cd > 0u) g_slash_cd--;
        else {
            u8 dmg = (u8)((5u + (lv_mach << 1)) * squad_get_damage_mult(pl->is_muddy));
            g_slash_cd = k_slash_cds[(lv_mach <= 5u) ? lv_mach : 5u];
            g_slash_timer = 8u;
            if (lv_mach >= 3u) {
                g_slash_mask = 3u;
                cleave_machete_side(pl->px, pl->py,  1, dmg);
                cleave_machete_side(pl->px, pl->py, -1, dmg);
            } else {
                g_slash_side ^= 1u;
                g_slash_mask = (g_slash_side != 0u) ? 1u : 2u;
                cleave_machete_side(pl->px, pl->py, (g_slash_side != 0u) ? (s8)1 : (s8)-1, dmg);
            }
            sound_play_sfx(SND_SFX_MUD_SWITCH);
        }
    }

    /* 2. Couteaux Orbitaux (1 à 5 lames rotatives rapides en cercle permanent) */
    g_orb_angle = (u8)((g_orb_angle + 1u) & 31u);
    if (lv_kniv > 0u) {
        static const u8 k_step32[6] = { 32u, 32u, 16u, 11u, 8u, 6u };
        u8 n = (lv_kniv > 5u) ? 5u : lv_kniv;
        g_orb_hit_tick++;
        if (g_orb_hit_tick >= 5u) {
            u8 k, dmg = (u8)(2u + (lv_kniv >> 1));
            g_orb_hit_tick = 0u;
            for (k = 0u; k < n; k++) {
                u8 ang = (u8)((g_orb_angle + (u8)(k * k_step32[n])) & 31u);
                s16 ox = (s16)(pl->px + ((g_cos32[ang] * 38) >> 8));
                s16 oy = (s16)(pl->py + ((g_sin32[ang] * 38) >> 8) - 10);
                u8 dummy = 0xFFu;
                (void)enemies_hit_point_ex(ox, oy, 15u, dmg, 1u, &dummy);
            }
        }
    }

    /* 3. Mortier Auto Ciblé (48 -> 24 frames, 1..4 réticules rouges + obus en cloche + explosion) */
    if (lv_mort > 0u) {
        if (g_mortar_cd > 0u) g_mortar_cd--;
        else {
            g_mortar_cd = k_mortar_cds[(lv_mort <= 5u) ? lv_mort : 5u];
            launch_mortar_salvo(pl, lv_mort, primary_target);
        }
    }

    for (i = 0u; i < MAX_MORTAR_STRIKES; i++) {
        mortar_strike_t *m = &g_mortars[i];
        if (m->active == 0u) continue;
        m->tick++;
        if (m->tick == MORTAR_FLIGHT_F) {
            palm_grid_blast_aoe(m->tx, m->ty, 38);
            destructibles_blast_aoe(m->tx, m->ty, 48, m->dmg);
            enemies_aoe_blast(m->tx, m->ty, 54, m->dmg, PRED_DECLOAK_FRAMES);
            traps_trigger_impact(0u, 4u);
            sound_play_sfx(SND_SFX_LOG_EXPLODE);
        } else if (m->tick >= (u8)(MORTAR_FLIGHT_F + 10u)) {
            m->active = 0u;
        }
    }

    for (i = 0u; i < MAX_PLASMA_SPARKS; i++) {
        if (g_sparks[i].active != 0u) {
            if (g_sparks[i].ttl > 0u) g_sparks[i].ttl--;
            else g_sparks[i].active = 0u;
        }
    }

    update_dog_tags_magnet(pl);
}

void arsenal_fx_render_ground(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < MAX_MORTAR_STRIKES; i++) {
        const mortar_strike_t *m = &g_mortars[i];
        if (m->active != 0u && m->tick < MORTAR_FLIGHT_F && ((m->tick & 2u) == 0u)) {
            (void)video_draw_asset(CROM_ID_WPN_MORTAR_RET,
                                   (s16)(m->tx - cam_x - 16), (s16)(m->ty - cam_y - 16), 0u);
        }
    }
}

void arsenal_fx_render_sorted(s16 cam_x, s16 cam_y) {
    static const s8 k_bounce16[16] = { 0, -4, -7, -9, -10, -10, -9, -7, -4, -1, 0, -2, -3, -2, -1, 0 };
    static const u8 k_step32[6]    = { 32u, 32u, 16u, 11u, 8u, 6u };
    const player_t *pl = player_get();
    u8 mag_lv = hunt_xp_get_level(UPG_MAGNET);
    s16 mag_vis_r = (mag_lv > 0u) ? (s16)(MAGNET_RADIUS_UNLOCKED + (s16)(mag_lv - 1u) * 42) : 0;
    u8 lv_kniv = weapons_get_rack_level(4u);
    u8 i, k, n = (lv_kniv > 5u) ? 5u : lv_kniv;

    for (i = 0u; i < MAX_LOOT_ITEMS; i++) {
        if (g_loot_items[i].active != 0u) {
            const loot_item_t *it = &g_loot_items[i];
            s16 lx = FP_TO_PX(it->x_fp), ly = FP_TO_PX(it->y_fp);
            u16 age = (it->ttl <= 1800u) ? (u16)(1800u - it->ttl) : 16u;
            s16 bob = (age < 16u) ? (s16)k_bounce16[age] : (s16)(-((it->ttl >> 3) & 1u));
            u16 spr;
            if (mag_vis_r > 0 && manhattan16((s16)(pl->px - lx), (s16)(pl->py - ly)) <= mag_vis_r) {
                spr = ((it->ttl & 4u) != 0u) ? CROM_ID_DOGTAG_MAGNET : CROM_ID_DOGTAG_SILVER_1;
            } else if (((it->ttl + i) & 7u) < 2u) {
                spr = CROM_ID_DOGTAG_SILVER_1; /* Scintillement métallique bien repérable ! */
            } else {
                spr = (it->is_gold != 0u) ? CROM_ID_DOGTAG_GOLD : CROM_ID_DOGTAG_SILVER_0;
            }
            render_sort_add(spr, (s16)(lx - cam_x - 8), (s16)(ly - cam_y - 8 + bob),
                            (s16)(ly - cam_y + 6), 0u, 0u);
        }
    }

    for (k = 0u; k < n; k++) {
        u8 ang = (u8)((g_orb_angle + (u8)(k * k_step32[n])) & 31u);
        s16 ox = (s16)(pl->px + ((g_cos32[ang] * 38) >> 8));
        s16 oy = (s16)(pl->py + ((g_sin32[ang] * 38) >> 8) - 10);
        u16 spr = ((ang & 4u) != 0u) ? CROM_ID_ORB_KNIFE_1 : CROM_ID_ORB_KNIFE_0;
        render_sort_add(spr, (s16)(ox - cam_x - 8), (s16)(oy - cam_y - 8),
                        (s16)(oy - cam_y + 8), 0u, (u8)(ang >= 16u));
    }
}

void arsenal_fx_render_air(s16 cam_x, s16 cam_y) {
    const player_t *pl = player_get();
    u8 i;

    if (g_slash_timer > 0u) {
        s16 py_s = (s16)(pl->py - cam_y - 30);
        if ((g_slash_mask & 1u) != 0u) {
            (void)video_draw_asset(CROM_ID_WPN_SLASH_R, (s16)(pl->px - cam_x + 6), py_s, 0u);
        }
        if ((g_slash_mask & 2u) != 0u) {
            (void)video_draw_asset(CROM_ID_WPN_SLASH_L, (s16)(pl->px - cam_x - 54), py_s, 0u);
        }
    }

    for (i = 0u; i < MAX_PLASMA_SPARKS; i++) {
        if (g_sparks[i].active != 0u) {
            (void)video_draw_asset(CROM_ID_WPN_PLASMA_SPARK,
                                   (s16)(g_sparks[i].wx - cam_x - 8), (s16)(g_sparks[i].wy - cam_y - 8), 0u);
        }
    }

    for (i = 0u; i < MAX_MORTAR_STRIKES; i++) {
        const mortar_strike_t *m = &g_mortars[i];
        if (m->active == 0u) continue;
        if (m->tick < MORTAR_FLIGHT_F) {
            u16 w = (u16)(m->tick * 12u);
            s16 wx = (s16)(m->sx + (((s32)(m->tx - m->sx) * (s32)w) >> 8));
            s16 wy = (s16)(m->sy + (((s32)(m->ty - m->sy) * (s32)w) >> 8));
            s16 d = (s16)m->tick - 11;
            s16 arc = (s16)(44 - ((d * d) >> 1));
            (void)video_draw_asset_ex(CROM_ID_WPN_MORTAR_SHELL,
                                      (s16)(wx - cam_x - 8), (s16)(wy - cam_y - 12 - arc),
                                      0u, (u8)(m->tx < m->sx));
        } else {
            (void)video_draw_asset(CROM_ID_WPN_MORTAR_BLAST,
                                   (s16)(m->tx - cam_x - 16), (s16)(m->ty - cam_y - 24), 0u);
        }
    }
}
