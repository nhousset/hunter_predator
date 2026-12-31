/*
 * deck_ui.h — Écran ARSENAL TACTIQUE (STATE_DECK_DRAFT : 4 Cartes au Choix Libre par Médailles)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_DECK_UI_H
#define HUNTER_DECK_UI_H

#include "neogeo_hw.h"
#include "input.h"

void deck_ui_init(void);
u8   deck_ui_is_open(void);
void deck_ui_open(void);
u8   deck_ui_update_and_render(const arcade_input_t *in);

#endif /* HUNTER_DECK_UI_H */
