/*
 * ui_screens.h — Écran-Titre, STATE_HOW_TO_PLAY (Metal Slug), QG RPG, Cinématiques & Scores
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_UI_SCREENS_H
#define HUNTER_UI_SCREENS_H

#include "neogeo_hw.h"
#include "input.h"

#define SCR_TITLE           0u
#define STATE_HOW_TO_PLAY   1u
#define SCR_HOW_TO_PLAY     STATE_HOW_TO_PLAY
#define SCR_ATTRACT_RANK    2u
#define SCR_ATTRACT_DEMO    3u
#define SCR_DIFFICULTY      4u
#define SCR_SELECT_COMMANDO SCR_DIFFICULTY
#define SCR_QG_RPG          5u
#define SCR_CUT_BRIEFING    6u
#define SCR_MISSION_GOAL    SCR_CUT_BRIEFING
#define SCR_GAMEPLAY        7u
#define SCR_CUT_TRUE_END    8u
#define SCR_LOOP_CLEAR      9u
#define SCR_CUT_GAMEOVER    10u
#define SCR_NAME_ENTRY      11u
#define SCR_RANKING          12u
#define SCR_CONTROLS         13u
#define SCR_ATTRACT_HOSTAGES 14u
#define SCR_CARRYOVER_SELECT 15u
#define STATE_CARRYOVER_SELECT SCR_CARRYOVER_SELECT

#define UI_REQ_NONE         0u
#define UI_REQ_NEW_RUN      1u
#define UI_REQ_NEXT_LOOP    2u

void ui_screens_init(void);
u8   ui_screens_get_state(void);
u8   ui_screens_update_and_render(const arcade_input_t *in);
u8   ui_screens_tick_attract_demo(const arcade_input_t *real_in, arcade_input_t *out_ai_in);
void ui_screens_draw_attract_overlay(void);
u8   ui_screens_handle_draft_modal(const arcade_input_t *in);
void ui_screens_on_loop_victory(void);
void ui_screens_on_game_over(void);

#endif /* HUNTER_UI_SCREENS_H */
