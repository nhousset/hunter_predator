/*
 * weapons_arsenal.c — Machette G/D, Couteaux, Mortier & Pool Compact Plaques (+40% Aimant) @ 60 FPS
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "weapons.h"
#include "enemies_priv.h"
#include "director.h"
#include "player.h"
#include "squad.h"
#include "deck.h"
#include "hostages.h"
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
    u8  active_pos, is_pulled;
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
    it->ttl = 1800u; it->is_gold = is_gold; it->is_pulled = 0u;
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
    /* Correspondance directe vers les 6 cartes d'armes du Deck (0=Minigun, 1=Machette, 2=Feu, 3=Plasma, 4=Couteaux, 5=Mortier) */
    return deck_get_weapon_level(slot_0_5);
}

static void cleave_machete_side(s16 px, s16 py, s8 dir_x, u8 dmg) {
    s16 reach = (deck_has_synergy(CARD_WPN_MACHETE) != 0u) ? 44 : 34;
    s16 cx = (dir_x < 0) ? (s16)(px - 28) : (s16)(px + 28);
    s16 cy = (s16)(py - 10);
    u8 k;
    (void)hostages_damage_at(cx, py, dmg);
    destructibles_blast_aoe(cx, py, 30, dmg);
    (void)director_damage_boss_aoe(cx, py, 42, dmg, PRED_DECLOAK_FRAMES);
    for (k = g_active_enemies; k > 0u; ) {
        u8 idx;
        const enemy_slot_t *e;
        k--;
        idx = active_enemy_ids[k];
        e = &g_enemy_pool[idx];
        if (iabs16((s16)(FP_TO_PX(e->x_fp) - cx)) <= reach &&
            iabs16((s16)((FP_TO_PX(e->y_fp) - 10) - cy)) <= 24) {
            enemy_apply_damage_ex(idx, dmg, 1u, 0u, 1u, (u8)(dir_x < 0));
        }
    }
}

static void launch_mortar_salvo(const player_t *pl, u8 lv, s8 primary_t) {
    u8 count = (u8)(((lv >= 5u) ? 4u : ((lv >= 4u) ? 3u : ((lv >= 2u) ? 2u : 1u))) + deck_has_synergy(CARD_WPN_MORTAR));
    u8 dmg = (u8)(12u + (lv << 2) + deck_get_passive_level(CARD_PAS_AMMO));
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
    u8 mag_lv = deck_get_passive_level(CARD_PAS_MAGNET);
    *out_pickup_r = (s16)(MAGNET_RADIUS_PICKUP + ((s16)mag_lv << 2));
    *out_magnet_r = (mag_lv > 0u) ? (s16)(96 + (s16)mulu16((u16)mag_lv, 44u)) : MAGNET_RADIUS_COMFORT;
    *out_pull_spd = (s16)((mag_lv > 0u) ? (12u + (mag_lv << 1)) : 7u);
}

static void update_dog_tags_magnet(const player_t *pl) {
    s16 pickup_r, magnet_r, pull_spd;
    u8 k, has_mag;
    if (g_active_loot_count == 0u) return;
    compute_magnet_radii(&pickup_r, &magnet_r, &pull_spd);
    has_mag = (u8)(deck_get_passive_level(CARD_PAS_MAGNET) != 0u);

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
        if (dx > magnet_r || dx < -magnet_r || dy > magnet_r || dy < -magnet_r) {
            it->is_pulled = 0u;
            continue;
        }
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
            it->x_fp += muls16((s16)ux, pull_spd);
            it->y_fp += muls16((s16)uy, pull_spd);
            it->is_pulled = has_mag;
        } else {
            it->is_pulled = 0u;
        }
    }
}

void arsenal_fx_update(s8 primary_target) {
    static const u8 k_slash_cds[6]  = { 34u, 34u, 29u, 24u, 19u, 15u };
    static const u8 k_mortar_cds[6] = { 46u, 46u, 40u, 34u, 28u, 22u };
    const player_t *pl = player_get();
    u8 lv_mach = deck_get_weapon_level(CARD_WPN_MACHETE);
    u8 lv_kniv = deck_get_weapon_level(CARD_WPN_KNIVES);
    u8 lv_mort = deck_get_weapon_level(CARD_WPN_MORTAR);
    u8 ammo_lv = deck_get_passive_level(CARD_PAS_AMMO);
    u8 surge   = (u8)(deck_get()->xeno_surge_timer > 0u);
    u8 i;

    if (g_slash_timer > 0u) g_slash_timer--;
    if (lv_mach > 0u) {
        if (g_slash_cd > 0u) g_slash_cd--;
        else {
            u8 cd = k_slash_cds[(lv_mach <= 5u) ? lv_mach : 5u];
            u8 dmg = (u8)((5u + (lv_mach << 1) + (ammo_lv >> 1)) * squad_get_damage_mult(pl->is_muddy));
            if (ammo_lv >= 2u && cd > 10u) cd = (u8)(cd - 3u);
            if (surge != 0u) cd = (u8)((cd >> 1) + 1u);
            g_slash_cd = cd;
            g_slash_timer = 8u;
            if (lv_mach >= 3u) {
                g_slash_mask = 3u;
                player_notify_melee(pl->shoot_dir_x);
                cleave_machete_side(pl->px, pl->py,  1, dmg);
                cleave_machete_side(pl->px, pl->py, -1, dmg);
            } else {
                s8 sdir;
                g_slash_side ^= 1u;
                sdir = (g_slash_side != 0u) ? (s8)1 : (s8)-1;
                g_slash_mask = (g_slash_side != 0u) ? 1u : 2u;
                player_notify_melee(sdir);
                cleave_machete_side(pl->px, pl->py, sdir, dmg);
            }
            sound_play_sfx(SND_SFX_MUD_SWITCH);
        }
    }

    g_orb_angle = (u8)((g_orb_angle + 1u + deck_has_synergy(CARD_WPN_KNIVES)) & 31u);
    if (lv_kniv > 0u) {
        static const u8 k_step32[7] = { 32u, 32u, 16u, 11u, 8u, 6u, 5u };
        u8 n = (u8)(((lv_kniv > 5u) ? 5u : lv_kniv) + deck_has_synergy(CARD_WPN_KNIVES));
        g_orb_hit_tick++;
        if (g_orb_hit_tick >= (u8)((surge != 0u) ? 3u : 5u)) {
            u8 k, dmg = (u8)(2u + (lv_kniv >> 1) + (ammo_lv >> 1)), step = k_step32[n], ang = g_orb_angle;
            g_orb_hit_tick = 0u;
            for (k = 0u; k < n; k++) {
                s16 ox = (s16)(pl->px + (g_cos32[ang] >> 3));
                s16 oy = (s16)(pl->py + (g_sin32[ang] >> 3) - 10);
                u8 dummy = 0xFFu;
                (void)hostages_damage_at(ox, oy, dmg);
                (void)enemies_hit_point_ex(ox, oy, 14u, dmg, 1u, (u8)(ang >= 16u), &dummy);
                ang = (u8)((ang + step) & 31u);
            }
        }
    }

    if (lv_mort > 0u) {
        if (g_mortar_cd > 0u) g_mortar_cd--;
        else {
            u8 cd = k_mortar_cds[(lv_mort <= 5u) ? lv_mort : 5u];
            if (ammo_lv >= 2u && cd > 14u) cd = (u8)(cd - 4u);
            if (surge != 0u) cd = (u8)((cd >> 1) + 2u);
            g_mortar_cd = cd;
            launch_mortar_salvo(pl, lv_mort, primary_target);
        }
    }

    for (i = 0u; i < MAX_MORTAR_STRIKES; i++) {
        mortar_strike_t *m = &g_mortars[i];
        if (m->active == 0u) continue;
        m->tick++;
        if (m->tick == MORTAR_FLIGHT_F) {
            (void)hostages_damage_at(m->tx, m->ty, m->dmg);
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
    u8 i;

    /* Zéro cible rouge au sol & tuiles SCB1 stables pour les plaques ! */
    for (i = 0u; i < g_active_loot_count; i++) {
        const loot_item_t *it = &g_loot_items[active_loot_ids[i]];
        s16 sx = (s16)(FP_TO_PX(it->x_fp) - cam_x - 8), sy, bob;
        u16 age, spr;
        if (sx <= -16 || sx >= SCREEN_W) continue;
        age = (it->ttl <= 1800u) ? (u16)(1800u - it->ttl) : 16u;
        bob = (age < 16u) ? (s16)k_bounce16[age] : (s16)(-((it->ttl >> 3) & 1u));
        sy = (s16)(FP_TO_PX(it->y_fp) - cam_y - 8 + bob);
        if (sy <= -16 || sy >= SCREEN_H) continue;
        spr = (it->is_pulled != 0u) ? CROM_ID_DOGTAG_MAGNET
                                    : ((it->is_gold != 0u) ? CROM_ID_DOGTAG_GOLD : CROM_ID_DOGTAG_SILVER_0);
        (void)video_draw_loot(spr, sx, sy);
    }
}

void arsenal_fx_render_sorted(s16 cam_x, s16 cam_y) {
    (void)cam_x; (void)cam_y;
}

void arsenal_fx_render_air(s16 cam_x, s16 cam_y) {
    static const u8 k_step32[7] = { 32u, 32u, 16u, 11u, 8u, 6u, 5u };
    const player_t *pl = player_get();
    u8 lv_kniv = deck_get_weapon_level(CARD_WPN_KNIVES);
    u8 i, k, n = (u8)(((lv_kniv > 5u) ? 5u : lv_kniv) + ((lv_kniv > 0u) ? deck_has_synergy(CARD_WPN_KNIVES) : 0u));
    u8 step = k_step32[n], ang = g_orb_angle;

    for (k = 0u; k < n; k++) {
        s16 ox = (s16)(pl->px + (g_cos32[ang] >> 3));
        s16 oy = (s16)(pl->py + (g_sin32[ang] >> 3) - 10);
        u16 spr = ((ang & 4u) != 0u) ? CROM_ID_ORB_KNIFE_1 : CROM_ID_ORB_KNIFE_0;
        (void)video_draw_asset_ex(spr, (s16)(ox - cam_x - 8), (s16)(oy - cam_y - 8), 0u, (u8)(ang >= 16u));
        ang = (u8)((ang + step) & 31u);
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
            s16 w = (s16)mulu16((u16)m->tick, 12u);
            s16 wx = (s16)(m->sx + (muls16((s16)(m->tx - m->sx), w) >> 8));
            s16 wy = (s16)(m->sy + (muls16((s16)(m->ty - m->sy), w) >> 8));
            s16 d = (s16)m->tick - 11;
            s16 arc = (s16)(44 - (muls16(d, d) >> 1));
            (void)video_draw_asset_ex(CROM_ID_WPN_MORTAR_SHELL,
                                      (s16)(wx - cam_x - 8), (s16)(wy - cam_y - 12 - arc),
                                      0u, (u8)(m->tx < m->sx));
        } else {
            (void)video_draw_asset(CROM_ID_WPN_MORTAR_BLAST,
                                   (s16)(m->tx - cam_x - 16), (s16)(m->ty - cam_y - 24), 0u);
        }
    }
}
