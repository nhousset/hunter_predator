/*
 * cdda_audio.c — Pilotage CD-DA 7 Pistes via BIOSF_CDDACMD ($C0056A) & Reprise Gameplay
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "cdda_audio.h"
#include "cdda_tracks.h"

/* BIOSF_CDDACMD ($C0056A) high-byte opcodes: 0x00 = Play+Loop, 0x02 = Pause/Stop */
#define CDDA_CMD_PLAY_LOOP  0x0000u
#define CDDA_CMD_PAUSE      0x0200u

static u8 g_cur_role;
static u8 g_saved_gameplay_role;
static u8 g_overlay_active;
static u8 g_cur_track;
static u8 g_pending_track;
static u8 g_pending_stop;

static u8 track_to_bcd(u8 trk) {
    u8 tens = 0u;
    while (trk >= 10u) {
        trk = (u8)(trk - 10u);
        tens++;
    }
    return (u8)((tens << 4) | trk);
}

static u8 role_to_track(u8 role) {
    if (role == BGM_MENU)     return CDDA_TRK_MENU;
    if (role == BGM_JUNGLE)   return CDDA_TRK_JUNGLE;
    if (role == BGM_HUNT)     return CDDA_TRK_HUNT;
    if (role == BGM_BOSS)     return CDDA_TRK_BOSS;
    if (role == BGM_VICTORY)  return CDDA_TRK_VICTORY;
    if (role == BGM_PAUSE)    return CDDA_TRK_PAUSE;
    if (role == BGM_ROULETTE) return CDDA_TRK_ROULETTE;
    return 0u;
}

static void issue_role_internal(u8 role) {
    u8 trk;
    if (role == g_cur_role) return;
    g_cur_role = role;
    if (role == BGM_STOP) {
        if (g_cur_track != 0u) {
            g_cur_track = 0u;
            g_pending_track = 0u;
            g_pending_stop = 1u;
        }
        return;
    }
    trk = role_to_track(role);
    if (trk >= 2u && trk != g_cur_track) {
        g_cur_track = trk;
        g_pending_stop = 0u;
        g_pending_track = trk;
    }
}

void cdda_audio_init(void) {
    g_cur_role = 0xFFu;
    g_saved_gameplay_role = BGM_JUNGLE;
    g_overlay_active = 0u;
    g_cur_track = 0u;
    g_pending_track = 0u;
    g_pending_stop = 0u;
}

void cdda_audio_play_role(u8 bgm_role) {
    if (bgm_role == BGM_JUNGLE || bgm_role == BGM_HUNT || bgm_role == BGM_BOSS) {
        g_saved_gameplay_role = bgm_role;
        if (g_overlay_active != 0u) return;
    } else if (bgm_role != BGM_PAUSE && bgm_role != BGM_ROULETTE) {
        g_overlay_active = 0u;
    }
    issue_role_internal(bgm_role);
}

void cdda_audio_push_overlay(u8 overlay_role) {
    if (g_overlay_active == 0u) {
        if (g_cur_role == BGM_JUNGLE || g_cur_role == BGM_HUNT || g_cur_role == BGM_BOSS) {
            g_saved_gameplay_role = g_cur_role;
        }
        g_overlay_active = 1u;
    }
    issue_role_internal(overlay_role);
}

void cdda_audio_pop_overlay(void) {
    if (g_overlay_active != 0u) {
        g_overlay_active = 0u;
        issue_role_internal(g_saved_gameplay_role);
    }
}

void cdda_audio_update_frame(void) {
    if (g_pending_stop != 0u) {
        g_pending_stop = 0u;
        neocd_bios_cddacmd((u32)CDDA_CMD_PAUSE);
    } else if (g_pending_track >= 2u) {
        u8 bcd = track_to_bcd(g_pending_track);
        g_pending_track = 0u;
        neocd_bios_cddacmd((u32)(CDDA_CMD_PLAY_LOOP | (u16)bcd));
    }
}

u8 cdda_audio_get_active_role(void) { return g_cur_role; }
u8 cdda_audio_get_saved_role(void)  { return g_saved_gameplay_role; }
