/*
 * sound.c — Pilotage Musique CD-DA en Boucle (BIOSF_CDDACMD $C0056A) + Bruitages Z80 ADPCM-A
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#include "sound.h"
#include "cdda_tracks.h"

#define SND_QUEUE_SIZE      8u
/* BIOSF_CDDACMD ($C0056A) high-byte opcodes: 0x00 = Play+Loop, 0x02 = Pause/Stop */
#define CDDA_CMD_PLAY_LOOP  0x0000u
#define CDDA_CMD_PAUSE      0x0200u

static u8 g_snd_queue[SND_QUEUE_SIZE];
static u8 g_q_wr;
static u8 g_q_rd;
static u8 g_cur_bgm_role;
static u8 g_cur_cdda_track;
static u8 g_pending_cdda_track;
static u8 g_pending_cdda_stop;
static u8 g_shot_rate_cd;
static u8 g_lock_rate_cd;
static u8 g_siren_rate_cd;

static void enqueue_z80(u8 cmd) {
    u8 next = (u8)((g_q_wr + 1u) & (SND_QUEUE_SIZE - 1u));
    if (next == g_q_rd) return;
    g_snd_queue[g_q_wr] = cmd;
    g_q_wr = next;
}

/* Division-free binary (2..99) -> 8-bit BCD conversion for BIOSF_CDDACMD */
static u8 track_to_bcd(u8 trk) {
    u8 tens = 0u;
    while (trk >= 10u) {
        trk = (u8)(trk - 10u);
        tens++;
    }
    return (u8)((tens << 4) | trk);
}

static u8 resolve_cdda_track(u8 bgm_role) {
    if (bgm_role == BGM_MENU)   return CDDA_TRK_MENU;
    if (bgm_role == BGM_JUNGLE) return CDDA_TRK_JUNGLE;
    if (bgm_role == BGM_NIGHT)  return CDDA_TRK_NIGHT;
    if (bgm_role == BGM_BOSS)   return CDDA_TRK_BOSS;
    return 0u;
}

void sound_init(void) {
    g_q_wr = 0u;
    g_q_rd = 0u;
    g_cur_bgm_role = 0xFFu;
    g_cur_cdda_track = 0u;
    g_pending_cdda_track = 0u;
    g_pending_cdda_stop = 0u;
    g_shot_rate_cd = 0u;
    g_lock_rate_cd = 0u;
    g_siren_rate_cd = 0u;
    /* Keep Z80 FM/SSG muted so YM2610 exclusively mixes crisp ADPCM-A SFX over CD-DA */
    enqueue_z80(SND_Z80_SILENCE_FM);
}

void sound_play_bgm(u8 bgm_role) {
    u8 trk;
    if (bgm_role == g_cur_bgm_role) return;
    g_cur_bgm_role = bgm_role;
    if (bgm_role == BGM_STOP) {
        if (g_cur_cdda_track != 0u) {
            g_cur_cdda_track = 0u;
            g_pending_cdda_track = 0u;
            g_pending_cdda_stop = 1u;
        }
        return;
    }
    trk = resolve_cdda_track(bgm_role);
    if (trk >= 2u && trk != g_cur_cdda_track) {
        g_cur_cdda_track = trk;
        g_pending_cdda_stop = 0u;
        g_pending_cdda_track = trk;
    }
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

    if (g_pending_cdda_stop != 0u) {
        g_pending_cdda_stop = 0u;
        neocd_bios_cddacmd((u32)CDDA_CMD_PAUSE);
    } else if (g_pending_cdda_track >= 2u) {
        u8 bcd = track_to_bcd(g_pending_cdda_track);
        g_pending_cdda_track = 0u;
        neocd_bios_cddacmd((u32)(CDDA_CMD_PLAY_LOOP | (u16)bcd));
    }
}
