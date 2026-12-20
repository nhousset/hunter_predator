/*
 * director.c — Timeline 10 Minutes, Musiques CD-DA par Phase, Chef Predator & Sprint Hélico
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#include "director.h"
#include "player.h"
#include "squad.h"
#include "enemies.h"
#include "map_poi.h"
#include "traps.h"
#include "weapons.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "video.h"
#include "crom_assets.h"

#define CRATER_BOSS_SPAWN_X     464
#define CRATER_BOSS_SPAWN_Y     128
#define CHOPPER_LZ_WORLD_X      184
#define CHOPPER_LZ_WORLD_Y      528

typedef struct {
    s32 x_fp, y_fp, leap_vx, leap_vy;
    u16 decloak_timer;
    s8  facing_x;
    u8  attack_cd, leap_timer, stun_timer, log_pinned_timer, hit_flash, tick;
} elder_boss_t;

static director_state_t g_dir;
static elder_boss_t     g_boss;
static u16              g_supply_tick;
static u8               g_supply_idx, g_nuke_fx_tick;
static s16              g_nuke_fx_x, g_nuke_fx_y;

static const s16 g_drop_sites[4][2] = {
    { 464, 496 }, { 184, 400 }, { 560, 320 }, { 384, 688 }
};

static u8 calc_boss_hp_pct(u8 hp) {
    u16 pct = (u16)(((u16)hp * 107u) >> 8);
    return (pct > 100u) ? 100u : (u8)pct;
}

static void start_chopper_self_destruct(void) {
    if (g_dir.phase >= DIR_PHASE_CHOPPER) return;
    g_dir.phase = DIR_PHASE_CHOPPER;
    g_dir.boss_active = 0u;
    g_dir.loop_frames = 1200u;
    g_dir.rem_min = 0u;
    g_dir.rem_sec = 20u;
    g_dir.fps_tick = 60u;
    g_nuke_fx_tick = 0u;

    map_poi_activate_chopper(CHOPPER_LZ_WORLD_X, CHOPPER_LZ_WORLD_Y);
    traps_trigger_impact(TRAP_HITSTOP_FRAMES, 14u);
    sound_play_bgm(BGM_BOSS);
    sound_play_sfx(SND_SFX_CHOPPER_SIREN);
    squad_set_banner(9u, 120u);
}

static void spawn_elder_predator(void) {
    if (g_dir.boss_active != 0u || g_dir.phase >= DIR_PHASE_BOSS_CRATER) return;
    g_dir.phase = DIR_PHASE_BOSS_CRATER;
    g_dir.boss_active = 1u;
    g_dir.boss_unmasked = 0u;
    g_dir.boss_hp = ELDER_BOSS_MAX_HP;
    g_dir.boss_hp_pct = 100u;

    g_boss.x_fp = PX_TO_FP(CRATER_BOSS_SPAWN_X);
    g_boss.y_fp = PX_TO_FP(CRATER_BOSS_SPAWN_Y);
    g_boss.leap_vx = 0; g_boss.leap_vy = 0;
    g_boss.facing_x = 1;
    g_boss.decloak_timer = 90u;
    g_boss.attack_cd = 45u;
    g_boss.leap_timer = 0u; g_boss.stun_timer = 0u;
    g_boss.log_pinned_timer = 0u;
    g_boss.hit_flash = 0u;  g_boss.tick = 0u;

    traps_trigger_impact(0u, 12u);
    sound_play_bgm(BGM_BOSS);
    sound_play_sfx(SND_SFX_PREDATOR_CLICK);
    squad_set_banner(10u, 90u);
}

static void apply_boss_damage(u8 dmg, u16 decloak_f, u8 stun_f) {
    u8 k;
    if (g_dir.boss_active == 0u || dmg == 0u) return;

    g_boss.hit_flash = 5u;
    if (decloak_f > g_boss.decloak_timer) g_boss.decloak_timer = decloak_f;
    if (stun_f > g_boss.stun_timer)       g_boss.stun_timer = stun_f;

    if (g_dir.boss_hp > dmg) {
        g_dir.boss_hp = (u8)(g_dir.boss_hp - dmg);
        g_dir.boss_hp_pct = calc_boss_hp_pct(g_dir.boss_hp);
        player_add_score32(rpg_calc_score(40u, 1u, 0u));
        if (g_dir.boss_unmasked == 0u && g_dir.boss_hp <= (ELDER_BOSS_MAX_HP >> 1)) {
            g_dir.boss_unmasked = 1u;
            g_boss.attack_cd = 20u;
            traps_trigger_impact(TRAP_HITSTOP_FRAMES, 12u);
            sound_play_sfx(SND_SFX_PREDATOR_CLICK);
            squad_set_banner(11u, 80u);
        }
        return;
    }

    g_dir.boss_hp = 0u;
    g_dir.boss_hp_pct = 0u;
    player_add_score32(rpg_calc_score(10000u, squad_get()->combo, 0u));
    squad_add_overdrive(100u);
    for (k = 0u; k < 8u; k++) {
        weapons_drop_dog_tag(FP_TO_PX(g_boss.x_fp), FP_TO_PX(g_boss.y_fp), (s8)((s8)(k << 2) - 14));
    }
    start_chopper_self_destruct();
}

void director_init(void) {
    g_dir.loop_frames = 36000u;
    g_dir.rem_min = 10u; g_dir.rem_sec = 0u; g_dir.fps_tick = 60u;
    g_dir.phase = DIR_PHASE_CAMP;
    g_dir.boss_active = 0u; g_dir.boss_unmasked = 0u;
    g_dir.boss_hp = 0u;     g_dir.boss_hp_pct = 0u;
    g_dir.extraction_bonus = 0u;
    g_supply_tick = 1800u; g_supply_idx = 0u;
    g_nuke_fx_tick = 0u;   g_nuke_fx_x = 0; g_nuke_fx_y = 0;
}

static void update_elder_boss(const player_t *pl) {
    s16 bx, by, dx, dy, dist_m;
    s32 vx = 0, vy = 0, ux, uy;

    g_boss.tick++;
    if (g_boss.hit_flash > 0u)        g_boss.hit_flash--;
    if (g_boss.decloak_timer > 0u)    g_boss.decloak_timer--;
    if (g_boss.log_pinned_timer > 0u) g_boss.log_pinned_timer--;
    if (g_boss.stun_timer > 0u)       { g_boss.stun_timer--; return; }
    if (g_boss.attack_cd > 0u)        g_boss.attack_cd--;

    bx = FP_TO_PX(g_boss.x_fp); by = FP_TO_PX(g_boss.y_fp);
    dx = (s16)(pl->px - bx);    dy = (s16)(pl->py - by);
    if (dx < -6) g_boss.facing_x = -1; else if (dx > 6) g_boss.facing_x = 1;
    dist_m = manhattan16(dx, dy);
    math_unit_vec_fp(dx, dy, &ux, &uy);

    if (g_dir.boss_unmasked == 0u) {
        s32 spd = (dist_m > 120) ? 280 : 128;
        vx = (ux * spd) >> 8;
        vy = (uy * spd) >> 8;
        if (pl->is_muddy == 0u && g_boss.attack_cd == 0u && dist_m <= 260) {
            s16 px_perp = (s16)((-uy) >> 3), py_perp = (s16)(ux >> 3);
            enemies_spawn_enemy_shot(bx, by, dx, dy, 1u);
            enemies_spawn_enemy_shot(bx, by, (s16)(dx + px_perp), (s16)(dy + py_perp), 1u);
            enemies_spawn_enemy_shot(bx, by, (s16)(dx - px_perp), (s16)(dy - py_perp), 1u);
            g_boss.decloak_timer = 45u;
            g_boss.attack_cd = 72u;
            sound_play_sfx(SND_SFX_LASER_LOCK);
        }
    } else {
        if (g_boss.leap_timer > 0u) {
            g_boss.leap_timer--;
            vx = g_boss.leap_vx;
            vy = g_boss.leap_vy;
        } else {
            vx = (ux * 420) >> 8;
            vy = (uy * 420) >> 8;
            if (g_boss.attack_cd == 0u && dist_m <= 210) {
                g_boss.leap_vx = (ux * 920) >> 8;
                g_boss.leap_vy = (uy * 920) >> 8;
                g_boss.leap_timer = 18u;
                g_boss.attack_cd = 60u;
                enemies_spawn_enemy_shot(bx, by, dx, dy, 1u);
                sound_play_sfx(SND_SFX_PREDATOR_CLICK);
            }
        }
    }

    if (vx != 0 && map_get_attr_px(FP_TO_PX(g_boss.x_fp + vx), by) != TILE_SOLID) g_boss.x_fp += vx;
    if (vy != 0 && map_get_attr_px(FP_TO_PX(g_boss.x_fp), FP_TO_PX(g_boss.y_fp + vy)) != TILE_SOLID) g_boss.y_fp += vy;
    if (dist_m <= 24) player_try_damage(2u);
}

void director_update(u8 chopper_extracted) {
    const player_t *pl = player_get();
    if (g_dir.phase >= DIR_PHASE_VICTORY) return;

    if (chopper_extracted != 0u && g_dir.phase == DIR_PHASE_CHOPPER) {
        u16 sec_left = (u16)((u16)g_dir.rem_min * 60u + (u16)g_dir.rem_sec);
        g_dir.phase = DIR_PHASE_VICTORY;
        g_dir.extraction_bonus = sec_left;
        player_add_score32(rpg_calc_score((u32)sec_left * 1500u, 1u, 0u));
        sound_play_bgm(BGM_MENU);
        return;
    }

    if (g_dir.loop_frames > 0u) {
        g_dir.loop_frames--;
        g_dir.fps_tick--;
        if (g_dir.fps_tick == 0u) {
            g_dir.fps_tick = 60u;
            if (g_dir.rem_sec > 0u)      g_dir.rem_sec--;
            else if (g_dir.rem_min > 0u) { g_dir.rem_min--; g_dir.rem_sec = 59u; }
        }
    }

    if (g_dir.loop_frames == 0u) {
        g_dir.phase = DIR_PHASE_FAILED;
        g_dir.boss_active = 0u;
        traps_trigger_impact(0u, 20u);
        sound_play_sfx(SND_SFX_LOG_EXPLODE);
        return;
    }

    if (g_dir.phase < DIR_PHASE_CHOPPER) {
        g_supply_tick++;
        if (g_supply_tick >= 4500u) {
            g_supply_tick = 0u;
            map_poi_spawn(POI_SUPPLY_DROP, g_drop_sites[g_supply_idx][0],
                          g_drop_sites[g_supply_idx][1], 1500u);
            g_supply_idx = (u8)((g_supply_idx + 1u) & 3u);
            squad_set_banner(12u, 70u);
        }
    }

    if (g_dir.phase == DIR_PHASE_CAMP && g_dir.loop_frames <= 27000u) {
        g_dir.phase = DIR_PHASE_CONTACT;
        map_poi_spawn(POI_SUPPLY_DROP, 184, 400, 1800u);
        sound_play_sfx(SND_SFX_PREDATOR_CLICK);
        squad_set_banner(12u, 70u);
    } else if (g_dir.phase == DIR_PHASE_CONTACT && g_dir.loop_frames <= 18000u) {
        g_dir.phase = DIR_PHASE_NIGHTFALL;
        sound_play_bgm(BGM_NIGHT);
    } else if (g_dir.phase == DIR_PHASE_NIGHTFALL && g_dir.loop_frames <= 9000u) {
        g_dir.phase = DIR_PHASE_MAX_HUNT;
    }

    if (g_dir.phase < DIR_PHASE_BOSS_CRATER &&
        (g_dir.loop_frames <= 3600u || (pl->py <= 248 && squad_get_total_kills() >= 10u))) {
        spawn_elder_predator();
    }

    if (g_dir.phase < DIR_PHASE_CHOPPER && g_dir.loop_frames <= 1200u) {
        start_chopper_self_destruct();
    }

    if (g_dir.boss_active != 0u) {
        update_elder_boss(pl);
    } else if (g_dir.phase == DIR_PHASE_CHOPPER) {
        g_nuke_fx_tick++;
        if (g_nuke_fx_tick >= 40u) {
            u8 r = rng_u8();
            g_nuke_fx_tick = 0u;
            g_nuke_fx_x = (s16)(pl->cam_x + 48 + (s16)(r & 127u));
            g_nuke_fx_y = (s16)(pl->cam_y + 36 + (s16)((r >> 1) & 127u));
            traps_trigger_impact(0u, 6u);
            sound_play_sfx(SND_SFX_CHOPPER_SIREN);
        }
    }
}

void director_render(s16 cam_x, s16 cam_y) {
    if (g_dir.boss_active != 0u) {
        s16 sx = (s16)(FP_TO_PX(g_boss.x_fp) - cam_x - 24);
        s16 sy = (s16)(FP_TO_PX(g_boss.y_fp) - cam_y - 24);
        u8 pal = (g_boss.hit_flash > 0u) ? 34u : 0u;
        u8 alt = (u8)((g_boss.tick >> 3) & 1u);
        u16 sprite;

        if (g_boss.log_pinned_timer > 0u) {
            sprite = CROM_ID_ELDER_CRUSHED;
        } else if (g_dir.boss_unmasked != 0u) {
            sprite = (alt != 0u || g_boss.leap_timer > 0u) ? CROM_ID_ELDER_P2_1 : CROM_ID_ELDER_P2_0;
        } else {
            sprite = (alt != 0u) ? CROM_ID_ELDER_P1_1 : CROM_ID_ELDER_P1_0;
        }

        if (g_dir.boss_unmasked == 0u && g_boss.decloak_timer == 0u &&
            g_boss.hit_flash == 0u && g_boss.log_pinned_timer == 0u) {
            if ((g_boss.tick & 1u) != 0u) return;
            pal = 36u;
        }
        (void)video_draw_asset_ex(sprite, sx, sy, pal, (u8)(g_boss.facing_x < 0));
    } else if (g_dir.phase == DIR_PHASE_CHOPPER && g_nuke_fx_tick < 14u) {
        (void)video_draw_asset(CROM_ID_FX_GRENADE, (s16)(g_nuke_fx_x - cam_x),
                               (s16)(g_nuke_fx_y - cam_y), 0u);
    }
}

u8 director_get_boss_pos(s16 *out_x, s16 *out_y) {
    if (g_dir.boss_active == 0u) return 0u;
    *out_x = FP_TO_PX(g_boss.x_fp);
    *out_y = FP_TO_PX(g_boss.y_fp);
    return 1u;
}

u8 director_get_boss_auto_target(s16 *out_x, s16 *out_y) {
    if (g_dir.boss_active == 0u) return 0u;
    if (g_dir.boss_unmasked == 0u && g_boss.decloak_timer == 0u) return 0u;
    *out_x = FP_TO_PX(g_boss.x_fp);
    *out_y = FP_TO_PX(g_boss.y_fp);
    return 1u;
}

u8 director_is_boss_near(s16 cx, s16 cy, s16 radius_m) {
    if (g_dir.boss_active == 0u) return 0u;
    return (u8)(manhattan16((s16)(FP_TO_PX(g_boss.x_fp) - cx),
                            (s16)(FP_TO_PX(g_boss.y_fp) - cy)) <= radius_m);
}

u8 director_hit_boss_bullet(s16 bx, s16 by, u8 dmg, u8 is_reveal) {
    u8 eff_dmg;
    if (g_dir.boss_active == 0u) return 0u;
    if (g_dir.boss_unmasked == 0u && g_boss.decloak_timer == 0u && is_reveal == 0u) return 0u;
    if (iabs16((s16)(bx - FP_TO_PX(g_boss.x_fp))) > 20 ||
        iabs16((s16)(by - FP_TO_PX(g_boss.y_fp))) > 22) {
        return 0u;
    }
    eff_dmg = (g_dir.boss_unmasked == 0u && is_reveal == 0u && squad_get()->ovr_timer == 0u)
              ? (u8)(dmg >> 2) : dmg;
    if (eff_dmg == 0u) eff_dmg = 1u;
    apply_boss_damage(eff_dmg, (is_reveal != 0u) ? 240u : 0u, 0u);
    return 1u;
}

u8 director_damage_boss_aoe(s16 cx, s16 cy, s16 radius_m, u8 dmg, u16 decloak_f) {
    if (!director_is_boss_near(cx, cy, (s16)(radius_m + 14))) return 0u;
    apply_boss_damage(dmg, decloak_f, 0u);
    return 1u;
}

u8 director_damage_boss_box(s16 cx, s16 cy, s16 half_w, s16 half_h, u8 trap_dmg, u8 stun_f, u8 is_log) {
    if (g_dir.boss_active == 0u) return 0u;
    if (iabs16((s16)(FP_TO_PX(g_boss.x_fp) - cx)) <= (s16)(half_w + 14) &&
        iabs16((s16)(FP_TO_PX(g_boss.y_fp) - cy)) <= (s16)(half_h + 14)) {
        if (is_log != 0u) g_boss.log_pinned_timer = stun_f;
        apply_boss_damage(trap_dmg, 300u, stun_f);
        player_add_score32(rpg_calc_score(2500u, squad_get()->combo, 1u));
        return 1u;
    }
    return 0u;
}

void director_reveal_boss(u16 decloak_f, u8 stun_f) {
    if (g_dir.boss_active == 0u) return;
    if (decloak_f > g_boss.decloak_timer) g_boss.decloak_timer = decloak_f;
    if (stun_f > g_boss.stun_timer)       g_boss.stun_timer = stun_f;
}

const director_state_t *director_get(void) { return &g_dir; }
u8 director_get_phase(void)                { return g_dir.phase; }
u8 director_is_run_ended(void)             { return (u8)(g_dir.phase >= DIR_PHASE_VICTORY); }

u8 director_get_bg_pal_mode(u8 thermal_flash_active) {
    if (g_dir.phase == DIR_PHASE_FAILED) return PAL_MODE_WHITEOUT;
    if (thermal_flash_active != 0u)      return PAL_MODE_THERMAL;
    if (g_dir.phase >= DIR_PHASE_NIGHTFALL && g_dir.phase <= DIR_PHASE_CHOPPER) {
        return PAL_MODE_NIGHTFALL;
    }
    return PAL_MODE_DAY;
}
