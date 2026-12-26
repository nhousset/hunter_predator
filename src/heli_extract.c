/*
 * heli_extract.c — Arrivée & Décollage Animés du Huey 96x64 (hd_helicopter_extraction)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "heli_extract.h"
#include "destructibles.h"
#include "player.h"
#include "sound.h"
#include "math_rng.h"
#include "video.h"
#include "crom_assets.h"

static u8  g_heli_state;
static u16 g_heli_tick;
static s16 g_lz_x;
static s16 g_lz_y;
static s32 g_alt_fp;        /* Altitude above ground in 8.8 fixed-point */
static s32 g_climb_x_fp;
static s32 g_climb_vel_fp;

void heli_extract_init(void) {
    g_heli_state = HELI_INACTIVE;
    g_heli_tick = 0u;
    g_lz_x = 0;
    g_lz_y = 0;
    g_alt_fp = PX_TO_FP(150);
    g_climb_x_fp = 0;
    g_climb_vel_fp = 0;
}

void heli_extract_start(s16 lz_x, s16 lz_y) {
    if (g_heli_state != HELI_INACTIVE) return;
    g_lz_x = lz_x;
    g_lz_y = lz_y;
    g_heli_state = HELI_SMOKE_LZ;
    g_heli_tick = 0u;
    g_alt_fp = PX_TO_FP(152);
    g_climb_x_fp = 0;
    g_climb_vel_fp = 256;
    sound_play_sfx(SND_SFX_CHOPPER_SIREN);
}

void heli_extract_update(s16 pl_x, s16 pl_y) {
    s16 dist_lz;
    if (g_heli_state == HELI_INACTIVE || g_heli_state == HELI_EXTRACTED_DONE) return;

    g_heli_tick++;
    dist_lz = manhattan16((s16)(pl_x - g_lz_x), (s16)(pl_y - g_lz_y));

    if (g_heli_state == HELI_SMOKE_LZ) {
        /* Start Huey descent once player approaches LZ or after 32 frames of green smoke */
        if (g_heli_tick >= 32u || dist_lz <= 280) {
            g_heli_state = HELI_DESCENDING;
            g_heli_tick = 0u;
            sound_play_sfx(SND_SFX_CHOPPER_SIREN);
        }
    } else if (g_heli_state == HELI_DESCENDING) {
        /* Smooth fixed-point braking descent from 152 px down to 26 px hover altitude */
        s32 target_fp = PX_TO_FP(26);
        s32 rem_fp = g_alt_fp - target_fp;
        s32 step_fp = (rem_fp >> 3) + 160;
        if (g_alt_fp - step_fp <= target_fp) {
            g_alt_fp = target_fp;
            g_heli_state = HELI_HOVER_LADDER;
            g_heli_tick = 0u;
            traps_trigger_impact(0u, 6u);
            sound_play_sfx(SND_SFX_CHOPPER_SIREN);
        } else {
            g_alt_fp -= step_fp;
        }
    } else if (g_heli_state == HELI_HOVER_LADDER) {
        /* Gentle 2px hover oscillation while waiting for commando to grab the rope ladder */
        s16 bob = (s16)((g_sin32[(g_heli_tick >> 1) & 31u] * 3) >> 8);
        g_alt_fp = PX_TO_FP(26 + bob);
        if ((g_heli_tick & 63u) == 0u) sound_play_sfx(SND_SFX_CHOPPER_SIREN);

        if (dist_lz <= 34) {
            g_heli_state = HELI_CLIMB_AWAY;
            g_heli_tick = 0u;
            g_climb_vel_fp = 320;
            g_climb_x_fp = 0;
            player_grant_invuln(200u);
            traps_trigger_impact(2u, 12u);
            sound_play_sfx(SND_SFX_CHOPPER_SIREN);
        }
    } else if (g_heli_state == HELI_CLIMB_AWAY) {
        /* Commando clings to rope ladder (3rd Huey pose): pitched-up climb + nuclear blasts! */
        g_climb_vel_fp += 42;
        g_alt_fp += g_climb_vel_fp;
        g_climb_x_fp += (g_climb_vel_fp >> 1);

        if ((g_heli_tick & 7u) == 0u && g_heli_tick < 56u) {
            s16 ex = (s16)(g_lz_x - 80 + (s16)(rng_u8() & 159u));
            s16 ey = (s16)(g_lz_y - 60 + (s16)(rng_u8() & 119u));
            destructibles_spawn_explosion(ex, ey);
            traps_trigger_impact(0u, 8u);
            if ((g_heli_tick & 15u) == 0u) sound_play_sfx(SND_SFX_LOG_EXPLODE);
        }
        if (g_heli_tick >= 68u) {
            g_heli_state = HELI_EXTRACTED_DONE;
        }
    }
}

void heli_extract_render_ground(s16 cam_x, s16 cam_y) {
    static const u8 k_cyc3[4] = { 0u, 1u, 2u, 1u };
    s16 sx, sy, alt_px, climb_dx;

    if (g_heli_state == HELI_INACTIVE || g_heli_state == HELI_EXTRACTED_DONE) return;
    sx = (s16)(g_lz_x - cam_x);
    sy = (s16)(g_lz_y - cam_y);
    alt_px = FP_TO_PX(g_alt_fp);
    climb_dx = FP_TO_PX(g_climb_x_fp);

    if (g_heli_state >= HELI_DESCENDING) {
        u16 sh_id = (alt_px > 96) ? CROM_ID_HUEY_SHADOW_0 :
                    ((alt_px > 48) ? CROM_ID_HUEY_SHADOW_1 : CROM_ID_HUEY_SHADOW_2);
        s16 sh_ox = (alt_px > 96) ? -24 : ((alt_px > 48) ? -32 : -40);
        (void)video_draw_asset(sh_id, (s16)(sx + climb_dx + sh_ox), (s16)(sy - 12), 0u);
    }
    if (g_heli_state == HELI_HOVER_LADDER || (g_heli_state == HELI_DESCENDING && alt_px < 56)) {
        u8 df = k_cyc3[(g_heli_tick >> 2) & 3u];
        static const u16 dust_ids[3] = { CROM_ID_HUEY_DUST_0, CROM_ID_HUEY_DUST_1, CROM_ID_HUEY_DUST_2 };
        static const s16 dust_ox[3]  = { -32, -40, -48 };
        (void)video_draw_asset(dust_ids[df], (s16)(sx + dust_ox[df]), (s16)(sy - 16), 0u);
    }
}

void heli_extract_render(s16 cam_x, s16 cam_y) {
    static const u8 k_cyc3[4] = { 0u, 1u, 2u, 1u };
    s16 sx, sy, alt_px, climb_dx;
    u8 rot_f, smk_f;

    if (g_heli_state == HELI_INACTIVE || g_heli_state == HELI_EXTRACTED_DONE) return;
    sx = (s16)(g_lz_x - cam_x);
    sy = (s16)(g_lz_y - cam_y);
    alt_px = FP_TO_PX(g_alt_fp);
    climb_dx = FP_TO_PX(g_climb_x_fp);
    rot_f = (u8)((g_heli_tick >> 1) & 3u);
    smk_f = k_cyc3[(g_heli_tick >> 3) & 3u];

    if (g_heli_state != HELI_CLIMB_AWAY || g_heli_tick < 48u) {
        static const u16 smk_ids[3] = { CROM_ID_LZ_SMOKE_0, CROM_ID_LZ_SMOKE_1, CROM_ID_LZ_SMOKE_2 };
        (void)video_draw_asset(smk_ids[smk_f], (s16)(sx - 36), (s16)(sy - 14), 0u);
    }
    if (g_heli_state >= HELI_DESCENDING) {
        s16 hx = (s16)(sx + climb_dx - 48);
        s16 hy = (s16)(sy - alt_px - 36);
        u16 body_id = (g_heli_state == HELI_DESCENDING) ? CROM_ID_HUEY_FLY :
                      ((g_heli_state == HELI_HOVER_LADDER) ? CROM_ID_HUEY_HOVER : CROM_ID_HUEY_CLIMB);
        (void)video_draw_asset(body_id, hx, hy, 0u);
        (void)video_draw_asset((u16)(CROM_ID_HUEY_ROTOR_0 + rot_f), (s16)(hx + 6), (s16)(hy - 8), 0u);
    }
}

u8 heli_extract_get_state(void) { return g_heli_state; }

u8 heli_extract_is_player_boarded(void) {
    return (u8)(g_heli_state == HELI_CLIMB_AWAY || g_heli_state == HELI_EXTRACTED_DONE);
}

u8 heli_extract_is_whiteout_flash(void) {
    return (u8)(g_heli_state == HELI_CLIMB_AWAY && g_heli_tick >= 68u);
}

u8 heli_extract_get_lz(s16 *out_x, s16 *out_y) {
    if (g_heli_state == HELI_INACTIVE) return 0u;
    *out_x = g_lz_x;
    *out_y = g_lz_y;
    return 1u;
}
