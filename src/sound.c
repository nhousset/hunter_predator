/*
 * sound.c — Non-Blocking 68000 -> Z80 / YM2610 Command Queue (REG_SOUND 0x320000)
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 *
 * Dispatches at most 1 command per frame (with per-channel rate limiting on
 * rapid auto-fire) so the 4 MHz Z80 NMI latch is never overrun or blocked.
 */

#include <ngdevkit/neogeo.h>
#include "sound.h"

#define SND_QUEUE_SIZE  8u

static u8 g_snd_queue[SND_QUEUE_SIZE];
static u8 g_q_wr;
static u8 g_q_rd;
static u8 g_cur_bgm;
static u8 g_shot_rate_cd;
static u8 g_lock_rate_cd;
static u8 g_siren_rate_cd;

static void enqueue_z80(u8 cmd) {
    u8 next = (u8)((g_q_wr + 1u) & (SND_QUEUE_SIZE - 1u));
    if (next == g_q_rd) return;
    g_snd_queue[g_q_wr] = cmd;
    g_q_wr = next;
}

void sound_init(void) {
    g_q_wr = 0u;
    g_q_rd = 0u;
    g_cur_bgm = 0u;
    g_shot_rate_cd = 0u;
    g_lock_rate_cd = 0u;
    g_siren_rate_cd = 0u;
}

void sound_play_bgm(u8 bgm_cmd) {
    if (bgm_cmd == g_cur_bgm) return;
    g_cur_bgm = bgm_cmd;
    enqueue_z80(bgm_cmd);
}

void sound_play_sfx(u8 sfx_cmd) {
    if (sfx_cmd == SND_SFX_SHOT_M16 || sfx_cmd == SND_SFX_SHOT_HEAVY) {
        if (g_shot_rate_cd > 0u) return;
        g_shot_rate_cd = 5u;
    } else if (sfx_cmd == SND_SFX_LASER_LOCK) {
        if (g_lock_rate_cd > 0u) return;
        g_lock_rate_cd = 16u;
    } else if (sfx_cmd == SND_SFX_CHOPPER_SIREN) {
        if (g_siren_rate_cd > 0u) return;
        g_siren_rate_cd = 32u;
    }
    enqueue_z80(sfx_cmd);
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
}
