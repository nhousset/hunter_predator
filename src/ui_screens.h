/*
 * ui_screens.h — Title Screen, Attract Mode, Difficulty, QG RPG Tree, Cutscenes & Ranking
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#ifndef HUNTER_UI_SCREENS_H
#define HUNTER_UI_SCREENS_H

#include <ngdevkit/types.h>
#include "input.h"

#define SCR_TITLE           0u
#define SCR_ATTRACT_RANK    1u
#define SCR_ATTRACT_DEMO    2u
#define SCR_DIFFICULTY      3u
#define SCR_QG_RPG          4u
#define SCR_CUT_BRIEFING    5u
#define SCR_GAMEPLAY        6u
#define SCR_CUT_TRUE_END    7u
#define SCR_LOOP_CLEAR      8u
#define SCR_CUT_GAMEOVER    9u
#define SCR_NAME_ENTRY      10u
#define SCR_RANKING         11u

/* Runtime loop transition requests returned to main.c */
#define UI_REQ_NONE         0u
#define UI_REQ_NEW_RUN      1u  /* Fresh deployment from Briefing / Attract Demo */
#define UI_REQ_NEXT_LOOP    2u  /* Endless Loop +1 continuation keeping score & squad */

void ui_screens_init(void);
u8   ui_screens_get_state(void);

/* Update & render non-gameplay screens (Title, Attract Rank, Diff, QG, Cutscenes, Ranking) */
u8   ui_screens_update_and_render(const arcade_input_t *in);

/* Generate synthetic AI stick/button input during SCR_ATTRACT_DEMO; returns 1 if interrupted */
u8   ui_screens_tick_attract_demo(const arcade_input_t *real_in, arcade_input_t *out_ai_in);
void ui_screens_draw_attract_overlay(void);

/* In-run 3-choice Rogue-lite Drop Card modal overlay (returns 1 while gameplay is paused) */
u8   ui_screens_handle_draft_modal(const arcade_input_t *in);

/* Triggered by main.c when Chopper extracts or Squad/Timer fails */
void ui_screens_on_loop_victory(void);
void ui_screens_on_game_over(void);

#endif /* HUNTER_UI_SCREENS_H */
