/*
 * fix_hud.c — Native Horizontal 40x28 FIX Layer Shadow Buffer & 100% French Arcade HUD
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#include "fix_hud.h"
#include "squad.h"
#include "enemies.h"
#include "director.h"
#include "map_poi.h"
#include "traps.h"
#include "rpg_save.h"

#define FIX_ENTRY(pal, tile) ((u16)((((u16)(pal) & 0x0Fu) << 12) | ((u16)(tile) & 0x0FFFu)))

static u16 g_fix_shadow[FIX_ROWS][FIX_COLS];
static u8  g_row_dirty[FIX_ROWS];
static u8  g_full_clear_pending;
static u8  g_hud_blink;
static u8  g_boss_row_drawn;

static const u16 g_pow10_u16[5] = { 10000u, 1000u, 100u, 10u, 1u };
static const u32 g_pow10_u32[7] = { 1000000u, 100000u, 10000u, 1000u, 100u, 10u, 1u };

/* Decode UTF-8 French accented characters (À, Ç, È, É, Ê, Î, Ô, Û) into 1-tile glyphs */
static u8 decode_utf8_glyph(const char **io_str) {
    const u8 *s = (const u8 *)(*io_str);
    u8 c0 = s[0];
    if (c0 == 0xC3u && s[1] != 0u) {
        u8 c1 = s[1];
        *io_str += 2;
        if (c1 == 0x80u || c1 == 0xA0u) return HUD_GLYPH_A_GRAVE;
        if (c1 == 0x87u || c1 == 0xA7u) return HUD_GLYPH_C_CEDIL;
        if (c1 == 0x88u || c1 == 0xA8u) return HUD_GLYPH_E_GRAVE;
        if (c1 == 0x89u || c1 == 0xA9u) return HUD_GLYPH_E_ACUTE;
        if (c1 == 0x8Au || c1 == 0xAAu) return HUD_GLYPH_E_CIRC;
        if (c1 == 0x8Eu || c1 == 0xAEu) return HUD_GLYPH_I_CIRC;
        if (c1 == 0x94u || c1 == 0xB4u) return HUD_GLYPH_O_CIRC;
        if (c1 == 0x9Bu || c1 == 0xBBu) return HUD_GLYPH_U_CIRC;
        return (u8)'E';
    }
    (*io_str)++;
    return (c0 == (u8)' ') ? HUD_GLYPH_EMPTY : c0;
}

void fix_hud_clear(void) {
    u8 r, c;
    u16 blank = FIX_ENTRY(0u, HUD_GLYPH_EMPTY);
    for (r = 0u; r < FIX_ROWS; r++) {
        for (c = 0u; c < FIX_COLS; c++) g_fix_shadow[r][c] = blank;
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
    if (tx >= FIX_COLS || ty >= FIX_ROWS) return;
    val = FIX_ENTRY(pal, tile);
    if (g_fix_shadow[ty][tx] != val) {
        g_fix_shadow[ty][tx] = val;
        g_row_dirty[ty] = 1u;
    }
}

void fix_hud_puts(u8 tx, u8 ty, u8 pal, const char *str) {
    if (ty >= FIX_ROWS || str == (const char *)0) return;
    while (*str != '\0' && tx < FIX_COLS) {
        u8 tile = decode_utf8_glyph(&str);
        fix_hud_put_tile(tx++, ty, pal, tile);
    }
}

void fix_hud_puts_centered(u8 ty, u8 pal, const char *str) {
    u8 len = 0u;
    const char *p = str;
    if (str == (const char *)0 || ty >= FIX_ROWS) return;
    while (*p != '\0' && len < FIX_COLS) {
        (void)decode_utf8_glyph(&p);
        len++;
    }
    fix_hud_puts((u8)((FIX_COLS - len) >> 1), ty, pal, str);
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
    for (c = 0u; c < FIX_COLS; c++) {
        fix_hud_put_tile(c, 5u, 0u, HUD_GLYPH_EMPTY);
        fix_hud_put_tile(c, 25u, 0u, HUD_GLYPH_EMPTY);
    }
    for (r = 6u; r < 25u; r++) {
        for (c = 0u; c < 7u; c++) {
            fix_hud_put_tile(c, r, 0u, HUD_GLYPH_EMPTY);
            fix_hud_put_tile((u8)(33u + c), r, 0u, HUD_GLYPH_EMPTY);
        }
    }
}

void fix_hud_init_gameplay(void) {
    g_boss_row_drawn = 0u;
    fix_hud_clear();
    /* Left (cols 5..15, next to 32x32 sprite portrait at px=4,py=4) */
    fix_hud_puts(5u, 1u, HUD_PAL_STEEL, "PV:");
    fix_hud_put_tile(5u, 2u, HUD_PAL_GOLD, HUD_GLYPH_DOGTAG);
    /* Center (cols 16..25): Timer & Boucle */
    fix_hud_puts(16u, 1u, HUD_PAL_STEEL, "BOUCLE");
    /* Right (cols 27..39): Score, Combo, Chaleur/Boue, Surcharge */
    fix_hud_puts(27u, 0u, HUD_PAL_STEEL, "SCORE");
    fix_hud_puts(27u, 1u, HUD_PAL_STEEL, "CHL:");
    fix_hud_puts(27u, 2u, HUD_PAL_STEEL, "SUR:");
    /* Bottom line (row 27): LSPC2 sprite budget telemetry */
    fix_hud_puts(1u, 27u, HUD_PAL_STEEL, "DEC:   SPR:    LIG:  /96   FPS");
}

static void render_status_alert(const player_t *pl, const squad_state_t *sq,
                                const director_state_t *dir, u8 locking, u8 urgent) {
    static const char *const k_banners[13] = {
        "  TIR AUTO EN CHASSE  ", " RELAIS D'ESCOUADE !  ", "  ESQUIVE PARFAITE !  ",
        "  CONTRE-TIR +1000 !  ", " SURCHARGE THERMIQUE! ", " OTAGE SAUVÉ +5000 !  ",
        " CAISSE : SOIN+ARME ! ", " SANG VERT : ÉLITE !  ", " PIÈGE MORTEL +2500 ! ",
        " REJOINS L'HÉLICO !!  ", "  CHEF PRÉDATEUR !!   ", " CHEF DÉMASQUÉ: PIÈGE!",
        " LARGAGE RADIO ACTIF! "
    };

    if (dir->phase == DIR_PHASE_CHOPPER) {
        fix_hud_puts(15u, 2u, ((g_hud_blink & 4u) != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD,
                     "REJOINS L'HÉLICO!");
        fix_hud_puts(9u, 3u, ((g_hud_blink & 4u) != 0u) ? HUD_PAL_GOLD : HUD_PAL_RED,
                     "  REJOINS L'HÉLICO !! ");
    } else if (locking != 0u) {
        u8 lpal = ((g_hud_blink & (urgent != 0u ? 2u : 4u)) != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD;
        fix_hud_put_tile(15u, 2u, HUD_PAL_RED, HUD_GLYPH_TRILASER);
        fix_hud_puts(16u, 2u, lpal, "VERROUILLAGE !");
        fix_hud_puts(9u, 3u, lpal, (urgent != 0u) ? " ESQUIVE [B] MAINT. ! " : " VISÉE LASER ENNEMIE! ");
    } else {
        fix_hud_puts(15u, 2u, (pl->is_muddy != 0u) ? HUD_PAL_GREEN : HUD_PAL_STEEL,
                     (pl->is_muddy != 0u) ? "  BOUE ACTIVE  " : "               ");
        if (sq->banner_timer > 0u && sq->banner_kind <= 12u) {
            u8 bpal = (sq->banner_kind == 3u || sq->banner_kind >= 9u) ? HUD_PAL_RED : HUD_PAL_GOLD;
            fix_hud_puts(9u, 3u, bpal, k_banners[sq->banner_kind]);
        } else if (pl->is_muddy == 0u && traps_is_prompt_nearby(pl->px, pl->py) != 0u) {
            fix_hud_puts(9u, 3u, ((g_hud_blink & 4u) != 0u) ? HUD_PAL_GOLD : HUD_PAL_GREEN,
                         " [B] ACTIVER PIÈGE !  ");
        } else if (pl->is_muddy != 0u) {
            fix_hud_puts(9u, 3u, HUD_PAL_GREEN, "CAMOUFLAGE ");
            put_mud_tenths(20u, 3u, HUD_PAL_GREEN, pl->mud_timer);
            fix_hud_puts(25u, 3u, HUD_PAL_GREEN, " [B]  ");
        } else if (pl->dash_timer > 0u) {
            fix_hud_puts(9u, 3u, HUD_PAL_GOLD, "  ROULADE INVINCIBLE  ");
        } else if (pl->silent_magnet_mode != 0u) {
            fix_hud_puts(9u, 3u, HUD_PAL_GOLD, "  SILENCE & AIMANT !  ");
        } else {
            fix_hud_puts(9u, 3u, HUD_PAL_WHITE,
                         (map_poi_get_weapon_buff_timer() > 0u) ? " CADENCE SURCHARGÉE ! " : "                      ");
        }
    }
}

void fix_hud_update_gameplay(const player_t *pl, const video_stats_t *st, u8 fps) {
    const squad_state_t *sq = squad_get();
    const hero_def_t *def = squad_active_def();
    const director_state_t *dir = director_get();
    const run_meta_t *rm = rpg_get_run();
    u8 i, urgent = 0u;
    u8 locking = enemies_is_laser_locking(&urgent);
    u8 heat_pal = (pl->heat >= 70u) ? HUD_PAL_RED : ((pl->is_muddy != 0u) ? HUD_PAL_GREEN : HUD_PAL_GOLD);
    u8 cur_hp = sq->hp[sq->active_idx];
    u8 hp_pct = (u8)(((u16)cur_hp * 100u) >> 4); /* Approx scaled below */
    u8 tpal = (dir->phase == DIR_PHASE_CHOPPER)
              ? (((g_hud_blink & 4u) != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD)
              : ((dir->rem_min == 0u) ? HUD_PAL_RED : HUD_PAL_WHITE);

    /* Exact division-free HP percentage for max_hp in {8, 9, 10, 14} */
    if (cur_hp >= def->max_hp) hp_pct = 100u;
    else if (def->max_hp == 14u) hp_pct = (u8)((u16)cur_hp * 7u);
    else if (def->max_hp == 10u) hp_pct = (u8)((u16)cur_hp * 10u);
    else if (def->max_hp == 9u)  hp_pct = (u8)((u16)cur_hp * 11u);
    else                         hp_pct = (u8)(((u16)cur_hp * 25u) >> 1);

    g_hud_blink++;

    /* Top-Left: Hero name + Squad [D][B][L][I][A], PV bar, Plaques & Combo */
    fix_hud_puts(5u, 0u, HUD_PAL_GREEN, def->name);
    for (i = 0u; i < HERO_COUNT; i++) {
        u8 pal = (sq->hp[i] == 0u) ? HUD_PAL_RED : ((i == sq->active_idx) ? HUD_PAL_GREEN : HUD_PAL_WHITE);
        fix_hud_put_tile((u8)(11u + i), 0u, pal, (sq->hp[i] == 0u) ? (u8)'-' : (u8)g_hero_defs[i].initial);
    }
    fix_hud_draw_bar(8u, 1u, 5u, (cur_hp <= 3u) ? HUD_PAL_RED : HUD_PAL_GREEN, hp_pct);
    fix_hud_put_u16(13u, 1u, (cur_hp <= 3u) ? HUD_PAL_RED : HUD_PAL_WHITE, cur_hp, 2u);
    fix_hud_put_u16(6u, 2u, HUD_PAL_WHITE, pl->dog_tags, 4u);
    fix_hud_puts(11u, 2u, (sq->combo > 1u) ? HUD_PAL_GOLD : HUD_PAL_STEEL, "X");
    fix_hud_put_tile(12u, 2u, (sq->combo > 1u) ? HUD_PAL_GOLD : HUD_PAL_WHITE, (u8)((u8)'0' + sq->combo));

    /* Top-Center: Chrono MM:SS & BOUCLE xMult */
    fix_hud_put_u16(18u, 0u, tpal, dir->rem_min, 2u);
    fix_hud_put_tile(20u, 0u, tpal, (u8)':');
    fix_hud_put_u16(21u, 0u, tpal, dir->rem_sec, 2u);
    fix_hud_puts(23u, 1u, HUD_PAL_GOLD, "X");
    fix_hud_put_u16(24u, 1u, HUD_PAL_GOLD, rm->loop_mult, 2u);

    /* Top-Right: 7-digit Score, Chaleur/Boue bar, Surcharge bar */
    fix_hud_put_u32_7(33u, 0u, HUD_PAL_GOLD, pl->score);
    fix_hud_puts(27u, 1u, (pl->is_muddy != 0u) ? HUD_PAL_GREEN : HUD_PAL_STEEL,
                 (pl->is_muddy != 0u) ? "BOU:" : "CHL:");
    if (pl->is_muddy != 0u) {
        u8 mpct = (pl->mud_timer > 900u) ? 100u : (u8)(((u32)pl->mud_timer * 29u) >> 8);
        fix_hud_draw_bar(31u, 1u, 8u, HUD_PAL_GREEN, mpct);
    } else {
        fix_hud_draw_bar(31u, 1u, 5u, heat_pal, pl->heat);
        fix_hud_put_u16(36u, 1u, heat_pal, pl->heat, 3u);
    }

    if (sq->overdrive >= OVERDRIVE_MAX) {
        fix_hud_puts(31u, 2u, ((g_hud_blink & 8u) != 0u) ? HUD_PAL_GREEN : HUD_PAL_GOLD, "PRÊT [C]!");
    } else {
        fix_hud_draw_bar(31u, 2u, 5u, HUD_PAL_GOLD, sq->overdrive);
        fix_hud_put_u16(36u, 2u, HUD_PAL_GOLD, sq->overdrive, 3u);
    }

    render_status_alert(pl, sq, dir, locking, urgent);

    clear_poi_arrow_borders();
    if (sq->alive_count > 0u && dir->phase < DIR_PHASE_VICTORY) {
        map_poi_draw_hud_arrows(pl->cam_x, pl->cam_y, g_hud_blink);
    }

    if (dir->boss_active != 0u) {
        g_boss_row_drawn = 1u;
        fix_hud_puts(8u, 4u, HUD_PAL_RED,
                     (dir->boss_unmasked != 0u) ? "RAGE PRÉDATEUR:" : "CHEF PRÉDATEUR:");
        fix_hud_draw_bar(24u, 4u, 10u, (dir->boss_unmasked != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD,
                         dir->boss_hp_pct);
    } else if (g_boss_row_drawn != 0u) {
        g_boss_row_drawn = 0u;
        fix_hud_puts(8u, 4u, HUD_PAL_WHITE, "                          ");
    }

    fix_hud_put_u16(5u, 27u, HUD_PAL_GREEN, st->bg_sprites, 2u);
    fix_hud_put_u16(12u, 27u, HUD_PAL_WHITE, st->entity_sprites, 3u);
    fix_hud_put_u16(20u, 27u, (st->peak_scanline_sprites < 80u) ? HUD_PAL_GREEN : HUD_PAL_RED,
                    st->peak_scanline_sprites, 2u);
    fix_hud_put_u16(26u, 27u, HUD_PAL_GREEN, fps, 2u);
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

    /* Native LSPC2 horizontal FIX row stride = +32 words per column! */
    *REG_VRAMMOD = 0x0020u;
    for (ty = 0u; ty < FIX_ROWS; ty++) {
        if (g_row_dirty[ty] != 0u) {
            *REG_VRAMADDR = FIX_VRAM_ADDR(0u, ty);
            for (tx = 0u; tx < FIX_COLS; tx++) *REG_VRAMRW = g_fix_shadow[ty][tx];
            g_row_dirty[ty] = 0u;
        }
    }
}
