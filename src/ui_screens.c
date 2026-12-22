/*
 * ui_screens.c — Écrans Multi-Palettes 320x224 : Titre HD, Comment Jouer, QG, Cigare & Classement
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "ui_screens.h"
#include "video.h"
#include "fix_hud.h"
#include "rpg_save.h"
#include "player.h"
#include "squad.h"
#include "director.h"
#include "hunt_xp.h"
#include "sound.h"
#include "crom_assets.h"

static u8   g_scr;
static u16  g_scr_timer;
static u8   g_htp_from_start;
static s8   g_prev_dx, g_prev_dy;
static u8   g_diff_sel, g_qg_branch, g_qg_tier, g_init_pos;
static char g_initials[3];

static u8 stick_edge_y(s8 dy) { u8 h = (u8)(dy != 0 && dy != g_prev_dy); g_prev_dy = dy; return h; }
static u8 stick_edge_x(s8 dx) { u8 h = (u8)(dx != 0 && dx != g_prev_dx); g_prev_dx = dx; return h; }
static u8 wrap3_move(u8 v, s8 d) { return (d < 0) ? ((v == 0u) ? 2u : (u8)(v - 1u)) : ((v >= 2u) ? 0u : (u8)(v + 1u)); }

static void enter_screen(u8 next_scr) {
    g_scr = next_scr; g_scr_timer = 0u;
    if (next_scr != SCR_GAMEPLAY && next_scr != SCR_ATTRACT_DEMO) {
        video_set_bg_enabled(0u);
        video_set_thermal_flash(PAL_MODE_DAY);
        fix_hud_clear();
    }
    if (next_scr == SCR_CUT_GAMEOVER) {
        sound_play_bgm(BGM_STOP);
        sound_play_sfx(SND_SFX_LOG_EXPLODE);
    } else if (next_scr == SCR_CUT_TRUE_END || next_scr == SCR_LOOP_CLEAR) {
        sound_play_bgm(BGM_VICTORY);
    } else if (next_scr != SCR_GAMEPLAY && next_scr != SCR_ATTRACT_DEMO && next_scr != SCR_CUT_BRIEFING) {
        sound_play_bgm(BGM_MENU);
    }
}

void ui_screens_init(void) {
    g_diff_sel = DIFF_RECRUIT; g_htp_from_start = 0u;
    g_qg_branch = 0u; g_qg_tier = 0u; g_init_pos = 0u;
    g_initials[0] = 'D'; g_initials[1] = 'U'; g_initials[2] = 'T';
    g_prev_dx = 0; g_prev_dy = 0;
    enter_screen(SCR_TITLE);
}

u8 ui_screens_get_state(void) { return g_scr; }

static void draw_fullscreen_320(u16 base_id) {
    u8 i;
    for (i = 0u; i < 5u; i++) {
        (void)video_draw_asset((u16)(base_id + i), (s16)((u16)i << 6), 0, 0u);
    }
}

static void draw_cutscene_vignette_256(u16 base_id) {
    u8 i;
    for (i = 0u; i < 4u; i++) {
        (void)video_draw_asset((u16)(base_id + i), (s16)(32 + ((u16)i << 6)), 16, 0u);
    }
}

/* Écran Animé COMMENT JOUER (360f = 6s, style Metal Slug : Stick 4 dir. puis Boutons A/B/C) */
static void render_how_to_play_metal_slug(void) {
    static const s16 top_xs[3]  = { 0, 96, 224 };
    static const s16 col_xs[5]  = { 0, 80, 144, 192, 256 };
    static const u16 btn_spr[3] = { CROM_ID_HTP_BTN_A_DOWN, CROM_ID_HTP_BTN_B_DOWN, CROM_ID_HTP_BTN_C_DOWN };
    static const u16 hi_top[3]  = { CROM_ID_HTP_HI_A_TOP,   CROM_ID_HTP_HI_B_TOP,   CROM_ID_HTP_HI_C_TOP };
    static const u16 hi_bot[3]  = { CROM_ID_HTP_HI_A_BOT,   CROM_ID_HTP_HI_B_BOT,   CROM_ID_HTP_HI_C_BOT };
    static const s16 btn_xs[3]  = { 84, 140, 196 };
    static const s16 hi_xs[3]   = { 80, 128, 192 };
    u8 i; u16 t = g_scr_timer;

    for (i = 0u; i < 3u; i++) (void)video_draw_asset((u16)(CROM_ID_UI_HTP_TOP_0 + i), top_xs[i], 0, 0u);
    for (i = 0u; i < 5u; i++) (void)video_draw_asset((u16)(CROM_ID_UI_HTP_COL_0 + i), col_xs[i], 80, 0u);

    if (t < 90u) {
        u16 stick_spr = (t < 22u) ? CROM_ID_HTP_STICK_LEFT : ((t < 45u) ? CROM_ID_HTP_STICK_UP :
                        ((t < 68u) ? CROM_ID_HTP_STICK_RIGHT : CROM_ID_HTP_STICK_DOWN));
        (void)video_draw_asset(stick_spr, 24, 126, 0u);
        video_set_pal_highlight(75u, (u8)((t & 8u) == 0u));
        if (g_htp_from_start != 0u && (t == 2u || t == 23u || t == 46u || t == 69u)) sound_play_sfx(SND_SFX_UI_BLIP);
    } else {
        u8 ph = (t < 180u) ? 0u : ((t < 270u) ? 1u : 2u);
        u16 sub = (u16)(t - (u16)(90u * (u16)(ph + 1u)));
        u8 down = (u8)(sub < 36u || (sub >= 48u && sub < 82u));
        if (down != 0u) (void)video_draw_asset(btn_spr[ph], btn_xs[ph], 120, 0u);
        if ((sub & 8u) == 0u) {
            (void)video_draw_asset(hi_top[ph], hi_xs[ph], 88, 0u);
            (void)video_draw_asset(hi_bot[ph], hi_xs[ph], 176, 0u);
        }
        video_set_pal_highlight((u8)(76u + ph), down);
        if (g_htp_from_start != 0u && (sub == 0u || sub == 48u)) sound_play_sfx(SND_SFX_UI_BLIP);
    }
    if ((t & 16u) == 0u) (void)video_draw_asset(CROM_ID_HTP_PROMPT_FR, 64, 208, 0u);
}

static void render_ranking_table(u8 is_attract) {
    static const u8 k_row_ty[5] = { 10u, 13u, 15u, 18u, 20u };
    const SaveData *sv = rpg_get_save();
    u8 i;

    draw_fullscreen_320(CROM_ID_UI_HISCORE_0);
    for (i = 0u; i < HIGHSCORE_COUNT; i++) {
        u8 ry = k_row_ty[i];
        u8 pal = (i == 0u) ? HUD_PAL_GOLD : ((i == 1u) ? HUD_PAL_GREEN : HUD_PAL_WHITE);
        char ini[4] = { sv->top5[i].initials[0], sv->top5[i].initials[1], sv->top5[i].initials[2], '\0' };
        fix_hud_put_tile(4u, ry, pal, (u8)'0');
        fix_hud_put_tile(5u, ry, pal, (u8)((u8)'1' + i));
        fix_hud_puts(9u, ry, pal, ini);
        fix_hud_put_u32_7(15u, ry, pal, sv->top5[i].score);
        fix_hud_puts(24u, ry, pal, "BOUCLE");
        fix_hud_put_u16(31u, ry, pal, sv->top5[i].loop_reached, 1u);
    }
    if (is_attract == 0u) {
        fix_hud_puts_centered(23u, HUD_PAL_GREEN, "[A] CAMP QG   [START] ÉCRAN-TITRE");
    }
}

static void render_qg_skill_tree(void) {
    static const char *const br_names[3] = { "SURVIE  ", "ARSENAL ", "GUÉRILLA" };
    const SaveData *sv = rpg_get_save();
    const run_meta_t *rm = rpg_get_run();
    u8 b, t, sel_id = (u8)(g_qg_branch * 3u + g_qg_tier);

    draw_fullscreen_320(CROM_ID_UI_HQ_0);
    (void)video_draw_asset(CROM_ID_DUTCH_PORT, 24, 15, 0u);
    fix_hud_puts(11u, 2u, HUD_PAL_GOLD, "CAMP DE BASE QG");
    fix_hud_puts(10u, 4u, HUD_PAL_STEEL, "ARBRE TACTIQUE 3X3");
    fix_hud_put_u16(34u, 4u, HUD_PAL_GOLD, sv->total_dog_tags, 4u);

    fix_hud_puts(4u, 8u, HUD_PAL_STEEL, "BRANCHE   NV1:12   NV2:25   NV3:40");
    for (b = 0u; b < 3u; b++) {
        u8 ry = (u8)(10u + (b * 3u));
        fix_hud_puts(3u, ry, (b == g_qg_branch) ? HUD_PAL_GOLD : HUD_PAL_WHITE, br_names[b]);
        for (t = 0u; t < 3u; t++) {
            u8 sid = (u8)(b * 3u + t), owned = rpg_has_skill(sid);
            u8 is_cur = (u8)(b == g_qg_branch && t == g_qg_tier);
            u8 pal = is_cur ? HUD_PAL_GOLD : (owned ? HUD_PAL_GREEN : HUD_PAL_DIM);
            fix_hud_puts((u8)(13u + (t * 8u)), ry, pal,
                         is_cur ? (owned ? ">ACQUIS<" : ">ACHAT< ") : (owned ? "[ACQUIS]" : " [----] "));
        }
    }

    fix_hud_puts(4u, 19u, HUD_PAL_GOLD,  rpg_get_skill_title(sel_id));
    fix_hud_puts(4u, 21u, HUD_PAL_WHITE, rpg_get_skill_desc(sel_id));
    if (rpg_has_skill(sel_id) != 0u)          fix_hud_puts(4u, 22u, HUD_PAL_GREEN, "ÉTAT : COMPÉTENCE ACQUISE (SAUVÉE)");
    else if (rpg_can_buy_skill(sel_id) != 0u) fix_hud_puts(4u, 22u, HUD_PAL_GOLD,  "[BOUTON A] DÉBLOQUER COMPÉTENCE");
    else                                      fix_hud_puts(4u, 22u, HUD_PAL_RED,   "PLAQUES OU NIVEAU PRÉCÉDENT REQUIS");

    fix_hud_puts(3u, 25u, HUD_PAL_GREEN, "BOUCLE");
    fix_hud_put_u16(10u, 25u, HUD_PAL_GOLD, rm->current_loop, 1u);
    fix_hud_puts(14u, 25u, ((g_scr_timer & 16u) != 0u) ? HUD_PAL_GREEN : HUD_PAL_GOLD,
                 "[START] LANCER MISSION");
}

u8 ui_screens_handle_draft_modal(const arcade_input_t *in) {
    (void)in;
    return 0u;
}

void ui_screens_on_loop_victory(void) {
    rpg_bank_run_dog_tags();
    player_add_score32(rpg_calc_score(20000u, 1u, 0u));
    enter_screen(SCR_CUT_TRUE_END);
}

void ui_screens_on_game_over(void) {
    rpg_bank_run_dog_tags();
    enter_screen(SCR_CUT_GAMEOVER);
}

u8 ui_screens_tick_attract_demo(const arcade_input_t *real_in, arcade_input_t *out_ai_in) {
    static const s8 pat_dx[8] = {  0,  1,  1,  0, -1, -1,  0,  1 };
    static const s8 pat_dy[8] = { -1, -1,  0,  1,  1,  0, -1,  0 };
    u8 seg;
    g_scr_timer++;
    if ((real_in->sys_pressed & SYS_BTN_START) != 0u || (real_in->pressed & INPUT_BTN_A) != 0u) {
        sound_play_sfx(SND_SFX_UI_BLIP);
        g_htp_from_start = 1u;
        enter_screen(STATE_HOW_TO_PLAY);
        return 1u;
    }
    if (g_scr_timer >= 540u) { enter_screen(SCR_TITLE); return 1u; }
    seg = (u8)((g_scr_timer >> 6) & 7u);
    out_ai_in->dx = pat_dx[seg]; out_ai_in->dy = pat_dy[seg];
    out_ai_in->held = ((g_scr_timer & 127u) > 104u) ? INPUT_BTN_A : 0u;
    out_ai_in->pressed = ((g_scr_timer & 63u) == 32u) ? INPUT_BTN_B : 0u;
    out_ai_in->released = 0u; out_ai_in->sys_held = 0u; out_ai_in->sys_pressed = 0u;
    return 0u;
}

void ui_screens_draw_attract_overlay(void) {
    fix_hud_puts_centered(24u, ((g_scr_timer & 16u) != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD,
                          "DÉMO ARCADE - APPUYEZ SUR START");
}

u8 ui_screens_update_and_render(const arcade_input_t *in) {
    u8 start_or_a = (u8)(((in->sys_pressed & SYS_BTN_START) != 0u) || ((in->pressed & INPUT_BTN_A) != 0u));
    g_scr_timer++;

    if (g_scr == SCR_TITLE) {
        draw_fullscreen_320(CROM_ID_UI_TITLE_0);
        if ((g_scr_timer & 16u) != 0u) {
            (void)video_draw_asset(CROM_ID_UI_TITLE_BLINK_MASK, 88, 196, 0u);
        }
        fix_hud_puts(1u, 0u, HUD_PAL_STEEL, "RECORD:");
        fix_hud_put_u32_7(8u, 0u, HUD_PAL_GOLD, rpg_get_high_score());
        fix_hud_puts(26u, 0u, HUD_PAL_GREEN, "PLAQUES:");
        fix_hud_put_u16(34u, 0u, HUD_PAL_GOLD, rpg_get_save()->total_dog_tags, 4u);

        if (start_or_a != 0u) { sound_play_sfx(SND_SFX_UI_BLIP); g_htp_from_start = 1u; enter_screen(STATE_HOW_TO_PLAY); }
        else if (g_scr_timer >= 600u) { g_htp_from_start = 0u; enter_screen(STATE_HOW_TO_PLAY); }
    } else if (g_scr == STATE_HOW_TO_PLAY) {
        render_how_to_play_metal_slug();
        if (g_scr_timer > 6u && start_or_a != 0u) { sound_play_sfx(SND_SFX_SHOT_M16); enter_screen(SCR_DIFFICULTY); }
        else if (g_scr_timer >= 360u) {
            if (g_htp_from_start != 0u) { sound_play_sfx(SND_SFX_UI_BLIP); enter_screen(SCR_DIFFICULTY); }
            else enter_screen(SCR_ATTRACT_RANK);
        }
    } else if (g_scr == SCR_ATTRACT_RANK) {
        render_ranking_table(1u);
        if (start_or_a != 0u) { sound_play_sfx(SND_SFX_UI_BLIP); g_htp_from_start = 1u; enter_screen(STATE_HOW_TO_PLAY); }
        else if (g_scr_timer >= 360u) {
            rpg_start_run(DIFF_COMMANDO); enter_screen(SCR_ATTRACT_DEMO); sound_play_bgm(BGM_JUNGLE);
            return UI_REQ_NEW_RUN;
        }
    } else if (g_scr == SCR_DIFFICULTY) {
        static const char *const d_titles[3] = {
            "RECRUE     (BOUCLE 1 - SCORE X1)",
            "COMMANDO   (BOUCLE 2 - SCORE X2)",
            "PRÉDATEUR  (BOUCLE 3 - SCORE X4)"
        };
        static const char *const d_sub[3] = {
            "VISÉE 1.6S | BOUE 12S | 360+ PALMIERS",
            "VISÉE 1.1S | BOUE  9S | MEUTE ACCRUE ",
            "VISÉE 0.7S | BOUE  6S | TRAQUE TOTALE"
        };
        u8 i;
        if (stick_edge_y(in->dy) != 0u) { g_diff_sel = wrap3_move(g_diff_sel, in->dy); sound_play_sfx(SND_SFX_UI_BLIP); }
        draw_fullscreen_320(CROM_ID_UI_HQ_0);
        (void)video_draw_asset(CROM_ID_DUTCH_PORT, 24, 15, 0u);
        fix_hud_puts(10u, 3u, HUD_PAL_GOLD, "DIFFICULTÉ DE MISSION");
        for (i = 0u; i < 3u; i++) {
            u8 ry = (u8)(9u + (i * 5u)), sel = (u8)(i == g_diff_sel);
            fix_hud_put_tile(3u, ry, HUD_PAL_GREEN, sel ? HUD_GLYPH_ARR_RIGHT : (u8)' ');
            fix_hud_puts(5u, ry, sel ? HUD_PAL_GREEN : HUD_PAL_WHITE, d_titles[i]);
            fix_hud_puts(3u, (u8)(ry + 2u), sel ? HUD_PAL_GOLD : HUD_PAL_STEEL, d_sub[i]);
        }
        fix_hud_puts_centered(25u, HUD_PAL_GREEN, "[A / START] CONFIRMER LA DIFFICULTÉ");
        if (g_scr_timer > 8u && start_or_a != 0u) {
            sound_play_sfx(SND_SFX_UI_BLIP);
            rpg_start_run(g_diff_sel);
            enter_screen(SCR_QG_RPG);
        }
    } else if (g_scr == SCR_QG_RPG) {
        if (stick_edge_y(in->dy) != 0u) { g_qg_branch = wrap3_move(g_qg_branch, in->dy); sound_play_sfx(SND_SFX_UI_BLIP); }
        if (stick_edge_x(in->dx) != 0u) { g_qg_tier   = wrap3_move(g_qg_tier,   in->dx); sound_play_sfx(SND_SFX_UI_BLIP); }
        if ((in->pressed & INPUT_BTN_A) != 0u) (void)rpg_buy_skill((u8)(g_qg_branch * 3u + g_qg_tier));
        render_qg_skill_tree();
        if ((in->sys_pressed & SYS_BTN_START) != 0u) { sound_play_sfx(SND_SFX_UI_BLIP); enter_screen(SCR_CUT_BRIEFING); }
    } else if (g_scr == SCR_CUT_BRIEFING) {
        draw_cutscene_vignette_256(CROM_ID_UI_CUT_ARM_0);
        fix_hud_puts_centered(0u, HUD_PAL_GOLD, "BRIEFING D'INSERTION - VAL VERDE");
        fix_hud_draw_box(2u, 17u, 36u, 8u, HUD_PAL_GREEN);
        fix_hud_puts(4u, 18u, HUD_PAL_GOLD, "DUTCH & DILLON :");
        fix_hud_puts(4u, 20u, HUD_PAL_WHITE, "FRANCHISSEZ LE PONT DE LA CREVASSE,");
        fix_hud_puts(4u, 21u, HUD_PAL_WHITE, "CHASSEZ LES PRÉDATEURS ET REJOIGNEZ");
        fix_hud_puts(4u, 22u, HUD_PAL_WHITE, "LE HUEY D'EXTRACTION À L'EST !");
        fix_hud_puts_centered(26u, HUD_PAL_GOLD, "[A / START] LARGAGE DANS LE DONJON");
        if ((g_scr_timer > 12u && start_or_a != 0u) || g_scr_timer >= 420u) {
            enter_screen(SCR_GAMEPLAY);
            sound_play_bgm(BGM_JUNGLE);
            return UI_REQ_NEW_RUN;
        }
    } else if (g_scr == SCR_CUT_TRUE_END || g_scr == SCR_LOOP_CLEAR) {
        const player_t *pl = player_get();
        draw_cutscene_vignette_256(CROM_ID_UI_CUT_CIGAR_0);
        fix_hud_puts_centered(0u, HUD_PAL_GOLD, "EXTRACTION RÉUSSIE - VICTOIRE !");
        fix_hud_draw_box(2u, 17u, 36u, 8u, HUD_PAL_GOLD);
        fix_hud_puts_centered(18u, HUD_PAL_GREEN, "DUTCH ALLUME SON CIGARE À L'AUBE !");
        fix_hud_puts(5u, 20u, HUD_PAL_WHITE, "SCORE ACTUEL    :");
        fix_hud_put_u32_7(24u, 20u, HUD_PAL_GOLD, pl->score);
        fix_hud_puts(5u, 22u, HUD_PAL_STEEL, "AMÉLIORATIONS   :");
        fix_hud_put_u16(24u, 22u, HUD_PAL_GREEN, hunt_xp_get()->active_upg_count, 2u);
        fix_hud_puts(26u, 22u, HUD_PAL_WHITE, "/12 CONSERVÉES");
        fix_hud_puts_centered(25u, HUD_PAL_GREEN, "[A/START] BOUCLE +1   [B] CLASSEMENT");
        if (g_scr_timer > 20u) {
            if ((in->pressed & INPUT_BTN_B) != 0u) {
                g_init_pos = 0u;
                enter_screen((rpg_qualifies_highscore(pl->score) != 0u) ? SCR_NAME_ENTRY : SCR_RANKING);
            } else if (start_or_a != 0u) {
                rpg_advance_next_loop();
                enter_screen(SCR_GAMEPLAY);
                sound_play_bgm(BGM_JUNGLE);
                return UI_REQ_NEXT_LOOP;
            }
        }
    } else if (g_scr == SCR_CUT_GAMEOVER) {
        const player_t *pl = player_get();
        draw_cutscene_vignette_256(CROM_ID_UI_CUT_NUKE_0);
        fix_hud_puts_centered(0u, HUD_PAL_RED, "MISSION ÉCHOUÉE - ESCOUADE ANÉANTIE");
        fix_hud_draw_box(2u, 17u, 36u, 8u, HUD_PAL_RED);
        fix_hud_puts_centered(19u, HUD_PAL_RED, "LE RIRE DU PRÉDATEUR RÉSONNE...");
        fix_hud_puts(7u, 21u, HUD_PAL_WHITE, "SCORE FINAL     :");
        fix_hud_put_u32_7(25u, 21u, HUD_PAL_GOLD, pl->score);
        fix_hud_puts(7u, 23u, HUD_PAL_GREEN, "PLAQUES SAUVÉES :");
        fix_hud_put_u16(25u, 23u, HUD_PAL_GOLD, pl->dog_tags, 4u);
        fix_hud_puts_centered(26u, HUD_PAL_GOLD, "[A / START] CONTINUER");
        if ((g_scr_timer > 20u && start_or_a != 0u) || g_scr_timer >= 420u) {
            g_init_pos = 0u;
            enter_screen((rpg_qualifies_highscore(pl->score) != 0u) ? SCR_NAME_ENTRY : SCR_RANKING);
        }
    } else if (g_scr == SCR_NAME_ENTRY) {
        u8 i;
        if (stick_edge_y(in->dy) != 0u) {
            char c = g_initials[g_init_pos];
            g_initials[g_init_pos] = (in->dy < 0) ? ((c >= 'Z') ? 'A' : (char)(c + 1)) : ((c <= 'A') ? 'Z' : (char)(c - 1));
            sound_play_sfx(SND_SFX_UI_BLIP);
        }
        if (stick_edge_x(in->dx) != 0u) {
            if (in->dx > 0 && g_init_pos < 2u) g_init_pos++;
            else if (in->dx < 0 && g_init_pos > 0u) g_init_pos--;
        }
        draw_fullscreen_320(CROM_ID_UI_HISCORE_0);
        fix_hud_draw_box(5u, 9u, 30u, 13u, HUD_PAL_GOLD);
        fix_hud_puts_centered(11u, HUD_PAL_GOLD, "NOUVEAU RECORD TOP 5 !");
        fix_hud_put_u32_7(16u, 13u, HUD_PAL_GREEN, player_get()->score);
        fix_hud_puts_centered(15u, HUD_PAL_WHITE, "ENTREZ VOS INITIALES :");
        for (i = 0u; i < 3u; i++) {
            u8 tx = (u8)(17u + (i * 3u)), pal = (i == g_init_pos) ? HUD_PAL_GOLD : HUD_PAL_WHITE;
            fix_hud_put_tile(tx, 17u, pal, (u8)g_initials[i]);
            fix_hud_put_tile(tx, 18u, pal, (i == g_init_pos) ? HUD_GLYPH_ARR_UP : (u8)'-');
        }
        fix_hud_puts_centered(20u, HUD_PAL_GREEN, "[A] SUIVANT   [START] ENREGISTRER");

        if ((in->pressed & INPUT_BTN_A) != 0u && g_init_pos < 2u) {
            g_init_pos++;
            sound_play_sfx(SND_SFX_UI_BLIP);
        } else if (((in->pressed & INPUT_BTN_A) != 0u && g_init_pos == 2u) || (in->sys_pressed & SYS_BTN_START) != 0u) {
            sound_play_sfx(SND_SFX_UI_BLIP);
            rpg_insert_highscore(player_get()->score, g_initials, rpg_get_run()->current_loop);
            enter_screen(SCR_RANKING);
        }
    } else if (g_scr == SCR_RANKING) {
        render_ranking_table(0u);
        if ((in->pressed & INPUT_BTN_A) != 0u)            { sound_play_sfx(SND_SFX_UI_BLIP); enter_screen(SCR_QG_RPG); }
        else if ((in->sys_pressed & SYS_BTN_START) != 0u) { sound_play_sfx(SND_SFX_UI_BLIP); enter_screen(SCR_TITLE); }
    }
    return UI_REQ_NONE;
}
