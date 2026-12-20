/*
 * input.h — Arcade 8-Way Stick + 3 Tactical Buttons (A, B, C) + START Reader
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#ifndef HUNTER_INPUT_H
#define HUNTER_INPUT_H

#include <ngdevkit/neogeo.h>

/* Logical TATE controller bitmask */
#define INPUT_UP        (1u << 0)
#define INPUT_DOWN      (1u << 1)
#define INPUT_LEFT      (1u << 2)
#define INPUT_RIGHT     (1u << 3)
#define INPUT_BTN_A     (1u << 4)   /* Hold: Silence Auto-Fire + Auto-Magnet */
#define INPUT_BTN_B     (1u << 5)   /* Mud Dash / Trap Trigger / Squad Switch in Mud */
#define INPUT_BTN_C     (1u << 6)   /* Thermal Pulse & Overdrive */
#define INPUT_BTN_D     (1u << 7)   /* Auxiliary debug toggle (unused in 3-btn gameplay) */

#define SYS_BTN_START   (1u << 0)
#define SYS_BTN_SELECT  (1u << 1)

typedef struct {
    u8  held;           /* Current frame logical TATE stick + A/B/C bitmask */
    u8  pressed;        /* Rising-edge (0 -> 1) bitmask this frame */
    u8  released;       /* Falling-edge (1 -> 0) bitmask this frame */
    u8  raw_hw_p1;      /* Raw hardware/BIOS P1 byte before optional 90-deg stick remap */
    u8  sys_held;       /* START / SELECT held bitmask */
    u8  sys_pressed;    /* START / SELECT rising-edge bitmask */
    s8  dx;             /* -1 (LEFT), 0, +1 (RIGHT) in logical TATE space */
    s8  dy;             /* -1 (UP),   0, +1 (DOWN)  in logical TATE space */
    u8  rotate_stick90; /* 0: Standard TATE cabinet stick, 1: 90-deg rotated window stick */
    u16 count_a;        /* Edge validation counter for Button A */
    u16 count_b;        /* Edge validation counter for Button B */
    u16 count_c;        /* Edge validation counter for Button C */
    u16 count_start;    /* Edge validation counter for START */
} arcade_input_t;

void input_init(void);
void input_update(void);
const arcade_input_t *input_get(void);
const char *input_dir_name(const arcade_input_t *in);

#endif /* HUNTER_INPUT_H */
