/*
 * sound.h — Non-Blocking 68000 -> Z80 / YM2610 Audio Command Interface
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#ifndef HUNTER_SOUND_H
#define HUNTER_SOUND_H

#include <ngdevkit/types.h>

/* Z80 FM + SSG BGM Sequencer commands (0x10..0x14) */
#define SND_BGM_STOP            0x10u
#define SND_BGM_TITLE           0x11u
#define SND_BGM_JUNGLE          0x12u
#define SND_BGM_BOSS_CHOPPER    0x13u
#define SND_BGM_VICTORY         0x14u

/* Z80 YM2610 6-Channel ADPCM-A SFX commands (0x20..0x27) */
#define SND_SFX_SHOT_M16        0x20u
#define SND_SFX_SHOT_HEAVY      0x21u
#define SND_SFX_PREDATOR_CLICK  0x22u
#define SND_SFX_LASER_LOCK      0x23u
#define SND_SFX_MUD_SWITCH      0x24u
#define SND_SFX_LOG_EXPLODE     0x25u
#define SND_SFX_CHOPPER_SIREN   0x26u
#define SND_SFX_UI_BLIP         0x27u

void sound_init(void);
void sound_update_frame(void);
void sound_play_bgm(u8 bgm_cmd);
void sound_play_sfx(u8 sfx_cmd);

#endif /* HUNTER_SOUND_H */
