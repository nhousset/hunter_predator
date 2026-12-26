/*
 * sound.c — File de Commandes Z80 / YM2610 (Musiques FM/SSG/Batterie + SFX ADPCM-A)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "sound.h"

#define SND_QUEUE_SIZE 16u

static u8 g_snd_queue[SND_QUEUE_SIZE];
static u8 g_q_wr;
static u8 g_q_rd;
static u8 g_shot_rate_cd;
static u8 g_lock_rate_cd;
static u8 g_siren_rate_cd;

void sound_enqueue_z80(u8 cmd) {
    u8 next = (u8)((g_q_wr + 1u) & (SND_QUEUE_SIZE - 1u));
    if (next == g_q_rd) return;
    g_snd_queue[g_q_wr] = cmd;
    g_q_wr = next;
}

void sound_init(void) {
    g_q_wr = 0u;
    g_q_rd = 0u;
    g_shot_rate_cd = 0u;
    g_lock_rate_cd = 0u;
    g_siren_rate_cd = 0u;
    cdda_audio_init();
    sound_enqueue_z80(SND_Z80_SILENCE_FM);
}

void sound_play_bgm(u8 bgm_role) {
    cdda_audio_play_role(bgm_role);
}

void sound_push_overlay_bgm(u8 overlay_role) {
    cdda_audio_push_overlay(overlay_role);
}

void sound_pop_overlay_bgm(void) {
    cdda_audio_pop_overlay();
}

void sound_play_sfx(u8 sfx_cmd) {
    if (sfx_cmd == SND_SFX_SHOT_M16 || sfx_cmd == SND_SFX_SHOT_HEAVY) {
        if (g_shot_rate_cd > 0u) return;
        g_shot_rate_cd = 4u;
    } else if (sfx_cmd == SND_SFX_LASER_LOCK) {
        if (g_lock_rate_cd > 0u) return;
        g_lock_rate_cd = 16u;
    } else if (sfx_cmd == SND_SFX_CHOPPER_SIREN) {
        if (g_siren_rate_cd > 0u) return;
        g_siren_rate_cd = 32u;
    }
    sound_enqueue_z80(sfx_cmd);
}

void sound_update_frame(void) {
    if (g_shot_rate_cd > 0u)  g_shot_rate_cd--;
    if (g_lock_rate_cd > 0u)  g_lock_rate_cd--;
    if (g_siren_rate_cd > 0u) g_siren_rate_cd--;

    if (g_q_rd != g_q_wr) {
        u8 cmd = g_snd_queue[g_q_rd];
        g_q_rd = (u8)((g_q_rd + 1u) & (SND_QUEUE_SIZE - 1u));
        *REG_SOUND = cmd;
    }
    cdda_audio_update_frame();
}
