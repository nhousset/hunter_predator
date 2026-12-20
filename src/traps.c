/*
 * traps.c — Interactive Environmental Traps (traps[12]), Hitstop & Screen Shake
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#include "traps.h"
#include "enemies.h"
#include "director.h"
#include "squad.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "tate_video.h"
#include "crom_assets.h"

typedef struct {
    s16 zone_x, zone_y;     /* Impact kill-zone center */
    s16 trig_x, trig_y;     /* Rope/pulley/lever trigger point (< 24 px for Button B) */
    u16 cooldown;           /* 0 = ARMED, >0 = frames until rearmed */
    u8  anim_timer;         /* Falling / explosion visual frames */
    u8  kind;
} Trap;

typedef struct {
    u8  kind;
    s16 zx, zy, tx, ty;
} trap_cfg_t;

/* 12 traps placed across North Crater Boss Arena, East Log Ravine, South Ruins & West Clearing */
static const trap_cfg_t g_trap_layout[MAX_TRAPS] = {
    /* 0..3: North Crater Boss Arena traps (Deadfall Log centerpiece + Punji + 2 Barrels!) */
    { TRAP_DEADFALL_LOG, 464, 136, 404, 148 },
    { TRAP_PUNJI_PIT,    464, 192, 492, 196 },
    { TRAP_BARREL,       368, 128, 368, 128 },
    { TRAP_BARREL,       560, 128, 560, 128 },
    /* 4..6: East Giant Log Ravine choke point */
    { TRAP_DEADFALL_LOG, 688, 480, 636, 480 },
    { TRAP_PUNJI_PIT,    616, 480, 596, 492 },
    { TRAP_BARREL,       744, 480, 744, 480 },
    /* 7..9: South Guerrilla Camp & Ruins corridors */
    { TRAP_BARREL,       256, 752, 256, 752 },
    { TRAP_BARREL,       448, 752, 448, 752 },
    { TRAP_PUNJI_PIT,    368, 816, 392, 816 },
    /* 10..11: Central Crossroads & West Deforested Clearing */
    { TRAP_BARREL,       472, 456, 472, 456 },
    { TRAP_PUNJI_PIT,    224, 448, 246, 448 },
};

static Trap traps[MAX_TRAPS];
static u8   g_hitstop_frames;
static u8   g_shake_frames;

void traps_init(void) {
    u8 i;
    for (i = 0u; i < MAX_TRAPS; i++) {
        traps[i].kind = g_trap_layout[i].kind;
        traps[i].zone_x = g_trap_layout[i].zx;
        traps[i].zone_y = g_trap_layout[i].zy;
        traps[i].trig_x = g_trap_layout[i].tx;
        traps[i].trig_y = g_trap_layout[i].ty;
        traps[i].cooldown = 0u;
        traps[i].anim_timer = 0u;
    }
    g_hitstop_frames = 0u;
    g_shake_frames = 0u;
}

void traps_trigger_impact(u8 hitstop_f, u8 shake_f) {
    if (hitstop_f > g_hitstop_frames) g_hitstop_frames = hitstop_f;
    if (shake_f > g_shake_frames)     g_shake_frames = shake_f;
}

static void execute_trap(Trap *tr) {
    u8 kills = 0u, boss_hit = 0u;

    sound_play_sfx(SND_SFX_LOG_EXPLODE);
    if (tr->kind == TRAP_BARREL) {
        tr->cooldown = rpg_modify_trap_cooldown(1500u);
        tr->anim_timer = 16u;
        kills = enemies_trap_kill_box(tr->zone_x, tr->zone_y, 44, 44, rpg_modify_trap_damage(16u), 20u, 1u);
        boss_hit = director_damage_boss_box(tr->zone_x, tr->zone_y, 48, 48, rpg_modify_trap_damage(36u), 24u);
        traps_trigger_impact(TRAP_HITSTOP_FRAMES, TRAP_SHAKE_FRAMES);
    } else if (tr->kind == TRAP_PUNJI_PIT) {
        tr->cooldown = rpg_modify_trap_cooldown(480u);
        tr->anim_timer = 24u;
        kills = enemies_trap_kill_box(tr->zone_x, tr->zone_y, 32, 32, rpg_modify_trap_damage(14u), 60u, 1u);
        boss_hit = director_damage_boss_box(tr->zone_x, tr->zone_y, 38, 38, rpg_modify_trap_damage(32u), 60u);
        traps_trigger_impact(TRAP_HITSTOP_FRAMES, 6u);
    } else {
        tr->cooldown = rpg_modify_trap_cooldown(720u);
        tr->anim_timer = 28u;
        kills = enemies_trap_kill_box(tr->zone_x, tr->zone_y, 44, 28, rpg_modify_trap_damage(40u), 45u, 1u);
        boss_hit = director_damage_boss_box(tr->zone_x, tr->zone_y, 52, 36, rpg_modify_trap_damage(85u), 50u);
        traps_trigger_impact(TRAP_HITSTOP_FRAMES, (u8)(TRAP_SHAKE_FRAMES + 4u));
    }

    if (kills > 0u || boss_hit != 0u) {
        squad_set_banner(8u, 65u);
    }
}

u8 traps_try_context_trigger(s16 px, s16 py) {
    u8 i;
    for (i = 0u; i < MAX_TRAPS; i++) {
        Trap *tr = &traps[i];
        if (tr->cooldown == 0u) {
            if (manhattan16((s16)(px - tr->trig_x), (s16)(py - tr->trig_y)) < 24) {
                execute_trap(tr);
                return 1u;
            }
        }
    }
    return 0u;
}

u8 traps_check_bullet_detonation(s16 bx, s16 by) {
    u8 i;
    for (i = 0u; i < MAX_TRAPS; i++) {
        Trap *tr = &traps[i];
        if (tr->kind == TRAP_BARREL && tr->cooldown == 0u) {
            if (iabs16((s16)(bx - tr->zone_x)) <= 12 && iabs16((s16)(by - tr->zone_y)) <= 12) {
                /* Auto-fire detonates barrel when any enemy or Boss is near the barrel! */
                if (enemies_any_near(tr->zone_x, tr->zone_y, 56) != 0u ||
                    director_is_boss_near(tr->zone_x, tr->zone_y, 64) != 0u) {
                    execute_trap(tr);
                    return 1u;
                }
            }
        }
    }
    return 0u;
}

u8 traps_is_prompt_nearby(s16 px, s16 py) {
    u8 i;
    for (i = 0u; i < MAX_TRAPS; i++) {
        if (traps[i].cooldown == 0u &&
            manhattan16((s16)(px - traps[i].trig_x), (s16)(py - traps[i].trig_y)) < 24) {
            return 1u;
        }
    }
    return 0u;
}

void traps_update(void) {
    u8 i;
    for (i = 0u; i < MAX_TRAPS; i++) {
        if (traps[i].cooldown > 0u)   traps[i].cooldown--;
        if (traps[i].anim_timer > 0u) traps[i].anim_timer--;
    }
}

u8 traps_consume_hitstop(void) {
    if (g_shake_frames > 0u) {
        g_shake_frames--;
    }
    if (g_hitstop_frames > 0u) {
        g_hitstop_frames--;
        return 1u;
    }
    return 0u;
}

void traps_get_camera_shake(s16 *out_dx, s16 *out_dy) {
    static const s8 shake_lut_x[4] = { -2,  2, -2,  2 };
    static const s8 shake_lut_y[4] = {  2, -2, -2,  2 };
    if (g_shake_frames == 0u) {
        *out_dx = 0;
        *out_dy = 0;
        return;
    }
    *out_dx = (s16)shake_lut_x[g_shake_frames & 3u];
    *out_dy = (s16)shake_lut_y[g_shake_frames & 3u];
}

void traps_render(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < MAX_TRAPS; i++) {
        const Trap *tr = &traps[i];
        s16 zx = (s16)(tr->zone_x - cam_x);
        s16 zy = (s16)(tr->zone_y - cam_y);

        /* Explosion / slam visual burst */
        if (tr->anim_timer > 0u) {
            if (tr->kind == TRAP_DEADFALL_LOG) {
                s16 drop_off = (tr->anim_timer > 20u) ? (s16)(-(s16)((tr->anim_timer - 20u) << 1)) : 0;
                (void)tate_video_draw_asset(CROM_ID_TRAP_LOG, (s16)(zx - 32), (s16)(zy - 16 + drop_off), 34u);
            } else if (tr->kind == TRAP_PUNJI_PIT) {
                (void)tate_video_draw_asset(CROM_ID_TRAP_PUNJI, (s16)(zx - 16), (s16)(zy - 16), 34u);
            }
            (void)tate_video_draw_asset(CROM_ID_FX_GRENADE, (s16)(zx - 8), (s16)(zy - 8), 0u);
            continue;
        }

        if (tr->cooldown > 0u) continue;

        /* Armed trap visuals + trigger lever */
        if (tr->kind == TRAP_BARREL) {
            (void)tate_video_draw_asset(CROM_ID_TRAP_BARREL, (s16)(zx - 8), (s16)(zy - 8), 0u);
        } else if (tr->kind == TRAP_PUNJI_PIT) {
            (void)tate_video_draw_asset(CROM_ID_TRAP_PUNJI, (s16)(zx - 16), (s16)(zy - 16), 0u);
            (void)tate_video_draw_asset(CROM_ID_TRAP_LEVER, (s16)(tr->trig_x - cam_x - 8), (s16)(tr->trig_y - cam_y - 8), 0u);
        } else {
            /* Giant Suspended Log hovers slightly higher (-10 px Y) with rope pulley trigger */
            (void)tate_video_draw_asset(CROM_ID_TRAP_LOG, (s16)(zx - 32), (s16)(zy - 22), 0u);
            (void)tate_video_draw_asset(CROM_ID_TRAP_LEVER, (s16)(tr->trig_x - cam_x - 8), (s16)(tr->trig_y - cam_y - 8), 0u);
        }
    }
}
