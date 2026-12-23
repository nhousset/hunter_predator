/*
 * ui_pause_upg.c — Écran Pause AMELIORATIONS RECOLTEES (07_pause), Roulette & Largage 3 Médaillons
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "ui_pause_upg.h"
#include "hostages.h"
#include "hunt_xp.h"
#include "player.h"
#include "squad.h"
#include "video.h"
#include "fix_hud.h"
#include "sound.h"
#include "crom_assets.h"

static u8 g_pause_open;
static u8 g_cursor_idx;
static s8 g_p_dx, g_p_dy;
static u8 g_modal_was_drawn;

void ui_pause_init(void) {
    g_pause_open = 0u;
    g_cursor_idx = 0u;
    g_p_dx = 0;
    g_p_dy = 0;
    g_modal_was_drawn = 0u;
}

u8 ui_pause_is_open(void) { return g_pause_open; }

void ui_pause_open(void) {
    g_pause_open = 1u;
    g_p_dx = 0;
    g_p_dy = 0;
    video_set_bg_enabled(0u);
    fix_hud_clear();
    sound_push_overlay_bgm(BGM_PAUSE);
    sound_play_sfx(SND_SFX_UI_BLIP);
}

u8 ui_pause_update_and_render(const arcade_input_t *in) {
    static const s16 k_col_x[4] = { 32, 100, 168, 236 };
    static const s16 k_row_y[3] = { 58, 101, 145 };
    static const u8  k_fix_x[4] = {  3u, 12u, 20u, 29u };
    static const u8  k_fix_y[3] = { 11u, 17u, 22u };
    const hunt_state_t *ht = hunt_xp_get();
    const hero_def_t *def = squad_active_def();
    const player_t *pl = player_get();
    u8 i, r, c;

    if ((in->sys_pressed & SYS_BTN_START) != 0u) {
        g_pause_open = 0u;
        sound_play_sfx(SND_SFX_UI_BLIP);
        sound_pop_overlay_bgm();
        fix_hud_init_gameplay();
        return 0u;
    }

    if (in->dx != 0 && in->dx != g_p_dx) {
        g_cursor_idx = (in->dx > 0) ? ((g_cursor_idx + 1u >= UPG_COUNT) ? 0u : (u8)(g_cursor_idx + 1u))
                                    : ((g_cursor_idx == 0u) ? (u8)(UPG_COUNT - 1u) : (u8)(g_cursor_idx - 1u));
        sound_play_sfx(SND_SFX_UI_BLIP);
    }
    if (in->dy != 0 && in->dy != g_p_dy) {
        u8 nxt = (in->dy > 0) ? (u8)(g_cursor_idx + 4u) : (u8)(g_cursor_idx + 8u);
        if (nxt >= UPG_COUNT) nxt = (u8)(nxt - UPG_COUNT);
        g_cursor_idx = nxt;
        sound_play_sfx(SND_SFX_UI_BLIP);
    }
    g_p_dx = in->dx;
    g_p_dy = in->dy;

    /* 1. Draw full-screen 320x224 Multi-Palette hd_collected_upgrades panel */
    for (i = 0u; i < 5u; i++) {
        (void)video_draw_asset((u16)(CROM_ID_UI_PAUSE_0 + i), (s16)((u16)i << 6), 0, 0u);
    }

    /* 2. Active Commando Portrait inside top-left monitor + live PLAQUES count */
    (void)video_draw_asset(def->spr_port, 24, 15, 0u);
    fix_hud_put_u16(34u, 4u, HUD_PAL_GOLD, pl->dog_tags, 4u);

    /* 3. Render 12 Upgrade Slots (4x3): clean 48x48 medallions + LV.1..5 & Stars! */
    i = 0u;
    for (r = 0u; r < 3u; r++) {
        for (c = 0u; c < 4u; c++) {
            u8 lv = ht->levels[i];
            u8 tx = k_fix_x[c], ty = k_fix_y[r];
            u8 is_sel = (u8)(i == g_cursor_idx);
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

    /* 4. Live X/12 Active Upgrades counter, Hostage Radar & Selected Medallion info */
    fix_hud_put_u16(3u, 25u, HUD_PAL_GOLD, ht->active_upg_count, 2u);
    fix_hud_puts(5u, 25u, HUD_PAL_WHITE, "/12");
    fix_hud_puts(12u, 24u, HUD_PAL_GOLD, hunt_xp_get_title(g_cursor_idx));
    hostages_render_radar(250, 174);
    return 1u;
}

void ui_render_hunt_modal(void) {
    const hunt_state_t *ht = hunt_xp_get();
    u8 i;

    if (ht->modal_mode == MODAL_NONE) {
        if (g_modal_was_drawn != 0u) {
            g_modal_was_drawn = 0u;
            video_set_bg_enabled(1u);
            fix_hud_init_gameplay();
        }
        return;
    }

    if (g_modal_was_drawn != ht->modal_mode) {
        g_modal_was_drawn = ht->modal_mode;
        fix_hud_clear();
        if (ht->modal_mode == MODAL_CAPSULE_3) {
            video_set_bg_enabled(0u);
        }
    }

    if (ht->modal_mode == MODAL_ROULETTE) {
        /* 4-Frame Illuminated Roulette Frame (64x64) + Nested 48x48 Clean Medallion! */
        u8 landed = (u8)(ht->roul_timer >= 110u);
        u8 rf = landed ? (((ht->roul_timer & 4u) != 0u) ? 3u : 2u) : (u8)((ht->roul_timer >> 2) & 3u);
        u8 icon = landed ? ht->roul_winner : ht->roul_cur_icon;

        /* Opaque black/steel box (28 cols: tx=6..33, ty=5..22) cleared BEFORE every text write */
        fix_hud_fill_rect(6u, 5u, 28u, 18u, HUD_PAL_STEEL, HUD_GLYPH_BLACK_BG);
        fix_hud_draw_box(5u, 5u, 30u, 18u, landed ? HUD_PAL_GOLD : HUD_PAL_STEEL);
        fix_hud_puts(6u, 6u, HUD_PAL_GOLD, "                            ");
        fix_hud_puts_centered(6u, HUD_PAL_GOLD, "ROULETTE PALIER PREDATOR !");
        fix_hud_puts(6u, 8u, HUD_PAL_RED, "                            ");
        fix_hud_puts(11u, 8u, HUD_PAL_RED, "MENACE :");
        for (i = 0u; i < 5u; i++) {
            fix_hud_put_tile((u8)(20u + i), 8u, (i < ht->threat_skulls) ? HUD_PAL_RED : HUD_PAL_DIM, HUD_GLYPH_SKULL);
        }

        /* Draw 48x48 Medallion first, then 64x64 Hollow Illuminated Roulette Frame on top! */
        (void)video_draw_hud_asset((u16)(CROM_ID_UPG_ICON_0 + icon), 136, 84, 0u, 0u);
        (void)video_draw_hud_asset((u16)(CROM_ID_ROUL_FRAME_0 + rf), 128, 76, 0u, 0u);

        fix_hud_puts(6u, 19u, HUD_PAL_WHITE, "                            ");
        fix_hud_puts(6u, 20u, HUD_PAL_WHITE, "                            ");
        fix_hud_puts(6u, 21u, HUD_PAL_WHITE, "                            ");
        fix_hud_puts_centered(19u, landed ? HUD_PAL_GREEN : HUD_PAL_WHITE, hunt_xp_get_title(icon));
        if (landed != 0u) {
            fix_hud_puts_centered(20u, HUD_PAL_GOLD, hunt_xp_get_desc(icon));
            fix_hud_puts(12u, 21u, HUD_PAL_GREEN, "NIVEAU +1 -> LV.");
            fix_hud_put_tile(28u, 21u, HUD_PAL_GOLD, (u8)((u8)'0' + ht->levels[icon]));
        } else {
            fix_hud_puts_centered(21u, HUD_PAL_STEEL, "TIRAGE EN COURS...");
        }
    } else if (ht->modal_mode == MODAL_CAPSULE_3) {
        /* Rare Golden Capsule: Full-Screen 320x224 Multi-Palette LARGAGE TACTIQUE (3 Cards [A/B/C]) */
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
            u8 sel = (u8)(i == ht->cap_sel);
            u8 tx = k_card_tx[i];
            (void)video_draw_asset((u16)(CROM_ID_UPG_ICON_0 + uid), k_card_icon_x[i], 90, 0u);
            /* Short 10-char clipped title + target level inside each card */
            fix_hud_puts(tx, 18u, sel ? HUD_PAL_GREEN : HUD_PAL_GOLD, sel ? ">CHOIX<" : "       ");
            fix_hud_puts(tx, 19u, HUD_PAL_WHITE, "PASSER LV.");
            fix_hud_put_tile((u8)(tx + 10u), 19u, HUD_PAL_GOLD, (u8)((u8)'0' + next_lv));
        }
        fix_hud_puts_centered(25u, HUD_PAL_GOLD, hunt_xp_get_title(ht->cap_choices[ht->cap_sel]));
        fix_hud_puts_centered(26u, HUD_PAL_WHITE, hunt_xp_get_desc(ht->cap_choices[ht->cap_sel]));
    }
}
