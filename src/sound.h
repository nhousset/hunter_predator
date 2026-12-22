/*
 * sound.h — Pilotage Audio Hybride CD-DA 7 Pistes + Bruitages Z80 / YM2610 ADPCM-A
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#ifndef HUNTER_SOUND_H
#define HUNTER_SOUND_H

#include "neogeo_hw.h"
#include "cdda_audio.h"

/* Commandes Z80 YM2610 (0x10 = silence FM/SSG, 0x20..0x27 = 6 canaux ADPCM-A SFX) */
#define SND_Z80_SILENCE_FM      0x10u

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
void sound_play_bgm(u8 bgm_role);
void sound_push_overlay_bgm(u8 overlay_role);
void sound_pop_overlay_bgm(void);
void sound_play_sfx(u8 sfx_cmd);

#endif /* HUNTER_SOUND_H */
