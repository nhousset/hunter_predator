/*
 * cutscene.h — Cut-Scene In-Engine de Sortie du Tunnel vers le Village (STATE_CUTSCENE_VILLAGE, ~4.5s)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_CUTSCENE_H
#define HUNTER_CUTSCENE_H

#include "neogeo_hw.h"
#include "input.h"

#define STATE_CUTSCENE_VILLAGE  1u

void cutscene_village_start(void);
u8   cutscene_village_is_active(void);
u8   cutscene_village_update_and_render(const arcade_input_t *in);

#endif /* HUNTER_CUTSCENE_H */
