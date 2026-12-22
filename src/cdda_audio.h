/*
 * cdda_audio.h — Pilotage CD-DA 7 Pistes (02_menu..08_roulette) & Pile de Reprise Pause/Roulette
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_CDDA_AUDIO_H
#define HUNTER_CDDA_AUDIO_H

#include "neogeo_hw.h"

#define BGM_STOP                0u
#define BGM_MENU                1u  /* TRACK 02 : 02_menu      */
#define BGM_JUNGLE              2u  /* TRACK 03 : 03_jungle    */
#define BGM_HUNT                3u  /* TRACK 04 : 04_night     */
#define BGM_NIGHT               BGM_HUNT
#define BGM_BOSS                4u  /* TRACK 05 : 05_boss      */
#define BGM_VICTORY             5u  /* TRACK 06 : 06_victory   */
#define BGM_PAUSE               6u  /* TRACK 07 : 07_pause     */
#define BGM_ROULETTE            7u  /* TRACK 08 : 08_roulette  */

void cdda_audio_init(void);
void cdda_audio_play_role(u8 bgm_role);
void cdda_audio_push_overlay(u8 overlay_role);
void cdda_audio_pop_overlay(void);
void cdda_audio_update_frame(void);
u8   cdda_audio_get_active_role(void);
u8   cdda_audio_get_saved_role(void);

#endif /* HUNTER_CDDA_AUDIO_H */
