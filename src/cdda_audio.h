/*
 * cdda_audio.h — Gestionnaire Musical YM2610 7 Thèmes & Pile de Reprise Pause/Roulette
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_CDDA_AUDIO_H
#define HUNTER_CDDA_AUDIO_H

#include "neogeo_hw.h"

#define BGM_STOP                0u
#define BGM_MENU                1u  /* YM2610 Thème 1 : 02_menu      */
#define BGM_JUNGLE              2u  /* YM2610 Thème 2 : 03_jungle    */
#define BGM_HUNT                3u  /* YM2610 Thème 3 : 04_night     */
#define BGM_NIGHT               BGM_HUNT
#define BGM_BOSS                4u  /* YM2610 Thème 4 : 05_boss      */
#define BGM_VICTORY             5u  /* YM2610 Thème 5 : 06_victory   */
#define BGM_PAUSE               6u  /* YM2610 Thème 6 : 07_pause     */
#define BGM_ROULETTE            7u  /* YM2610 Thème 7 : 08_roulette  */

void cdda_audio_init(void);
void cdda_audio_play_role(u8 bgm_role);
void cdda_audio_push_overlay(u8 overlay_role);
void cdda_audio_pop_overlay(void);
void cdda_audio_update_frame(void);
u8   cdda_audio_get_active_role(void);
u8   cdda_audio_get_saved_role(void);

#endif /* HUNTER_CDDA_AUDIO_H */
