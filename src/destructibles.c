/*
 * destructibles.c — 25 Structures Destructibles, 4 Capsules Dorées, Explosions 6 Frames & Pièges
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "destructibles.h"
#include "proc_map.h"
#include "biomes.h"
#include "hunt_xp.h"
#include "weapons.h"
#include "timed_bombs.h"
#include "enemies.h"
#include "director.h"
#include "squad.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "video.h"
#include "render_sort.h"
#include "crom_assets.h"

typedef struct {
    s16 wx, wy;
    u8  kind, hp, flash, has_gold, destroyed;
} destruct_prop_t;

typedef struct {
    s16 wx, wy;
    u8  tick, active;
} expl_fx_t;

typedef struct {
    s16 zone_x, zone_y, trig_x, trig_y;
    u16 cooldown;
    u8  anim_timer, kind;
} trap_slot_t;

static destruct_prop_t g_props[MAX_DESTRUCT_PROPS];
static expl_fx_t       g_expls[MAX_ACTIVE_EXPLOSIONS];
static trap_slot_t     g_traps[MAX_TRAPS];
static u16             g_prop_bits[32][3];
static u8              g_hitstop_frames;
static u8              g_shake_frames;

static const u8  k_prop_hp[5]    = { 6u, 10u, 16u, 22u, 18u };
static const s16 k_prop_half[5]  = { 14, 15,  22,  28,  26  };

static void mark_prop_cells(s16 wx, s16 wy, s16 pad) {
    s16 c0 = (s16)((wx - pad) >> 6), c1 = (s16)((wx + pad) >> 6);
    s16 r0 = (s16)((wy - pad) >> 6), r1 = (s16)((wy + pad) >> 6), r, c;
    for (r = r0; r <= r1; r++) {
        if ((u16)r >= 32u) continue;
        for (c = c0; c <= c1; c++) {
            if ((u16)c < 48u) g_prop_bits[r][(u16)c >> 4] |= (u16)(1u << ((u16)c & 15u));
        }
    }
}

void destructibles_spawn_explosion(s16 wx, s16 wy) {
    u8 i;
    for (i = 0u; i < MAX_ACTIVE_EXPLOSIONS; i++) {
        if (g_expls[i].active == 0u) {
            g_expls[i].wx = wx; g_expls[i].wy = wy;
            g_expls[i].tick = 0u; g_expls[i].active = 1u;
            return;
        }
    }
}

void traps_trigger_impact(u8 hitstop_f, u8 shake_f) {
    if (hitstop_f > g_hitstop_frames) g_hitstop_frames = hitstop_f;
    if (shake_f > g_shake_frames)     g_shake_frames = shake_f;
}

void destructibles_init(void) {
    const dungeon_info_t *di = proc_map_get_info();
    static const s16 ar_offs[3][2] = { { -92, -52 }, { 92, -52 }, { 76, 56 } };
    s16 pre_dx = (biomes_get_preset() != 0u) ? 24 : -16;
    u8 zone = biomes_get_current_zone(), a, k, idx = 0u, gold_cnt = 0u;

    g_hitstop_frames = 0u; g_shake_frames = 0u;
    for (k = 0u; k < 32u; k++) { g_prop_bits[k][0] = 0u; g_prop_bits[k][1] = 0u; g_prop_bits[k][2] = 0u; }
    for (k = 0u; k < MAX_ACTIVE_EXPLOSIONS; k++) g_expls[k].active = 0u;
    for (k = 0u; k < MAX_DESTRUCT_PROPS; k++) g_props[k].destroyed = 1u;

    for (a = 0u; a < ARENA_COUNT; a++) {
        for (k = 0u; k < 3u && idx < MAX_DESTRUCT_PROPS; k++) {
            destruct_prop_t *p = &g_props[idx];
            u8 kind = (k == 0u) ? PROP_CRATE : ((k == 1u) ? PROP_CHEST : ((zone == BIOME_ZONE2_VILLAGE && (a & 1u) != 0u) ? PROP_JEEP : PROP_CRATE));
            s16 px = (s16)(di->arena_cx[a] + ar_offs[k][0] + pre_dx);
            s16 py = (s16)(di->arena_cy[a] + ar_offs[k][1]);
            if (px < 144) px = 144; else if (px > (WORLD_WIDTH_PX - 144))  px = (s16)(WORLD_WIDTH_PX - 144);
            if (py < 192) py = 192; else if (py > (WORLD_HEIGHT_PX - 144)) py = (s16)(WORLD_HEIGHT_PX - 144);
            if (map_aabb_hits_solid((s16)(px - 20), (s16)(py - 20), (s16)(px + 20), (s16)(py + 20)) != 0u) {
                px = di->arena_cx[a]; py = (s16)(di->arena_cy[a] + ((k == 0u) ? -32 : 32));
                if (map_aabb_hits_solid((s16)(px - 16), (s16)(py - 16), (s16)(px + 16), (s16)(py + 16)) != 0u) continue;
            }
            p->wx = px; p->wy = py;
            p->kind = kind; p->hp = k_prop_hp[kind]; p->flash = 0u; p->destroyed = 0u;
            p->has_gold = (u8)(gold_cnt < 4u && (k == 2u || (a == 4u && k == 1u)));
            if (p->has_gold != 0u) gold_cnt++;
            mark_prop_cells(p->wx, p->wy, 32);
            idx++;
        }
    }

    for (k = 0u; k < MAX_TRAPS; k++) {
        trap_slot_t *tr = &g_traps[k];
        s16 bx = (k < 4u) ? di->arena_cx[4] : ((k < 8u) ? di->arena_cx[1] : di->arena_cx[2]);
        s16 by = (k < 4u) ? di->arena_cy[4] : ((k < 8u) ? di->arena_cy[1] : di->arena_cy[2]);
        u8 sub = (u8)(k & 3u);
        s16 tx = (s16)(bx + ((sub == 0u || sub == 2u) ? -88 : 88));
        s16 ty = (s16)(by + ((sub < 2u) ? -48 : 52));
        if (tx < 144) tx = 144; else if (tx > (WORLD_WIDTH_PX - 144))  tx = (s16)(WORLD_WIDTH_PX - 144);
        if (ty < 192) ty = 192; else if (ty > (WORLD_HEIGHT_PX - 144)) ty = (s16)(WORLD_HEIGHT_PX - 144);
        if (map_blocks_move_px(tx, ty) != 0u) { tx = bx; ty = by; }
        tr->kind = (zone == BIOME_ZONE1_CANYON) ? TRAP_BARREL : ((sub == 0u) ? TRAP_DEADFALL_LOG : ((sub == 1u) ? TRAP_PUNJI_PIT : TRAP_BARREL));
        tr->zone_x = tx; tr->zone_y = ty;
        tr->trig_x = (tr->kind == TRAP_BARREL) ? tr->zone_x : (s16)(tr->zone_x - 24);
        tr->trig_y = (s16)(tr->zone_y + 12);
        tr->cooldown = 0u; tr->anim_timer = 0u;
        if (tr->kind == TRAP_BARREL) mark_prop_cells(tr->zone_x, tr->zone_y, 16);
    }
}

static void destroy_prop(destruct_prop_t *p) {
    p->hp = 0u;
    p->destroyed = 1u;
    p->flash = 0u;
    destructibles_spawn_explosion(p->wx, p->wy);
    traps_trigger_impact(2u, 8u);
    sound_play_sfx(SND_SFX_LOG_EXPLODE);

    if (p->has_gold != 0u) {
        p->has_gold = 0u;
        hunt_xp_spawn_golden_capsule(p->wx, (s16)(p->wy + 8));
    } else if (p->kind == PROP_CHEST || p->kind == PROP_HELI_WRECK) {
        hunt_xp_spawn_med_capsule(p->wx, (s16)(p->wy + 6));
        timed_bombs_try_drop((s16)(p->wx + 10), (s16)(p->wy + 8), 255u, 1u);
        weapons_drop_dog_tag(p->wx, p->wy, -8);
        weapons_drop_dog_tag(p->wx, p->wy,  8);
    } else {
        timed_bombs_try_drop((s16)(p->wx - 8), (s16)(p->wy + 6), 140u, (u8)(p->wx & 1));
        weapons_drop_dog_tag(p->wx, p->wy, -4);
        hunt_xp_spawn_trophy(TROPHY_SHARD, (s16)(p->wx + 6), p->wy);
    }
}

static void execute_trap(trap_slot_t *tr) {
    u8 kills = 0u, boss_hit = 0u;
    sound_play_sfx(SND_SFX_LOG_EXPLODE);
    destructibles_spawn_explosion(tr->zone_x, tr->zone_y);
    if (tr->kind == TRAP_BARREL) {
        tr->cooldown = rpg_modify_trap_cooldown(1200u);
        tr->anim_timer = 16u;
        kills = enemies_trap_kill_box(tr->zone_x, tr->zone_y, 48, 48, rpg_modify_trap_damage(18u), 24u, 1u);
        boss_hit = director_damage_boss_box(tr->zone_x, tr->zone_y, 52, 52, rpg_modify_trap_damage(38u), 28u, 0u);
        traps_trigger_impact(TRAP_HITSTOP_FRAMES, TRAP_SHAKE_FRAMES);
    } else if (tr->kind == TRAP_PUNJI_PIT) {
        tr->cooldown = rpg_modify_trap_cooldown(480u);
        tr->anim_timer = 24u;
        kills = enemies_trap_kill_box(tr->zone_x, tr->zone_y, 34, 34, rpg_modify_trap_damage(16u), 60u, 1u);
        boss_hit = director_damage_boss_box(tr->zone_x, tr->zone_y, 40, 40, rpg_modify_trap_damage(34u), 60u, 0u);
        traps_trigger_impact(TRAP_HITSTOP_FRAMES, 6u);
    } else {
        tr->cooldown = rpg_modify_trap_cooldown(660u);
        tr->anim_timer = 42u;
        kills = enemies_trap_kill_box(tr->zone_x, tr->zone_y, 48, 30, rpg_modify_trap_damage(45u), 48u, 1u);
        boss_hit = director_damage_boss_box(tr->zone_x, tr->zone_y, 56, 38, rpg_modify_trap_damage(88u), 64u, 1u);
        traps_trigger_impact(TRAP_HITSTOP_FRAMES, (u8)(TRAP_SHAKE_FRAMES + 4u));
    }
    if (kills > 0u || boss_hit != 0u) squad_set_banner(8u, 65u);
}

u8 destructibles_hit_bullet(s16 bx, s16 by, u8 dmg) {
    u16 bc = (u16)bx >> 6, br = (u16)by >> 6;
    u8 i;
    if (br >= 32u || bc >= 48u || (g_prop_bits[br][bc >> 4] & (u16)(1u << (bc & 15u))) == 0u) return 0u;
    for (i = 0u; i < MAX_DESTRUCT_PROPS; i++) {
        destruct_prop_t *p = &g_props[i];
        s16 hw;
        if (p->destroyed != 0u) continue;
        hw = k_prop_half[p->kind];
        if (iabs16((s16)(bx - p->wx)) <= hw && iabs16((s16)(by - p->wy)) <= hw) {
            p->flash = 2u;
            if (p->hp > dmg) p->hp = (u8)(p->hp - dmg);
            else destroy_prop(p);
            return 1u;
        }
    }
    for (i = 0u; i < MAX_TRAPS; i++) {
        trap_slot_t *tr = &g_traps[i];
        if (tr->kind == TRAP_BARREL && tr->cooldown == 0u) {
            if (iabs16((s16)(bx - tr->zone_x)) <= 12 && iabs16((s16)(by - tr->zone_y)) <= 12) {
                execute_trap(tr);
                return 1u;
            }
        }
    }
    return 0u;
}

void destructibles_blast_aoe(s16 cx, s16 cy, s16 radius_m, u8 dmg) {
    u8 i;
    for (i = 0u; i < MAX_DESTRUCT_PROPS; i++) {
        destruct_prop_t *p = &g_props[i];
        if (p->destroyed == 0u && manhattan16((s16)(p->wx - cx), (s16)(p->wy - cy)) <= radius_m) {
            if (p->hp > dmg) { p->hp = (u8)(p->hp - dmg); p->flash = 2u; }
            else destroy_prop(p);
        }
    }
}

u8 traps_try_context_trigger(s16 px, s16 py) {
    u8 i;
    for (i = 0u; i < MAX_TRAPS; i++) {
        if (g_traps[i].cooldown == 0u &&
            manhattan16((s16)(px - g_traps[i].trig_x), (s16)(py - g_traps[i].trig_y)) < 26) {
            execute_trap(&g_traps[i]);
            return 1u;
        }
    }
    return 0u;
}

u8 traps_is_prompt_nearby(s16 px, s16 py) {
    u8 i;
    for (i = 0u; i < MAX_TRAPS; i++) {
        if (g_traps[i].cooldown == 0u &&
            manhattan16((s16)(px - g_traps[i].trig_x), (s16)(py - g_traps[i].trig_y)) < 26) {
            return 1u;
        }
    }
    return 0u;
}

void destructibles_update(void) {
    u8 i;
    for (i = 0u; i < MAX_DESTRUCT_PROPS; i++) {
        if (g_props[i].flash > 0u) g_props[i].flash--;
    }
    for (i = 0u; i < MAX_ACTIVE_EXPLOSIONS; i++) {
        if (g_expls[i].active != 0u) {
            g_expls[i].tick++;
            if (g_expls[i].tick >= 18u) g_expls[i].active = 0u;
        }
    }
    for (i = 0u; i < MAX_TRAPS; i++) {
        if (g_traps[i].cooldown > 0u)   g_traps[i].cooldown--;
        if (g_traps[i].anim_timer > 0u) g_traps[i].anim_timer--;
    }
}

u8 traps_consume_hitstop(void) {
    if (g_shake_frames > 0u)   g_shake_frames--;
    if (g_hitstop_frames > 0u) { g_hitstop_frames--; return 1u; }
    return 0u;
}

void traps_get_camera_shake(s16 *out_dx, s16 *out_dy) {
    static const s8 sx_lut[4] = { -2, 2, -2, 2 };
    static const s8 sy_lut[4] = {  2,-2, -2, 2 };
    if (g_shake_frames == 0u) { *out_dx = 0; *out_dy = 0; return; }
    *out_dx = (s16)sx_lut[g_shake_frames & 3u];
    *out_dy = (s16)sy_lut[g_shake_frames & 3u];
}

u8 destructibles_aabb_hits_solid(s16 left, s16 top, s16 right, s16 bottom) {
    static const s16 k_foot_hw[5] = {  9,  9, 15, 20, 20 };
    static const s16 k_foot_y0[5] = {  2,  2,  4,  4,  4 };
    static const s16 k_foot_y1[5] = { 12, 12, 18, 18, 18 };
    u8 i;
    for (i = 0u; i < MAX_DESTRUCT_PROPS; i++) {
        const destruct_prop_t *p = &g_props[i];
        s16 hw;
        if (p->destroyed != 0u) continue;
        hw = k_foot_hw[p->kind];
        if (right >= (s16)(p->wx - hw) && left <= (s16)(p->wx + hw - 1) &&
            bottom >= (s16)(p->wy + k_foot_y0[p->kind]) && top <= (s16)(p->wy + k_foot_y1[p->kind])) {
            return 1u;
        }
    }
    return 0u;
}

void destructibles_push_circle(s32 *io_fx_fp, s32 *io_fy_fp, s16 rad_px) {
    static const s16 k_seg_hw[5]  = { 4, 4,  9, 14, 14 };
    static const s16 k_foot_cy[5] = { 7, 7, 11, 11, 11 };
    static const s16 k_rad_p[5]   = { 5, 5,  6,  6,  6 };
    u16 bc = (u16)(*io_fx_fp >> 14), br = (u16)(*io_fy_fp >> 14);
    u8 i;
    if (br >= 32u || bc >= 48u || (g_prop_bits[br][bc >> 4] & (u16)(1u << (bc & 15u))) == 0u) return;
    for (i = 0u; i < MAX_DESTRUCT_PROPS; i++) {
        const destruct_prop_t *p = &g_props[i];
        s32 min_x, max_x, qx_fp, qy_fp;
        s16 r_sum, r_q4, dx_q4, dy_q4;
        if (p->destroyed != 0u) continue;
        min_x = (s32)(p->wx - k_seg_hw[p->kind]) << 8;
        max_x = (s32)(p->wx + k_seg_hw[p->kind]) << 8;
        qx_fp = (*io_fx_fp < min_x) ? min_x : ((*io_fx_fp > max_x) ? max_x : *io_fx_fp);
        qy_fp = (s32)(p->wy + k_foot_cy[p->kind]) << 8;
        r_sum = (s16)(rad_px + k_rad_p[p->kind]);
        r_q4 = (s16)(r_sum << 4);
        dx_q4 = (s16)((*io_fx_fp - qx_fp) >> 4);
        dy_q4 = (s16)((*io_fy_fp - qy_fp) >> 4);
        if (iabs16(dx_q4) < r_q4 && iabs16(dy_q4) < r_q4 &&
            ((s32)dx_q4 * (s32)dx_q4 + (s32)dy_q4 * (s32)dy_q4) < ((s32)r_q4 * (s32)r_q4)) {
            s32 ux, uy;
            if (dx_q4 == 0 && dy_q4 == 0) dy_q4 = 1;
            math_unit_vec_fp(dx_q4, dy_q4, &ux, &uy);
            *io_fx_fp = qx_fp + (s32)(s16)ux * (s32)r_sum;
            *io_fy_fp = qy_fp + (s32)(s16)uy * (s32)r_sum;
        }
    }
}

void destructibles_render_ground(s16 cam_x, s16 cam_y) {
    static const u16 k_wreck_id[5] = {
        CROM_ID_PROP_CRATE_1, CROM_ID_PROP_CHEST_1, CROM_ID_PROP_JEEP_1, CROM_ID_PROP_HELI_1, CROM_ID_PROP_HUT_1
    };
    static const s16 k_ox[5] = { -16, -16, -24, -32, -32 };
    static const s16 k_oy[5] = { -16, -16, -24, -24, -24 };
    u8 i;

    for (i = 0u; i < MAX_DESTRUCT_PROPS; i++) {
        const destruct_prop_t *p = &g_props[i];
        s16 sx, sy;
        if (p->destroyed == 0u) continue;
        sx = (s16)(p->wx - cam_x + k_ox[p->kind]); sy = (s16)(p->wy - cam_y + k_oy[p->kind]);
        if (sx > -64 && sx < SCREEN_W && sy > -48 && sy < SCREEN_H)
            (void)video_draw_ground(k_wreck_id[p->kind], sx, sy);
    }
    for (i = 0u; i < MAX_TRAPS; i++) {
        const trap_slot_t *tr = &g_traps[i];
        if (tr->kind == TRAP_PUNJI_PIT && (tr->anim_timer > 0u || tr->cooldown == 0u)) {
            s16 sx = (s16)(tr->zone_x - cam_x - 16), sy = (s16)(tr->zone_y - cam_y - 16);
            if (sx > -32 && sx < SCREEN_W && sy > -32 && sy < SCREEN_H)
                (void)video_draw_ground(CROM_ID_TRAP_PUNJI, sx, sy);
        }
    }
}

void destructibles_render(s16 cam_x, s16 cam_y) {
    static const u16 k_intact_id[5] = {
        CROM_ID_PROP_CRATE_0, CROM_ID_PROP_CHEST_0, CROM_ID_PROP_JEEP_0, CROM_ID_PROP_HELI_0, CROM_ID_PROP_HUT_0
    };
    static const s16 k_ox[5] = { -16, -16, -24, -32, -32 };
    static const s16 k_oy[5] = { -16, -16, -24, -24, -24 };
    u8 i;

    for (i = 0u; i < MAX_DESTRUCT_PROPS; i++) {
        const destruct_prop_t *p = &g_props[i];
        s16 sx, sy;
        if (p->destroyed != 0u) continue;
        sx = (s16)(p->wx - cam_x + k_ox[p->kind]); sy = (s16)(p->wy - cam_y + k_oy[p->kind]);
        if (sx > -64 && sx < SCREEN_W && sy > -48 && sy < SCREEN_H)
            (void)video_draw_prop(k_intact_id[p->kind], sx, sy, (p->flash > 0u) ? PAL_HIT_FLASH_WHITE : 0u, 0u);
    }

    for (i = 0u; i < MAX_TRAPS; i++) {
        const trap_slot_t *tr = &g_traps[i];
        s16 zx = (s16)(tr->zone_x - cam_x), zy = (s16)(tr->zone_y - cam_y);
        if (zx <= -64 || zx >= (SCREEN_W + 64) || zy <= -48 || zy >= (SCREEN_H + 32)) continue;
        if (tr->anim_timer > 0u) {
            if (tr->kind == TRAP_DEADFALL_LOG) {
                u16 lspr = (tr->anim_timer > 28u) ? CROM_ID_TRAP_LOG_1 : ((tr->anim_timer > 12u) ? CROM_ID_TRAP_LOG_2 : CROM_ID_TRAP_LOG_3);
                (void)video_draw_prop(lspr, (s16)(zx - 32), (s16)(zy - 16), 0u, 0u);
            }
            continue;
        }
        if (tr->cooldown > 0u) continue;
        if (tr->kind == TRAP_BARREL) {
            (void)video_draw_prop(CROM_ID_TRAP_BARREL, (s16)(zx - 8), (s16)(zy - 8), 0u, 0u);
        } else if (tr->kind == TRAP_PUNJI_PIT) {
            (void)video_draw_prop(CROM_ID_TRAP_LEVER, (s16)(tr->trig_x - cam_x - 8), (s16)(tr->trig_y - cam_y - 8), 0u, 0u);
        } else {
            (void)video_draw_prop(CROM_ID_TRAP_LOG_0, (s16)(zx - 32), (s16)(zy - 22), 0u, 0u);
            (void)video_draw_prop(CROM_ID_TRAP_LEVER, (s16)(tr->trig_x - cam_x - 8), (s16)(tr->trig_y - cam_y - 8), 0u, 0u);
        }
    }
}

void destructibles_render_fx(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < MAX_ACTIVE_EXPLOSIONS; i++) {
        if (g_expls[i].active != 0u) {
            u8 tk = g_expls[i].tick;
            u8 f = (tk >= 15u) ? 5u : ((tk >= 12u) ? 4u : ((tk >= 9u) ? 3u : ((tk >= 6u) ? 2u : ((tk >= 3u) ? 1u : 0u))));
            if (tk >= 2u && tk < 8u) {
                s16 so = (tk < 5u) ? 16 : 24;
                (void)video_draw_asset((tk < 5u) ? CROM_ID_SHOCKWAVE_0 : CROM_ID_SHOCKWAVE_1,
                                       (s16)(g_expls[i].wx - cam_x - so), (s16)(g_expls[i].wy - cam_y - so), 0u);
            }
            (void)video_draw_asset((u16)(CROM_ID_FX_EXPL_0 + f),
                                   (s16)(g_expls[i].wx - cam_x - 16),
                                   (s16)(g_expls[i].wy - cam_y - 16), 0u);
        }
    }
}
