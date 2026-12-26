/*
 * input.h — Stick 8 Directions + Boutons A/B (Roulade Unifiée) + START (Carte Tactique)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_INPUT_H
#define HUNTER_INPUT_H

#include "neogeo_hw.h"

/* Contrôles Arcade Pur Survivor : Stick 8-Dir + A ou B = Roulade (Boutons C & D désactivés) */
#define INPUT_UP        (1u << 0)
#define INPUT_DOWN      (1u << 1)
#define INPUT_LEFT      (1u << 2)
#define INPUT_RIGHT     (1u << 3)
#define INPUT_BTN_A     (1u << 4)   /* Roulade d'esquive (identique au Bouton B) */
#define INPUT_BTN_B     (1u << 5)   /* Roulade d'esquive (identique au Bouton A) */
#define INPUT_BTN_C     (1u << 6)   /* Désactivé (zéro bouton bombe manuel)      */
#define INPUT_BTN_D     (1u << 7)   /* Désactivé                                 */
#define INPUT_BTN_ROLL  (INPUT_BTN_A | INPUT_BTN_B)

#define SYS_BTN_START   (1u << 0)
#define SYS_BTN_SELECT  (1u << 1)

typedef struct {
    u8  held;           /* Stick 8 directions + boutons A/B maintenus */
    u8  pressed;        /* Front montant (0 -> 1) sur cette frame */
    u8  released;       /* Front descendant (1 -> 0) sur cette frame */
    u8  sys_held;       /* START / SELECT maintenus */
    u8  sys_pressed;    /* START / SELECT front montant */
    s8  dx;             /* -1 (GAUCHE), 0, +1 (DROITE) */
    s8  dy;             /* -1 (HAUT),   0, +1 (BAS) */
} arcade_input_t;

void input_init(void);
void input_update(void);
const arcade_input_t *input_get(void);

#endif /* HUNTER_INPUT_H */
