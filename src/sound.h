/*
 * sound.h — Pilotage Musique CD-DA (BIOSF_CDDACMD $C0056A) & Bruitages Z80 / YM2610 ADPCM-A
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#ifndef HUNTER_SOUND_H
#define HUNTER_SOUND_H

#include "neogeo_hw.h"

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

/* Rôles musicaux CD-DA adaptés dynamiquement aux pistes de music_raw/ (cdda_tracks.h) */
#define BGM_STOP                0u
#define BGM_MENU                1u  /* 02_menu.*   : Titre, Comment Jouer, QG, Victoire */
#define BGM_JUNGLE              2u  /* 03_jungle.* : Assaut du Camp & Contact (10:00..05:00) */
#define BGM_NIGHT               3u  /* 04_night.*  : Traque Nocturne (05:00..01:00) */
#define BGM_BOSS                4u  /* 05_boss.*   : Duel du Cratère & Sprint Hélico */

void sound_init(void);
void sound_update_frame(void);
void sound_play_bgm(u8 bgm_role);
void sound_play_sfx(u8 sfx_cmd);

#endif /* HUNTER_SOUND_H */
