/*
 * ui_pause_upg.h — Pause START (AMELIORATIONS RECOLTEES + 07_pause), Roulette & Capsules Dorées
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_UI_PAUSE_UPG_H
#define HUNTER_UI_PAUSE_UPG_H

#include "neogeo_hw.h"
#include "input.h"

void ui_pause_init(void);
u8   ui_pause_is_open(void);
void ui_pause_open(void);
u8   ui_pause_update_and_render(const arcade_input_t *in);

void ui_close_hunt_modal_to_gameplay(void);
void ui_render_hunt_modal(void);

#endif /* HUNTER_UI_PAUSE_UPG_H */
