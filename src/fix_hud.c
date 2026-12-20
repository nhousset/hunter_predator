/*
 * fix_hud.c — Upright TATE (28x40 tiles) FIX Layer Shadow Buffer & v1.0.0 Arcade HUD
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#include "fix_hud.h"
#include "squad.h"
#include "enemies.h"
#include "director.h"
#include "map_poi.h"
#include "traps.h"
#include "rpg_save.h"

#define FIX_ENTRY(pal, tile) ((u16)((((u16)(pal) & 0x0Fu) << 12) | ((u16)(tile) & 0x0FFFu)))

static u16 g_fix_shadow[TATE_FIX_ROWS][TATE_FIX_COLS];
static u8  g_row_dirty[TATE_FIX_ROWS];
static u8  g_full_clear_pending;
static u8  g_hud_blink;
static u8  g_boss_row_drawn;

static const u16 g_pow10_u16[5] = { 10000u, 1000u, 100u, 10u, 1u };
static const u32 g_pow10_u32[7] = { 1000000u, 100000u, 10000u, 1000u, 100u, 10u, 1u };
static const char g_hex_chars[16] = {
    '0', '1', '2', '3', '4', '5', '6', '7',
    '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'
};

void fix_hud_clear(void) {
    u8 r, c;
    u16 blank = FIX_ENTRY(0u, HUD_GLYPH_EMPTY);
    for (r = 0u; r < TATE_FIX_ROWS; r++) {
        for (c = 0u; c < TATE_FIX_COLS; c++) g_fix_shadow[r][c] = blank;
        g_row_dirty[r] = 1u;
    }
}

void fix_hud_init(void) {
    g_full_clear_pending = 1u;
    g_hud_blink = 0u;
    g_boss_row_drawn = 0u;
    fix_hud_clear();
}

void fix_hud_put_tile(u8 tx, u8 ty, u8 pal, u8 tile) {
    u16 val;
    if (tx >= TATE_FIX_COLS || ty >= TATE_FIX_ROWS) return;
    val = FIX_ENTRY(pal, tile);
    if (g_fix_shadow[ty][tx] != val) {
        g_fix_shadow[ty][tx] = val;
        g_row_dirty[ty] = 1u;
    }
}

void fix_hud_puts(u8 tx, u8 ty, u8 pal, const char *str) {
    if (ty >= TATE_FIX_ROWS || str == (const char *)0) return;
    while (*str != '\0' && tx < TATE_FIX_COLS) {
        u8 ch = (u8)(*str++);
        fix_hud_put_tile(tx++, ty, pal, (ch == (u8)' ') ? HUD_GLYPH_EMPTY : ch);
    }
}

void fix_hud_puts_centered(u8 ty, u8 pal, const char *str) {
    u8 len = 0u;
    const char *p = str;
    if (str == (const char *)0 || ty >= TATE_FIX_ROWS) return;
    while (*p != '\0' && len < TATE_FIX_COLS) { len++; p++; }
    fix_hud_puts((u8)((TATE_FIX_COLS - len) >> 1), ty, pal, str);
}

void fix_hud_put_u16(u8 tx, u8 ty, u8 pal, u16 value, u8 digits) {
    u8 i, start_idx;
    if (digits == 0u || digits > 5u) digits = 5u;
    start_idx = (u8)(5u - digits);
    for (i = start_idx; i < 5u; i++) {
        u16 step = g_pow10_u16[i];
        u8 d = (u8)'0';
        while (value >= step) { value = (u16)(value - step); d++; }
        fix_hud_put_tile(tx++, ty, pal, d);
    }
}

void fix_hud_put_u32_6(u8 tx, u8 ty, u8 pal, u32 value) {
    u8 i;
    if (value > 999999u) value = 999999u;
    for (i = 1u; i < 7u; i++) {
        u32 step = g_pow10_u32[i];
        u8 d = (u8)'0';
        while (value >= step) { value -= step; d++; }
        fix_hud_put_tile(tx++, ty, pal, d);
    }
}

void fix_hud_put_u32_7(u8 tx, u8 ty, u8 pal, u32 value) {
    u8 i;
    if (value > 9999999u) value = 9999999u;
    for (i = 0u; i < 7u; i++) {
        u32 step = g_pow10_u32[i];
        u8 d = (u8)'0';
        while (value >= step) { value -= step; d++; }
        fix_hud_put_tile(tx++, ty, pal, d);
    }
}

void fix_hud_put_hex8(u8 tx, u8 ty, u8 pal, u8 value) {
    fix_hud_put_tile(tx, ty, pal, (u8)g_hex_chars[(value >> 4) & 0x0Fu]);
    fix_hud_put_tile((u8)(tx + 1u), ty, pal, (u8)g_hex_chars[value & 0x0Fu]);
}

void fix_hud_draw_box(u8 tx, u8 ty, u8 w, u8 h, u8 pal) {
    u8 x, y;
    if (w < 2u || h < 2u) return;
    fix_hud_put_tile(tx, ty, pal, HUD_GLYPH_BOX_TL);
    fix_hud_put_tile((u8)(tx + w - 1u), ty, pal, HUD_GLYPH_BOX_TR);
    fix_hud_put_tile(tx, (u8)(ty + h - 1u), pal, HUD_GLYPH_BOX_BL);
    fix_hud_put_tile((u8)(tx + w - 1u), (u8)(ty + h - 1u), pal, HUD_GLYPH_BOX_BR);
    for (x = (u8)(tx + 1u); x < (u8)(tx + w - 1u); x++) {
        fix_hud_put_tile(x, ty, pal, HUD_GLYPH_BOX_H);
        fix_hud_put_tile(x, (u8)(ty + h - 1u), pal, HUD_GLYPH_BOX_H);
    }
    for (y = (u8)(ty + 1u); y < (u8)(ty + h - 1u); y++) {
        fix_hud_put_tile(tx, y, pal, HUD_GLYPH_BOX_V);
        fix_hud_put_tile((u8)(tx + w - 1u), y, pal, HUD_GLYPH_BOX_V);
    }
}

void fix_hud_draw_bar(u8 tx, u8 ty, u8 width_tiles, u8 pal, u8 pct_0_100) {
    u16 quarters;
    u8 i;
    if (pct_0_100 > 100u) pct_0_100 = 100u;
    quarters = (u16)(((u32)pct_0_100 * (u32)(width_tiles << 2) * 205u) >> 11);
    for (i = 0u; i < width_tiles; i++) {
        u8 tile;
        if (quarters >= 4u) { tile = HUD_GLYPH_BAR_100; quarters = (u16)(quarters - 4u); }
        else                { tile = (u8)(HUD_GLYPH_BAR_0 + (u8)quarters); quarters = 0u; }
        fix_hud_put_tile((u8)(tx + i), ty, pal, tile);
    }
}

static void put_mud_tenths(u8 tx, u8 ty, u8 pal, u16 mud_frames) {
    u16 tenths = (u16)(((u32)mud_frames * 683u) >> 12);
    u8 d10 = (u8)'0', d1 = (u8)'0';
    if (tenths > 199u) tenths = 199u;
    while (tenths >= 100u) { tenths = (u16)(tenths - 100u); d10++; }
    while (tenths >= 10u)  { tenths = (u16)(tenths - 10u);  d1++; }
    fix_hud_put_tile(tx, ty, pal, d10);
    fix_hud_put_tile((u8)(tx + 1u), ty, pal, d1);
    fix_hud_put_tile((u8)(tx + 2u), ty, pal, (u8)'.');
    fix_hud_put_tile((u8)(tx + 3u), ty, pal, (u8)((u8)'0' + (u8)tenths));
    fix_hud_put_tile((u8)(tx + 4u), ty, pal, (u8)'S');
}

static void clear_poi_arrow_borders(void) {
    u8 c, r;
    for (c = 0u; c < TATE_FIX_COLS; c++) {
        fix_hud_put_tile(c, 5u, 0u, HUD_GLYPH_EMPTY);
        fix_hud_put_tile(c, 35u, 0u, HUD_GLYPH_EMPTY);
    }
    for (r = 6u; r < 35u; r++) {
        fix_hud_put_tile(0u, r, 0u, HUD_GLYPH_EMPTY);
        fix_hud_put_tile(27u, r, 0u, HUD_GLYPH_EMPTY);
    }
}

void fix_hud_init_gameplay(void) {
    g_boss_row_drawn = 0u;
    fix_hud_clear();
    fix_hud_put_tile(15u, 1u, HUD_PAL_WHITE, (u8)':');
    fix_hud_puts(19u, 1u, HUD_PAL_STEEL, "S");
    fix_hud_puts(1u, 2u, HUD_PAL_STEEL, "HP:  /  HT:");
    fix_hud_puts(21u, 2u, HUD_PAL_STEEL, "X  L");
    fix_hud_puts(1u, 3u, HUD_PAL_STEEL, "OVR:");
    fix_hud_put_tile(21u, 3u, HUD_PAL_GOLD, HUD_GLYPH_DOGTAG);
    fix_hud_puts(1u, 4u, HUD_PAL_STEEL, "STS:");
    fix_hud_puts(1u, 37u, HUD_PAL_STEEL, "BG:   ENT:    SCN:  /96   F");
}

static void render_status_row(const player_t *pl, const squad_state_t *sq,
                              const director_state_t *dir, u8 locking, u8 urgent) {
    static const char *const k_banners[13] = {
        "AUTO-FIRE HUNTING    ", "MUD TAG-TEAM RELAY!  ", "PERFECT DODGE SLOWMO!",
        "COUNTER-KILL +1000!  ", "THERMAL OVERDRIVE!   ", "HOSTAGE SAVED +5000! ",
        "SUPPLY BUFF + HEAL!  ", "GREEN BLOOD: ELITE!  ", "TRAP-KILL +2500 PTS! ",
        "GET TO THE CHOPPER!! ", "BOSS: ELDER PREDATOR!", "ELDER UNMASKED! LOG! ",
        "RADIO DROP INBOUND!  "
    };

    if (dir->phase == DIR_PHASE_CHOPPER) {
        fix_hud_puts(5u, 4u, ((g_hud_blink & 4u) != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD,
                     "GET TO THE CHOPPER!!  ");
    } else if (locking != 0u) {
        u8 lpal = ((g_hud_blink & (urgent != 0u ? 2u : 4u)) != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD;
        fix_hud_put_tile(5u, 4u, HUD_PAL_RED, HUD_GLYPH_TRILASER);
        fix_hud_puts(7u, 4u, lpal, (urgent != 0u) ? "LOCK! DODGE [B]!   " : "PREDATOR LASER LOCK");
    } else if (sq->banner_timer > 0u && sq->banner_kind <= 12u) {
        u8 bpal = (sq->banner_kind == 3u || sq->banner_kind >= 9u) ? HUD_PAL_RED : HUD_PAL_GOLD;
        fix_hud_puts(5u, 4u, bpal, k_banners[sq->banner_kind]);
    } else if (pl->is_muddy == 0u && traps_is_prompt_nearby(pl->px, pl->py) != 0u) {
        fix_hud_puts(5u, 4u, ((g_hud_blink & 4u) != 0u) ? HUD_PAL_GOLD : HUD_PAL_GREEN,
                     "[B] TRIGGER TRAP NOW! ");
    } else if (pl->is_muddy != 0u) {
        fix_hud_puts(5u, 4u, HUD_PAL_GREEN, "MUD [B:TAG] ");
        put_mud_tenths(17u, 4u, HUD_PAL_GREEN, pl->mud_timer);
        fix_hud_puts(22u, 4u, HUD_PAL_GREEN, "    ");
    } else if (pl->dash_timer > 0u) {
        fix_hud_puts(5u, 4u, HUD_PAL_GOLD, "MUD DASH INVINCIBLE! ");
    } else if (pl->silent_magnet_mode != 0u) {
        fix_hud_puts(5u, 4u, HUD_PAL_GOLD, "SILENT + MAGNET PULL ");
    } else {
        fix_hud_puts(5u, 4u, HUD_PAL_WHITE,
                     (map_poi_get_weapon_buff_timer() > 0u) ? "RAPID OVERDRIVE BUFF!" : "AUTO-FIRE HUNTING    ");
    }
}

void fix_hud_update_gameplay(const player_t *pl, const tate_video_stats_t *st, u8 fps) {
    const squad_state_t *sq = squad_get();
    const hero_def_t *def = squad_active_def();
    const director_state_t *dir = director_get();
    const run_meta_t *rm = rpg_get_run();
    u8 i, urgent = 0u;
    u8 locking = enemies_is_laser_locking(&urgent);
    u8 heat_pal = (pl->heat >= 70u) ? HUD_PAL_RED : ((pl->is_muddy != 0u) ? HUD_PAL_GREEN : HUD_PAL_GOLD);
    u8 cur_hp = sq->hp[sq->active_idx];
    u8 tpal = (dir->phase == DIR_PHASE_CHOPPER)
              ? (((g_hud_blink & 4u) != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD)
              : ((dir->rem_min == 0u) ? HUD_PAL_RED : HUD_PAL_WHITE);

    g_hud_blink++;

    /* Row 1: Hero (1..6), Squad DBLIA (7..11), MM:SS Timer (13..17), 7-digit Score (20..26) */
    fix_hud_puts(1u, 1u, HUD_PAL_GREEN, def->name);
    for (i = 0u; i < HERO_COUNT; i++) {
        u8 pal = (sq->hp[i] == 0u) ? HUD_PAL_RED : ((i == sq->active_idx) ? HUD_PAL_GREEN : HUD_PAL_WHITE);
        fix_hud_put_tile((u8)(7u + i), 1u, pal, (sq->hp[i] == 0u) ? (u8)'-' : (u8)g_hero_defs[i].initial);
    }
    fix_hud_put_u16(13u, 1u, tpal, dir->rem_min, 2u);
    fix_hud_put_tile(15u, 1u, tpal, (u8)':');
    fix_hud_put_u16(16u, 1u, tpal, dir->rem_sec, 2u);
    fix_hud_put_u32_7(20u, 1u, HUD_PAL_GOLD, pl->score);

    /* Row 2: Active Hero HP, Heat Bar + %, Combo X1..X8 + Loop L1..L99 */
    fix_hud_put_u16(4u, 2u, (cur_hp <= 3u) ? HUD_PAL_RED : HUD_PAL_GREEN, cur_hp, 2u);
    fix_hud_put_u16(7u, 2u, HUD_PAL_WHITE, def->max_hp, 2u);
    fix_hud_draw_bar(12u, 2u, 5u, heat_pal, pl->heat);
    fix_hud_put_u16(17u, 2u, heat_pal, pl->heat, 3u);
    fix_hud_put_tile(22u, 2u, (sq->combo > 1u) ? HUD_PAL_GOLD : HUD_PAL_WHITE, (u8)((u8)'0' + sq->combo));
    fix_hud_put_u16(25u, 2u, HUD_PAL_GREEN, rm->current_loop, 2u);

    /* Row 3: Overdrive Gauge + Dog Tags */
    if (sq->overdrive >= OVERDRIVE_MAX) {
        fix_hud_puts(5u, 3u, ((g_hud_blink & 8u) != 0u) ? HUD_PAL_GREEN : HUD_PAL_GOLD, "READY PRESS C! ");
    } else {
        fix_hud_draw_bar(5u, 3u, 10u, HUD_PAL_GOLD, sq->overdrive);
        fix_hud_put_u16(16u, 3u, HUD_PAL_GOLD, sq->overdrive, 3u);
        fix_hud_put_tile(19u, 3u, HUD_PAL_GOLD, (u8)'%');
    }
    fix_hud_put_u16(22u, 3u, HUD_PAL_WHITE, pl->dog_tags, 4u);

    render_status_row(pl, sq, dir, locking, urgent);

    clear_poi_arrow_borders();
    if (sq->alive_count > 0u && dir->phase < DIR_PHASE_VICTORY) {
        map_poi_draw_hud_arrows(pl->cam_x, pl->cam_y, g_hud_blink);
    }

    /* Row 6: Dedicated Elder Predator Boss HP Bar */
    if (dir->boss_active != 0u) {
        g_boss_row_drawn = 1u;
        fix_hud_puts(2u, 6u, HUD_PAL_RED,
                     (dir->boss_unmasked != 0u) ? "ELDER RAGE:" : "BOSS ELDER:");
        fix_hud_draw_bar(13u, 6u, 13u, (dir->boss_unmasked != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD,
                         dir->boss_hp_pct);
    } else if (g_boss_row_drawn != 0u) {
        g_boss_row_drawn = 0u;
        fix_hud_puts(2u, 6u, HUD_PAL_WHITE, "                        ");
    }

    /* Row 37: Exact LSPC2 Sprite Budget (BG:21 <= 22, ENT:24..380, SCN/96, FPS) */
    fix_hud_put_u16(4u, 37u, HUD_PAL_GREEN, st->bg_sprites, 2u);
    fix_hud_put_u16(11u, 37u, HUD_PAL_WHITE, st->entity_sprites, 3u);
    fix_hud_put_u16(19u, 37u, (st->peak_scanline_sprites < 80u) ? HUD_PAL_GREEN : HUD_PAL_RED,
                    st->peak_scanline_sprites, 2u);
    fix_hud_put_u16(25u, 37u, HUD_PAL_GREEN, fps, 2u);
}

void fix_hud_flush_vblank(void) {
    u8 ty, tx;
    if (g_full_clear_pending != 0u) {
        u16 i, blank = FIX_ENTRY(0u, HUD_GLYPH_EMPTY);
        *REG_VRAMADDR = ADDR_FIXMAP;
        *REG_VRAMMOD = 1u;
        for (i = 0u; i < 1280u; i++) *REG_VRAMRW = blank;
        g_full_clear_pending = 0u;
    }

    *REG_VRAMMOD = 1u;
    for (ty = 0u; ty < TATE_FIX_ROWS; ty++) {
        if (g_row_dirty[ty] != 0u) {
            *REG_VRAMADDR = TATE_FIX_VRAM_ADDR(0u, ty);
            for (tx = 0u; tx < TATE_FIX_COLS; tx++) *REG_VRAMRW = g_fix_shadow[ty][tx];
            g_row_dirty[ty] = 0u;
        }
    }
}
