/*
 * weapons.c — Arsenal Auto @ 60 FPS : Pool Compact active_bullet_ids O(1) & Math 16-bit muls.w
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "weapons.h"
#include "player.h"
#include "squad.h"
#include "enemies.h"
#include "proc_map.h"
#include "destructibles.h"
#include "hostages.h"
#include "villagers.h"
#include "deck.h"
#include "hunt_xp.h"
#include "heli_extract.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "video.h"
#include "crom_assets.h"

#define BKIND_TRACER_1      0u
#define BKIND_TRACER_2      1u
#define BKIND_FIREBALL_ORB  2u
#define BKIND_PLASMA_BOUNCE 3u
#define BKIND_FLARE         4u
#define BKIND_GRENADE_ARC   5u

/* Structure strictement de 16 octets : indexation player_bullets[idx] en 1 décalage (idx << 4) ! */
typedef struct {
    s32 x_fp, y_fp;
    s16 vx_fp, vy_fp;
    u8  ttl, total_ttl;
    u8  dmg, pierce;
    u8  kind, bounces;
    u8  last_hit_enemy, active;
} bullet_t;

static const u16 k_bullet_spr[6] = {
    CROM_ID_FX_TRACER_1, CROM_ID_FX_TRACER_2, CROM_ID_WPN_FIREBALL_ORB,
    CROM_ID_WPN_PLASMA_BOLT, CROM_ID_FX_PLASMA, CROM_ID_FX_GRENADE
};
static const u8 k_bullet_rad[6] = { 13u, 16u, 16u, 16u, 16u, 16u };

static bullet_t player_bullets[MAX_PLAYER_BULLETS];
static u8 active_bullet_ids[MAX_PLAYER_BULLETS], free_bullet_ids[MAX_PLAYER_BULLETS];
static u8 g_active_bullet_count, g_free_bullet_top;
static u8 g_rifle_cd, g_fire_cd, g_plasma_cd, g_burst_cycle, g_sticky_lock_timer;
static s8 g_locked_t1, g_locked_t2;

static void spawn_bullet_ex(s16 px, s16 py, s16 vx_fp, s16 vy_fp, u8 ttl,
                            u8 dmg, u8 pierce, u8 kind, u8 bounces) {
    u8 slot; bullet_t *b;
    if (g_free_bullet_top == 0u) return;
    slot = free_bullet_ids[--g_free_bullet_top];
    b = &player_bullets[slot];
    b->x_fp = PX_TO_FP(px); b->y_fp = PX_TO_FP(py - 10);
    b->vx_fp = vx_fp; b->vy_fp = vy_fp; b->ttl = ttl; b->total_ttl = ttl;
    b->dmg = dmg; b->pierce = pierce; b->kind = kind; b->bounces = bounces;
    b->last_hit_enemy = 0xFFu; b->active = 1u;
    active_bullet_ids[g_active_bullet_count++] = slot;
}

static inline void kill_bullet_at(u8 active_k, u8 slot) {
    player_bullets[slot].active = 0u;
    free_bullet_ids[g_free_bullet_top++] = slot;
    g_active_bullet_count--;
    active_bullet_ids[active_k] = active_bullet_ids[g_active_bullet_count];
}

void weapons_fire_angle32(s16 px, s16 py, u8 angle32, u8 dmg, u8 pierce, u8 is_explosive) {
    u8 a = (u8)(angle32 & 31u);
    s16 ux = g_cos32[a], uy = g_sin32[a];
    s16 spd = (is_explosive != 0u) ? 9 : 14;
    spawn_bullet_ex(px, py, (s16)(ux * spd), (s16)(uy * spd), (is_explosive != 0u) ? 20u : 22u,
                    dmg, pierce, (is_explosive != 0u) ? BKIND_GRENADE_ARC : BKIND_TRACER_2, 0u);
}

void weapons_spawn_anna_flare(s16 px, s16 py) {
    const player_t *pl = player_get();
    s16 vx = (s16)((s16)pl->facing_dx * 3328), vy = (s16)((s16)pl->facing_dy * 3328);
    if (vx == 0 && vy == 0) vy = -3328;
    enemies_aoe_blast(px, py, 148, 2u, PRED_DECLOAK_FRAMES);
    spawn_bullet_ex(px, py, vx, vy, 20u, 3u, 3u, BKIND_FLARE, 0u);
    player_notify_shot(pl->facing_dx);
}

static void get_aim_unit_vec16(const player_t *pl, s8 t1, s16 *out_ux, s16 *out_uy, s16 *out_dx, s16 *out_dy) {
    s16 tx = 0, ty = 0, dx, dy;
    s32 ux32, uy32;
    if (t1 >= 0 && enemies_get_pos((u8)t1, &tx, &ty)) {
        dx = (s16)(tx - pl->px);
        dy = (s16)(ty - pl->py);
    } else {
        dx = (s16)((s16)pl->facing_dx << 6);
        dy = (s16)((s16)pl->facing_dy << 6);
        if (dx == 0 && dy == 0) dy = 64;
    }
    *out_dx = dx; *out_dy = dy;
    math_unit_vec_fp(dx, dy, &ux32, &uy32);
    *out_ux = (s16)ux32;
    *out_uy = (s16)uy32;
}

static void fire_base_commando_rifle(const player_t *pl, const hero_def_t *def, u8 hero, s8 t1, s8 t2) {
    s16 dx, dy, ux, uy, px_p, py_p;
    u8 lv = deck_get_weapon_level(CARD_WPN_RIFLE);
    u8 ammo_lv = deck_get_passive_level(CARD_PAS_AMMO);
    u8 dmg = (u8)(def->base_dmg + ((ammo_lv + 1u) >> 1) + (lv >> 1));
    u8 prc = (u8)(1u + deck_has_synergy(CARD_WPN_RIFLE));
    if (lv == 0u) lv = 1u; /* Pistolet/carabine d'appoint LV.1 si Minigun pas encore dans le Deck */
    dmg = (u8)(dmg * squad_get_damage_mult(pl->is_muddy));
    if (pl_mud_ambush_bonus() != 0u) dmg = (u8)(dmg + ((dmg + 1u) >> 1));

    get_aim_unit_vec16(pl, t1, &ux, &uy, &dx, &dy);
    px_p = (s16)(-uy); py_p = ux;
    g_burst_cycle++;
    if (t1 >= 0) player_notify_aim_vec(dx, dy);
    player_notify_shot((dx < 0) ? (s8)(-1) : (s8)1);
    if ((g_burst_cycle & 1u) == 0u) {
        sound_play_sfx((hero == HERO_BLAIN || hero == HERO_BILLY) ? SND_SFX_SHOT_HEAVY : SND_SFX_SHOT_M16);
    }

    if (lv == 1u) {
        spawn_bullet_ex(pl->px, pl->py, (s16)(ux * 15), (s16)(uy * 15), 21u, dmg, prc, BKIND_TRACER_1, 0u);
    } else if (lv == 2u) {
        spawn_bullet_ex((s16)(pl->px + (px_p >> 6)), (s16)(pl->py + (py_p >> 6)),
                        (s16)(ux * 15), (s16)(uy * 15), 21u, dmg, prc, BKIND_TRACER_2, 0u);
        spawn_bullet_ex((s16)(pl->px - (px_p >> 6)), (s16)(pl->py - (py_p >> 6)),
                        (s16)(ux * 15), (s16)(uy * 15), 21u, dmg, prc, BKIND_TRACER_1, 0u);
    } else {
        spawn_bullet_ex(pl->px, pl->py, (s16)(ux * 15), (s16)(uy * 15), 21u, dmg, (u8)(prc + 1u), BKIND_TRACER_2, 0u);
        spawn_bullet_ex(pl->px, pl->py, (s16)(ux * 14 + px_p * 3), (s16)(uy * 14 + py_p * 3), 20u, dmg, prc, BKIND_TRACER_1, 0u);
        spawn_bullet_ex(pl->px, pl->py, (s16)(ux * 14 - px_p * 3), (s16)(uy * 14 - py_p * 3), 20u, dmg, prc, BKIND_TRACER_1, 0u);
        if (lv >= 4u) {
            spawn_bullet_ex(pl->px, pl->py, (s16)(ux * 13 + px_p * 6), (s16)(uy * 13 + py_p * 6), 19u, dmg, prc, BKIND_TRACER_1, 0u);
            spawn_bullet_ex(pl->px, pl->py, (s16)(ux * 13 - px_p * 6), (s16)(uy * 13 - py_p * 6), 19u, dmg, prc, BKIND_TRACER_1, 0u);
        }
        if (lv >= 5u) {
            spawn_bullet_ex(pl->px, pl->py, (s16)(-ux * 14), (s16)(-uy * 14), 18u, dmg, prc, BKIND_TRACER_2, 0u);
        }
    }

    if (hero == HERO_DILLON && t2 >= 0) {
        s16 tx2 = 0, ty2 = 0;
        if (enemies_get_pos((u8)t2, &tx2, &ty2)) {
            s32 ux2, uy2;
            math_unit_vec_fp((s16)(tx2 - pl->px), (s16)(ty2 - pl->py), &ux2, &uy2);
            spawn_bullet_ex(pl->px, pl->py, (s16)((s16)ux2 * 15), (s16)((s16)uy2 * 15), 20u, dmg, prc, BKIND_TRACER_2, 0u);
        }
    }
}

static void fire_fireball_fan(const player_t *pl, s8 t1, u8 lv) {
    static const s8 k_fan5[5] = { 0, -3, 3, -6, 6 };
    s16 dx, dy, ux, uy, px_p, py_p;
    u8 k, count = (lv >= 5u) ? 5u : ((lv >= 3u) ? 4u : 3u);
    u8 dmg = (u8)(4u + lv + (deck_get_passive_level(CARD_PAS_AMMO) >> 1) + (deck_has_synergy(CARD_WPN_FIREBALL) << 1));
    u8 pierce = (u8)(2u + (lv >> 1));

    get_aim_unit_vec16(pl, t1, &ux, &uy, &dx, &dy);
    px_p = (s16)(-uy); py_p = ux;
    sound_play_sfx(SND_SFX_SHOT_HEAVY);
    for (k = 0u; k < count; k++) {
        s16 sp = (s16)k_fan5[k];
        spawn_bullet_ex(pl->px, pl->py, (s16)(ux * 11 + px_p * sp), (s16)(uy * 11 + py_p * sp),
                        24u, dmg, pierce, BKIND_FIREBALL_ORB, 0u);
    }
}

static void fire_ricochet_plasma(const player_t *pl, s8 t1, u8 lv) {
    s16 dx, dy, ux, uy;
    u8 bounces = (u8)(1u + lv + (deck_has_synergy(CARD_WPN_PLASMA) << 1));
    u8 dmg = (u8)(3u + lv + (deck_get_passive_level(CARD_PAS_AMMO) >> 1));

    get_aim_unit_vec16(pl, t1, &ux, &uy, &dx, &dy);
    if (ux == 0) ux = 96;
    if (uy == 0) uy = -96;
    spawn_bullet_ex(pl->px, pl->py, (s16)(ux * 11), (s16)(uy * 11),
                    72u, dmg, 99u, BKIND_PLASMA_BOUNCE, bounces);
}

void weapons_init(void) {
    u8 i;
    g_active_bullet_count = 0u;
    g_free_bullet_top = 0u;
    for (i = MAX_PLAYER_BULLETS; i > 0u; ) {
        i--;
        player_bullets[i].active = 0u;
        free_bullet_ids[g_free_bullet_top++] = i;
    }
    g_rifle_cd = 0u; g_fire_cd = 12u; g_plasma_cd = 18u;
    g_burst_cycle = 0u; g_sticky_lock_timer = 0u;
    g_locked_t1 = -1; g_locked_t2 = -1;
    arsenal_fx_init();
}

static void detonate_fireball_aoe(const bullet_t *b, s16 bx, s16 by) {
    s16 rad = (b->kind == BKIND_GRENADE_ARC) ? 54 : 36;
    destructibles_spawn_explosion(bx, by);
    destructibles_blast_aoe(bx, by, rad, b->dmg);
    enemies_aoe_blast_gore(bx, by, rad, b->dmg, PRED_DECLOAK_FRAMES, 1u);
}

static u8 step_plasma_ricochet(bullet_t *b, s16 cam_x, s16 cam_y) {
    s32 nx_fp = b->x_fp + (s32)b->vx_fp;
    s32 ny_fp = b->y_fp + (s32)b->vy_fp;
    s16 nx = FP_TO_PX(nx_fp), ny = FP_TO_PX(ny_fp);
    u8 hit_x = (u8)((nx <= (s16)(cam_x + 8)) || (nx >= (s16)(cam_x + SCREEN_W - 8)) ||
                    map_blocks_bullet_px(nx, FP_TO_PX(b->y_fp)) != 0u);
    u8 hit_y = (u8)((ny <= (s16)(cam_y + 26)) || (ny >= (s16)(cam_y + SCREEN_H - 18)) ||
                    map_blocks_bullet_px(FP_TO_PX(b->x_fp), ny) != 0u);
    if (hit_x == 0u && hit_y == 0u) {
        b->x_fp = nx_fp; b->y_fp = ny_fp;
        return 1u;
    }
    if (b->bounces == 0u) return 0u;
    b->bounces--;
    b->last_hit_enemy = 0xFFu;
    if (hit_x != 0u) b->vx_fp = (s16)-b->vx_fp; else b->x_fp = nx_fp;
    if (hit_y != 0u) b->vy_fp = (s16)-b->vy_fp; else b->y_fp = ny_fp;
    if (b->ttl < 24u) b->ttl = 24u;
    weapons_spawn_plasma_spark(FP_TO_PX(b->x_fp), FP_TO_PX(b->y_fp));
    return 1u;
}

static void update_bullets(const player_t *pl) {
    u8 k;
    /* Parcours strictement compact O(N_balles_actives) sur active_bullet_ids[0..n-1] ! */
    for (k = g_active_bullet_count; k > 0u; ) {
        u8 slot;
        bullet_t *b;
        s16 bx, by;
        u8 is_aoe, reveal, rad;

        k--;
        slot = active_bullet_ids[k];
        b = &player_bullets[slot];
        if (b->ttl == 0u) {
            if (b->kind == BKIND_FIREBALL_ORB || b->kind == BKIND_GRENADE_ARC) {
                detonate_fireball_aoe(b, FP_TO_PX(b->x_fp), FP_TO_PX(b->y_fp));
            }
            kill_bullet_at(k, slot);
            continue;
        }
        b->ttl--;

        if (b->kind == BKIND_PLASMA_BOUNCE) {
            if (step_plasma_ricochet(b, pl->cam_x, pl->cam_y) == 0u) {
                kill_bullet_at(k, slot);
                continue;
            }
            bx = FP_TO_PX(b->x_fp); by = FP_TO_PX(b->y_fp);
        } else {
            b->x_fp += (s32)b->vx_fp;
            b->y_fp += (s32)b->vy_fp;
            bx = FP_TO_PX(b->x_fp); by = FP_TO_PX(b->y_fp);
            is_aoe = (u8)(b->kind == BKIND_FIREBALL_ORB || b->kind == BKIND_GRENADE_ARC);
            if (map_blocks_bullet_px(bx, by) != 0u) {
                if (is_aoe != 0u) detonate_fireball_aoe(b, bx, by);
                kill_bullet_at(k, slot);
                continue;
            }
        }

        is_aoe = (u8)(b->kind == BKIND_FIREBALL_ORB || b->kind == BKIND_GRENADE_ARC);
        if (b->kind != BKIND_GRENADE_ARC) {
            if (hostages_damage_at(bx, by, b->dmg) != 0u && b->kind != BKIND_PLASMA_BOUNCE) {
                kill_bullet_at(k, slot);
                continue;
            }
            if (destructibles_hit_bullet(bx, by, b->dmg) != 0u && b->kind != BKIND_PLASMA_BOUNCE) {
                if (is_aoe != 0u) detonate_fireball_aoe(b, bx, by);
                kill_bullet_at(k, slot);
                continue;
            }
        }

        rad = k_bullet_rad[b->kind];
        reveal = (u8)(b->kind == BKIND_PLASMA_BOUNCE || b->kind == BKIND_FIREBALL_ORB ||
                      b->kind == BKIND_FLARE || rpg_roll_ap_reveal() != 0u);
        (void)villagers_hit_point(bx, by, rad, b->dmg);
        if (enemies_hit_point_ex(bx, by, rad, b->dmg, reveal, (u8)(b->vx_fp < 0), &b->last_hit_enemy) != 0u) {
            if (b->pierce <= 1u) {
                if (is_aoe != 0u) detonate_fireball_aoe(b, bx, by);
                kill_bullet_at(k, slot);
                continue;
            }
            b->pierce--;
            if (b->kind == BKIND_FIREBALL_ORB) detonate_fireball_aoe(b, bx, by);
        }
    }
}

void weapons_update(void) {
    static const u8 k_rifle_cds[6]  = { 10u, 5u, 5u, 4u, 4u, 3u };
    static const u8 k_fire_cds[6]   = { 40u, 40u, 35u, 30u, 25u, 20u };
    static const u8 k_plasma_cds[6] = { 38u, 38u, 33u, 28u, 23u, 18u };
    const player_t *pl = player_get();
    const squad_state_t *sq = squad_get();
    const hero_def_t *def = squad_active_def();
    u8 lv_salvo  = deck_get_weapon_level(CARD_WPN_RIFLE);
    u8 lv_fire   = deck_get_weapon_level(CARD_WPN_FIREBALL);
    u8 lv_plasma = deck_get_weapon_level(CARD_WPN_PLASMA);
    u8 ammo_lv   = deck_get_passive_level(CARD_PAS_AMMO);
    u8 surge     = (u8)(deck_get()->xeno_surge_timer > 0u);
    s16 eff_range = (s16)(def->range_m + 36 + ((s16)deck_get_passive_level(CARD_PAS_MAGNET) << 4));

    if (sq->alive_count == 0u || heli_extract_is_player_boarded() != 0u) return;

    if (g_sticky_lock_timer > 0u && g_locked_t1 >= 0 &&
        enemies_is_valid_auto_target((u8)g_locked_t1, pl->px, pl->py, eff_range) != 0u) {
        g_sticky_lock_timer--;
    } else {
        enemies_find_auto_targets(pl->px, pl->py, eff_range, &g_locked_t1, &g_locked_t2);
        g_sticky_lock_timer = (g_locked_t1 >= 0) ? 14u : 0u;
    }

    if (g_locked_t1 >= 0) {
        s16 ax = 0, ay = 0;
        if (enemies_get_pos((u8)g_locked_t1, &ax, &ay)) player_notify_aim_vec((s16)(ax - pl->px), (s16)(ay - pl->py));
    }

    if (g_rifle_cd > 0u) g_rifle_cd--;
    else {
        u8 cd = k_rifle_cds[(lv_salvo <= 5u) ? lv_salvo : 5u];
        if (sq->active_idx == HERO_BLAIN && cd > 3u) cd = 3u;
        if (ammo_lv >= 3u && cd > 2u) cd--;
        if (surge != 0u && cd > 2u) cd = (u8)((cd >> 1) + 1u);
        fire_base_commando_rifle(pl, def, sq->active_idx, g_locked_t1, g_locked_t2);
        g_rifle_cd = cd;
    }

    if (lv_fire > 0u) {
        if (g_fire_cd > 0u) g_fire_cd--;
        else {
            u8 cd = k_fire_cds[(lv_fire <= 5u) ? lv_fire : 5u];
            if (ammo_lv >= 2u && cd > 12u) cd = (u8)(cd - 3u);
            if (surge != 0u) cd = (u8)((cd >> 1) + 1u);
            g_fire_cd = cd;
            fire_fireball_fan(pl, g_locked_t1, lv_fire);
        }
    }

    if (lv_plasma > 0u) {
        if (g_plasma_cd > 0u) g_plasma_cd--;
        else {
            u8 cd = k_plasma_cds[(lv_plasma <= 5u) ? lv_plasma : 5u];
            if (ammo_lv >= 2u && cd > 12u) cd = (u8)(cd - 3u);
            if (surge != 0u) cd = (u8)((cd >> 1) + 1u);
            g_plasma_cd = cd;
            fire_ricochet_plasma(pl, (g_locked_t2 >= 0) ? g_locked_t2 : g_locked_t1, lv_plasma);
        }
    }

    arsenal_fx_update(g_locked_t1);
    update_bullets(pl);
    hunt_xp_update_drops(pl->px, pl->py, 1u);
}

void weapons_render_ground(s16 cam_x, s16 cam_y) {
    arsenal_fx_render_ground(cam_x, cam_y);
}

void weapons_render(s16 cam_x, s16 cam_y) {
    hunt_xp_render_drops(cam_x, cam_y);
    arsenal_fx_render_sorted(cam_x, cam_y);
}

void weapons_render_fx(s16 cam_x, s16 cam_y) {
    u8 k;
    for (k = 0u; k < g_active_bullet_count; k++) {
        const bullet_t *b = &player_bullets[active_bullet_ids[k]];
        s16 sx = (s16)(FP_TO_PX(b->x_fp) - cam_x - 8);
        s16 sy = (s16)(FP_TO_PX(b->y_fp) - cam_y - 8);
        if (sx <= -16 || sx >= SCREEN_W || sy <= -24 || sy >= SCREEN_H) continue;
        if (b->kind == BKIND_GRENADE_ARC) {
            u8 mid = (u8)(b->total_ttl >> 1);
            u8 d = (b->ttl > mid) ? (u8)(b->ttl - mid) : (u8)(mid - b->ttl);
            sy = (s16)(sy - (s16)(14u - ((u16)(d * d) >> 3)));
        }
        (void)video_draw_asset_ex(k_bullet_spr[b->kind], sx, sy, 0u, (u8)(b->vx_fp < 0));
    }
    arsenal_fx_render_air(cam_x, cam_y);
}

u8 weapons_get_active_bullets(void) { return g_active_bullet_count; }
