/*
 * spawner.h — Vagues d'Escouades Groupées (32..44 Actifs, Pelotons 5..9 toutes les 25..35f)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_SPAWNER_H
#define HUNTER_SPAWNER_H

#include "neogeo_hw.h"
#include "player.h"

void spawner_init(s16 start_px, s16 start_py);
void spawner_tick(const player_t *pl, u8 active_count);

#endif /* HUNTER_SPAWNER_H */
