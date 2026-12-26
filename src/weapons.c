/*
 * weapons.c — Tirs Rapides (9..12 px/f), Visée 8-Dir Hystérésis, Salves LV.1..5 & Y-Sort
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "weapons.h"
#include "player.h"
#include "render_sort.h"
#include "squad.h"
#include "enemies.h"
#include "proc_map.h"
#include "palm_grid.h"
#include "destructibles.h"
#include "hostages.h"
#include "villagers.h"
#include "hunt_xp.h"
#include "heli_extract.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "video.h"
#include "crom_assets.h"

#define BKIND_TRACER_1      0u
#define BKIND_TRACER_2      1u
#define BKIND_TRACER_3      2u
#define BKIND_CYAN_PIERCE   3u
#define BKIND_FIREBALL      4u
#define BKIND_GRENADE_ARC   5u
#define BKIND_FLARE         6u
#define BKIND_MEGA_FAN5     7u
#define BKIND_MEGA_FLAMES2  8u
#define BKIND_MEGA_CRESCENT 9u
#define BKIND_MEGA_ROCKETS3 10u

typedef struct {
    s32 x_fp, y_fp, vx_fp, vy_fp;
    u8  ttl, total_ttl, dmg, pierce, kind, hit_rad;
    u16 sprite_id;
    u8  last_hit_enemy, active;
} bullet_t;

typedef struct {
    s32 x_fp, y_fp;
    u16 ttl;
    u8  active;
} loot_item_t;

typedef struct {
    s16 wx, wy;
    u16 ttl;
    u8  dmg, active;
} auto_mine_t;

static bullet_t    player_bullets[MAX_PLAYER_BULLETS];
static loot_item_t loot_items[MAX_LOOT_ITEMS];
static auto_mine_t auto_mines[MAX_AUTO_MINES];

static u8 g_fire_cooldown, g_burst_cycle, g_grenade_cd, g_mine_cd, g_sticky_lock_timer;
static s8 g_locked_t1, g_locked_t2;
static u8 g_active_bullet_count, g_active_loot_count;

void weapons_drop_dog_tag(s16 wx, s16 wy, s8 offset_x) {
    u8 i;
    for (i = 0u; i < MAX_LOOT_ITEMS; i++) {
        if (loot_items[i].active == 0u) {
            loot_items[i].x_fp = PX_TO_FP(wx + (s16)offset_x);
            loot_items[i].y_fp = PX_TO_FP(wy);
            loot_items[i].ttl = 1800u; loot_items[i].active = 1u;
            return;
        }
    }
}

static void alloc_bullet(s16 px, s16 py, s32 vx_fp, s32 vy_fp, u8 ttl, u8 dmg, u8 pierce, u8 kind) {
    static const u16 k_spr[11] = {
        CROM_ID_FX_TRACER_1, CROM_ID_FX_TRACER_2, CROM_ID_FX_TRACER_3,
        CROM_ID_FX_CYAN_BOLT, CROM_ID_FX_FIREBALL, CROM_ID_FX_GRENADE, CROM_ID_FX_PLASMA,
        CROM_ID_MEGA_FAN5, CROM_ID_MEGA_FLAMES2, CROM_ID_MEGA_CRESCENT, CROM_ID_MEGA_ROCKETS3
    };
    static const u8 k_rad[11] = { 13u, 17u, 21u, 15u, 17u, 16u, 16u, 24u, 22u, 26u, 22u };
    u8 i;
    for (i = 0u; i < MAX_PLAYER_BULLETS; i++) {
        if (player_bullets[i].active == 0u) {
            bullet_t *b = &player_bullets[i];
            b->x_fp = PX_TO_FP(px); b->y_fp = PX_TO_FP(py - 8);
            b->vx_fp = vx_fp; b->vy_fp = vy_fp;
            b->ttl = ttl; b->total_ttl = ttl; b->dmg = dmg; b->pierce = pierce;
            b->kind = kind; b->hit_rad = k_rad[kind]; b->sprite_id = k_spr[kind];
            b->last_hit_enemy = 0xFFu; b->active = 1u;
            return;
        }
    }
}

void weapons_fire_angle32(s16 px, s16 py, u8 angle32, u8 dmg, u8 pierce, u8 is_explosive) {
    u8 a = (u8)(angle32 & 31u);
    s32 ux = (s32)g_cos32[a], uy = (s32)g_sin32[a];
    s32 spd = (is_explosive != 0u) ? 6 : 10;
    alloc_bullet(px, py, ux * spd, uy * spd, (is_explosive != 0u) ? 28u : 32u, dmg, pierce,
                 (is_explosive != 0u) ? BKIND_GRENADE_ARC : BKIND_TRACER_2);
}

void weapons_spawn_anna_flare(s16 px, s16 py) {
    const player_t *pl = player_get();
    s32 vx = (s32)pl->facing_dx * 2304, vy = (s32)pl->facing_dy * 2304;
    if (vx == 0 && vy == 0) vy = -2304;
    enemies_aoe_blast(px, py, 148, 2u, PRED_DECLOAK_FRAMES);
    alloc_bullet(px, py, vx, vy, 26u, 3u, 3u, BKIND_FLARE);
    player_notify_shot(pl->facing_dx);
}

static void deploy_auto_mine(s16 px, s16 py, u8 lv) {
    u8 i;
    for (i = 0u; i < MAX_AUTO_MINES; i++) {
        if (auto_mines[i].active == 0u) {
            auto_mines[i].wx = px; auto_mines[i].wy = (s16)(py + 6);
            auto_mines[i].ttl = 900u; auto_mines[i].dmg = (u8)(10u + (lv << 2));
            auto_mines[i].active = 1u;
            return;
        }
    }
}

static void fire_cumulative_salvo(const player_t *pl, const hero_def_t *def, u8 hero, s8 t1, s8 t2) {
    s16 tx1 = 0, ty1 = 0, dx, dy;
    s32 ux, uy;
    u8 lv_salvo  = hunt_xp_get_level(UPG_SALVO),  lv_pierce = hunt_xp_get_level(UPG_PIERCE);
    u8 lv_gatl   = hunt_xp_get_level(UPG_GATLING), lv_fire   = hunt_xp_get_level(UPG_FIREBALL);
    u8 lv_gren   = hunt_xp_get_level(UPG_GRENADE);
    u8 dmg = (u8)(def->base_dmg + rpg_get_bonus_bullet_dmg() + (lv_salvo >> 1));
    u8 main_kind;

    dmg = (u8)(dmg * squad_get_damage_mult(pl->is_muddy));
    if (pl_mud_ambush_bonus() != 0u) dmg = (u8)(dmg + ((dmg + 1u) >> 1));
    if (!enemies_get_pos((u8)t1, &tx1, &ty1)) return;
    dx = (s16)(tx1 - pl->px); dy = (s16)(ty1 - pl->py);
    math_unit_vec_fp(dx, dy, &ux, &uy);

    g_burst_cycle++;
    player_notify_aim_vec(dx, dy);
    player_notify_shot((dx < 0) ? (s8)(-1) : (s8)1);
    sound_play_sfx((hero == HERO_BLAIN || hero == HERO_BILLY || lv_fire >= 2u) ? SND_SFX_SHOT_HEAVY : SND_SFX_SHOT_M16);

    main_kind = (lv_salvo >= 3u) ? BKIND_MEGA_FAN5 : ((lv_salvo == 2u) ? BKIND_TRACER_2 : BKIND_TRACER_1);
    alloc_bullet(pl->px, pl->py, (ux * 42) >> 2, (uy * 42) >> 2, 30u, dmg, 1u, main_kind);

    if (lv_pierce > 0u && ((g_burst_cycle & 1u) == 0u)) {
        alloc_bullet(pl->px, pl->py, ux * 12, uy * 12, 32u, (u8)(dmg + lv_pierce), (u8)(3u + lv_pierce), BKIND_MEGA_CRESCENT);
    }
    if (lv_fire > 0u && ((g_burst_cycle & 1u) != 0u)) {
        alloc_bullet(pl->px, pl->py, ux * 9, uy * 9, 26u, (u8)(dmg + lv_fire + 1u), 1u, BKIND_MEGA_FLAMES2);
    }
    if (lv_gren > 0u && ((g_burst_cycle & 3u) == 0u)) {
        alloc_bullet(pl->px, pl->py, ux * 8, uy * 8, 30u, (u8)(dmg + (lv_gren << 1)), 1u, BKIND_MEGA_ROCKETS3);
    }
    if (lv_salvo >= 4u || hero == HERO_BILLY) {
        s32 px_p = (-uy) * 3, py_p = ux * 3, bvx = ux * 9, bvy = uy * 9;
        alloc_bullet(pl->px, pl->py, bvx + px_p, bvy + py_p, 24u, dmg, 1u, BKIND_TRACER_1);
        alloc_bullet(pl->px, pl->py, bvx - px_p, bvy - py_p, 24u, dmg, 1u, BKIND_TRACER_1);
    }
    if (hero == HERO_DILLON && t2 >= 0) {
        s16 tx2 = 0, ty2 = 0;
        if (enemies_get_pos((u8)t2, &tx2, &ty2)) {
            s32 ux2, uy2;
            math_unit_vec_fp((s16)(tx2 - pl->px), (s16)(ty2 - pl->py), &ux2, &uy2);
            alloc_bullet(pl->px, pl->py, ux2 * 10, uy2 * 10, 28u, dmg, 1u, main_kind);
        }
    } else if (lv_gatl >= 2u && ((g_burst_cycle & 1u) != 0u)) {
        alloc_bullet(pl->px, pl->py, -ux * 9, -uy * 9, 24u, dmg, 1u, BKIND_TRACER_1);
    }
}

void weapons_init(void) {
    u8 i;
    for (i = 0u; i < MAX_PLAYER_BULLETS; i++) player_bullets[i].active = 0u;
    for (i = 0u; i < MAX_LOOT_ITEMS; i++)     loot_items[i].active = 0u;
    for (i = 0u; i < MAX_AUTO_MINES; i++)     auto_mines[i].active = 0u;
    g_fire_cooldown = 0u; g_burst_cycle = 0u; g_grenade_cd = 60u; g_mine_cd = 90u; g_sticky_lock_timer = 0u;
    g_locked_t1 = -1; g_locked_t2 = -1;
    g_active_bullet_count = 0u; g_active_loot_count = 0u;
}

static void detonate_bullet_aoe(const bullet_t *b, s16 bx, s16 by) {
    s16 rad = (b->kind == BKIND_GRENADE_ARC) ? 56 : 38;
    destructibles_spawn_explosion(bx, by);
    palm_grid_blast_aoe(bx, by, (s16)(rad - 10));
    destructibles_blast_aoe(bx, by, rad, b->dmg);
    enemies_aoe_blast(bx, by, rad, b->dmg, PRED_DECLOAK_FRAMES);
    sound_play_sfx(SND_SFX_LOG_EXPLODE);
}

static void update_bullets_and_mines(void) {
    u8 i, live = 0u;
    for (i = 0u; i < MAX_PLAYER_BULLETS; i++) {
        bullet_t *b = &player_bullets[i];
        s16 bx, by;
        u8 is_aoe, reveal;
        if (b->active == 0u) continue;
        b->x_fp += b->vx_fp; b->y_fp += b->vy_fp;
        bx = FP_TO_PX(b->x_fp); by = FP_TO_PX(b->y_fp);
        is_aoe = (u8)(b->kind == BKIND_GRENADE_ARC || b->kind == BKIND_FIREBALL ||
                      b->kind == BKIND_MEGA_FLAMES2 || b->kind == BKIND_MEGA_ROCKETS3);
        if (b->ttl == 0u || map_blocks_bullet_px(bx, by) != 0u) {
            if (is_aoe != 0u) detonate_bullet_aoe(b, bx, by);
            b->active = 0u; continue;
        }
        b->ttl--;
        if (b->kind != BKIND_GRENADE_ARC) {
            if (hostages_damage_at(bx, by, b->dmg) != 0u) { b->active = 0u; continue; }
            if (palm_grid_hit_bullet(bx, by, 1u) != 0u) {
                if (is_aoe != 0u) detonate_bullet_aoe(b, bx, by);
                if (b->pierce <= 1u) { b->active = 0u; continue; }
                b->pierce--;
            }
            if (destructibles_hit_bullet(bx, by, b->dmg) != 0u) {
                if (is_aoe != 0u) detonate_bullet_aoe(b, bx, by);
                b->active = 0u; continue;
            }
        }
        reveal = (u8)(b->kind == BKIND_CYAN_PIERCE || b->kind == BKIND_MEGA_CRESCENT ||
                      b->kind == BKIND_FIREBALL || b->kind == BKIND_FLARE || rpg_roll_ap_reveal() != 0u);
        if (villagers_hit_point(bx, by, b->hit_rad, b->dmg) != 0u) {
            if (b->pierce <= 1u) { b->active = 0u; continue; }
            b->pierce--;
        }
        if (enemies_hit_point_ex(bx, by, b->hit_rad, b->dmg, reveal, &b->last_hit_enemy) != 0u) {
            if (is_aoe != 0u) { detonate_bullet_aoe(b, bx, by); b->active = 0u; continue; }
            if (b->pierce <= 1u) { b->active = 0u; continue; }
            b->pierce--;
        }
        live++;
    }
    g_active_bullet_count = live;

    for (i = 0u; i < MAX_AUTO_MINES; i++) {
        auto_mine_t *m = &auto_mines[i];
        if (m->active == 0u) continue;
        if (m->ttl == 0u) { m->active = 0u; continue; }
        m->ttl--;
        if (enemies_any_near(m->wx, m->wy, 24) != 0u) {
            m->active = 0u;
            destructibles_spawn_explosion(m->wx, m->wy);
            enemies_aoe_blast(m->wx, m->wy, 54, m->dmg, PRED_DECLOAK_FRAMES);
            traps_trigger_impact(0u, 5u);
            sound_play_sfx(SND_SFX_LOG_EXPLODE);
        }
    }
}

static void update_loot_magnet(const player_t *pl) {
    u8 i, live = 0u, mag_lv = hunt_xp_get_level(UPG_MAGNET);
    s16 pickup_r = (s16)(MAGNET_RADIUS_PICKUP + (s16)(mag_lv << 2));
    s16 magnet_r = (s16)(MAGNET_RADIUS_BASE + (s16)(mag_lv << 5));
    for (i = 0u; i < MAX_LOOT_ITEMS; i++) {
        loot_item_t *it = &loot_items[i];
        s16 dx, dy, dist_m;
        if (it->active == 0u) continue;
        if (it->ttl == 0u) { it->active = 0u; continue; }
        it->ttl--;
        dx = (s16)(pl->px - FP_TO_PX(it->x_fp)); dy = (s16)(pl->py - FP_TO_PX(it->y_fp));
        dist_m = manhattan16(dx, dy);
        if (dist_m <= pickup_r) { it->active = 0u; player_add_dog_tag(); continue; }
        if ((pl->silent_magnet_mode != 0u && dist_m <= magnet_r) || dist_m <= (s16)(32 + (s16)(mag_lv * 16))) {
            s32 ux, uy; math_unit_vec_fp(dx, dy, &ux, &uy);
            it->x_fp += ux * 5; it->y_fp += uy * 5;
        }
        live++;
    }
    g_active_loot_count = live;
}

void weapons_update(void) {
    const player_t *pl = player_get();
    const squad_state_t *sq = squad_get();
    const hero_def_t *def = squad_active_def();
    u8 lv_gren, lv_mine, lv_radar, lv_gatl;
    if (sq->alive_count == 0u || heli_extract_is_player_boarded() != 0u) return;
    if (g_fire_cooldown > 0u) g_fire_cooldown--;
    lv_gren = hunt_xp_get_level(UPG_GRENADE); lv_mine = hunt_xp_get_level(UPG_MINES);
    lv_radar = hunt_xp_get_level(UPG_RADAR);  lv_gatl = hunt_xp_get_level(UPG_GATLING);
    if (pl->silent_magnet_mode != 0u) {
        g_locked_t1 = -1; g_locked_t2 = -1; g_sticky_lock_timer = 0u;
    } else {
        s16 eff_range = (s16)(def->range_m + rpg_get_bonus_range() + (s16)lv_radar * 28);
        /* Verrouillage de cible (sticky target) de 15 frames tant que la cible est vivante et à portée */
        if (g_sticky_lock_timer > 0u && g_locked_t1 >= 0 &&
            enemies_is_valid_auto_target((u8)g_locked_t1, pl->px, pl->py, eff_range) != 0u) {
            g_sticky_lock_timer--;
        } else {
            enemies_find_auto_targets(pl->px, pl->py, eff_range, &g_locked_t1, &g_locked_t2);
            g_sticky_lock_timer = (g_locked_t1 >= 0) ? 15u : 0u;
        }
        if (g_locked_t1 >= 0) {
            s16 ax = 0, ay = 0;
            if (enemies_get_pos((u8)g_locked_t1, &ax, &ay)) {
                player_notify_aim_vec((s16)(ax - pl->px), (s16)(ay - pl->py));
            }
            if (g_fire_cooldown == 0u) {
                u8 cd = rpg_modify_fire_cd(def->fire_cd);
                cd = (lv_gatl > 0u && cd > (u8)(lv_gatl + 2u)) ? (u8)(cd - lv_gatl) : ((lv_gatl > 0u) ? 2u : cd);
                fire_cumulative_salvo(pl, def, sq->active_idx, g_locked_t1, g_locked_t2);
                player_add_heat(rpg_modify_heat(def->heat_shot));
                g_fire_cooldown = cd;
            }
        }
        if ((lv_gren > 0u || sq->active_idx == HERO_DUTCH) && g_locked_t1 >= 0) {
            if (g_grenade_cd > 0u) g_grenade_cd--;
            else {
                s16 tx = 0, ty = 0;
                g_grenade_cd = (u8)(105u - (u8)(lv_gren * 15u));
                if (enemies_get_pos((u8)g_locked_t1, &tx, &ty)) {
                    s32 ux, uy; math_unit_vec_fp((s16)(tx - pl->px), (s16)(ty - pl->py), &ux, &uy);
                    alloc_bullet(pl->px, pl->py, ux * 6, uy * 6, 26u, (u8)(7u + (lv_gren << 1)), 1u, BKIND_GRENADE_ARC);
                }
            }
        }
    }
    if (lv_mine > 0u) {
        if (g_mine_cd > 0u) g_mine_cd--;
        else { g_mine_cd = (u8)(165u - (u8)(lv_mine * 22u)); deploy_auto_mine(pl->px, pl->py, lv_mine); }
    }

    update_bullets_and_mines();
    update_loot_magnet(pl);
    hunt_xp_update_drops(pl->px, pl->py, pl->silent_magnet_mode);
}

void weapons_render_ground(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < MAX_AUTO_MINES; i++) {
        if (auto_mines[i].active != 0u) {
            (void)video_draw_asset(CROM_ID_PROP_AUTO_MINE, (s16)(auto_mines[i].wx - cam_x - 8),
                                   (s16)(auto_mines[i].wy - cam_y - 8), 0u);
        }
    }
}

void weapons_render(s16 cam_x, s16 cam_y) {
    const player_t *pl = player_get();
    u8 i, k, n_orb = hunt_xp_get_level(UPG_ROLL);

    hunt_xp_render_drops(cam_x, cam_y);

    for (i = 0u; i < MAX_LOOT_ITEMS; i++) {
        if (loot_items[i].active != 0u) {
            s16 lx = FP_TO_PX(loot_items[i].x_fp), ly = FP_TO_PX(loot_items[i].y_fp);
            render_sort_add(CROM_ID_FX_DOGTAG, (s16)(lx - cam_x - 8), (s16)(ly - cam_y - 8),
                            (s16)(ly - cam_y + 6), 0u, 0u);
        }
    }

    if (n_orb > 4u) n_orb = 4u;
    if (n_orb == 0u && hunt_xp_get_level(UPG_SALVO) >= 2u) n_orb = 1u;
    for (k = 0u; k < n_orb; k++) {
        u8 ang = (u8)(((video_get_stats()->vblank_frames >> 1) + (k << 3)) & 31u);
        s16 ox = (s16)(pl->px + ((g_cos32[ang] * 34) >> 8));
        s16 oy = (s16)(pl->py + ((g_sin32[ang] * 34) >> 8) - 8);
        u16 ospr = (k == 0u && hunt_xp_get_level(UPG_RADAR) > 0u) ? CROM_ID_ORB_DRONE :
                   (((ang & 4u) != 0u) ? CROM_ID_ORB_KNIFE_1 : CROM_ID_ORB_KNIFE_0);
        render_sort_add(ospr, (s16)(ox - cam_x - 8), (s16)(oy - cam_y - 8),
                        (s16)(oy - cam_y + 8), 0u, 0u);
        if ((video_get_stats()->vblank_frames & 7u) == 0u) {
            u8 dummy_hit = 0xFFu;
            (void)enemies_hit_point_ex(ox, oy, 14, 2u, 0u, &dummy_hit);
        }
    }
}

void weapons_render_fx(s16 cam_x, s16 cam_y) {
    u8 i;
    s16 tx, ty;
    if (g_locked_t1 >= 0 && enemies_get_pos((u8)g_locked_t1, &tx, &ty)) {
        (void)video_draw_asset(CROM_ID_FX_RETICLE, (s16)(tx - cam_x - 8), (s16)(ty - cam_y - 16), 0u);
    }
    for (i = 0u; i < MAX_PLAYER_BULLETS; i++) {
        if (player_bullets[i].active != 0u) {
            const bullet_t *b = &player_bullets[i];
            s16 sx = (s16)(FP_TO_PX(b->x_fp) - cam_x - ((b->kind >= BKIND_MEGA_FAN5) ? 16 : 8));
            s16 sy = (s16)(FP_TO_PX(b->y_fp) - cam_y - ((b->kind >= BKIND_MEGA_FAN5) ? 16 : 8));
            if (b->kind == BKIND_GRENADE_ARC) {
                u8 mid = (u8)(b->total_ttl >> 1);
                u8 d = (b->ttl > mid) ? (u8)(b->ttl - mid) : (u8)(mid - b->ttl);
                sy = (s16)(sy - (s16)(14u - ((u16)(d * d) >> 3)));
            }
            (void)video_draw_asset_ex(b->sprite_id, sx, sy, 0u, (u8)(b->vx_fp < 0));
        }
    }
}

u8 weapons_get_active_bullets(void) { return g_active_bullet_count; }
u8 weapons_get_active_loot(void)    { return g_active_loot_count; }
