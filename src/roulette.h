/*
 * roulette.h — Quota Strict Têtes Predator (Max 2 en Diff 0..2, 0 en Extrême) & Roulette Trophée Xéno
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_ROULETTE_H
#define HUNTER_ROULETTE_H

#include "neogeo_hw.h"
#include "input.h"

#define MAX_PREDATOR_HEADS_STD  2u      /* FACILE / NORMAL / DIFFICILE : max 2 par niveau */
#define MAX_PREDATOR_HEADS_EXT  0u      /* EXTREME / EXTREME+ : 0 Tête de Predator !      */
#define MAX_PRED_HEAD_DROPS     2u
#define PRED_HEAD_TTL_FRAMES    720u    /* 12.0 secondes au sol @ 60 Hz                   */

#define ROUL_PRIZE_UPG_LV       0u      /* +1 Niveau gratuit sur une carte */
#define ROUL_PRIZE_SURPRISE     1u      /* Carte surprise (slot libre)     */
#define ROUL_PRIZE_XENO_SURGE   2u      /* Surcharge Xéno 8s (x2 + boucl.) */
#define ROUL_PRIZE_C4_RAIN      3u      /* Pluie de 3 C4 Auto (2.0s)       */
#define ROUL_PRIZE_HEAL_50      4u      /* Soin Xéno +50 PV                */
#define ROUL_PRIZE_COUNT        5u

void roulette_init(void);
void roulette_reset_drops(void);

u8   roulette_get_max_heads(void);
u8   roulette_count_heads_on_ground(void);
u8   roulette_can_drop_predator_head(void);

/* Appelé UNIQUEMENT à la mort d'un Predator (bloqué à 2 max en Diff 0..2, et 0 en Extrême) */
void roulette_spawn_predator_head(s16 wx, s16 wy, u8 is_boss);
void roulette_update_drops(s16 pl_x, s16 pl_y);
void roulette_render_drops(s16 cam_x, s16 cam_y);
u8   roulette_find_nearest_head(s16 px, s16 py, s16 *out_wx, s16 *out_wy);

u8   roulette_is_open(void);
void roulette_open_modal(void);
u8   roulette_update_and_render(const arcade_input_t *in);

#endif /* HUNTER_ROULETTE_H */
