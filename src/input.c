/*
 * input.c — Lecture Matérielle Stick 8 Directions + Boutons A/B (Roulade) + START
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "input.h"

static arcade_input_t g_input;

void input_init(void) {
    g_input.held = 0u;
    g_input.pressed = 0u;
    g_input.released = 0u;
    g_input.sys_held = 0u;
    g_input.sys_pressed = 0u;
    g_input.dx = 0;
    g_input.dy = 0;
}

void input_update(void) {
    u8 hw_p1 = (u8)(~(*REG_P1CNT));
    u8 hw_sys = (u8)((~(*REG_STATUS_B)) & 0x03u);
    /* Masque strictement les boutons C (bit 6) et D (bit 7) : seuls Stick + A/B sont actifs */
    u8 raw_p1 = (u8)((bios_p1current | hw_p1) & 0x3Fu);
    u8 raw_sys = (u8)((bios_statcurnt & 0x03u) | hw_sys);
    u8 prev_held = g_input.held;
    u8 prev_sys = g_input.sys_held;

    g_input.sys_held = raw_sys;
    g_input.sys_pressed = (u8)(raw_sys & (~prev_sys));

    g_input.held = raw_p1;
    g_input.pressed = (u8)(raw_p1 & (~prev_held));
    g_input.released = (u8)((~raw_p1) & prev_held);

    g_input.dx = 0;
    g_input.dy = 0;
    if ((raw_p1 & INPUT_LEFT) != 0u)       g_input.dx = -1;
    else if ((raw_p1 & INPUT_RIGHT) != 0u) g_input.dx = 1;

    if ((raw_p1 & INPUT_UP) != 0u)         g_input.dy = -1;
    else if ((raw_p1 & INPUT_DOWN) != 0u)  g_input.dy = 1;
}

const arcade_input_t *input_get(void) {
    return &g_input;
}
