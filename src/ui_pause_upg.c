/*
 * ui_pause_upg.c — Pause Tactique START (Grande Carte Donjon 4096x2048 + Bonus + 07_pause) & Roulette
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "ui_pause_upg.h"
#include "proc_map.h"
#include "hostages.h"
#include "hunt_xp.h"
#include "director.h"
#include "player.h"
#include "squad.h"
#include "video.h"
#include "fix_hud.h"
#include "sound.h"
#include "crom_assets.h"

static u8  g_pause_open, g_pause_just_opened, g_view_mode, g_cursor_idx, g_modal_was_drawn;
static u16 g_pause_tick;
static s8  g_p_dx, g_p_dy;

static const u8 k_map_y0[13] = { 0u, 11u, 21u, 32u, 43u, 53u, 64u, 75u, 85u, 96u, 107u, 117u, 128u };

void ui_pause_init(void) {
    g_pause_open = 0u; g_pause_just_opened = 0u; g_view_mode = 0u; g_cursor_idx = 0u;
    g_pause_tick = 0u; g_p_dx = 0; g_p_dy = 0; g_modal_was_drawn = 0u;
}

u8 ui_pause_is_open(void) { return g_pause_open; }

void ui_pause_open(void) {
    g_pause_open = 1u; g_pause_just_opened = 1u; g_view_mode = 0u;
    g_pause_tick = 0u; g_p_dx = 0; g_p_dy = 0;
    video_set_bg_enabled(0u);
    video_set_thermal_flash(PAL_MODE_DAY);
    video_purge_all_sprites_and_cache();
    sound_push_overlay_bgm(BGM_PAUSE);
    sound_play_sfx(SND_SFX_UI_BLIP);
}

static u8 wy_to_map_row(s16 wy) {
    s16 r;
    if (wy < 0) return 0u;
    r = (s16)(((s32)wy * 3) >> 9);
    return (r > 11) ? 11u : (u8)r;
}

static u8 wx_to_map_col(s16 wx) {
    s16 c;
    if (wx < 0) return 0u;
    c = (s16)(((s32)wx * 683) >> 16); /* wx / 96 exact sur 0..3071 -> 0..31 sans division ! */
    return (c > 31) ? 31u : (u8)c;
}

static u8 sample_quad_walkable(u16 tx0, u16 tx1, u16 ty0, u16 ty1, u8 *io_has_pool) {
    u16 ty, tx;
    u8 walk = 0u;
    for (ty = ty0; ty < ty1 && ty < WORLD_MAP_ROWS; ty++) {
        for (tx = tx0; tx < tx1 && tx < WORLD_MAP_COLS; tx++) {
            u8 a = g_metatile_attr[g_world_map[ty][tx]];
            if (a != TILE_SOLID && a != TILE_RAVINE) walk++;
            if (a == TILE_MUD || a == TILE_WATER) *io_has_pool = 1u;
        }
    }
    return (u8)(walk >= 4u);
}

static void render_tactical_dungeon_map(const player_t *pl) {
    const dungeon_info_t *di = proc_map_get_info();
    u8 map_tiles[12][32];
    u8 mr, mc, i;
    u8 br_row = wy_to_map_row(di->bridge_y);
    u8 locked = hostages_is_bridge_locked();

    /* 1. Sample 3072x2048 (192x128) 6-glade topology into 32x12 S-ROM radar tiles (6 metatiles/col) */
    for (mr = 0u; mr < 12u; mr++) {
        u16 y0 = k_map_y0[mr], y2 = k_map_y0[mr + 1u];
        u16 ym = (u16)((y0 + y2) >> 1);
        for (mc = 0u; mc < 32u; mc++) {
            if (mc == 19u) {
                map_tiles[mr][mc] = (mr == br_row) ? (locked ? HUD_MAP_BR_LOCK : HUD_MAP_BR_OPEN) : HUD_MAP_ABYSS;
            } else {
                u16 x0 = (u16)((u16)mc * 6u), xm = (u16)(x0 + 3u), x2 = (u16)(x0 + 6u);
                u8 pool = 0u, q = 0u;
                if (sample_quad_walkable(x0, xm, y0, ym, &pool) != 0u) q |= 1u;
                if (sample_quad_walkable(xm, x2, y0, ym, &pool) != 0u) q |= 2u;
                if (sample_quad_walkable(x0, xm, ym, y2, &pool) != 0u) q |= 4u;
                if (sample_quad_walkable(xm, x2, ym, y2, &pool) != 0u) q |= 8u;
                map_tiles[mr][mc] = (q == 15u && pool != 0u) ? HUD_MAP_POOL : (u8)(HUD_MAP_QUAD_BASE + q);
            }
        }
    }

    map_tiles[wy_to_map_row(di->boss_y)][wx_to_map_col(di->boss_x)] = HUD_MAP_BOSS;
    map_tiles[wy_to_map_row(di->heli_lz_y)][wx_to_map_col(di->heli_lz_x)] = HUD_MAP_LZ;

    if ((g_pause_tick & 16u) < 13u) {
        for (i = 0u; i < MAX_HOSTAGES; i++) {
            s16 hx = 0, hy = 0;
            if (hostages_get_caged_pos(i, &hx, &hy) != 0u) {
                u8 hc = wx_to_map_col(hx), hr = wy_to_map_row(hy);
                if (hc == 19u) hc = 18u;
                if (map_tiles[hr][hc] == HUD_MAP_HOSTAGE) {
                    if (hc > 1u && hc != 20u && map_tiles[hr][hc - 1u] != HUD_MAP_HOSTAGE) hc--;
                    else if (hc < 30u && hc != 18u) hc++;
                }
                map_tiles[hr][hc] = HUD_MAP_HOSTAGE;
            }
        }
    }

    if ((g_pause_tick & 8u) < 6u) {
        u8 pc = wx_to_map_col(pl->px), pr = wy_to_map_row(pl->py);
        if (pc != 19u || pr != br_row) map_tiles[pr][pc] = HUD_MAP_PLAYER;
    }

    for (mr = 0u; mr < 12u; mr++) {
        for (mc = 0u; mc < 32u; mc++) {
            fix_hud_put_tile((u8)(4u + mc), (u8)(6u + mr), HUD_PAL_MAP, map_tiles[mr][mc]);
        }
    }
}

static void render_pause_map_and_upgrades(const hunt_state_t *ht, const hero_def_t *def, const player_t *pl) {
    u8 obtained[UPG_COUNT];
    u8 n_obt = 0u, sel_slot = 0u, start_slot = 0u, i;

    for (i = 0u; i < 5u; i++) {
        (void)video_draw_asset((u16)(CROM_ID_UI_PAUSE_MAP_0 + i), (s16)((u16)i << 6), 0, 0u);
    }
    (void)video_draw_asset(def->spr_port, 22, 12, 0u);

    /* Header: CARTE TACTIQUE DES CLAIRIÈRES, OTAGES, PONT & PLQ:0000 */
    fix_hud_puts(10u, 2u, HUD_PAL_GOLD, "CARTE TACTIQUE CLAIRIÈRES");
    fix_hud_puts(9u, 4u, HUD_PAL_CYAN, "OTG:");
    fix_hud_put_tile(13u, 4u, HUD_PAL_CYAN, (u8)((u8)'0' + hostages_get_rescued()));
    fix_hud_put_tile(14u, 4u, HUD_PAL_WHITE, (u8)'/');
    fix_hud_put_tile(15u, 4u, HUD_PAL_GOLD, (u8)((u8)'0' + hostages_get_required()));
    fix_hud_puts(17u, 4u, hostages_is_bridge_locked() ? HUD_PAL_RED : HUD_PAL_GREEN,
                 hostages_is_bridge_locked() ? "PONT:FERMÉ" : "PONT:OUVERT");
    fix_hud_puts(29u, 4u, HUD_PAL_STEEL, "PLQ:");
    fix_hud_put_u16(33u, 4u, HUD_PAL_GOLD, pl->dog_tags, 4u);

    render_tactical_dungeon_map(pl);

    for (i = 0u; i < UPG_COUNT; i++) {
        if (ht->levels[i] > 0u) {
            if (i == g_cursor_idx) sel_slot = n_obt;
            obtained[n_obt++] = i;
        }
    }
    if (n_obt > 0u && ht->levels[g_cursor_idx] == 0u) {
        g_cursor_idx = obtained[0];
        sel_slot = 0u;
    }
    if (n_obt > 7u && sel_slot >= 4u) {
        start_slot = (u8)(sel_slot - 3u);
        if ((u8)(start_slot + 7u) > n_obt) start_slot = (u8)(n_obt - 7u);
    }

    fix_hud_puts(3u, 19u, HUD_PAL_STEEL, "BONUS:");
    fix_hud_put_u16(9u, 19u, HUD_PAL_GOLD, ht->active_upg_count, 2u);
    fix_hud_puts(11u, 19u, HUD_PAL_WHITE, "/12 ");
    fix_hud_puts(15u, 19u, HUD_PAL_GOLD, "                      ");
    fix_hud_puts(15u, 19u, HUD_PAL_GOLD, hunt_xp_get_title(g_cursor_idx));

    for (i = 0u; i < 7u; i++) {
        u8 idx = (u8)(start_slot + i);
        u8 tx = (u8)(3u + i * 5u);
        if (idx < n_obt) {
            u8 uid = obtained[idx];
            u8 lv = ht->levels[uid];
            u8 is_sel = (u8)(uid == g_cursor_idx);
            (void)video_draw_asset((u16)(CROM_ID_UPG_SM_0 + uid), (s16)(24 + (s16)i * 40), 160, 0u);
            fix_hud_puts(tx, 24u, is_sel ? HUD_PAL_GREEN : HUD_PAL_WHITE, is_sel ? ">LV" : " LV");
            fix_hud_put_tile((u8)(tx + 3u), 24u, HUD_PAL_GOLD, (u8)((u8)'0' + lv));
        } else {
            fix_hud_puts(tx, 24u, HUD_PAL_DIM, " -- ");
        }
    }
    fix_hud_puts_centered(26u, HUD_PAL_STEEL, "[START] REPRENDRE   [B] GRILLE 12 BONUS");
}

static void render_pause_full_grid(const hunt_state_t *ht, const hero_def_t *def, const player_t *pl) {
    static const s16 k_col_x[4] = { 32, 100, 168, 236 };
    static const s16 k_row_y[3] = { 58, 101, 145 };
    static const u8  k_fix_x[4] = {  3u, 12u, 20u, 29u };
    static const u8  k_fix_y[3] = { 11u, 17u, 22u };
    u8 i = 0u, r, c;

    for (c = 0u; c < 5u; c++) {
        (void)video_draw_asset((u16)(CROM_ID_UI_PAUSE_0 + c), (s16)((u16)c << 6), 0, 0u);
    }
    (void)video_draw_asset(def->spr_port, 24, 15, 0u);
    fix_hud_puts(30u, 4u, HUD_PAL_STEEL, "PLQ:");
    fix_hud_put_u16(34u, 4u, HUD_PAL_GOLD, pl->dog_tags, 4u);

    for (r = 0u; r < 3u; r++) {
        for (c = 0u; c < 4u; c++) {
            u8 lv = ht->levels[i], tx = k_fix_x[c], ty = k_fix_y[r], is_sel = (u8)(i == g_cursor_idx);
            if (lv > 0u) {
                u8 s;
                (void)video_draw_asset((u16)(CROM_ID_UPG_ICON_0 + i), k_col_x[c], k_row_y[r], 0u);
                fix_hud_puts(tx, ty, is_sel ? HUD_PAL_GOLD : HUD_PAL_WHITE, "LV");
                fix_hud_put_tile((u8)(tx + 2u), ty, HUD_PAL_GOLD, (u8)((u8)'0' + lv));
                for (s = 0u; s < lv && s < 4u; s++) {
                    fix_hud_put_tile((u8)(tx + 4u + s), ty, HUD_PAL_GREEN, HUD_GLYPH_STAR);
                }
            } else {
                fix_hud_puts(tx, ty, is_sel ? HUD_PAL_GOLD : HUD_PAL_DIM, is_sel ? ">VERR.< " : "        ");
            }
            i++;
        }
    }
    fix_hud_put_u16(3u, 25u, HUD_PAL_GOLD, ht->active_upg_count, 2u);
    fix_hud_puts(5u, 25u, HUD_PAL_WHITE, "/12");
    fix_hud_puts(10u, 24u, HUD_PAL_GOLD, hunt_xp_get_title(g_cursor_idx));
    fix_hud_puts(10u, 26u, HUD_PAL_STEEL, "[B] CARTE   [START] JEU");
}

u8 ui_pause_update_and_render(const arcade_input_t *in) {
    const hunt_state_t *ht = hunt_xp_get();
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
        u8 step;
        for (step = 0u; step < UPG_COUNT; step++) {
            g_cursor_idx = (in->dx > 0)
                ? ((g_cursor_idx + 1u >= UPG_COUNT) ? 0u : (u8)(g_cursor_idx + 1u))
                : ((g_cursor_idx == 0u) ? (u8)(UPG_COUNT - 1u) : (u8)(g_cursor_idx - 1u));
            if (g_view_mode != 0u || ht->levels[g_cursor_idx] > 0u) break;
        }
        sound_play_sfx(SND_SFX_UI_BLIP);
    }
    if (g_view_mode != 0u && in->dy != 0 && in->dy != g_p_dy) {
        u8 nxt = (in->dy > 0) ? (u8)(g_cursor_idx + 4u) : (u8)(g_cursor_idx + 8u);
        if (nxt >= UPG_COUNT) nxt = (u8)(nxt - UPG_COUNT);
        g_cursor_idx = nxt;
        sound_play_sfx(SND_SFX_UI_BLIP);
    }
    g_p_dx = in->dx; g_p_dy = in->dy;

    if (g_view_mode == 0u) render_pause_map_and_upgrades(ht, def, pl);
    else                   render_pause_full_grid(ht, def, pl);
    return 1u;
}

static u8 wrap_upg12(s16 idx) {
    while (idx < 0) idx = (s16)(idx + (s16)UPG_COUNT);
    while (idx >= (s16)UPG_COUNT) idx = (s16)(idx - (s16)UPG_COUNT);
    return (u8)idx;
}

static void wipe_and_center_row(u8 ty, u8 pal, const char *str) {
    fix_hud_puts(3u, ty, HUD_PAL_STEEL, "                                  ");
    if (str != (const char *)0 && str[0] != '\0') fix_hud_puts_centered(ty, pal, str);
}

void ui_close_hunt_modal_to_gameplay(void) {
    const player_t *pl = player_get();
    g_modal_was_drawn = 0u;
    video_set_bg_enabled(1u);
    video_scroll_bg(pl->cam_x, pl->cam_y);
    video_set_thermal_flash(director_get_bg_pal_mode(0u));
    video_purge_all_sprites_and_cache();
    fix_hud_init_gameplay();
}

void ui_render_hunt_modal(void) {
    const hunt_state_t *ht = hunt_xp_get();
    u8 i;

    if (ht->modal_mode == MODAL_NONE) {
        if (g_modal_was_drawn != 0u) ui_close_hunt_modal_to_gameplay();
        return;
    }

    if (g_modal_was_drawn != ht->modal_mode) {
        g_modal_was_drawn = ht->modal_mode;
        video_set_bg_enabled(0u);
        video_set_thermal_flash(PAL_MODE_DAY);
        video_purge_all_sprites_and_cache();
    }
    video_set_bg_enabled(0u);
    video_discard_world_and_hud();

    if (ht->modal_mode == MODAL_ROULETTE) {
        static const s8 k_slot_off[5] = { -2, -1, 0, 1, 2 };
        static const s16 k_base_cx[5] = { 48, 104, 160, 216, 272 };
        u8 landed = (u8)(ht->roul_steps_left == 0u);
        u8 rf = landed ? (((ht->roul_timer & 4u) != 0u) ? 3u : 2u) : (u8)((ht->roul_timer >> 2) & 3u);
        s16 slide_dx = (s16)(((u16)ht->roul_slide_px * 19u) >> 4);
        u8 focus_icon = (ht->roul_slide_px >= 26u)
                        ? wrap_upg12((s16)ht->roul_cur_icon + 1)
                        : ht->roul_cur_icon;

        /* 1. Châssis acier riveté plein écran 320x224 en sprites SCB (ZÉRO dalle FIX noire opaque au-dessus !) */
        for (i = 0u; i < 5u; i++) {
            (void)video_draw_asset((u16)(CROM_ID_UI_HQ_0 + i), (s16)((u16)i << 6), 0, 0u);
        }
        (void)video_draw_asset(squad_active_def()->spr_port, 24, 15, 0u);
        fix_hud_put_u16(34u, 4u, HUD_PAL_GOLD, player_get()->dog_tags, 4u);

        fix_hud_puts(10u, 2u, HUD_PAL_GOLD, "ROULETTE PALIER");
        fix_hud_puts(10u, 4u, HUD_PAL_RED,  "MENACE :");
        for (i = 0u; i < 5u; i++) {
            fix_hud_put_tile((u8)(19u + i), 4u, (i < ht->threat_skulls) ? HUD_PAL_RED : HUD_PAL_DIM, HUD_GLYPH_SKULL);
        }
        fix_hud_puts_centered(8u, HUD_PAL_GOLD, "ROULETTE PALIER PREDATOR !");

        /* 2. Roue / Carrousel horizontal animé de 5 médaillons clippé dans l'écran [22..298] */
        for (i = 0u; i < 5u; i++) {
            u8 uid = wrap_upg12((s16)ht->roul_cur_icon + (s16)k_slot_off[i]);
            s16 cx = (s16)(k_base_cx[i] - slide_dx);
            s16 dist_c = (cx >= 160) ? (s16)(cx - 160) : (s16)(160 - cx);
            if (dist_c <= 26) {
                if (cx >= 44 && cx <= 276) {
                    (void)video_draw_asset((u16)(CROM_ID_UPG_ICON_0 + uid), (s16)(cx - 24), 88, 0u);
                }
            } else if (cx >= 36 && cx <= 284) {
                (void)video_draw_asset((u16)(CROM_ID_UPG_SM_0 + uid), (s16)(cx - 16), 96, 0u);
            }
        }

        /* Cadre doré électrique / lauriers Predator 64x64 + flèche indicatrice au centre (X=160, Y=112) */
        (void)video_draw_asset((u16)(CROM_ID_ROUL_FRAME_0 + rf), 128, 80, 0u);
        (void)video_draw_asset(CROM_ID_HUD_ARR_S_GREEN, 152, 68, 0u);

        /* 3. Libellés français nettoyés à chaque frame (zéro chevauchement avec TIRAGE EN COURS...) */
        wipe_and_center_row(19u, landed ? HUD_PAL_GREEN : HUD_PAL_WHITE, hunt_xp_get_title(focus_icon));
        wipe_and_center_row(20u, landed ? HUD_PAL_GOLD  : HUD_PAL_STEEL, hunt_xp_get_desc(focus_icon));

        if (landed != 0u) {
            u8 new_lv = ht->levels[ht->roul_winner];
            char lv_line[27] = "BONUS REMPORTE : NIVEAU 1/5";
            lv_line[24] = (char)('0' + ((new_lv <= 5u && new_lv > 0u) ? new_lv : 1u));
            lv_line[26] = '\0';
            wipe_and_center_row(22u, HUD_PAL_CYAN, "                          ");
            fix_hud_puts(7u, 22u, HUD_PAL_GREEN, "BONUS REMPORTE : NIVEAU ");
            fix_hud_put_tile(31u, 22u, HUD_PAL_GOLD, (u8)lv_line[24]);
            fix_hud_puts(32u, 22u, HUD_PAL_WHITE, "/5");
            wipe_and_center_row(25u, ((ht->roul_timer & 16u) == 0u) ? HUD_PAL_GOLD : HUD_PAL_GREEN,
                                "[A / B / START] REPRENDRE COMBAT");
        } else {
            wipe_and_center_row(22u, ((ht->roul_timer & 8u) == 0u) ? HUD_PAL_GOLD : HUD_PAL_WHITE,
                                "TIRAGE EN COURS...");
            wipe_and_center_row(25u, HUD_PAL_STEEL, "[A / B] ARRETER LA ROUE");
        }
    } else if (ht->modal_mode == MODAL_CAPSULE_3) {
        static const s16 k_card_icon_x[3] = { 39, 136, 233 };
        static const u8  k_card_tx[3]     = {  3u, 15u, 27u };
        for (i = 0u; i < 5u; i++) {
            (void)video_draw_asset((u16)(CROM_ID_UI_DROP_0 + i), (s16)((u16)i << 6), 0, 0u);
        }
        (void)video_draw_asset(squad_active_def()->spr_port, 16, 12, 0u);
        fix_hud_put_u16(34u, 4u, HUD_PAL_GOLD, player_get()->dog_tags, 4u);

        for (i = 0u; i < 3u; i++) {
            u8 uid = ht->cap_choices[i];
            u8 next_lv = (u8)((ht->levels[uid] < UPG_MAX_LV) ? (ht->levels[uid] + 1u) : UPG_MAX_LV);
            u8 sel = (u8)(i == ht->cap_sel), tx = k_card_tx[i];
            (void)video_draw_asset((u16)(CROM_ID_UPG_ICON_0 + uid), k_card_icon_x[i], 90, 0u);
            fix_hud_puts(tx, 18u, sel ? HUD_PAL_GREEN : HUD_PAL_GOLD, sel ? ">CHOIX<" : "       ");
            fix_hud_puts(tx, 19u, HUD_PAL_WHITE, "PASSER LV.");
            fix_hud_put_tile((u8)(tx + 10u), 19u, HUD_PAL_GOLD, (u8)((u8)'0' + next_lv));
        }
        wipe_and_center_row(25u, HUD_PAL_GOLD,  hunt_xp_get_title(ht->cap_choices[ht->cap_sel]));
        wipe_and_center_row(26u, HUD_PAL_WHITE, hunt_xp_get_desc(ht->cap_choices[ht->cap_sel]));
    }
}
