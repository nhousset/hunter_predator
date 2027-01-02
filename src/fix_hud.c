/*
 * fix_hud.c — HUD Moderne Épuré + Cadre Opaque 304x152 @ 60 FPS (Timer 8x16, Score+FPS, Plaques, Otages, Radar)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "fix_hud.h"
#include "biomes.h"
#include "math_rng.h"
#include "deck.h"
#include "squad.h"
#include "director.h"
#include "proc_map.h"
#include "hostages.h"
#include "heli_extract.h"
#include "crom_assets.h"

#define FIX_ENTRY(pal, tile) ((u16)((((u16)(pal) & 0x0Fu) << 12) | ((u16)(tile) & 0x0FFFu)))
#define FIX_DIRTY_MAX        128u

static u16 g_fix_shadow[FIX_ROWS][FIX_COLS], g_dirty_addr[FIX_DIRTY_MAX], g_dirty_val[FIX_DIRTY_MAX], g_dirty_count;
static u8  g_full_sync_pending, g_full_clear_pending, g_hud_blink, g_boss_row_drawn, g_show_perf;

/* Cache différentiel des valeurs HUD : ZÉRO écriture FIX si la valeur est inchangée ! */
static u8  g_c_hero, g_c_hp, g_c_max_hp, g_c_resc, g_c_req, g_c_min, g_c_sec, g_c_tpal;
static u8  g_c_gauge, g_c_fps, g_c_perf, g_obj_kind;
static u16 g_c_alert_sig, g_c_spr, g_c_boss_sig;
static u32 g_c_score;
static s16 g_obj_wx, g_obj_wy;

static const u16 g_pow10_u16[5] = { 10000u, 1000u, 100u, 10u, 1u };
static const u32 g_pow10_u32[7] = { 1000000u, 100000u, 10000u, 1000u, 100u, 10u, 1u };
static const u16 g_rcp100_hp[32] = {
    0u, 25600u, 12800u, 8534u, 6400u, 5120u, 4267u, 3658u,
    3200u, 2845u, 2560u, 2328u, 2134u, 1970u, 1829u, 1707u,
    1600u, 1506u, 1423u, 1348u, 1280u, 1219u, 1164u, 1113u,
    1067u, 1024u, 985u, 949u, 915u, 883u, 854u, 826u
};

static u8 decode_utf8_glyph(const char **io_str) {
    const u8 *s = (const u8 *)(*io_str); u8 c0 = s[0];
    if (c0 == 0xC3u && s[1] != 0u) {
        u8 c1 = s[1]; *io_str += 2;
        if (c1 == 0x80u || c1 == 0xA0u) return HUD_GLYPH_A_GRAVE;
        if (c1 == 0x82u || c1 == 0xA2u) return HUD_GLYPH_A_CIRC;
        if (c1 == 0x87u || c1 == 0xA7u) return HUD_GLYPH_C_CEDIL;
        if (c1 == 0x88u || c1 == 0xA8u) return HUD_GLYPH_E_GRAVE;
        if (c1 == 0x89u || c1 == 0xA9u) return HUD_GLYPH_E_ACUTE;
        if (c1 == 0x8Au || c1 == 0xAAu) return HUD_GLYPH_E_CIRC;
        if (c1 == 0x8Eu || c1 == 0xAEu) return HUD_GLYPH_I_CIRC;
        if (c1 == 0x94u || c1 == 0xB4u) return HUD_GLYPH_O_CIRC;
        return (c1 == 0x9Bu || c1 == 0xBBu) ? HUD_GLYPH_U_CIRC : (u8)'E';
    }
    (*io_str)++; return (c0 == (u8)' ') ? HUD_GLYPH_EMPTY : c0;
}

void fix_hud_clear(void) {
    u8 r, c; u16 blank = FIX_ENTRY(0u, HUD_GLYPH_EMPTY);
    for (r = 0u; r < FIX_ROWS; r++) for (c = 0u; c < FIX_COLS; c++) g_fix_shadow[r][c] = blank;
    g_dirty_count = 0u; g_full_sync_pending = 1u;
}
void fix_hud_force_full_clear(void) {
    u8 r, c;
    for (r = 0u; r < FIX_ROWS; r++) for (c = 0u; c < FIX_COLS; c++) g_fix_shadow[r][c] = 0xFFFFu;
    g_dirty_count = 0u; g_full_sync_pending = 0u; g_full_clear_pending = 1u;
}
void fix_hud_purge_vblank(void) {
    u16 i, blank = FIX_ENTRY(0u, HUD_GLYPH_EMPTY); u8 r, c;
    *REG_VRAMADDR = ADDR_FIXMAP; *REG_VRAMMOD = 1u;
    for (i = 0u; i < 1280u; i++) *REG_VRAMRW = blank;
    for (r = 0u; r < FIX_ROWS; r++) for (c = 0u; c < FIX_COLS; c++) g_fix_shadow[r][c] = 0xFFFFu;
    g_dirty_count = 0u; g_full_clear_pending = 0u; g_full_sync_pending = 0u;
}
void fix_hud_init(void) { g_hud_blink = 0u; g_boss_row_drawn = 0u; g_show_perf = 0u; fix_hud_force_full_clear(); }
void fix_hud_toggle_perf(void) { g_show_perf ^= 1u; }

void fix_hud_put_tile16(u8 tx, u8 ty, u8 pal, u16 tile) {
    u16 val;
    if (tx >= FIX_COLS || ty >= FIX_ROWS) return;
    val = FIX_ENTRY(pal, tile);
    if (g_fix_shadow[ty][tx] != val) {
        g_fix_shadow[ty][tx] = val;
        if (g_full_sync_pending == 0u) {
            if (g_dirty_count < FIX_DIRTY_MAX) { g_dirty_addr[g_dirty_count] = FIX_VRAM_ADDR(tx, ty); g_dirty_val[g_dirty_count++] = val; }
            else g_full_sync_pending = 1u;
        }
    }
}
void fix_hud_put_tile(u8 tx, u8 ty, u8 pal, u8 tile) { fix_hud_put_tile16(tx, ty, pal, (u16)tile); }

void fix_hud_puts(u8 tx, u8 ty, u8 pal, const char *str) {
    if (ty >= FIX_ROWS || str == (const char *)0) return;
    while (*str != '\0' && tx < FIX_COLS) fix_hud_put_tile(tx++, ty, pal, decode_utf8_glyph(&str));
}
static void hud_puts_olive(u8 tx, u8 ty, u8 pal, const char *str) {
    if (ty >= FIX_ROWS || str == (const char *)0) return;
    while (*str != '\0' && tx < FIX_COLS) {
        u8 gl = decode_utf8_glyph(&str);
        if (gl == HUD_GLYPH_EMPTY) fix_hud_put_tile(tx++, ty, HUD_PAL_WHITE, HUD_BEZEL_FILL);
        else fix_hud_put_tile16(tx++, ty, pal, (u16)(HUD_OLIVE_FONT_BANK | (u16)gl));
    }
}
void fix_hud_puts_centered(u8 ty, u8 pal, const char *str) {
    u8 len = 0u; const char *p = str;
    if (str == (const char *)0 || ty >= FIX_ROWS) return;
    while (*p != '\0' && len < FIX_COLS) { (void)decode_utf8_glyph(&p); len++; }
    fix_hud_puts((u8)((FIX_COLS - len) >> 1), ty, pal, str);
}
static void put_u16_bank(u8 tx, u8 ty, u8 pal, u16 value, u8 digits, u16 bank) {
    u8 i, start_idx = (digits == 0u || digits > 5u) ? 0u : (u8)(5u - digits);
    for (i = start_idx; i < 5u; i++) {
        u16 step = g_pow10_u16[i]; u8 d = (u8)'0';
        while (value >= step) { value = (u16)(value - step); d++; }
        fix_hud_put_tile16(tx++, ty, pal, (u16)(bank | (u16)d));
    }
}
void fix_hud_put_u16(u8 tx, u8 ty, u8 pal, u16 value, u8 digits) { put_u16_bank(tx, ty, pal, value, digits, 0u); }
static void hud_put_u16_olive(u8 tx, u8 ty, u8 pal, u16 value, u8 digits) { put_u16_bank(tx, ty, pal, value, digits, HUD_OLIVE_FONT_BANK); }

static void put_u32_7_bank(u8 tx, u8 ty, u8 pal, u32 value, u16 bank) {
    u8 i; if (value > 9999999u) value = 9999999u;
    for (i = 0u; i < 7u; i++) {
        u32 step = g_pow10_u32[i]; u8 d = (u8)'0';
        while (value >= step) { value -= step; d++; }
        fix_hud_put_tile16(tx++, ty, pal, (u16)(bank | (u16)d));
    }
}
void fix_hud_put_u32_7(u8 tx, u8 ty, u8 pal, u32 value) { put_u32_7_bank(tx, ty, pal, value, 0u); }
static void hud_put_u32_7_olive(u8 tx, u8 ty, u8 pal, u32 value) { put_u32_7_bank(tx, ty, pal, value, HUD_OLIVE_FONT_BANK); }

static void hud_put_big_glyph(u8 tx, u8 ty, u8 pal, u8 idx_0_11) {
    if (idx_0_11 > 11u) idx_0_11 = 0u;
    fix_hud_put_tile(tx, ty, pal, (u8)(HUD_BIG_TOP_BASE + idx_0_11));
    fix_hud_put_tile(tx, (u8)(ty + 1u), pal, (u8)(HUD_BIG_BOT_BASE + idx_0_11));
}
void fix_hud_fill_rect(u8 tx, u8 ty, u8 w, u8 h, u8 pal, u8 tile) {
    u8 x, y;
    for (y = ty; y < (u8)(ty + h) && y < FIX_ROWS; y++)
        for (x = tx; x < (u8)(tx + w) && x < FIX_COLS; x++) fix_hud_put_tile(x, y, pal, tile);
}
void fix_hud_draw_box(u8 tx, u8 ty, u8 w, u8 h, u8 pal) {
    u8 x, y; if (w < 2u || h < 2u) return;
    fix_hud_put_tile(tx, ty, pal, HUD_GLYPH_BOX_TL); fix_hud_put_tile((u8)(tx + w - 1u), ty, pal, HUD_GLYPH_BOX_TR);
    fix_hud_put_tile(tx, (u8)(ty + h - 1u), pal, HUD_GLYPH_BOX_BL); fix_hud_put_tile((u8)(tx + w - 1u), (u8)(ty + h - 1u), pal, HUD_GLYPH_BOX_BR);
    for (x = (u8)(tx + 1u); x < (u8)(tx + w - 1u); x++) { fix_hud_put_tile(x, ty, pal, HUD_GLYPH_BOX_H); fix_hud_put_tile(x, (u8)(ty + h - 1u), pal, HUD_GLYPH_BOX_H); }
    for (y = (u8)(ty + 1u); y < (u8)(ty + h - 1u); y++) { fix_hud_put_tile(tx, y, pal, HUD_GLYPH_BOX_V); fix_hud_put_tile((u8)(tx + w - 1u), y, pal, HUD_GLYPH_BOX_V); }
}

static void draw_bar_base(u8 tx, u8 ty, u8 width_tiles, u8 pal, u8 pct_0_100, u8 base_top, u8 base_bot) {
    u16 quarters; u8 i;
    if (pct_0_100 > 100u) pct_0_100 = 100u;
    quarters = (u16)((mulu16((u16)(pct_0_100 * (width_tiles << 2)), 205u)) >> 11);
    for (i = 0u; i < width_tiles; i++) {
        u8 q = (quarters >= 4u) ? 4u : (u8)quarters;
        quarters = (quarters >= 4u) ? (u16)(quarters - 4u) : 0u;
        fix_hud_put_tile((u8)(tx + i), ty, pal, (u8)(base_top + q));
        if (base_bot != 0u) fix_hud_put_tile((u8)(tx + i), (u8)(ty + 1u), pal, (u8)(base_bot + q));
    }
}
void fix_hud_draw_bar(u8 tx, u8 ty, u8 width_tiles, u8 pal, u8 pct_0_100) { draw_bar_base(tx, ty, width_tiles, pal, pct_0_100, HUD_GLYPH_BAR_0, 0u); }
static void hud_draw_obar(u8 tx, u8 ty, u8 w, u8 pal, u8 pct) { draw_bar_base(tx, ty, w, pal, pct, HUD_OBAR_0, 0u); }
static void hud_draw_chunky_bar(u8 tx, u8 ty, u8 w, u8 pal, u8 pct) { draw_bar_base(tx, ty, w, pal, pct, HUD_CBAR_TOP_0, HUD_CBAR_BOT_0); }

void fix_hud_init_gameplay(void) {
    static const u8 k_bot_holes[12] = { 2u, 3u, 5u, 6u, 8u, 9u, 11u, 12u, 14u, 15u, 24u, 25u };
    u8 x, y, i;
    video_set_hud_viewport(1u); g_boss_row_drawn = 0u;
    g_c_hero = 0xFFu; g_c_hp = 0xFFu; g_c_max_hp = 0xFFu; g_c_resc = 0xFFu; g_c_req = 0xFFu;
    g_c_min = 0xFFu; g_c_sec = 0xFFu; g_c_tpal = 0xFFu; g_c_gauge = 0xFFu; g_c_fps = 0xFFu; g_c_perf = 0xFFu;
    g_c_alert_sig = 0xFFFFu; g_c_spr = 0xFFFFu; g_c_boss_sig = 0xFFFFu; g_c_score = 0xFFFFFFFFu;
    g_obj_kind = 0u; g_obj_wx = 0; g_obj_wy = 0;
    fix_hud_clear();

    fix_hud_put_tile(0u, 0u, HUD_PAL_WHITE, HUD_BEZEL_TOP_TL); fix_hud_put_tile(39u, 0u, HUD_PAL_WHITE, HUD_BEZEL_TOP_TR);
    fix_hud_put_tile(0u, 4u, HUD_PAL_WHITE, HUD_BEZEL_JOINT_TL); fix_hud_put_tile(39u, 4u, HUD_PAL_WHITE, HUD_BEZEL_JOINT_TR);
    for (x = 1u; x <= 4u; x++)  { fix_hud_put_tile(x, 0u, HUD_PAL_WHITE, HUD_BEZEL_PORT_TOP); fix_hud_put_tile(x, 4u, HUD_PAL_WHITE, HUD_BEZEL_PORT_BOT); }
    for (x = 5u; x <= 38u; x++) { fix_hud_put_tile(x, 0u, HUD_PAL_WHITE, HUD_BEZEL_TOP_H); fix_hud_put_tile(x, 4u, HUD_PAL_WHITE, HUD_BEZEL_TOP_BOT); }
    for (y = 1u; y <= 3u; y++) {
        fix_hud_put_tile(0u, y, HUD_PAL_WHITE, HUD_BEZEL_SIDE_L); fix_hud_put_tile(39u, y, HUD_PAL_WHITE, HUD_BEZEL_SIDE_R);
        for (x = 5u; x <= 38u; x++) fix_hud_put_tile(x, y, HUD_PAL_WHITE, HUD_BEZEL_FILL);
    }
    for (y = 5u; y <= 23u; y++) { fix_hud_put_tile(0u, y, HUD_PAL_WHITE, HUD_BEZEL_SIDE_L); fix_hud_put_tile(39u, y, HUD_PAL_WHITE, HUD_BEZEL_SIDE_R); }

    fix_hud_put_tile(0u, 24u, HUD_PAL_WHITE, HUD_BEZEL_JOINT_BL); fix_hud_put_tile(39u, 24u, HUD_PAL_WHITE, HUD_BEZEL_SIDE_R);
    fix_hud_put_tile(0u, 27u, HUD_PAL_WHITE, HUD_BEZEL_BOT_BL);   fix_hud_put_tile(39u, 27u, HUD_PAL_WHITE, HUD_BEZEL_BOT_BR);
    for (x = 1u; x <= 30u; x++) { fix_hud_put_tile(x, 24u, HUD_PAL_WHITE, HUD_BEZEL_BOT_TOP); fix_hud_put_tile(x, 27u, HUD_PAL_WHITE, HUD_BEZEL_BOT_H); }
    for (y = 25u; y <= 26u; y++) {
        fix_hud_put_tile(0u, y, HUD_PAL_WHITE, HUD_BEZEL_SIDE_L); fix_hud_put_tile(39u, y, HUD_PAL_WHITE, HUD_BEZEL_SIDE_R);
        for (x = 1u; x <= 30u; x++) fix_hud_put_tile(x, y, HUD_PAL_WHITE, HUD_BEZEL_FILL);
        for (i = 0u; i < 12u; i++)  fix_hud_put_tile(k_bot_holes[i], y, HUD_PAL_WHITE, HUD_GLYPH_EMPTY);
    }
    hud_puts_olive(5u, 2u, HUD_PAL_GOLD, "PV"); hud_puts_olive(18u, 3u, HUD_PAL_GOLD, "TIME"); hud_puts_olive(25u, 1u, HUD_PAL_GOLD, "SCORE:");
    hud_put_big_glyph(19u, 1u, HUD_PAL_GOLD, 10u); hud_put_big_glyph(27u, 25u, HUD_PAL_GOLD, 11u);
}

static void render_center_alert_cached(const player_t *pl, const squad_state_t *sq, const director_state_t *dir) {
    static const char *const k_banners[13] = {
        "FRANCHIR LE CANYON !", "RELAIS D'ESCOUADE ! ", "ROULADE COMMANDO !  ",
        "TIR PERFORANT !!    ", "BOMBE C4 AMORCÉE !  ", "SANCTUAIRE PREDATOR!",
        "CAPSULE SOIN +30 PV!", "PISTE PRÉDATEUR !!  ", "PIÈGE MORTEL +2500 !",
        "REJOINS L'HÉLICO !! ", "ELDER PRÉDATEUR !!  ", "ELDER ENRAGÉ: SLAM! ",
        "SURCHARGE XENO 8S !!"
    };
    u16 sig = 0u; u8 blink4 = (u8)((g_hud_blink >> 2) & 1u);

    if (deck_get()->xeno_surge_timer > 0u) {
        sig = (u16)(0x0800u | blink4);
        if (sig != g_c_alert_sig) { g_c_alert_sig = sig; fix_hud_puts(10u, 5u, (blink4 != 0u) ? HUD_PAL_CYAN : HUD_PAL_GREEN, "SURCHARGE XENO X2 !!"); }
    } else if (hostages_get_open_banner_timer() > 0u) {
        sig = (u16)(0x0100u | blink4);
        if (sig != g_c_alert_sig) { g_c_alert_sig = sig; fix_hud_puts(10u, 5u, (blink4 != 0u) ? HUD_PAL_GREEN : HUD_PAL_GOLD, "ROUTE NORD OUVERTE !"); }
    } else if (dir->phase == DIR_PHASE_CHOPPER) {
        u8 hst = heli_extract_get_state();
        sig = (u16)(0x0200u | ((u16)hst << 1) | blink4);
        if (sig != g_c_alert_sig) {
            g_c_alert_sig = sig;
            fix_hud_puts(10u, 5u, (blink4 != 0u) ? HUD_PAL_GREEN : HUD_PAL_GOLD,
                         (hst == HELI_CLIMB_AWAY) ? "EXTRACTION EN COURS!" : ((hst == HELI_HOVER_LADDER) ? "SAISIS L'ÉCHELLE !! " : "HÉLICO EN APPROCHE !"));
        }
    } else if (hostages_is_bridge_locked() != 0u &&
               iabs16((s16)(pl->px - proc_map_get_info()->bridge_x)) <= 140 &&
               iabs16((s16)(pl->py - proc_map_get_info()->bridge_y)) <= 104) {
        u8 r = hostages_get_rescued();
        sig = (u16)(0x0300u | r);
        if (sig != g_c_alert_sig) {
            g_c_alert_sig = sig; fix_hud_puts(10u, 5u, HUD_PAL_RED, "  OTAGES ");
            fix_hud_put_tile(19u, 5u, HUD_PAL_CYAN, (u8)((u8)'0' + r)); fix_hud_put_tile(20u, 5u, HUD_PAL_WHITE, (u8)'/');
            fix_hud_put_tile(21u, 5u, HUD_PAL_GOLD, (u8)((u8)'0' + hostages_get_required())); fix_hud_puts(22u, 5u, HUD_PAL_RED, " !      ");
        }
    } else if (sq->banner_timer > 0u && sq->banner_kind <= 12u) {
        sig = (u16)(0x0600u | sq->banner_kind);
        if (sig != g_c_alert_sig) { g_c_alert_sig = sig; fix_hud_puts(10u, 5u, HUD_PAL_GOLD, k_banners[sq->banner_kind]); }
    } else if (g_c_alert_sig != 0u) {
        g_c_alert_sig = 0u; fix_hud_puts(10u, 5u, HUD_PAL_WHITE, "                    ");
    }
}

void fix_hud_update_gameplay(const player_t *pl, const video_stats_t *st, u8 fps) {
    const squad_state_t *sq = squad_get();
    const hero_def_t *def = squad_active_def();
    const director_state_t *dir = director_get();
    u8 cur_hp = sq->hp[sq->active_idx], max_hp = squad_get_active_max_hp();
    u8 resc = hostages_get_rescued(), req = hostages_get_required();
    u8 gauge = deck_get_medal_gauge_pct();
    u8 tpal = (dir->phase == DIR_PHASE_CHOPPER)
              ? (((g_hud_blink & 4u) != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD)
              : ((dir->rem_min == 0u) ? HUD_PAL_RED : HUD_PAL_GOLD);

    g_hud_blink++;
    if (sq->active_idx != g_c_hero) { g_c_hero = sq->active_idx; hud_puts_olive(5u, 1u, HUD_PAL_GOLD, def->name); }
    if (cur_hp != g_c_hp || max_hp != g_c_max_hp) {
        u8 hp_pct = (cur_hp >= max_hp) ? 100u : (u8)(mulu16((u16)cur_hp, g_rcp100_hp[max_hp & 31u]) >> 8);
        g_c_hp = cur_hp; g_c_max_hp = max_hp;
        hud_draw_obar(7u, 2u, 5u, (cur_hp <= 3u) ? HUD_PAL_RED : HUD_PAL_GREEN, hp_pct);
        hud_put_u16_olive(12u, 2u, (cur_hp <= 3u) ? HUD_PAL_RED : HUD_PAL_GOLD, (u16)((u16)cur_hp * 10u), 3u);
    }
    if (dir->rem_min != g_c_min || dir->rem_sec != g_c_sec || tpal != g_c_tpal) {
        u8 m10 = 0u, m1 = dir->rem_min, s10 = 0u, s1 = dir->rem_sec;
        while (m1 >= 10u) { m1 = (u8)(m1 - 10u); m10++; }
        while (s1 >= 10u) { s1 = (u8)(s1 - 10u); s10++; }
        g_c_min = dir->rem_min; g_c_sec = dir->rem_sec; g_c_tpal = tpal;
        hud_put_big_glyph(17u, 1u, tpal, m10);
        hud_put_big_glyph(18u, 1u, tpal, m1);
        hud_put_big_glyph(19u, 1u, tpal, 10u);
        hud_put_big_glyph(20u, 1u, tpal, s10);
        hud_put_big_glyph(21u, 1u, tpal, s1);
    }
    if (pl->score != g_c_score) { g_c_score = pl->score; hud_put_u32_7_olive(31u, 1u, HUD_PAL_GOLD, pl->score); }
    if (fps != g_c_fps) {
        u8 fpal = (fps >= 55u) ? HUD_PAL_GREEN : ((fps >= 45u) ? HUD_PAL_GOLD : HUD_PAL_RED);
        g_c_fps = fps; hud_puts_olive(32u, 3u, fpal, "FPS:"); hud_put_u16_olive(36u, 3u, fpal, (u16)fps, 2u);
    }
    if (gauge != g_c_gauge) { g_c_gauge = gauge; hud_draw_chunky_bar(16u, 25u, 7u, HUD_PAL_GOLD, gauge); }
    if (resc != g_c_resc || req != g_c_req) {
        u8 r_clamp = (resc > 9u) ? 9u : resc, q_clamp = (req > 9u) ? 9u : req;
        u8 rpal = (req > 0u && resc >= req) ? HUD_PAL_GREEN : HUD_PAL_GOLD;
        g_c_resc = resc; g_c_req = req;
        hud_put_big_glyph(26u, 25u, rpal, r_clamp);
        hud_put_big_glyph(27u, 25u, HUD_PAL_GOLD, 11u);
        hud_put_big_glyph(28u, 25u, HUD_PAL_GOLD, q_clamp);
    }

    render_center_alert_cached(pl, sq, dir);

    if (dir->boss_active != 0u) {
        u16 bsig = (u16)(((u16)dir->boss_unmasked << 8) | dir->boss_hp_pct);
        g_boss_row_drawn = 1u;
        if (bsig != g_c_boss_sig) {
            g_c_boss_sig = bsig;
            fix_hud_puts(9u, 6u, HUD_PAL_RED, (dir->boss_unmasked != 0u) ? "ELDER ENRAGÉ:" : "ELDER PRED. :");
            fix_hud_draw_bar(22u, 6u, 9u, (dir->boss_unmasked != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD, dir->boss_hp_pct);
        }
    } else if (g_boss_row_drawn != 0u) {
        g_boss_row_drawn = 0u; g_c_boss_sig = 0xFFFFu; fix_hud_puts(9u, 6u, HUD_PAL_WHITE, "                      ");
    }

    if (g_show_perf != 0u) {
        u16 ps = (u16)((st->active_sprites << 7) | st->peak_scanline_sprites);
        if (g_c_perf == 0u || ps != g_c_spr) {
            g_c_perf = 1u; g_c_spr = ps;
            fix_hud_puts(2u, 22u, HUD_PAL_DIM, "SPR:"); fix_hud_put_u16(6u, 22u, HUD_PAL_WHITE, st->active_sprites, 3u);
            fix_hud_puts(10u, 22u, HUD_PAL_DIM, "LIG:");
            fix_hud_put_u16(14u, 22u, (st->peak_scanline_sprites < 80u) ? HUD_PAL_GREEN : HUD_PAL_RED, st->peak_scanline_sprites, 2u);
        }
    } else if (g_c_perf != 0u) {
        g_c_perf = 0u; fix_hud_puts(2u, 22u, HUD_PAL_DIM, "               ");
    }
}

static void draw_objective_indicator_16(s16 cam_x, s16 cam_y, s16 tx, s16 ty, u8 is_green) {
    s16 sx = (s16)(tx - cam_x), sy = (s16)(ty - cam_y), ax, ay;
    u16 spr; u8 hf;
    if (sx >= 20 && sx <= (VP_PLAY_X1 - 12) && sy >= (VP_PLAY_Y0 + 8) && sy <= (VP_PLAY_Y1 - 12)) return;
    ax = (sx < 16) ? 12 : ((sx > (VP_PLAY_X1 - 20)) ? (VP_PLAY_X1 - 20) : (s16)(sx - 8));
    ay = (sy < (VP_PLAY_Y0 + 8)) ? (VP_PLAY_Y0 + 4) : ((sy > (VP_PLAY_Y1 - 20)) ? (VP_PLAY_Y1 - 20) : (s16)(sy - 8));
    if (ax >= 232 && ay > 156) ay = 156;
    if (is_green == 0u) { spr = (sy > (VP_PLAY_Y1 - 36)) ? CROM_ID_HUD_ARR_SE_CYAN : CROM_ID_HUD_ARR_E_CYAN; hf = (u8)(sx < 56); }
    else                { spr = (sx < 72 || sx > (SCREEN_W - 72)) ? CROM_ID_HUD_ARR_SW_GREEN : CROM_ID_HUD_ARR_S_GREEN; hf = (u8)(sx > (SCREEN_W - 72)); }
    (void)video_draw_hud_asset(spr, ax, ay, 0u, hf);
}

void fix_hud_render_tactical_sprites(const player_t *pl) {
    static const s16 k_hud_wpn_x[4] = { 16, 40, 64, 88 };
    const deck_state_t *dk = deck_get();
    const dungeon_info_t *di = proc_map_get_info();
    const director_state_t *dir = director_get();
    u8 i, zone = biomes_get_current_zone();

    for (i = 0u; i < 4u; i++) {
        u8 wid = dk->wpn_id[i];
        (void)video_draw_hud_asset(CROM_ID_HUD_WPN_SLOT, k_hud_wpn_x[i], 200, 0u, 0u);
        if (wid < DECK_WEAPON_KINDS && dk->wpn_lv[i] > 0u)
            (void)video_draw_hud_asset(deck_get_mini_asset(wid), k_hud_wpn_x[i], 200, 0u, 0u);
    }
    (void)video_draw_hud_asset(CROM_ID_HUD_DOGTAG_ICON, 112, 200, 0u, 0u);
    (void)video_draw_hud_asset(CROM_ID_HUD_HOSTAGE_HEAD, 192, 200, 0u, 0u);
    hostages_render_radar(248, 176);

    if ((g_hud_blink & 3u) == 0u) {
        if (zone == BIOME_ZONE1_CANYON) { g_obj_wx = di->bridge_x; g_obj_wy = di->bridge_y; g_obj_kind = 2u; }
        else if (zone == BIOME_ZONE2_VILLAGE) {
            if (hostages_find_nearest(pl->px, pl->py, &g_obj_wx, &g_obj_wy) != 0u) g_obj_kind = 1u;
            else { g_obj_wx = di->bridge_x; g_obj_wy = di->bridge_y; g_obj_kind = 2u; }
        } else if (dir->phase == DIR_PHASE_CHOPPER && heli_extract_get_lz(&g_obj_wx, &g_obj_wy) != 0u) g_obj_kind = 2u;
        else { g_obj_wx = di->boss_x; g_obj_wy = di->boss_y; g_obj_kind = 2u; }
    }
    if (g_obj_kind != 0u) draw_objective_indicator_16(pl->cam_x, pl->cam_y, g_obj_wx, g_obj_wy, (u8)(g_obj_kind == 2u));
}

void fix_hud_flush_vblank(void) {
    u16 i;
    if (g_full_clear_pending != 0u) {
        u16 blank = FIX_ENTRY(0u, HUD_GLYPH_EMPTY);
        *REG_VRAMADDR = ADDR_FIXMAP; *REG_VRAMMOD = 1u;
        for (i = 0u; i < 1280u; i++) *REG_VRAMRW = blank;
        g_full_clear_pending = 0u;
    }
    if (g_full_sync_pending != 0u) {
        u8 ty, tx; *REG_VRAMMOD = 0x0020u;
        for (ty = 0u; ty < FIX_ROWS; ty++) {
            *REG_VRAMADDR = FIX_VRAM_ADDR(0u, ty);
            for (tx = 0u; tx < FIX_COLS; tx++) {
                u16 w = g_fix_shadow[ty][tx];
                if (w == 0xFFFFu) { w = FIX_ENTRY(0u, HUD_GLYPH_EMPTY); g_fix_shadow[ty][tx] = w; }
                *REG_VRAMRW = w;
            }
        }
        g_full_sync_pending = 0u; g_dirty_count = 0u; return;
    }
    if (g_dirty_count > 0u) {
        *REG_VRAMMOD = 1u;
        for (i = 0u; i < g_dirty_count; i++) { *REG_VRAMADDR = g_dirty_addr[i]; *REG_VRAMRW = g_dirty_val[i]; }
        g_dirty_count = 0u;
    }
}
