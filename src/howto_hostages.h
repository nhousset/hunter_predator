/*
 * howto_hostages.h — Second Écran Tutoriel Animé « OBJECTIF : SAUVER LES OTAGES » (60 FPS)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_HOWTO_HOSTAGES_H
#define HUNTER_HOWTO_HOSTAGES_H

#include "neogeo_hw.h"
#include "input.h"

#define HTH_ACT_NONE          0u
#define HTH_ACT_CONFIRM       1u
#define HTH_ACT_ATTRACT_DONE  2u

void howto_hostages_reset(u8 is_attract);
u8   howto_hostages_update_and_render(const arcade_input_t *in);

#endif /* HUNTER_HOWTO_HOSTAGES_H */
