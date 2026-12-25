/*
 * heli_extract.h — Extraction Finale Animée du Huey 96x64 (Fumigène, Ombre, Rotors, Échelle & Flash)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_HELI_EXTRACT_H
#define HUNTER_HELI_EXTRACT_H

#include "neogeo_hw.h"

#define HELI_INACTIVE       0u
#define HELI_SMOKE_LZ       1u  /* Fumigène vert LZ actif                          */
#define HELI_DESCENDING     2u  /* Ombre grandissante + descente freinée du Huey   */
#define HELI_HOVER_LADDER   3u  /* Stationnaire + rotors 4f + poussière + échelle  */
#define HELI_CLIMB_AWAY     4u  /* Commando accroché (Pose 3) + décollage + flash  */
#define HELI_EXTRACTED_DONE 5u  /* Extraction accomplie -> Victoire / Boucle +1    */

void heli_extract_init(void);
void heli_extract_start(s16 lz_x, s16 lz_y);
void heli_extract_update(s16 pl_x, s16 pl_y);
void heli_extract_render_ground(s16 cam_x, s16 cam_y);
void heli_extract_render(s16 cam_x, s16 cam_y);

u8   heli_extract_get_state(void);
u8   heli_extract_is_player_boarded(void);
u8   heli_extract_is_whiteout_flash(void);
u8   heli_extract_get_lz(s16 *out_x, s16 *out_y);

#endif /* HUNTER_HELI_EXTRACT_H */
