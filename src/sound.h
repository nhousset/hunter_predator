/*
 * sound.h — Pilotage Audio Natif Z80 / YM2610 (7 Thèmes FM/SSG/ADPCM-A + 8 Bruitages SFX)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_SOUND_H
#define HUNTER_SOUND_H

#include "neogeo_hw.h"
#include "cdda_audio.h"

/* Commandes Z80 YM2610 : 0x10=stop, 0x11..0x17=BGM 1..7, 0x19..0x1F=reprise BGM, 0x20..0x27=SFX */
#define SND_Z80_SILENCE_FM      0x10u
#define SND_Z80_BGM_PLAY_BASE   0x10u
#define SND_Z80_BGM_RESUME_BASE 0x18u

#define SND_SFX_SHOT_M16        0x20u
#define SND_SFX_SHOT_HEAVY      0x21u
#define SND_SFX_PREDATOR_CLICK  0x22u
#define SND_SFX_LASER_LOCK      0x23u
#define SND_SFX_MUD_SWITCH      0x24u
#define SND_SFX_LOG_EXPLODE     0x25u
#define SND_SFX_CHOPPER_SIREN   0x26u
#define SND_SFX_UI_BLIP         0x27u

void sound_init(void);
void sound_enqueue_z80(u8 cmd);
void sound_update_frame(void);
void sound_play_bgm(u8 bgm_role);
void sound_push_overlay_bgm(u8 overlay_role);
void sound_pop_overlay_bgm(void);
void sound_play_sfx(u8 sfx_cmd);

#endif /* HUNTER_SOUND_H */
