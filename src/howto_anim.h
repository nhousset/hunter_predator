/*
 * howto_anim.h — Écran « COMMENT JOUER » 100 % Animé en Temps Réel 60 FPS façon Metal Slug
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_HOWTO_ANIM_H
#define HUNTER_HOWTO_ANIM_H

#include "neogeo_hw.h"
#include "input.h"

#define HOWTO_ACT_NONE          0u
#define HOWTO_ACT_CONFIRM       1u
#define HOWTO_ACT_ATTRACT_DONE  2u

void howto_anim_reset(u8 is_attract);
u8   howto_anim_update_and_render(const arcade_input_t *in);

#endif /* HUNTER_HOWTO_ANIM_H */
