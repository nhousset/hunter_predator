/*
 * cdda_audio.c — Routage Musical 100 % Natif Z80 / YM2610 (Zéro Piste CD-DA, Reprise 0 ms)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "cdda_audio.h"
#include "sound.h"

static u8 g_cur_role;
static u8 g_saved_gameplay_role;
static u8 g_overlay_active;

static void issue_ym2610_role(u8 role, u8 resume_saved_step) {
    if (role == g_cur_role) return;
    g_cur_role = role;
    if (role == BGM_STOP || role > BGM_ROULETTE) {
        sound_enqueue_z80(SND_Z80_SILENCE_FM);
        return;
    }
    if (resume_saved_step != 0u) {
        sound_enqueue_z80((u8)(SND_Z80_BGM_RESUME_BASE + role));
    } else {
        sound_enqueue_z80((u8)(SND_Z80_BGM_PLAY_BASE + role));
    }
}

void cdda_audio_init(void) {
    g_cur_role = 0xFFu;
    g_saved_gameplay_role = BGM_JUNGLE;
    g_overlay_active = 0u;
}

void cdda_audio_play_role(u8 bgm_role) {
    if (bgm_role == BGM_JUNGLE || bgm_role == BGM_HUNT || bgm_role == BGM_BOSS) {
        g_saved_gameplay_role = bgm_role;
        if (g_overlay_active != 0u) return;
    } else if (bgm_role != BGM_PAUSE && bgm_role != BGM_ROULETTE) {
        g_overlay_active = 0u;
    }
    issue_ym2610_role(bgm_role, 0u);
}

void cdda_audio_push_overlay(u8 overlay_role) {
    if (g_overlay_active == 0u) {
        if (g_cur_role == BGM_JUNGLE || g_cur_role == BGM_HUNT || g_cur_role == BGM_BOSS) {
            g_saved_gameplay_role = g_cur_role;
        }
        g_overlay_active = 1u;
    }
    issue_ym2610_role(overlay_role, 0u);
}

void cdda_audio_pop_overlay(void) {
    if (g_overlay_active != 0u) {
        g_overlay_active = 0u;
        issue_ym2610_role(g_saved_gameplay_role, 1u);
    }
}

void cdda_audio_update_frame(void) {
    /* Zéro accès lecteur CD-ROM en jeu : 100 % synthétisé en temps réel par le Z80 / YM2610 */
}

u8 cdda_audio_get_active_role(void) { return g_cur_role; }
u8 cdda_audio_get_saved_role(void)  { return g_saved_gameplay_role; }
