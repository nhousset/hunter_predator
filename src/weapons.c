/*
 * weapons.c — Armes Automatiques Manhattan, Flash de Tir, Embuscade +25% & Aimant Butin
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#include "weapons.h"
#include "player.h"
#include "squad.h"
#include "enemies.h"
#include "map_poi.h"
#include "traps.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "video.h"
#include "crom_assets.h"

#define BKIND_STANDARD      0u
#define BKIND_EXPLOSIVE     1u
#define BKIND_FLARE         2u
#define BKIND_AP_REVEAL     3u

typedef struct {
    s32 x_fp, y_fp, vx_fp, vy_fp;
    u8  ttl, dmg, pierce, kind;
    u16 sprite_id;
    u8  last_hit_enemy, active;
} bullet_t;

typedef struct {
    s32 x_fp, y_fp;
    u16 ttl;
    u8  active;
} loot_item_t;

static bullet_t    player_bullets[MAX_PLAYER_BULLETS];
static loot_item_t loot_items[MAX_LOOT_ITEMS];

static u8 g_fire_cooldown;
static s8 g_locked_t1;
static s8 g_locked_t2;
static u8 g_dutch_m203_cnt;
static u8 g_active_bullet_count;
static u8 g_active_loot_count;

void weapons_drop_dog_tag(s16 wx, s16 wy, s8 offset_x) {
    u8 i;
    for (i = 0u; i < MAX_LOOT_ITEMS; i++) {
        if (loot_items[i].active == 0u) {
            loot_items[i].x_fp = PX_TO_FP(wx + (s16)offset_x);
            loot_items[i].y_fp = PX_TO_FP(wy);
            loot_items[i].ttl = 1800u;
            loot_items[i].active = 1u;
            return;
        }
    }
}

static void alloc_bullet(s16 px, s16 py, s32 vx_fp, s32 vy_fp, u8 ttl, u8 dmg, u8 pierce, u8 kind) {
    u8 i;
    for (i = 0u; i < MAX_PLAYER_BULLETS; i++) {
        if (player_bullets[i].active == 0u) {
            bullet_t *b = &player_bullets[i];
            b->x_fp = PX_TO_FP(px);
            b->y_fp = PX_TO_FP(py - 2);
            b->vx_fp = vx_fp;
            b->vy_fp = vy_fp;
            b->ttl = ttl;
            b->dmg = dmg;
            b->pierce = pierce;
            b->kind = kind;
            b->sprite_id = (kind == BKIND_EXPLOSIVE) ? CROM_ID_FX_GRENADE :
                           ((kind == BKIND_FLARE || kind == BKIND_AP_REVEAL) ? CROM_ID_FX_PLASMA : CROM_ID_FX_BULLET);
            b->last_hit_enemy = 0xFFu;
            b->active = 1u;
            return;
        }
    }
}

void weapons_fire_angle32(s16 px, s16 py, u8 angle32, u8 dmg, u8 pierce, u8 is_explosive) {
    u8 a = (u8)(angle32 & 31u);
    s32 ux = (s32)g_cos32[a], uy = (s32)g_sin32[a];
    s32 vx = (is_explosive != 0u) ? (ux << 2) : ((ux * 25) >> 2);
    s32 vy = (is_explosive != 0u) ? (uy << 2) : ((uy * 25) >> 2);
    alloc_bullet(px, py, vx, vy, (is_explosive != 0u) ? 26u : 42u, dmg, pierce,
                 (is_explosive != 0u) ? BKIND_EXPLOSIVE : BKIND_STANDARD);
}

void weapons_spawn_anna_flare(s16 px, s16 py) {
    const player_t *pl = player_get();
    s32 vx = (s32)pl->facing_dx * 768, vy = (s32)pl->facing_dy * 768;
    if (vx == 0 && vy == 0) vy = -768;
    enemies_aoe_blast(px, py, 140, 1u, PRED_DECLOAK_FRAMES);
    alloc_bullet(px, py, vx, vy, 28u, 2u, 2u, BKIND_FLARE);
    player_notify_shot(pl->facing_dx);
}

static void fire_hero_burst(const player_t *pl, const hero_def_t *def, u8 hero, s8 t1, s8 t2) {
    s16 tx1 = 0, ty1 = 0, dx, dy;
    s32 ux, uy;
    u8 base_d = (u8)(def->base_dmg + rpg_get_bonus_bullet_dmg());
    u8 dmg = (u8)(base_d * squad_get_damage_mult(pl->is_muddy));
    u8 bkind = (rpg_roll_ap_reveal() != 0u) ? BKIND_AP_REVEAL : BKIND_STANDARD;

    if (pl_mud_ambush_bonus() != 0u) dmg = (u8)(dmg + ((dmg >= 4u) ? (dmg >> 2) : 1u));
    if (!enemies_get_pos((u8)t1, &tx1, &ty1)) return;
    dx = (s16)(tx1 - pl->px);
    dy = (s16)(ty1 - pl->py);
    math_unit_vec_fp(dx, dy, &ux, &uy);

    player_notify_shot((dx < 0) ? (s8)(-1) : (s8)1);
    sound_play_sfx((hero == HERO_BLAIN || hero == HERO_BILLY) ? SND_SFX_SHOT_HEAVY : SND_SFX_SHOT_M16);

    if (hero == HERO_DUTCH) {
        alloc_bullet(pl->px, pl->py, (ux * 25) >> 2, (uy * 25) >> 2, 42u, dmg, 1u, bkind);
        g_dutch_m203_cnt++;
        if (g_dutch_m203_cnt >= 5u) {
            g_dutch_m203_cnt = 0u;
            alloc_bullet(pl->px, pl->py, ux << 2, uy << 2, 30u, (u8)(6u + base_d), 1u, BKIND_EXPLOSIVE);
        }
    } else if (hero == HERO_BLAIN) {
        s16 jitter = (s16)((s16)(rng_u8() & 31u) - 16);
        s32 vx = ((ux * 26) >> 2) + (((-uy) * jitter) >> 6);
        s32 vy = ((uy * 26) >> 2) + ((ux * jitter) >> 6);
        alloc_bullet(pl->px, pl->py, vx, vy, 38u, dmg, 2u, bkind);
    } else if (hero == HERO_BILLY) {
        s32 px_perp = (-uy) >> 2, py_perp = ux >> 2;
        s32 bvx = (ux * 23) >> 2, bvy = (uy * 23) >> 2;
        alloc_bullet(pl->px, pl->py, bvx, bvy, 22u, dmg, 1u, bkind);
        alloc_bullet(pl->px, pl->py, bvx + px_perp, bvy + py_perp, 20u, dmg, 1u, bkind);
        alloc_bullet(pl->px, pl->py, bvx - px_perp, bvy - py_perp, 20u, dmg, 1u, bkind);
    } else if (hero == HERO_DILLON) {
        s16 tx2 = 0, ty2 = 0;
        if (t2 >= 0 && enemies_get_pos((u8)t2, &tx2, &ty2)) {
            s32 ux2, uy2;
            math_unit_vec_fp((s16)(tx2 - pl->px), (s16)(ty2 - pl->py), &ux2, &uy2);
            alloc_bullet(pl->px, pl->py, (ux * 25) >> 2, (uy * 25) >> 2, 40u, dmg, 1u, bkind);
            alloc_bullet(pl->px, pl->py, (ux2 * 25) >> 2, (uy2 * 25) >> 2, 40u, dmg, 1u, bkind);
        } else {
            s16 ox = (s16)((-uy) >> 6), oy = (s16)(ux >> 6);
            alloc_bullet((s16)(pl->px - ox), (s16)(pl->py - oy), (ux * 25) >> 2, (uy * 25) >> 2, 40u, dmg, 1u, bkind);
            alloc_bullet((s16)(pl->px + ox), (s16)(pl->py + oy), (ux * 25) >> 2, (uy * 25) >> 2, 40u, dmg, 1u, bkind);
        }
    } else {
        alloc_bullet(pl->px, pl->py, (ux * 27) >> 2, (uy * 27) >> 2, 44u, dmg, 1u, bkind);
    }
}

void weapons_init(void) {
    u8 i;
    for (i = 0u; i < MAX_PLAYER_BULLETS; i++) player_bullets[i].active = 0u;
    for (i = 0u; i < MAX_LOOT_ITEMS; i++)     loot_items[i].active = 0u;

    weapons_drop_dog_tag(472, 488, 0);
    weapons_drop_dog_tag(552, 488, 0);
    weapons_drop_dog_tag(480, 548, 0);
    weapons_drop_dog_tag(548, 548, 0);

    g_fire_cooldown = 0u;
    g_locked_t1 = -1;
    g_locked_t2 = -1;
    g_dutch_m203_cnt = 0u;
    g_active_bullet_count = 0u;
    g_active_loot_count = 4u;
}

static void update_bullets(void) {
    u8 i, live = 0u;
    for (i = 0u; i < MAX_PLAYER_BULLETS; i++) {
        bullet_t *b = &player_bullets[i];
        s16 bx, by;
        u8 reveal;

        if (b->active == 0u) continue;
        b->x_fp += b->vx_fp;
        b->y_fp += b->vy_fp;
        bx = FP_TO_PX(b->x_fp);
        by = FP_TO_PX(b->y_fp);

        if (b->ttl == 0u || map_get_attr_px(bx, by) == TILE_SOLID) {
            if (b->kind == BKIND_EXPLOSIVE) {
                s16 rad = (s16)(44 + ((s16)rpg_get_bonus_bullet_dmg() << 3));
                enemies_aoe_blast(bx, by, rad, b->dmg, PRED_DECLOAK_FRAMES);
                sound_play_sfx(SND_SFX_LOG_EXPLODE);
            } else if (b->kind == BKIND_FLARE) {
                enemies_aoe_blast(bx, by, 120, 1u, PRED_DECLOAK_FRAMES);
            }
            b->active = 0u;
            continue;
        }
        b->ttl--;

        if (traps_check_bullet_detonation(bx, by) != 0u) {
            b->active = 0u;
            continue;
        }
        reveal = (u8)(b->kind != BKIND_STANDARD);
        if (enemies_hit_point(bx, by, b->dmg, reveal, &b->last_hit_enemy) != 0u) {
            if (b->kind == BKIND_EXPLOSIVE) {
                s16 rad = (s16)(44 + ((s16)rpg_get_bonus_bullet_dmg() << 3));
                enemies_aoe_blast(bx, by, rad, b->dmg, PRED_DECLOAK_FRAMES);
                sound_play_sfx(SND_SFX_LOG_EXPLODE);
                b->active = 0u;
                continue;
            }
            if (b->kind == BKIND_FLARE) {
                enemies_aoe_blast(bx, by, 120, 1u, PRED_DECLOAK_FRAMES);
            }
            if (b->pierce <= 1u) {
                b->active = 0u;
                continue;
            }
            b->pierce--;
        }
        live++;
    }
    g_active_bullet_count = live;
}

static void update_loot_magnet(const player_t *pl) {
    u8 i, live = 0u;
    u8 is_anna = (u8)(squad_get()->active_idx == HERO_ANNA);
    s16 pickup_r = (is_anna != 0u) ? (MAGNET_RADIUS_PICKUP << 1) : MAGNET_RADIUS_PICKUP;
    s16 magnet_r = (is_anna != 0u) ? (MAGNET_RADIUS_BASE << 1) : MAGNET_RADIUS_BASE;

    for (i = 0u; i < MAX_LOOT_ITEMS; i++) {
        loot_item_t *it = &loot_items[i];
        s16 lx, ly, dx, dy, dist_m;

        if (it->active == 0u) continue;
        if (it->ttl == 0u) { it->active = 0u; continue; }
        it->ttl--;

        lx = FP_TO_PX(it->x_fp);
        ly = FP_TO_PX(it->y_fp);
        dx = (s16)(pl->px - lx);
        dy = (s16)(pl->py - ly);
        dist_m = manhattan16(dx, dy);

        if (dist_m <= pickup_r) {
            it->active = 0u;
            player_add_dog_tag();
            continue;
        }
        if ((pl->silent_magnet_mode != 0u && dist_m <= magnet_r) ||
            (is_anna != 0u && dist_m <= 64)) {
            s32 ux, uy;
            math_unit_vec_fp(dx, dy, &ux, &uy);
            it->x_fp += (ux * 9) >> 1;
            it->y_fp += (uy * 9) >> 1;
        }
        live++;
    }
    g_active_loot_count = live;
}

void weapons_update(void) {
    const player_t *pl = player_get();
    const squad_state_t *sq = squad_get();
    const hero_def_t *def = squad_active_def();

    if (sq->alive_count == 0u) return;
    if (g_fire_cooldown > 0u) g_fire_cooldown--;

    if (pl->silent_magnet_mode != 0u) {
        g_locked_t1 = -1;
        g_locked_t2 = -1;
    } else {
        s16 eff_range = (s16)(def->range_m + rpg_get_bonus_range());
        enemies_find_auto_targets(pl->px, pl->py, eff_range, &g_locked_t1, &g_locked_t2);
        if (g_locked_t1 >= 0 && g_fire_cooldown == 0u) {
            u8 cd = rpg_modify_fire_cd(def->fire_cd);
            if (map_poi_get_weapon_buff_timer() > 0u) cd >>= 1;
            if (cd < 2u) cd = 2u;
            fire_hero_burst(pl, def, sq->active_idx, g_locked_t1, g_locked_t2);
            player_add_heat(rpg_modify_heat(def->heat_shot));
            g_fire_cooldown = cd;
        }
    }

    update_bullets();
    update_loot_magnet(pl);
}

void weapons_render(s16 cam_x, s16 cam_y) {
    u8 i;
    s16 tx, ty;

    for (i = 0u; i < MAX_LOOT_ITEMS; i++) {
        if (loot_items[i].active != 0u) {
            s16 sx = (s16)(FP_TO_PX(loot_items[i].x_fp) - cam_x - 8);
            s16 sy = (s16)(FP_TO_PX(loot_items[i].y_fp) - cam_y - 8);
            (void)video_draw_asset(CROM_ID_FX_DOGTAG, sx, sy, 0u);
        }
    }

    if (g_locked_t1 >= 0 && enemies_get_pos((u8)g_locked_t1, &tx, &ty)) {
        (void)video_draw_asset(CROM_ID_FX_RETICLE, (s16)(tx - cam_x - 8), (s16)(ty - cam_y - 8), 0u);
    }
    if (squad_get()->active_idx == HERO_DILLON && g_locked_t2 >= 0 && enemies_get_pos((u8)g_locked_t2, &tx, &ty)) {
        (void)video_draw_asset(CROM_ID_FX_RETICLE, (s16)(tx - cam_x - 8), (s16)(ty - cam_y - 8), 0u);
    }

    for (i = 0u; i < MAX_PLAYER_BULLETS; i++) {
        if (player_bullets[i].active != 0u) {
            const bullet_t *b = &player_bullets[i];
            s16 sx = (s16)(FP_TO_PX(b->x_fp) - cam_x - 8);
            s16 sy = (s16)(FP_TO_PX(b->y_fp) - cam_y - 8);
            u16 spr = (b->sprite_id == CROM_ID_FX_PLASMA && (b->ttl & 2u) != 0u) ? CROM_ID_FX_PLASMA_1 : b->sprite_id;
            (void)video_draw_asset_ex(spr, sx, sy, 0u, (u8)(b->vx_fp < 0));
        }
    }
}

u8 weapons_get_active_bullets(void) { return g_active_bullet_count; }
u8 weapons_get_active_loot(void)    { return g_active_loot_count; }
