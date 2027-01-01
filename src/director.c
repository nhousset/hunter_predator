/*
 * director.c — Timeline 10:00, Boss Elder Predator 64x64, Crâne d'Or +250 & Extraction Huey
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "director.h"
#include "gore_fx.h"
#include "player.h"
#include "squad.h"
#include "enemies.h"
#include "proc_map.h"
#include "biomes.h"
#include "anim.h"
#include "destructibles.h"
#include "hostages.h"
#include "hunt_xp.h"
#include "heli_extract.h"
#include "weapons.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "video.h"
#include "crom_assets.h"

typedef struct {
    s32 x_fp, y_fp, leap_vx, leap_vy;
    u16 decloak_timer;
    s8  facing_x;
    u8  attack_cd, leap_timer, slam_timer, walk_f, stun_timer, log_pinned_timer, hit_flash, tick;
} elder_boss_t;

static director_state_t g_dir;
static elder_boss_t     g_boss;

static u8 calc_boss_hp_pct(u8 hp) {
    u16 pct = (u16)(((u16)hp * 107u) >> 8);
    return (pct > 100u) ? 100u : (u8)pct;
}

static void start_chopper_self_destruct(void) {
    const dungeon_info_t *di = proc_map_get_info();
    if (g_dir.phase >= DIR_PHASE_CHOPPER) return;
    g_dir.phase = DIR_PHASE_CHOPPER;
    g_dir.boss_active = 0u;
    g_dir.loop_frames = 1200u;
    g_dir.rem_min = 0u;
    g_dir.rem_sec = 20u;
    g_dir.fps_tick = 60u;

    heli_extract_start(di->heli_lz_x, di->heli_lz_y);
    traps_trigger_impact(TRAP_HITSTOP_FRAMES, 14u);
    sound_play_bgm(BGM_BOSS);
    squad_set_banner(9u, 120u);
}

static void spawn_elder_predator(void) {
    const dungeon_info_t *di = proc_map_get_info();
    if (g_dir.boss_active != 0u || g_dir.phase >= DIR_PHASE_BOSS_CRATER) return;
    g_dir.phase = DIR_PHASE_BOSS_CRATER;
    g_dir.boss_active = 1u;
    g_dir.boss_unmasked = 0u;
    g_dir.boss_hp = ELDER_BOSS_MAX_HP;
    g_dir.boss_hp_pct = 100u;

    g_boss.x_fp = PX_TO_FP(di->boss_x);
    g_boss.y_fp = PX_TO_FP(di->boss_y);
    g_boss.leap_vx = 0; g_boss.leap_vy = 0;
    g_boss.facing_x = -1;
    g_boss.decloak_timer = 150u;
    g_boss.attack_cd = 40u;
    g_boss.leap_timer = 0u; g_boss.slam_timer = 0u;
    g_boss.walk_f = 0u;     g_boss.stun_timer = 0u;
    g_boss.log_pinned_timer = 0u;
    g_boss.hit_flash = 0u;  g_boss.tick = 0u;

    traps_trigger_impact(0u, 12u);
    sound_play_bgm(BGM_BOSS);
    sound_play_sfx(SND_SFX_PREDATOR_CLICK);
    squad_set_banner(10u, 90u);
}

static void apply_boss_damage(u8 dmg, u16 decloak_f, u8 stun_f) {
    u8 k;
    s16 bx, by;
    if (g_dir.boss_active == 0u || dmg == 0u) return;

    bx = FP_TO_PX(g_boss.x_fp);
    by = FP_TO_PX(g_boss.y_fp);
    g_boss.hit_flash = 4u;
    if (decloak_f > g_boss.decloak_timer) g_boss.decloak_timer = decloak_f;
    if (stun_f > g_boss.stun_timer)       g_boss.stun_timer = stun_f;

    if (g_dir.boss_hp > dmg) {
        g_dir.boss_hp = (u8)(g_dir.boss_hp - dmg);
        g_dir.boss_hp_pct = calc_boss_hp_pct(g_dir.boss_hp);
        gore_fx_on_hit(bx, (s16)(by - 6), (u8)(g_boss.facing_x > 0), 1u);
        player_add_score32(rpg_calc_score(40u, 1u, 0u));
        if (g_dir.boss_unmasked == 0u && g_dir.boss_hp <= (ELDER_BOSS_MAX_HP >> 1)) {
            g_dir.boss_unmasked = 1u;
            g_boss.attack_cd = 18u;
            gore_fx_on_kill(bx, by, 1u, 1u);
            traps_trigger_impact(TRAP_HITSTOP_FRAMES, 12u);
            sound_play_sfx(SND_SFX_PREDATOR_CLICK);
            squad_set_banner(11u, 80u);
        }
        return;
    }

    g_dir.boss_hp = 0u;
    g_dir.boss_hp_pct = 0u;
    gore_fx_on_kill(bx, by, 1u, 1u);
    gore_fx_on_kill((s16)(bx - 14), (s16)(by + 4), 1u, 1u);
    destructibles_spawn_explosion(bx, by);
    destructibles_spawn_explosion((s16)(bx - 16), (s16)(by - 12));
    destructibles_spawn_explosion((s16)(bx + 16), (s16)(by + 10));
    hunt_xp_on_predator_killed(1u, 1u, bx, by);
    player_add_score32(rpg_calc_score(12000u, squad_get()->combo, 0u));
    squad_add_overdrive(100u);
    for (k = 0u; k < 8u; k++) {
        weapons_drop_dog_tag(bx, by, (s8)((s8)(k << 2) - 14));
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
    heli_extract_init();
}

static void update_elder_boss(const player_t *pl) {
    s16 bx, by, dx, dy, dist_m;
    s32 vx = 0, vy = 0, ux, uy;

    g_boss.tick++;
    if ((g_boss.tick & 3u) == 0u) {
        g_boss.walk_f++;
        if (g_boss.walk_f >= 5u) g_boss.walk_f = 0u;
    }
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

    /* Onde de choc Slam au sol (4f) au Combi-Staff ! */
    if (g_boss.slam_timer > 0u) {
        g_boss.slam_timer--;
        if (g_boss.slam_timer == 8u) {
            traps_trigger_impact(0u, 11u);
            destructibles_spawn_explosion(bx, (s16)(by + 4));
            if (dist_m <= 64) {
                player_add_soft_push(dx, dy, 220);
                player_try_damage(2u);
            }
        }
        return;
    }

    if (g_boss.leap_timer > 0u) {
        g_boss.leap_timer--;
        vx = g_boss.leap_vx;
        vy = g_boss.leap_vy;
    } else {
        s16 walk_spd = (g_dir.boss_unmasked != 0u) ? 620 : 480;
        vx = muls16((s16)ux, walk_spd) >> 8;
        vy = muls16((s16)uy, walk_spd) >> 8;
        if (g_boss.attack_cd == 0u) {
            if (dist_m <= 76) {
                g_boss.slam_timer = 16u;
                g_boss.decloak_timer = 90u;
                g_boss.attack_cd = (g_dir.boss_unmasked != 0u) ? 38u : 48u;
                sound_play_sfx(SND_SFX_PREDATOR_CLICK);
            } else if (pl->in_cover == 0u && dist_m <= 210) {
                s16 lspd = (g_dir.boss_unmasked != 0u) ? 1200 : 960;
                g_boss.leap_vx = muls16((s16)ux, lspd) >> 8;
                g_boss.leap_vy = muls16((s16)uy, lspd) >> 8;
                g_boss.leap_timer = 14u;
                g_boss.decloak_timer = 75u;
                g_boss.attack_cd = (g_dir.boss_unmasked != 0u) ? 42u : 52u;
                sound_play_sfx(SND_SFX_PREDATOR_CLICK);
            }
        }
    }

    if (vx != 0 && map_blocks_move_px(FP_TO_PX(g_boss.x_fp + vx), by) == 0u) g_boss.x_fp += vx;
    if (vy != 0 && map_blocks_move_px(FP_TO_PX(g_boss.x_fp), FP_TO_PX(g_boss.y_fp + vy)) == 0u) g_boss.y_fp += vy;
    if (dist_m <= 28) {
        player_add_soft_push(dx, dy, 170);
        player_try_damage(2u);
    }
}

void director_update(u8 chopper_extracted) {
    const player_t *pl = player_get();
    const dungeon_info_t *di = proc_map_get_info();
    u8 zone = biomes_get_current_zone();

    if (g_dir.phase >= DIR_PHASE_VICTORY) return;

    if (g_dir.phase == DIR_PHASE_CHOPPER) {
        heli_extract_update(pl->px, pl->py);
        if (chopper_extracted != 0u || heli_extract_get_state() == HELI_EXTRACTED_DONE) {
            u16 sec_left = (u16)(mulu16(g_dir.rem_min, 60u) + (u16)g_dir.rem_sec);
            g_dir.phase = DIR_PHASE_VICTORY;
            g_dir.extraction_bonus = sec_left;
            player_add_score32(rpg_calc_score(mulu16(sec_left, 1500u) + 15000u, 1u, 0u));
            sound_play_bgm(BGM_VICTORY);
            return;
        }
    }

    if (heli_extract_is_player_boarded() == 0u && g_dir.loop_frames > 0u) {
        g_dir.loop_frames--;
        g_dir.fps_tick--;
        if (g_dir.fps_tick == 0u) {
            g_dir.fps_tick = 60u;
            if (g_dir.rem_sec > 0u)      g_dir.rem_sec--;
            else if (g_dir.rem_min > 0u) { g_dir.rem_min--; g_dir.rem_sec = 59u; }
        }
    }

    if (g_dir.loop_frames == 0u && heli_extract_is_player_boarded() == 0u) {
        g_dir.phase = DIR_PHASE_FAILED;
        g_dir.boss_active = 0u;
        traps_trigger_impact(0u, 20u);
        sound_play_sfx(SND_SFX_LOG_EXPLODE);
        return;
    }

    if (g_dir.phase == DIR_PHASE_CAMP &&
        (g_dir.loop_frames <= 27000u || zone >= BIOME_ZONE2_VILLAGE)) {
        g_dir.phase = DIR_PHASE_CONTACT;
    } else if (g_dir.phase == DIR_PHASE_CONTACT &&
               (g_dir.loop_frames <= 18000u || zone == BIOME_ZONE3_SANCTUARY)) {
        g_dir.phase = DIR_PHASE_NIGHTFALL;
    } else if (g_dir.phase == DIR_PHASE_NIGHTFALL && g_dir.loop_frames <= 9000u) {
        g_dir.phase = DIR_PHASE_MAX_HUNT;
    }

    /* Biome 3 Sanctuaire : Boss Elder Predator au centre de l'Arène Circulaire devant la Tête Monumentale ! */
    if (zone == BIOME_ZONE3_SANCTUARY && g_dir.phase < DIR_PHASE_BOSS_CRATER &&
        (pl->py <= 416 || g_dir.loop_frames <= 5400u ||
         manhattan16((s16)(pl->px - di->boss_x), (s16)(pl->py - di->boss_y)) <= 220)) {
        spawn_elder_predator();
    }

    if (zone == BIOME_ZONE3_SANCTUARY && g_dir.phase < DIR_PHASE_CHOPPER && g_dir.loop_frames <= 1200u) {
        start_chopper_self_destruct();
    }

    if (g_dir.boss_active != 0u) {
        update_elder_boss(pl);
    }
}

void director_render(s16 cam_x, s16 cam_y) {
    if (g_dir.boss_active != 0u) {
        s16 foot_sx = (s16)(FP_TO_PX(g_boss.x_fp) - cam_x);
        s16 foot_sy = (s16)(FP_TO_PX(g_boss.y_fp) - cam_y), sx, sy;
        u8 pal = (g_boss.hit_flash >= 3u) ? PAL_HIT_FLASH_WHITE : 0u;
        u16 sprite;

        if (g_boss.log_pinned_timer > 0u || g_boss.stun_timer > 6u) {
            sprite = anim_get_elder_boss_frame(ELDER_ANIM_DEFEAT, (u8)((g_boss.tick >> 3) & 1u));
        } else if (g_boss.slam_timer > 0u) {
            u8 sf = (u8)((16u - g_boss.slam_timer) >> 2);
            sprite = anim_get_elder_boss_frame(ELDER_ANIM_SLAM, sf);
        } else if (g_boss.leap_timer > 0u) {
            u8 swf = (u8)((14u - g_boss.leap_timer) >> 2);
            sprite = anim_get_elder_boss_frame(ELDER_ANIM_SWEEP, swf);
        } else {
            sprite = anim_get_elder_boss_frame(ELDER_ANIM_WALK, g_boss.walk_f);
        }

        (void)video_draw_shadow((s16)(foot_sx - 8), (s16)(foot_sy - 8));
        anim_calc_foot_xy(sprite, foot_sx, foot_sy, &sx, &sy);
        (void)video_draw_asset_ex(sprite, sx, sy, pal, (u8)(g_boss.facing_x < 0));
    }
}

u8 director_get_boss_pos(s16 *out_x, s16 *out_y) {
    if (g_dir.boss_active == 0u) return 0u;
    *out_x = FP_TO_PX(g_boss.x_fp);
    *out_y = FP_TO_PX(g_boss.y_fp);
    return 1u;
}

u8 director_get_boss_auto_target(s16 *out_x, s16 *out_y) {
    const player_t *pl;
    s16 bx, by;
    if (g_dir.boss_active == 0u) return 0u;
    bx = FP_TO_PX(g_boss.x_fp);
    by = FP_TO_PX(g_boss.y_fp);
    pl = player_get();
    if (g_dir.boss_unmasked == 0u && g_boss.decloak_timer == 0u &&
        manhattan16((s16)(bx - pl->px), (s16)(by - pl->py)) > 160) {
        return 0u;
    }
    *out_x = bx;
    *out_y = by;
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
    if (iabs16((s16)(bx - FP_TO_PX(g_boss.x_fp))) > 28 ||
        iabs16((s16)(by - (FP_TO_PX(g_boss.y_fp) - 16))) > 30) {
        return 0u;
    }
    eff_dmg = (g_dir.boss_unmasked == 0u && is_reveal == 0u && squad_get()->ovr_timer == 0u)
              ? (u8)((dmg + 1u) >> 1) : dmg;
    if (eff_dmg == 0u) eff_dmg = 1u;
    apply_boss_damage(eff_dmg, (is_reveal != 0u) ? 240u : 60u, 0u);
    return 1u;
}

u8 director_damage_boss_aoe(s16 cx, s16 cy, s16 radius_m, u8 dmg, u16 decloak_f) {
    if (!director_is_boss_near(cx, cy, (s16)(radius_m + 20))) return 0u;
    apply_boss_damage(dmg, decloak_f, 0u);
    return 1u;
}

u8 director_damage_boss_box(s16 cx, s16 cy, s16 half_w, s16 half_h, u8 trap_dmg, u8 stun_f, u8 is_log) {
    if (g_dir.boss_active == 0u) return 0u;
    if (iabs16((s16)(FP_TO_PX(g_boss.x_fp) - cx)) <= (s16)(half_w + 18) &&
        iabs16((s16)(FP_TO_PX(g_boss.y_fp) - cy)) <= (s16)(half_h + 18)) {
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
    if (g_dir.phase == DIR_PHASE_FAILED || heli_extract_is_whiteout_flash() != 0u) {
        return PAL_MODE_WHITEOUT;
    }
    if (thermal_flash_active != 0u) return PAL_MODE_THERMAL;
    if (g_dir.phase >= DIR_PHASE_NIGHTFALL && g_dir.phase <= DIR_PHASE_CHOPPER) {
        return PAL_MODE_NIGHTFALL;
    }
    return PAL_MODE_DAY;
}
