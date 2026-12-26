/*
 * title_intro.h — Intro Animée 4 Actes (Bellevue Studio / Le Bunker + Logo HUNTER PREDATOR)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_TITLE_INTRO_H
#define HUNTER_TITLE_INTRO_H

#include "neogeo_hw.h"
#include "input.h"

#define TITLE_ACT_NONE      0u
#define TITLE_ACT_START     1u
#define TITLE_ACT_ATTRACT   2u

void title_intro_reset(void);
u8   title_intro_update_and_render(const arcade_input_t *in, u8 is_splash_only);

#endif /* HUNTER_TITLE_INTRO_H */
