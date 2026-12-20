/*
 * input.c — Arcade 8-Way Stick + 3 Tactical Buttons (A, B, C) + START Reader
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#include "input.h"

static arcade_input_t g_input;

void input_init(void) {
    g_input.held = 0u;
    g_input.pressed = 0u;
    g_input.released = 0u;
    g_input.raw_hw_p1 = 0u;
    g_input.sys_held = 0u;
    g_input.sys_pressed = 0u;
    g_input.dx = 0;
    g_input.dy = 0;
    g_input.rotate_stick90 = 0u;
    g_input.count_a = 0u;
    g_input.count_b = 0u;
    g_input.count_c = 0u;
    g_input.count_start = 0u;
}

static u8 remap_stick_90_ccw(u8 raw) {
    /*
     * Optional desktop helper when testing on an unrotated horizontal 320x224
     * emulator window: maps physical RIGHT (hx+) -> logical TATE UP (ly-),
     * physical LEFT (hx-) -> TATE DOWN (ly+), physical UP -> TATE LEFT,
     * physical DOWN -> TATE RIGHT.
     */
    u8 out = (u8)(raw & 0xF0u);
    if ((raw & CNT_RIGHT) != 0u) {
        out |= INPUT_UP;
    }
    if ((raw & CNT_LEFT) != 0u) {
        out |= INPUT_DOWN;
    }
    if ((raw & CNT_UP) != 0u) {
        out |= INPUT_LEFT;
    }
    if ((raw & CNT_DOWN) != 0u) {
        out |= INPUT_RIGHT;
    }
    return out;
}

void input_update(void) {
    /*
     * Combine BIOS polled state with direct active-low hardware registers
     * (REG_P1CNT / REG_STATUS_B) so controls respond identically on SNK Neo Geo
     * CD, CDZ, Front/Top Loader System ROMs and Universe BIOS CD.
     */
    u8 hw_p1 = (u8)(~(*REG_P1CNT));
    u8 hw_sys = (u8)((~(*REG_STATUS_B)) & 0x03u);
    u8 raw_p1 = (u8)(bios_p1current | hw_p1);
    u8 raw_sys = (u8)((bios_statcurnt & 0x03u) | hw_sys);
    u8 prev_held = g_input.held;
    u8 prev_sys = g_input.sys_held;
    u8 mapped;

    g_input.raw_hw_p1 = raw_p1;
    g_input.sys_held = raw_sys;
    g_input.sys_pressed = (u8)(raw_sys & (~prev_sys));

    /* Allow SELECT or unused D button to toggle stick 90-deg window orientation */
    if (((g_input.sys_pressed & SYS_BTN_SELECT) != 0u) ||
        (((raw_p1 & INPUT_BTN_D) != 0u) && ((prev_held & INPUT_BTN_D) == 0u))) {
        g_input.rotate_stick90 ^= 1u;
    }

    mapped = (g_input.rotate_stick90 != 0u) ? remap_stick_90_ccw(raw_p1) : raw_p1;
    /* Preserve raw bit 7 edge tracking on held for D-button debounce */
    mapped = (u8)((mapped & 0x7Fu) | (raw_p1 & INPUT_BTN_D));

    g_input.held = mapped;
    g_input.pressed = (u8)(mapped & (~prev_held));
    g_input.released = (u8)((~mapped) & prev_held);

    g_input.dx = 0;
    g_input.dy = 0;
    if ((mapped & INPUT_LEFT) != 0u) {
        g_input.dx = -1;
    } else if ((mapped & INPUT_RIGHT) != 0u) {
        g_input.dx = 1;
    }
    if ((mapped & INPUT_UP) != 0u) {
        g_input.dy = -1;
    } else if ((mapped & INPUT_DOWN) != 0u) {
        g_input.dy = 1;
    }

    if ((g_input.pressed & INPUT_BTN_A) != 0u) {
        g_input.count_a++;
    }
    if ((g_input.pressed & INPUT_BTN_B) != 0u) {
        g_input.count_b++;
    }
    if ((g_input.pressed & INPUT_BTN_C) != 0u) {
        g_input.count_c++;
    }
    if ((g_input.sys_pressed & SYS_BTN_START) != 0u) {
        g_input.count_start++;
    }
}

const arcade_input_t *input_get(void) {
    return &g_input;
}

const char *input_dir_name(const arcade_input_t *in) {
    if (in->dy < 0) {
        if (in->dx < 0) {
            return "UP-LEFT ";
        }
        if (in->dx > 0) {
            return "UP-RIGHT";
        }
        return "UP      ";
    }
    if (in->dy > 0) {
        if (in->dx < 0) {
            return "DN-LEFT ";
        }
        if (in->dx > 0) {
            return "DN-RIGHT";
        }
        return "DOWN    ";
    }
    if (in->dx < 0) {
        return "LEFT    ";
    }
    if (in->dx > 0) {
        return "RIGHT   ";
    }
    return "NEUTRAL ";
}
