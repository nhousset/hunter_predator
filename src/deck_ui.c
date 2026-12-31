/*
 * deck_ui.c — ARSENAL TACTIQUE : 4 Grandes Cartes 48x64 en Haut, 8 Mini-Icônes 16x16 en Bas & FIX Propre
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "deck_ui.h"
#include "deck.h"
#include "player.h"
#include "director.h"
#include "video.h"
#include "fix_hud.h"
#include "sound.h"
#include "crom_assets.h"

static u8  g_draft_open, g_draft_sel, g_draft_just_opened;
static u16 g_draft_tick;
static s8  g_prev_dx;

/* Coordonnées mesurées au pixel sur hd_deck_builder_screen (320x224) */
static const s16 k_card_cx[4]  = {  53, 127, 200, 273 };
static const u8  k_card_tx[4]  = {  5u, 14u, 23u, 32u };
static const s16 k_notch_cx[8] = {  36,  69, 103, 136, 183, 215, 248, 281 };
static const u8  k_notch_tx[8] = {  4u,  8u, 12u, 16u, 22u, 26u, 30u, 34u };

void deck_ui_init(void) {
    g_draft_open = 0u; g_draft_sel = 0u; g_draft_just_opened = 0u;
    g_draft_tick = 0u; g_prev_dx = 0;
}

u8 deck_ui_is_open(void) { return g_draft_open; }

void deck_ui_open(void) {
    g_draft_open = 1u; g_draft_just_opened = 1u;
    g_draft_sel = 0u;  g_draft_tick = 0u; g_prev_dx = 0;
    video_set_bg_enabled(0u);
    video_set_thermal_flash(PAL_MODE_DAY);
    video_purge_all_sprites_and_cache();
    sound_play_sfx(SND_SFX_UI_BLIP);
}

static void close_draft_to_gameplay(void) {
    const player_t *pl = player_get();
    g_draft_open = 0u;
    deck_close_draft();
    video_set_bg_enabled(1u);
    video_scroll_bg(pl->cam_x, pl->cam_y);
    video_set_thermal_flash(director_get_bg_pal_mode(0u));
    video_purge_all_sprites_and_cache();
    fix_hud_init_gameplay();
}

static void put_centered_on_black(u8 ty, u8 pal, const char *str) {
    u8 tx, len = 0u, x0;
    const char *p = str;
    for (tx = 3u; tx < 37u; tx++) fix_hud_put_tile(tx, ty, HUD_PAL_WHITE, HUD_GLYPH_BLACK_BG);
    while (*p != '\0' && len < 34u) { p++; len++; }
    x0 = (u8)((FIX_COLS - len) >> 1);
    for (tx = 0u; tx < len; tx++) {
        u8 ch = (u8)str[tx];
        fix_hud_put_tile((u8)(x0 + tx), ty, (ch == (u8)' ') ? HUD_PAL_WHITE : pal,
                         (ch == (u8)' ') ? HUD_GLYPH_BLACK_BG : ch);
    }
}

u8 deck_ui_update_and_render(const arcade_input_t *in) {
    const deck_state_t *dk = deck_get();
    u8 i, sel_card, sel_lv;
    s16 pulse;

    if (g_draft_open == 0u) return 0u;
    g_draft_tick++;

    if (g_draft_just_opened != 0u) {
        g_draft_just_opened = 0u;
        g_prev_dx = in->dx;
    } else {
        if (in->dx != 0 && in->dx != g_prev_dx) {
            g_draft_sel = (in->dx > 0) ? (u8)((g_draft_sel + 1u) & 3u) : (u8)((g_draft_sel + 3u) & 3u);
            sound_play_sfx(SND_SFX_UI_BLIP);
        }
        g_prev_dx = in->dx;

        if ((in->pressed & INPUT_BTN_B) != 0u) {
            if (deck_reroll_hand() == 0u) sound_play_sfx(SND_SFX_PREDATOR_CLICK);
        } else if (g_draft_tick > 6u &&
                   (((in->pressed & INPUT_BTN_A) != 0u) || ((in->sys_pressed & SYS_BTN_START) != 0u))) {
            deck_pick_hand_slot(g_draft_sel);
            sound_play_sfx(SND_SFX_SHOT_HEAVY);
            close_draft_to_gameplay();
            return 0u;
        }
    }

    video_set_bg_enabled(0u);
    video_discard_world_and_hud();
    for (i = 0u; i < 5u; i++) {
        (void)video_draw_asset((u16)(CROM_ID_UI_DECK_DRAFT_0 + i), (s16)((u16)i << 6), 0, 0u);
    }

    /* 1. UNIQUEMENT CARD_BIG_TILE (48x64 = 3x4 tuiles) dans les 4 grands cadres verticaux du haut ! */
    for (i = 0u; i < DECK_HAND_SIZE; i++) {
        u8 cid = dk->hand_card[i];
        u8 nlv = dk->hand_next_lv[i];
        u8 tx  = k_card_tx[i];
        (void)video_draw_asset(deck_get_big_asset(cid), (s16)(k_card_cx[i] - 24), 63, 0u);
        if (cid == CARD_RESCUE_HEAL) {
            fix_hud_puts(tx, 16u, HUD_PAL_GREEN, "+30P");
        } else if (dk->hand_is_new[i] != 0u) {
            fix_hud_puts(tx, 16u, HUD_PAL_CYAN, "NOUV");
        } else {
            fix_hud_puts(tx, 16u, (nlv >= DECK_MAX_LV) ? HUD_PAL_GREEN : HUD_PAL_GOLD, "LV.");
            fix_hud_put_tile((u8)(tx + 3u), 16u, (nlv >= DECK_MAX_LV) ? HUD_PAL_GREEN : HUD_PAL_GOLD,
                             (u8)((u8)'0' + nlv));
        }
    }

    /* 2. Curseur Doré ajouré mobile autour de la carte sélectionnée */
    pulse = ((g_draft_tick & 16u) != 0u) ? -1 : 0;
    video_set_pal_highlight(101u, (u8)((g_draft_tick & 8u) != 0u));
    (void)video_draw_asset(CROM_ID_DECK_CURSOR, (s16)(k_card_cx[g_draft_sel] - 32), (s16)(59 + pulse), 0u);

    /* 3. UNIQUEMENT CARD_MINI_TILE (16x16 = 1x1 tuile) dans les 8 petites encoches du bas (zéro '--' !) */
    for (i = 0u; i < 8u; i++) {
        u8 cid = (i < 4u) ? dk->wpn_id[i] : dk->pas_id[i - 4u];
        u8 clv = (i < 4u) ? dk->wpn_lv[i] : dk->pas_lv[i - 4u];
        u8 tx  = k_notch_tx[i];
        if (cid < DECK_CARD_COUNT && clv > 0u) {
            u8 syn = (i < 4u) ? deck_has_synergy(cid) : 0u;
            (void)video_draw_asset(deck_get_mini_asset(cid), (s16)(k_notch_cx[i] - 8), 167, 0u);
            fix_hud_put_tile(tx, 23u, syn ? HUD_PAL_GREEN : HUD_PAL_STEEL, syn ? HUD_GLYPH_STAR : (u8)'L');
            fix_hud_put_tile((u8)(tx + 1u), 23u, (clv >= DECK_MAX_LV) ? HUD_PAL_GREEN : HUD_PAL_GOLD,
                             (u8)((u8)'0' + clv));
        } else {
            fix_hud_puts(tx, 23u, HUD_PAL_WHITE, "  ");
        }
    }

    /* 4. Zone FIX unique propre tout en haut (ty=0..1) au-dessus d'ARSENAL TACTIQUE : Titre + Description */
    sel_card = dk->hand_card[g_draft_sel];
    sel_lv   = dk->hand_next_lv[g_draft_sel];
    {
        char top_hdr[35];
        const char *nm = deck_get_card_name(sel_card);
        u8 p = 0u;
        while (nm[p] != '\0' && p < 24u) { top_hdr[p] = nm[p]; p++; }
        if (sel_card < DECK_CARD_COUNT) {
            const char *tag = (dk->hand_is_new[g_draft_sel] != 0u) ? " [NOUV LV.1]" : " [PASSE LV.1]";
            u8 k = 0u;
            while (tag[k] != '\0' && p < 34u) {
                char c = tag[k++];
                if (c == '1') c = (char)('0' + sel_lv);
                top_hdr[p++] = c;
            }
        }
        top_hdr[p] = '\0';
        put_centered_on_black(0u, HUD_PAL_GOLD, top_hdr);
        put_centered_on_black(1u, HUD_PAL_CYAN, deck_get_card_desc(sel_card, sel_lv));
    }

    /* Option B : REPIOCH centrée dans l'espace libre ty=26 (tx=17..25) sans toucher STICK:CHOISIR ni A:EQUIPER */
    if (dk->reroll_avail != 0u) {
        fix_hud_puts(17u, 26u, ((g_draft_tick & 16u) != 0u) ? HUD_PAL_GOLD : HUD_PAL_CYAN, "B:REPIOCH");
    } else {
        fix_hud_puts(17u, 26u, HUD_PAL_DIM, "         ");
    }
    return 1u;
}
