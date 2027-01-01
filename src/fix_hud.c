/*
 * fix_hud.c — HUD Tactique @ 60 FPS (Difficulté FAC/NOR/DIF/EXT, Deck 4+4, TETE:XX, PLQ:XXXX, FPS:XX)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "fix_hud.h"
#include "biomes.h"
#include "math_rng.h"
#include "deck.h"
#include "roulette.h"
#include "save_carryover.h"
#include "squad.h"
#include "enemies.h"
#include "director.h"
#include "proc_map.h"
#include "destructibles.h"
#include "hostages.h"
#include "heli_extract.h"
#include "weapons.h"
#include "crom_assets.h"

#define FIX_ENTRY(pal, tile) ((u16)((((u16)(pal) & 0x0Fu) << 12) | ((u16)(tile) & 0x0FFFu)))
#define FIX_DIRTY_MAX        128u

static u16 g_fix_shadow[FIX_ROWS][FIX_COLS], g_dirty_addr[FIX_DIRTY_MAX], g_dirty_val[FIX_DIRTY_MAX], g_dirty_count;
static u8  g_full_sync_pending, g_full_clear_pending, g_hud_blink, g_boss_row_drawn, g_show_perf;

/* Cache différentiel des valeurs HUD : ZÉRO écriture FIX si la valeur est inchangée ! */
static u8  g_c_hero, g_c_diff_sig, g_c_hp, g_c_max_hp, g_c_resc, g_c_req, g_c_min, g_c_sec, g_c_tpal;
static u8  g_c_gauge, g_c_fps, g_c_deck_cnt, g_c_phead, g_c_perf, g_c_slot_sig[8], g_obj_kind;
static u16 g_c_tags, g_c_alert_sig, g_c_spr, g_c_boss_sig;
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

void fix_hud_put_tile(u8 tx, u8 ty, u8 pal, u8 tile) {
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
void fix_hud_puts(u8 tx, u8 ty, u8 pal, const char *str) {
    if (ty >= FIX_ROWS || str == (const char *)0) return;
    while (*str != '\0' && tx < FIX_COLS) fix_hud_put_tile(tx++, ty, pal, decode_utf8_glyph(&str));
}
static void hud_puts_on_black(u8 tx, u8 ty, u8 pal, const char *str) {
    if (ty >= FIX_ROWS || str == (const char *)0) return;
    while (*str != '\0' && tx < FIX_COLS) {
        u8 gl = decode_utf8_glyph(&str);
        fix_hud_put_tile(tx++, ty, (gl == HUD_GLYPH_EMPTY) ? HUD_PAL_WHITE : pal, (gl == HUD_GLYPH_EMPTY) ? HUD_GLYPH_BLACK_BG : gl);
    }
}
void fix_hud_puts_centered(u8 ty, u8 pal, const char *str) {
    u8 len = 0u; const char *p = str;
    if (str == (const char *)0 || ty >= FIX_ROWS) return;
    while (*p != '\0' && len < FIX_COLS) { (void)decode_utf8_glyph(&p); len++; }
    fix_hud_puts((u8)((FIX_COLS - len) >> 1), ty, pal, str);
}
void fix_hud_put_u16(u8 tx, u8 ty, u8 pal, u16 value, u8 digits) {
    u8 i, start_idx = (digits == 0u || digits > 5u) ? 0u : (u8)(5u - digits);
    for (i = start_idx; i < 5u; i++) {
        u16 step = g_pow10_u16[i]; u8 d = (u8)'0';
        while (value >= step) { value = (u16)(value - step); d++; }
        fix_hud_put_tile(tx++, ty, pal, d);
    }
}
void fix_hud_put_u32_7(u8 tx, u8 ty, u8 pal, u32 value) {
    u8 i; if (value > 9999999u) value = 9999999u;
    for (i = 0u; i < 7u; i++) {
        u32 step = g_pow10_u32[i]; u8 d = (u8)'0';
        while (value >= step) { value -= step; d++; }
        fix_hud_put_tile(tx++, ty, pal, d);
    }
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

void fix_hud_draw_bar(u8 tx, u8 ty, u8 width_tiles, u8 pal, u8 pct_0_100) {
    u16 quarters; u8 i;
    if (pct_0_100 > 100u) pct_0_100 = 100u;
    quarters = (u16)((mulu16((u16)(pct_0_100 * (width_tiles << 2)), 205u)) >> 11);
    for (i = 0u; i < width_tiles; i++) {
        u8 tile = (quarters >= 4u) ? HUD_GLYPH_BAR_100 : (u8)(HUD_GLYPH_BAR_0 + (u8)quarters);
        quarters = (quarters >= 4u) ? (u16)(quarters - 4u) : 0u;
        fix_hud_put_tile((u8)(tx + i), ty, pal, tile);
    }
}

void fix_hud_init_gameplay(void) {
    u8 i, zone = biomes_get_current_zone();
    g_boss_row_drawn = 0u;
    g_c_hero = 0xFFu; g_c_diff_sig = 0xFFu; g_c_hp = 0xFFu; g_c_max_hp = 0xFFu;
    g_c_resc = 0xFFu; g_c_req = 0xFFu; g_c_min = 0xFFu; g_c_sec = 0xFFu; g_c_tpal = 0xFFu;
    g_c_gauge = 0xFFu; g_c_fps = 0xFFu; g_c_deck_cnt = 0xFFu; g_c_phead = 0xFFu;
    g_c_perf = 0xFFu; g_c_tags = 0xFFFFu; g_c_alert_sig = 0xFFFFu;
    g_c_spr = 0xFFFFu; g_c_boss_sig = 0xFFFFu; g_c_score = 0xFFFFFFFFu;
    for (i = 0u; i < 8u; i++) g_c_slot_sig[i] = 0xFFu;
    g_obj_kind = 0u; g_obj_wx = 0; g_obj_wy = 0;

    fix_hud_clear();
    fix_hud_fill_rect(5u, 0u, (u8)(FIX_COLS - 5u), 3u, HUD_PAL_WHITE, HUD_GLYPH_BLACK_BG);
    fix_hud_fill_rect(0u, 26u, FIX_COLS, 2u, HUD_PAL_WHITE, HUD_GLYPH_BLACK_BG);
    hud_puts_on_black(5u, 1u, HUD_PAL_STEEL, "PV");
    if (zone == BIOME_ZONE1_CANYON) {
        hud_puts_on_black(5u, 2u, HUD_PAL_GOLD, "Z1:CANYON ");
    } else if (zone == BIOME_ZONE2_VILLAGE) {
        hud_puts_on_black(5u, 2u, HUD_PAL_CYAN, "OTAGES ");
        fix_hud_put_tile(13u, 2u, HUD_PAL_WHITE, (u8)'/');
    } else {
        hud_puts_on_black(5u, 2u, HUD_PAL_GREEN, "Z3:TEMPLE ");
    }
    hud_puts_on_black(16u, 1u, HUD_PAL_GOLD, "MED");
    hud_puts_on_black(17u, 2u, HUD_PAL_STEEL, "DECK:"); fix_hud_put_tile(23u, 2u, HUD_PAL_WHITE, (u8)'/');
    fix_hud_put_tile(24u, 2u, HUD_PAL_STEEL, (u8)'8');  hud_puts_on_black(29u, 1u, HUD_PAL_GOLD, "PLQ:");
    hud_puts_on_black(29u, 2u, HUD_PAL_GREEN, "TETE:");
    hud_puts_on_black(25u, 26u, HUD_PAL_GOLD, "[A/B]ROULADE"); hud_puts_on_black(25u, 27u, HUD_PAL_DIM, "[START] DECK");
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
        if (sig != g_c_alert_sig) { g_c_alert_sig = sig; fix_hud_puts(17u, 3u, (blink4 != 0u) ? HUD_PAL_CYAN : HUD_PAL_GREEN, "SURCHARGE XENO X2 !!"); }
    } else if (hostages_get_open_banner_timer() > 0u) {
        sig = (u16)(0x0100u | blink4);
        if (sig != g_c_alert_sig) { g_c_alert_sig = sig; fix_hud_puts(17u, 3u, (blink4 != 0u) ? HUD_PAL_GREEN : HUD_PAL_GOLD, "ROUTE NORD OUVERTE !"); }
    } else if (dir->phase == DIR_PHASE_CHOPPER) {
        u8 hst = heli_extract_get_state();
        sig = (u16)(0x0200u | ((u16)hst << 1) | blink4);
        if (sig != g_c_alert_sig) {
            g_c_alert_sig = sig;
            fix_hud_puts(17u, 3u, (blink4 != 0u) ? HUD_PAL_GREEN : HUD_PAL_GOLD,
                         (hst == HELI_CLIMB_AWAY) ? "EXTRACTION EN COURS!" : ((hst == HELI_HOVER_LADDER) ? "SAISIS L'ÉCHELLE !! " : "HÉLICO EN APPROCHE !"));
        }
    } else if (hostages_is_bridge_locked() != 0u &&
               iabs16((s16)(pl->px - proc_map_get_info()->bridge_x)) <= 140 &&
               iabs16((s16)(pl->py - proc_map_get_info()->bridge_y)) <= 104) {
        u8 r = hostages_get_rescued();
        sig = (u16)(0x0300u | r);
        if (sig != g_c_alert_sig) {
            g_c_alert_sig = sig; fix_hud_puts(17u, 3u, HUD_PAL_RED, "  OTAGES ");
            fix_hud_put_tile(26u, 3u, HUD_PAL_CYAN, (u8)((u8)'0' + r)); fix_hud_put_tile(27u, 3u, HUD_PAL_WHITE, (u8)'/');
            fix_hud_put_tile(28u, 3u, HUD_PAL_GOLD, (u8)((u8)'0' + hostages_get_required())); fix_hud_puts(29u, 3u, HUD_PAL_RED, " !      ");
        }
    } else if (sq->banner_timer > 0u && sq->banner_kind <= 12u) {
        sig = (u16)(0x0600u | sq->banner_kind);
        if (sig != g_c_alert_sig) { g_c_alert_sig = sig; fix_hud_puts(17u, 3u, HUD_PAL_GOLD, k_banners[sq->banner_kind]); }
    } else if (g_c_alert_sig != 0u) {
        g_c_alert_sig = 0u; fix_hud_puts(17u, 3u, HUD_PAL_WHITE, "                    ");
    }
}

void fix_hud_update_gameplay(const player_t *pl, const video_stats_t *st, u8 fps) {
    static const char *const k_diff_tags[5] = { "FAC", "NOR", "DIF", "EXT", "EX+" };
    const squad_state_t *sq = squad_get();
    const hero_def_t *def = squad_active_def();
    const director_state_t *dir = director_get();
    const deck_state_t *dk = deck_get();
    u8 i, cur_hp = sq->hp[sq->active_idx], max_hp = squad_get_active_max_hp();
    u8 resc = hostages_get_rescued(), req = hostages_get_required();
    u8 diff = save_carryover_get_active_diff(), rank = save_carryover_get_active_loop_rank();
    u8 diff_idx = (diff >= 3u && rank > 0u) ? 4u : (diff & 3u);
    u8 deck_cnt = (u8)(dk->wpn_count + dk->pas_count), gauge = deck_get_medal_gauge_pct();
    u8 tpal = (dir->phase == DIR_PHASE_CHOPPER)
              ? (((g_hud_blink & 4u) != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD)
              : ((dir->rem_min == 0u) ? HUD_PAL_RED : HUD_PAL_WHITE);

    g_hud_blink++;
    if (sq->active_idx != g_c_hero) { g_c_hero = sq->active_idx; hud_puts_on_black(5u, 0u, HUD_PAL_GREEN, def->name); }
    if (diff_idx != g_c_diff_sig) {
        g_c_diff_sig = diff_idx;
        hud_puts_on_black(12u, 0u, (diff_idx >= 3u) ? HUD_PAL_RED : ((diff_idx == 2u) ? HUD_PAL_GOLD : HUD_PAL_CYAN), k_diff_tags[diff_idx]);
    }
    if (cur_hp != g_c_hp || max_hp != g_c_max_hp) {
        u8 hp_pct = (cur_hp >= max_hp) ? 100u : (u8)(mulu16((u16)cur_hp, g_rcp100_hp[max_hp & 31u]) >> 8);
        g_c_hp = cur_hp; g_c_max_hp = max_hp;
        fix_hud_draw_bar(7u, 1u, 5u, (cur_hp <= 3u) ? HUD_PAL_RED : HUD_PAL_GREEN, hp_pct);
        fix_hud_put_u16(12u, 1u, (cur_hp <= 3u) ? HUD_PAL_RED : HUD_PAL_WHITE, (u16)((u16)cur_hp * 10u), 3u);
    }
    if (req > 0u && (resc != g_c_resc || req != g_c_req)) {
        g_c_resc = resc; g_c_req = req;
        fix_hud_put_tile(12u, 2u, HUD_PAL_CYAN, (u8)((u8)'0' + resc));
        fix_hud_put_tile(14u, 2u, HUD_PAL_GOLD, (u8)((u8)'0' + req));
    }
    /* Chiffres de niveau 1..5 juste sous les 4 mini-icônes d'armes 16x16 (X=12,30,48,66, Y=42 -> ty=7, tx=2,4,6,8) */
    for (i = 0u; i < 4u; i++) {
        u8 cid = dk->wpn_id[i], lv = dk->wpn_lv[i];
        u8 syn = (cid < DECK_WEAPON_KINDS) ? deck_has_synergy(cid) : 0u;
        u8 sig = (u8)((lv & 7u) | (syn << 3) | ((cid & 15u) << 4));
        if (sig != g_c_slot_sig[i]) {
            u8 tx = (u8)(2u + (i << 1)); g_c_slot_sig[i] = sig;
            if (cid < DECK_WEAPON_KINDS && lv > 0u)
                fix_hud_put_tile(tx, 7u, (syn != 0u || lv >= 5u) ? HUD_PAL_GREEN : HUD_PAL_GOLD, (u8)((u8)'0' + lv));
            else fix_hud_put_tile(tx, 7u, HUD_PAL_DIM, HUD_GLYPH_EMPTY);
        }
    }
    if (dir->rem_min != g_c_min || dir->rem_sec != g_c_sec || tpal != g_c_tpal) {
        g_c_min = dir->rem_min; g_c_sec = dir->rem_sec; g_c_tpal = tpal;
        fix_hud_put_u16(16u, 0u, tpal, dir->rem_min, 2u); fix_hud_put_tile(18u, 0u, tpal, (u8)':'); fix_hud_put_u16(19u, 0u, tpal, dir->rem_sec, 2u);
    }
    if (gauge != g_c_gauge) { g_c_gauge = gauge; fix_hud_draw_bar(19u, 1u, 7u, HUD_PAL_GOLD, gauge); }
    if (deck_cnt != g_c_deck_cnt) { g_c_deck_cnt = deck_cnt; fix_hud_put_tile(22u, 2u, HUD_PAL_GOLD, (u8)((u8)'0' + deck_cnt)); }
    if (pl->score != g_c_score) { g_c_score = pl->score; fix_hud_put_u32_7(23u, 0u, HUD_PAL_GOLD, pl->score); }
    if (fps != g_c_fps) {
        u8 fpal = (fps >= 55u) ? HUD_PAL_GREEN : ((fps >= 45u) ? HUD_PAL_GOLD : HUD_PAL_RED);
        g_c_fps = fps; hud_puts_on_black(32u, 0u, fpal, "FPS:"); fix_hud_put_u16(36u, 0u, fpal, (u16)fps, 2u);
    }
    if (pl->dog_tags != g_c_tags) { g_c_tags = pl->dog_tags; fix_hud_put_u16(33u, 1u, HUD_PAL_GOLD, pl->dog_tags, 4u); }
    {
        u8 max_h = roulette_get_max_heads();
        u8 ph = (dk->phead_collected > max_h) ? max_h : dk->phead_collected;
        u8 ph_sig = (u8)((max_h << 4) | (ph & 15u));
        if (ph_sig != g_c_phead) {
            g_c_phead = ph_sig;
            if (max_h == 0u) hud_puts_on_black(34u, 2u, HUD_PAL_DIM, "---");
            else {
                fix_hud_put_tile(34u, 2u, (ph >= max_h) ? HUD_PAL_GREEN : HUD_PAL_CYAN, (u8)((u8)'0' + ph));
                fix_hud_put_tile(35u, 2u, HUD_PAL_WHITE, (u8)'/');
                fix_hud_put_tile(36u, 2u, HUD_PAL_GOLD, (u8)((u8)'0' + max_h));
            }
        }
    }

    render_center_alert_cached(pl, sq, dir);

    if (dir->boss_active != 0u) {
        u16 bsig = (u16)(((u16)dir->boss_unmasked << 8) | dir->boss_hp_pct);
        g_boss_row_drawn = 1u;
        if (bsig != g_c_boss_sig) {
            g_c_boss_sig = bsig;
            fix_hud_puts(17u, 4u, HUD_PAL_RED, (dir->boss_unmasked != 0u) ? "ELDER ENRAGÉ:" : "ELDER PRED. :");
            fix_hud_draw_bar(30u, 4u, 9u, (dir->boss_unmasked != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD, dir->boss_hp_pct);
        }
    } else if (g_boss_row_drawn != 0u) {
        g_boss_row_drawn = 0u; g_c_boss_sig = 0xFFFFu; fix_hud_puts(17u, 4u, HUD_PAL_WHITE, "                      ");
    }

    if (g_show_perf != 0u) {
        u16 ps = (u16)((st->active_sprites << 7) | st->peak_scanline_sprites);
        if (g_c_perf == 0u || ps != g_c_spr) {
            g_c_perf = 1u; g_c_spr = ps;
            hud_puts_on_black(1u, 27u, HUD_PAL_DIM, "SPR:"); fix_hud_put_u16(5u, 27u, HUD_PAL_WHITE, st->active_sprites, 3u);
            hud_puts_on_black(9u, 27u, HUD_PAL_DIM, "LIG:");
            fix_hud_put_u16(13u, 27u, (st->peak_scanline_sprites < 80u) ? HUD_PAL_GREEN : HUD_PAL_RED, st->peak_scanline_sprites, 2u);
        }
    } else if (g_c_perf != 0u) {
        g_c_perf = 0u; hud_puts_on_black(1u, 27u, HUD_PAL_DIM, "               ");
    }
}

static void draw_objective_indicator_16(s16 cam_x, s16 cam_y, s16 tx, s16 ty, u8 is_green) {
    s16 sx = (s16)(tx - cam_x), sy = (s16)(ty - cam_y), ax, ay;
    u16 spr; u8 hf;
    if (sx >= 12 && sx <= (SCREEN_W - 12) && sy >= 32 && sy <= (SCREEN_H - 24)) return;
    ax = (sx < 8) ? 6 : ((sx > (SCREEN_W - 24)) ? (SCREEN_W - 22) : (s16)(sx - 8));
    ay = (sy < 66 && sx < 92) ? 66 : ((sy < 32) ? 30 : ((sy > (SCREEN_H - 36)) ? (SCREEN_H - 38) : (s16)(sy - 8)));
    if (is_green == 0u) { spr = (sy > (SCREEN_H - 56)) ? CROM_ID_HUD_ARR_SE_CYAN : CROM_ID_HUD_ARR_E_CYAN; hf = (u8)(sx < 48); }
    else                { spr = (sx < 64 || sx > (SCREEN_W - 64)) ? CROM_ID_HUD_ARR_SW_GREEN : CROM_ID_HUD_ARR_S_GREEN; hf = (u8)(sx > (SCREEN_W - 64)); }
    (void)video_draw_hud_asset(spr, ax, ay, 0u, hf);
}

void fix_hud_render_tactical_sprites(const player_t *pl) {
    static const s16 k_hud_wpn_x[4] = { 12, 30, 48, 66 };
    const deck_state_t *dk = deck_get();
    const dungeon_info_t *di = proc_map_get_info();
    const director_state_t *dir = director_get();
    u8 i, zone = biomes_get_current_zone();

    for (i = 0u; i < 4u; i++) {
        u8 wid = dk->wpn_id[i];
        if (wid < DECK_WEAPON_KINDS && dk->wpn_lv[i] > 0u)
            (void)video_draw_hud_asset(deck_get_mini_asset(wid), k_hud_wpn_x[i], 42, 0u, 0u);
    }
    hostages_render_radar(252, 158);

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
