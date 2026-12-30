/*
 * weapons_arsenal.c — Machette G/D, Couteaux, Mortier & Pool Compact Plaques (+40% Aimant) @ 60 FPS
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "weapons.h"
#include "enemies_priv.h"
#include "director.h"
#include "player.h"
#include "squad.h"
#include "destructibles.h"
#include "hunt_xp.h"
#include "math_rng.h"
#include "sound.h"
#include "video.h"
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
    u8  active_pos, pad0;
} loot_item_t;

static mortar_strike_t g_mortars[MAX_MORTAR_STRIKES];
static spark_fx_t      g_sparks[MAX_PLASMA_SPARKS];
static loot_item_t     g_loot_items[MAX_LOOT_ITEMS];
static u8              active_loot_ids[MAX_LOOT_ITEMS];
static u8              free_loot_ids[MAX_LOOT_ITEMS];
static u8              g_free_loot_top;

static u8 g_slash_cd, g_slash_timer, g_slash_mask, g_slash_side;
static u8 g_mortar_cd, g_orb_angle, g_orb_hit_tick, g_active_loot_count;

void arsenal_fx_init(void) {
    u8 i;
    for (i = 0u; i < MAX_MORTAR_STRIKES; i++) g_mortars[i].active = 0u;
    for (i = 0u; i < MAX_PLASMA_SPARKS; i++)  g_sparks[i].active = 0u;
    g_active_loot_count = 0u;
    g_free_loot_top = 0u;
    for (i = MAX_LOOT_ITEMS; i > 0u; ) {
        i--;
        g_loot_items[i].active = 0u;
        free_loot_ids[g_free_loot_top++] = i;
    }
    g_slash_cd = 10u; g_slash_timer = 0u; g_slash_mask = 0u; g_slash_side = 0u;
    g_mortar_cd = 20u; g_orb_angle = 0u; g_orb_hit_tick = 0u;
}

static void kill_loot_slot(u8 slot) {
    loot_item_t *it = &g_loot_items[slot];
    u8 pos = it->active_pos, last_slot;
    it->active = 0u;
    free_loot_ids[g_free_loot_top++] = slot;
    g_active_loot_count--;
    last_slot = active_loot_ids[g_active_loot_count];
    if (pos < g_active_loot_count) {
        active_loot_ids[pos] = last_slot;
        g_loot_items[last_slot].active_pos = pos;
    }
}

void weapons_drop_dog_tag_ex(s16 wx, s16 wy, u8 is_gold) {
    u8 slot;
    loot_item_t *it;
    if (g_free_loot_top > 0u) {
        slot = free_loot_ids[--g_free_loot_top];
        it = &g_loot_items[slot];
        it->active = 1u;
        it->active_pos = g_active_loot_count;
        active_loot_ids[g_active_loot_count++] = slot;
    } else {
        slot = active_loot_ids[0];
        it = &g_loot_items[slot];
        player_add_dog_tag();
        if (it->is_gold != 0u) player_add_dog_tag();
    }
    it->x_fp = PX_TO_FP(wx); it->y_fp = PX_TO_FP(wy);
    it->ttl = 1800u; it->is_gold = is_gold;
}

void weapons_drop_dog_tag(s16 wx, s16 wy, s8 offset_x) { weapons_drop_dog_tag_ex((s16)(wx + (s16)offset_x), wy, 0u); }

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
    s16 cx = (s16)(px + (s16)dir_x * 28);
    s16 cy = (s16)(py - 10);
    u8 k;
    destructibles_blast_aoe(cx, py, 30, dmg);
    (void)director_damage_boss_aoe(cx, py, 42, dmg, PRED_DECLOAK_FRAMES);
    for (k = g_active_enemies; k > 0u; ) {
        u8 idx;
        const enemy_slot_t *e;
        k--;
        idx = active_enemy_ids[k];
        e = &g_enemy_pool[idx];
        if (iabs16((s16)(FP_TO_PX(e->x_fp) - cx)) <= 34 &&
            iabs16((s16)((FP_TO_PX(e->y_fp) - 10) - cy)) <= 24) {
            enemy_apply_damage_ex(idx, dmg, 1u, 0u, 1u, (u8)(dir_x < 0));
        }
    }
}

static void launch_mortar_salvo(const player_t *pl, u8 lv, s8 primary_t) {
    u8 count = (lv >= 5u) ? 4u : ((lv >= 4u) ? 3u : ((lv >= 2u) ? 2u : 1u));
    u8 dmg = (u8)(12u + (lv << 2));
    u8 spawned = 0u, scan = (u8)(rng_u8() & 31u), k;
    if (g_active_enemies == 0u && primary_t < 0) return;

    for (k = 0u; k < g_active_enemies && spawned < count; k++) {
        u8 pos = (u8)(scan + k);
        s16 tx = 0, ty = 0;
        u8 s;
        while (pos >= g_active_enemies) pos = (u8)(pos - g_active_enemies);
        if (spawned == 0u && primary_t >= 0 && enemies_get_pos((u8)primary_t, &tx, &ty)) {
            /* Cible prioritaire */
        } else {
            const enemy_slot_t *e = &g_enemy_pool[active_enemy_ids[pos]];
            tx = FP_TO_PX(e->x_fp);
            ty = FP_TO_PX(e->y_fp);
            if (manhattan16((s16)(tx - pl->px), (s16)(ty - pl->py)) > 230) continue;
        }
        for (s = 0u; s < MAX_MORTAR_STRIKES; s++) {
            if (g_mortars[s].active == 0u) {
                g_mortars[s].sx = pl->px; g_mortars[s].sy = (s16)(pl->py - 12);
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

static void compute_magnet_radii(s16 *out_pickup_r, s16 *out_magnet_r, s16 *out_pull_spd) {
    u8 mag_lv = hunt_xp_get_level(UPG_MAGNET);
    u8 tag_lv = hunt_xp_get_level(UPG_TAG_MAGNET);
    s16 base_pick = (s16)(MAGNET_RADIUS_PICKUP + (s16)(mag_lv << 2));
    s16 base_mag  = (mag_lv > 0u)
                    ? (s16)(MAGNET_RADIUS_UNLOCKED + (s16)(mag_lv - 1u) * 42)
                    : MAGNET_RADIUS_COMFORT;
    s16 bonus_q8  = (s16)((s16)tag_lv * 102); /* +40% par niveau (102/256 = 0.3984) */
    *out_pickup_r = (s16)(base_pick + (((s32)base_pick * (s32)bonus_q8) >> 8));
    *out_magnet_r = (s16)(base_mag  + (((s32)base_mag  * (s32)bonus_q8) >> 8));
    *out_pull_spd = (s16)((mag_lv > 0u || tag_lv > 0u) ? (12u + mag_lv + tag_lv) : 7u);
}

static void update_dog_tags_magnet(const player_t *pl) {
    s16 pickup_r, magnet_r, pull_spd;
    u8 k;
    if (g_active_loot_count == 0u) return;
    compute_magnet_radii(&pickup_r, &magnet_r, &pull_spd);

    for (k = g_active_loot_count; k > 0u; ) {
        u8 slot;
        loot_item_t *it;
        s16 dx, dy, dist_m;
        k--;
        slot = active_loot_ids[k];
        it = &g_loot_items[slot];
        if (it->ttl == 0u) {
            kill_loot_slot(slot);
            continue;
        }
        it->ttl--;
        dx = (s16)(pl->px - FP_TO_PX(it->x_fp));
        dy = (s16)(pl->py - FP_TO_PX(it->y_fp));
        dist_m = manhattan16(dx, dy);
        if (dist_m <= pickup_r) {
            u8 gold = it->is_gold;
            kill_loot_slot(slot);
            sound_play_sfx(SND_SFX_UI_BLIP);
            player_add_dog_tag();
            if (gold != 0u) player_add_dog_tag();
            continue;
        }
        if (dist_m <= magnet_r) {
            s32 ux, uy;
            math_unit_vec_fp(dx, dy, &ux, &uy);
            it->x_fp += (s32)(s16)ux * (s32)pull_spd;
            it->y_fp += (s32)(s16)uy * (s32)pull_spd;
        }
    }
}

void arsenal_fx_update(s8 primary_target) {
    static const u8 k_slash_cds[6]  = { 36u, 36u, 31u, 26u, 21u, 16u };
    static const u8 k_mortar_cds[6] = { 48u, 48u, 42u, 36u, 30u, 24u };
    const player_t *pl = player_get();
    u8 lv_mach = weapons_get_rack_level(0u);
    u8 lv_kniv = weapons_get_rack_level(4u);
    u8 lv_mort = weapons_get_rack_level(5u);
    u8 i;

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
                s16 ox = (s16)(pl->px + ((g_cos32[ang] * 32) >> 8));
                s16 oy = (s16)(pl->py + ((g_sin32[ang] * 32) >> 8) - 10);
                u8 dummy = 0xFFu;
                (void)enemies_hit_point_ex(ox, oy, 14u, dmg, 1u, (u8)(ang >= 16u), &dummy);
            }
        }
    }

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
            destructibles_blast_aoe(m->tx, m->ty, 48, m->dmg);
            enemies_aoe_blast_gore(m->tx, m->ty, 54, m->dmg, PRED_DECLOAK_FRAMES, 1u);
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
    static const s8 k_bounce16[16] = { 0, -4, -7, -9, -10, -10, -9, -7, -4, -1, 0, -2, -3, -2, -1, 0 };
    const player_t *pl = player_get();
    s16 dummy_p, mag_vis_r, dummy_s;
    u8 i, has_mag = (u8)((hunt_xp_get_level(UPG_MAGNET) | hunt_xp_get_level(UPG_TAG_MAGNET)) != 0u);
    compute_magnet_radii(&dummy_p, &mag_vis_r, &dummy_s);
    if (has_mag == 0u) mag_vis_r = 0;

    for (i = 0u; i < MAX_MORTAR_STRIKES; i++) {
        const mortar_strike_t *m = &g_mortars[i];
        if (m->active != 0u && m->tick < MORTAR_FLIGHT_F && ((m->tick & 2u) == 0u)) {
            (void)video_draw_asset(CROM_ID_WPN_MORTAR_RET,
                                   (s16)(m->tx - cam_x - 16), (s16)(m->ty - cam_y - 16), 0u);
        }
    }

    for (i = 0u; i < g_active_loot_count; i++) {
        u8 slot = active_loot_ids[i];
        const loot_item_t *it = &g_loot_items[slot];
        s16 lx = FP_TO_PX(it->x_fp), ly = FP_TO_PX(it->y_fp);
        s16 sx = (s16)(lx - cam_x - 8), sy;
        u16 age, spr;
        s16 bob;
        if (sx <= -16 || sx >= SCREEN_W) continue;
        age = (it->ttl <= 1800u) ? (u16)(1800u - it->ttl) : 16u;
        bob = (age < 16u) ? (s16)k_bounce16[age] : (s16)(-((it->ttl >> 3) & 1u));
        sy = (s16)(ly - cam_y - 8 + bob);
        if (sy <= -16 || sy >= SCREEN_H) continue;
        if (mag_vis_r > 0 && manhattan16((s16)(pl->px - lx), (s16)(pl->py - ly)) <= mag_vis_r) {
            spr = ((it->ttl & 4u) != 0u) ? CROM_ID_DOGTAG_MAGNET : CROM_ID_DOGTAG_SILVER_1;
        } else if (((it->ttl + slot) & 7u) < 2u) {
            spr = CROM_ID_DOGTAG_SILVER_1;
        } else {
            spr = (it->is_gold != 0u) ? CROM_ID_DOGTAG_GOLD : CROM_ID_DOGTAG_SILVER_0;
        }
        (void)video_draw_asset(spr, sx, sy, 0u);
    }
}

void arsenal_fx_render_sorted(s16 cam_x, s16 cam_y) {
    (void)cam_x; (void)cam_y;
}

void arsenal_fx_render_air(s16 cam_x, s16 cam_y) {
    static const u8 k_step32[6] = { 32u, 32u, 16u, 11u, 8u, 6u };
    const player_t *pl = player_get();
    u8 lv_kniv = weapons_get_rack_level(4u);
    u8 i, k, n = (lv_kniv > 5u) ? 5u : lv_kniv;

    for (k = 0u; k < n; k++) {
        u8 ang = (u8)((g_orb_angle + (u8)(k * k_step32[n])) & 31u);
        s16 ox = (s16)(pl->px + ((g_cos32[ang] * 32) >> 8));
        s16 oy = (s16)(pl->py + ((g_sin32[ang] * 32) >> 8) - 10);
        u16 spr = ((ang & 4u) != 0u) ? CROM_ID_ORB_KNIFE_1 : CROM_ID_ORB_KNIFE_0;
        (void)video_draw_asset_ex(spr, (s16)(ox - cam_x - 8), (s16)(oy - cam_y - 8), 0u, (u8)(ang >= 16u));
    }

    if (g_slash_timer > 0u) {
        s16 py_s = (s16)(pl->py - cam_y - 24);
        if ((g_slash_mask & 1u) != 0u) {
            (void)video_draw_asset(CROM_ID_WPN_SLASH_R, (s16)(pl->px - cam_x + 4), py_s, 0u);
        }
        if ((g_slash_mask & 2u) != 0u) {
            (void)video_draw_asset(CROM_ID_WPN_SLASH_L, (s16)(pl->px - cam_x - 52), py_s, 0u);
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
            s16 w = (s16)(m->tick * 12u);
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
