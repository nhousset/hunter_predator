/*
 * input.h — Native 4:3 Horizontal Arcade 8-Way Stick + 3 Tactical Buttons (A, B, C) + START
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#ifndef HUNTER_INPUT_H
#define HUNTER_INPUT_H

#include "neogeo_hw.h"

/* Native horizontal Neo Geo controller bitmask (Button D inactive per GDD) */
#define INPUT_UP        (1u << 0)
#define INPUT_DOWN      (1u << 1)
#define INPUT_LEFT      (1u << 2)
#define INPUT_RIGHT     (1u << 3)
#define INPUT_BTN_A     (1u << 4)   /* Maintenu : Silence Tir Auto + Aimant Butin */
#define INPUT_BTN_B     (1u << 5)   /* Roulade / Piège / Relais d'Escouade dans la boue */
#define INPUT_BTN_C     (1u << 6)   /* Surcharge & Impulsion Thermique / Embuscade +25% */
#define INPUT_BTN_D     (1u << 7)   /* Non utilisé / Inactif */

#define SYS_BTN_START   (1u << 0)
#define SYS_BTN_SELECT  (1u << 1)

typedef struct {
    u8  held;           /* Stick 8 directions + boutons A/B/C maintenus */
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
