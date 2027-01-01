/*
 * ui_pause_upg.c — Pause Tactique START : Grande Carte 3072x2048 + Deck Complet 4 Armes & 4 Passifs
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "ui_pause_upg.h"
#include "deck.h"
#include "save_carryover.h"
#include "proc_map.h"
#include "tilemap_bg.h"
#include "biomes.h"
#include "hostages.h"
#include "director.h"
#include "player.h"
#include "squad.h"
#include "video.h"
#include "fix_hud.h"
#include "sound.h"
#include "crom_assets.h"

static u8  g_pause_open, g_pause_just_opened, g_view_mode, g_cursor_slot;
static u16 g_pause_tick;
static s8  g_p_dx, g_p_dy;

void ui_pause_init(void) {
    g_pause_open = 0u; g_pause_just_opened = 0u; g_view_mode = 0u; g_cursor_slot = 0u;
    g_pause_tick = 0u; g_p_dx = 0; g_p_dy = 0;
}

u8 ui_pause_is_open(void) { return g_pause_open; }

void ui_pause_open(void) {
    g_pause_open = 1u; g_pause_just_opened = 1u; g_view_mode = 0u; g_cursor_slot = 0u;
    g_pause_tick = 0u; g_p_dx = 0; g_p_dy = 0;
    video_set_bg_enabled(0u);
    video_set_thermal_flash(PAL_MODE_DAY);
    video_purge_all_sprites_and_cache();
    sound_push_overlay_bgm(BGM_PAUSE);
    sound_play_sfx(SND_SFX_UI_BLIP);
}

static u8 wy_to_map_row(s16 wy) {
    s16 dx = 0, dy = 0;
    u8 r;
    biomes_project_radar_xy(0, wy, &dx, &dy);
    r = (u8)((mulu16((u16)dy, 102u)) >> 8);
    return (r > 11u) ? 11u : r;
}

static u8 wx_to_map_col(s16 wx) {
    s16 dx = 0, dy = 0;
    u8 c;
    biomes_project_radar_xy(wx, 0, &dx, &dy);
    c = (u8)((mulu16((u16)dx, 170u)) >> 8);
    return (c > 31u) ? 31u : c;
}

static u8 sample_quad_walkable(u16 tx0, u16 tx1, u16 ty0, u16 ty1, u8 *io_has_void) {
    u16 ty, tx;
    u8 walk = 0u, tot = 0u;
    for (ty = ty0; ty < ty1 && ty < g_zone_coll_rows; ty++) {
        for (tx = tx0; tx < tx1 && tx < g_zone_coll_cols; tx++) {
            u8 a = (u8)(tile_collision_map[ty][tx] & COLL_SOLID_MASK);
            tot++;
            if (a == COLL_GROUND) walk++;
            else if (a == COLL_VOID) *io_has_void = 1u;
        }
    }
    return (u8)(tot > 0u && (walk << 1) >= tot);
}

static void render_tactical_dungeon_map(const player_t *pl) {
    const dungeon_info_t *di = proc_map_get_info();
    u8 zone = biomes_get_current_zone();
    u8 map_tiles[12][32];
    u8 mr, mc, i;
    u8 br_col = wx_to_map_col(di->bridge_x), br_row = wy_to_map_row(di->bridge_y);
    u8 locked = hostages_is_bridge_locked();

    for (mr = 0u; mr < 12u; mr++) {
        u16 y0 = (u16)((mulu16(mr, g_zone_coll_rows) * 21u) >> 8);
        u16 y2 = (u16)((mulu16((u16)(mr + 1u), g_zone_coll_rows) * 21u) >> 8);
        u16 ym;
        if (y2 <= y0) y2 = (u16)(y0 + 2u);
        ym = (u16)((y0 + y2) >> 1);
        for (mc = 0u; mc < 32u; mc++) {
            u16 x0 = (u16)((mulu16(mc, g_zone_coll_cols)) >> 5);
            u16 x2 = (u16)((mulu16((u16)(mc + 1u), g_zone_coll_cols)) >> 5);
            u16 xm;
            u8 has_void = 0u, q = 0u;
            if (x2 <= x0) x2 = (u16)(x0 + 2u);
            xm = (u16)((x0 + x2) >> 1);
            if (sample_quad_walkable(x0, xm, y0, ym, &has_void) != 0u) q |= 1u;
            if (sample_quad_walkable(xm, x2, y0, ym, &has_void) != 0u) q |= 2u;
            if (sample_quad_walkable(x0, xm, ym, y2, &has_void) != 0u) q |= 4u;
            if (sample_quad_walkable(xm, x2, ym, y2, &has_void) != 0u) q |= 8u;
            map_tiles[mr][mc] = (q == 0u && has_void != 0u) ? HUD_MAP_ABYSS : (u8)(HUD_MAP_QUAD_BASE + q);
        }
    }

    if (zone == BIOME_ZONE3_SANCTUARY) {
        map_tiles[wy_to_map_row(di->boss_y)][wx_to_map_col(di->boss_x)] = HUD_MAP_BOSS;
        map_tiles[wy_to_map_row(di->heli_lz_y)][wx_to_map_col(di->heli_lz_x)] = HUD_MAP_LZ;
    } else {
        map_tiles[br_row][br_col] = locked ? HUD_MAP_BR_LOCK : HUD_MAP_BR_OPEN;
    }

    if (zone == BIOME_ZONE2_VILLAGE && (g_pause_tick & 16u) < 13u) {
        for (i = 0u; i < MAX_HOSTAGES; i++) {
            s16 hx = 0, hy = 0;
            if (hostages_get_caged_pos(i, &hx, &hy) != 0u) {
                map_tiles[wy_to_map_row(hy)][wx_to_map_col(hx)] = HUD_MAP_HOSTAGE;
            }
        }
    }

    if ((g_pause_tick & 8u) < 6u) {
        map_tiles[wy_to_map_row(pl->py)][wx_to_map_col(pl->px)] = HUD_MAP_PLAYER;
    }

    for (mr = 0u; mr < 12u; mr++) {
        for (mc = 0u; mc < 32u; mc++) {
            fix_hud_put_tile((u8)(4u + mc), (u8)(6u + mr), HUD_PAL_MAP, map_tiles[mr][mc]);
        }
    }
}

static void get_slot_card(const deck_state_t *dk, u8 slot_0_7, u8 *out_id, u8 *out_lv) {
    if (slot_0_7 < 4u) { *out_id = dk->wpn_id[slot_0_7]; *out_lv = dk->wpn_lv[slot_0_7]; }
    else               { *out_id = dk->pas_id[slot_0_7 - 4u]; *out_lv = dk->pas_lv[slot_0_7 - 4u]; }
}

static void render_pause_map_and_deck(const deck_state_t *dk, const hero_def_t *def, const player_t *pl) {
    static const s16 k_icon_x[8] = { 24, 58, 92, 126, 174, 208, 242, 276 };
    static const u8  k_lbl_tx[8] = { 3u, 7u, 11u, 15u, 21u, 26u, 30u, 34u };
    u8 i, sel_id = CARD_NONE, sel_lv = 0u;

    for (i = 0u; i < 5u; i++) {
        (void)video_draw_asset((u16)(CROM_ID_UI_PAUSE_MAP_0 + i), (s16)((u16)i << 6), 0, 0u);
    }
    (void)video_draw_asset(def->spr_port, 22, 12, 0u);

    fix_hud_puts(9u, 2u, HUD_PAL_GOLD, "CARTE TACTIQUE & DECK 4+4");
    fix_hud_puts(9u, 4u, HUD_PAL_CYAN, "OTG:");
    fix_hud_put_tile(13u, 4u, HUD_PAL_CYAN, (u8)((u8)'0' + hostages_get_rescued()));
    fix_hud_put_tile(14u, 4u, HUD_PAL_WHITE, (u8)'/');
    fix_hud_put_tile(15u, 4u, HUD_PAL_GOLD, (u8)((u8)'0' + hostages_get_required()));
    fix_hud_puts(17u, 4u, HUD_PAL_GREEN, "TET:");
    fix_hud_put_u16(21u, 4u, HUD_PAL_CYAN, (u16)dk->phead_collected, 2u);
    fix_hud_puts(24u, 4u, HUD_PAL_GOLD, save_carryover_diff_label(save_carryover_get_active_diff(), save_carryover_get_active_loop_rank()));
    fix_hud_puts(32u, 4u, HUD_PAL_STEEL, "PLQ");
    fix_hud_put_u16(35u, 4u, HUD_PAL_GOLD, pl->dog_tags, 4u);

    render_tactical_dungeon_map(pl);

    get_slot_card(dk, g_cursor_slot, &sel_id, &sel_lv);
    fix_hud_puts(3u, 19u, HUD_PAL_STEEL, "DECK ");
    fix_hud_put_tile(8u, 19u, HUD_PAL_GOLD, (u8)((u8)'0' + dk->wpn_count + dk->pas_count));
    fix_hud_puts(9u, 19u, HUD_PAL_WHITE, "/8:");
    fix_hud_puts(13u, 19u, HUD_PAL_WHITE, "                        ");
    if (sel_id < DECK_CARD_COUNT && sel_lv > 0u) {
        fix_hud_puts(13u, 19u, HUD_PAL_GOLD, deck_get_card_name(sel_id));
        fix_hud_puts(30u, 19u, HUD_PAL_GREEN, "LV.");
        fix_hud_put_tile(33u, 19u, HUD_PAL_GOLD, (u8)((u8)'0' + sel_lv));
    } else {
        fix_hud_puts(13u, 19u, HUD_PAL_DIM, (g_cursor_slot < 4u) ? "SLOT ARME LIBRE" : "SLOT PASSIF LIBRE");
    }

    for (i = 0u; i < 8u; i++) {
        u8 cid = CARD_NONE, clv = 0u, tx = k_lbl_tx[i];
        get_slot_card(dk, i, &cid, &clv);
        if (cid < DECK_CARD_COUNT && clv > 0u) {
            u8 syn = (i < 4u) ? deck_has_synergy(cid) : 0u;
            (void)video_draw_asset(deck_get_mini_asset(cid), k_icon_x[i], 164, 0u);
            fix_hud_put_tile(tx, 23u, syn ? HUD_PAL_GREEN : HUD_PAL_STEEL, syn ? HUD_GLYPH_STAR : (u8)'L');
            fix_hud_put_tile((u8)(tx + 1u), 23u, (clv >= 5u) ? HUD_PAL_GREEN : HUD_PAL_GOLD, (u8)((u8)'0' + clv));
        } else {
            fix_hud_puts(tx, 23u, HUD_PAL_WHITE, "  ");
        }
    }
    video_set_pal_highlight(101u, (u8)((g_pause_tick & 8u) != 0u));
    (void)video_draw_asset(CROM_ID_DECK_NOTCH_CUR, (s16)(k_icon_x[g_cursor_slot] - 8), 156, 0u);
    fix_hud_puts_centered(26u, HUD_PAL_STEEL, "[START] REPRENDRE   [B] CARTES DECK 4+4");
}

static void render_pause_deck_cards(const deck_state_t *dk, const player_t *pl) {
    static const s16 k_col_cx[4] = { 56, 125, 195, 264 };
    static const u8  k_col_tx[4] = { 5u, 14u, 23u, 31u };
    u8 i, sel_id = CARD_NONE, sel_lv = 0u;

    for (i = 0u; i < 5u; i++) {
        (void)video_draw_asset((u16)(CROM_ID_UI_HQ_0 + i), (s16)((u16)i << 6), 0, 0u);
    }
    fix_hud_puts(8u, 2u, HUD_PAL_GOLD, "DECK ACTIF : 4 ARMES + 4 PASSIFS");
    fix_hud_puts(30u, 4u, HUD_PAL_STEEL, "PLQ:");
    fix_hud_put_u16(34u, 4u, HUD_PAL_GOLD, pl->dog_tags, 4u);

    for (i = 0u; i < 8u; i++) {
        u8 r = (u8)(i >> 2), c = (u8)(i & 3u), cid = CARD_NONE, clv = 0u;
        s16 cx = k_col_cx[c], cy = (r == 0u) ? 50 : 122;
        u8 ty = (r == 0u) ? 14u : 23u;
        get_slot_card(dk, i, &cid, &clv);
        if (cid < DECK_CARD_COUNT && clv > 0u) {
            (void)video_draw_asset(deck_get_big_asset(cid), (s16)(cx - 24), cy, 0u);
            fix_hud_puts(k_col_tx[c], ty, (i == g_cursor_slot) ? HUD_PAL_GREEN : HUD_PAL_GOLD, "LV.");
            fix_hud_put_tile((u8)(k_col_tx[c] + 3u), ty, HUD_PAL_WHITE, (u8)((u8)'0' + clv));
        } else {
            fix_hud_puts(k_col_tx[c], ty, (i == g_cursor_slot) ? HUD_PAL_CYAN : HUD_PAL_DIM, "LIBR");
        }
    }
    get_slot_card(dk, g_cursor_slot, &sel_id, &sel_lv);
    fix_hud_puts(3u, 25u, HUD_PAL_WHITE, "                                  ");
    if (sel_id < DECK_CARD_COUNT && sel_lv > 0u) {
        fix_hud_puts_centered(25u, HUD_PAL_GOLD, deck_get_card_desc(sel_id, sel_lv));
    } else {
        fix_hud_puts_centered(25u, HUD_PAL_STEEL, "[B] RETOUR CARTE   [START] REPRENDRE");
    }
}

u8 ui_pause_update_and_render(const arcade_input_t *in) {
    const deck_state_t *dk = deck_get();
    const hero_def_t *def = squad_active_def();
    const player_t *pl = player_get();

    g_pause_tick++;
    if (g_pause_just_opened != 0u) {
        g_pause_just_opened = 0u;
    } else if ((in->sys_pressed & SYS_BTN_START) != 0u) {
        g_pause_open = 0u;
        sound_play_sfx(SND_SFX_UI_BLIP);
        sound_pop_overlay_bgm();
        video_set_bg_enabled(1u);
        video_scroll_bg(pl->cam_x, pl->cam_y);
        video_set_thermal_flash(director_get_bg_pal_mode(0u));
        video_purge_all_sprites_and_cache();
        fix_hud_init_gameplay();
        return 0u;
    } else if ((in->pressed & INPUT_BTN_B) != 0u) {
        g_view_mode ^= 1u;
        video_purge_all_sprites_and_cache();
        sound_play_sfx(SND_SFX_UI_BLIP);
    }

    if (in->dx != 0 && in->dx != g_p_dx) {
        g_cursor_slot = (in->dx > 0) ? (u8)((g_cursor_slot + 1u) & 7u) : (u8)((g_cursor_slot + 7u) & 7u);
        sound_play_sfx(SND_SFX_UI_BLIP);
    }
    if (g_view_mode != 0u && in->dy != 0 && in->dy != g_p_dy) {
        g_cursor_slot ^= 4u;
        sound_play_sfx(SND_SFX_UI_BLIP);
    }
    g_p_dx = in->dx; g_p_dy = in->dy;

    if (g_view_mode == 0u) render_pause_map_and_deck(dk, def, pl);
    else                   render_pause_deck_cards(dk, pl);
    return 1u;
}
