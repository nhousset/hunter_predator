/*
 * ui_screens.c — Écrans Multi-Palettes 320x224 : Titre HD, Comment Jouer, QG, Cigare & Classement
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "ui_screens.h"
#include "title_intro.h"
#include "howto_anim.h"
#include "howto_hostages.h"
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
static s8   g_prev_dx, g_prev_dy;
static u8   g_diff_sel, g_qg_branch, g_qg_tier, g_init_pos;
static u8   g_sel_confirm_timer, g_sel_idle_div, g_sel_idle_step, g_sel_act_div, g_sel_step6;
static char g_initials[3];

static u8 stick_edge_y(s8 dy) { u8 h = (u8)(dy != 0 && dy != g_prev_dy); g_prev_dy = dy; return h; }
static u8 stick_edge_x(s8 dx) { u8 h = (u8)(dx != 0 && dx != g_prev_dx); g_prev_dx = dx; return h; }
static u8 wrap3_move(u8 v, s8 d) { return (d < 0) ? ((v == 0u) ? 2u : (u8)(v - 1u)) : ((v >= 2u) ? 0u : (u8)(v + 1u)); }

static void enter_screen(u8 next_scr) {
    g_scr = next_scr; g_scr_timer = 0u;
    video_set_master_fade(16u);
    video_set_slot_fade(0u, 16u);
    if (next_scr != SCR_GAMEPLAY && next_scr != SCR_ATTRACT_DEMO) {
        video_set_bg_enabled(0u);
        video_set_thermal_flash(PAL_MODE_DAY);
        fix_hud_clear();
    } else {
        video_set_bg_enabled(1u);
        video_set_thermal_flash(PAL_MODE_DAY);
    }
    if (next_scr == SCR_SELECT_COMMANDO) {
        g_sel_confirm_timer = 0u;
        g_sel_idle_div = 0u; g_sel_idle_step = 0u;
        g_sel_act_div = 0u;  g_sel_step6 = 0u;
    }
    if (next_scr == SCR_TITLE)                 title_intro_reset();
    else if (next_scr == STATE_HOW_TO_PLAY)    howto_anim_reset(1u);
    else if (next_scr == SCR_CONTROLS)         howto_anim_reset(0u);
    else if (next_scr == SCR_ATTRACT_HOSTAGES) howto_hostages_reset(1u);
    else if (next_scr == SCR_MISSION_GOAL)     howto_hostages_reset(0u);
    else if (next_scr == SCR_CUT_GAMEOVER)     { sound_play_bgm(BGM_STOP); sound_play_sfx(SND_SFX_LOG_EXPLODE); }
    else if (next_scr == SCR_CUT_TRUE_END || next_scr == SCR_LOOP_CLEAR) sound_play_bgm(BGM_VICTORY);
    else if (next_scr != SCR_GAMEPLAY && next_scr != SCR_ATTRACT_DEMO)   sound_play_bgm(BGM_MENU);
}

void ui_screens_init(void) {
    g_diff_sel = 1u; /* BILLY (NORMAL) sélectionné par défaut (colonne 1) */
    g_sel_confirm_timer = 0u;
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
    if ((real_in->sys_pressed & SYS_BTN_START) != 0u ||
        (real_in->pressed & (INPUT_BTN_A | INPUT_BTN_B)) != 0u) {
        sound_play_sfx(SND_SFX_UI_BLIP);
        enter_screen(SCR_SELECT_COMMANDO);
        return 1u;
    }
    if (g_scr_timer >= 540u) { enter_screen(SCR_TITLE); return 1u; }
    seg = (u8)((g_scr_timer >> 6) & 7u);
    out_ai_in->dx = pat_dx[seg]; out_ai_in->dy = pat_dy[seg];
    out_ai_in->held = 0u;
    out_ai_in->pressed = ((g_scr_timer & 63u) == 32u) ? INPUT_BTN_B : 0u;
    out_ai_in->released = 0u; out_ai_in->sys_held = 0u; out_ai_in->sys_pressed = 0u;
    return 0u;
}

void ui_screens_draw_attract_overlay(void) {
    fix_hud_puts_centered(24u, ((g_scr_timer & 16u) != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD,
                          "DÉMO ARCADE - APPUYEZ SUR START");
}

u8 ui_screens_update_and_render(const arcade_input_t *in) {
    u8 start_or_ab = (u8)(((in->sys_pressed & SYS_BTN_START) != 0u) ||
                          ((in->pressed & (INPUT_BTN_A | INPUT_BTN_B)) != 0u));
    g_scr_timer++;

    if (g_scr == SCR_TITLE) {
        u8 tr = title_intro_update_and_render(in, 0u);
        if (tr == TITLE_ACT_START)        enter_screen(SCR_SELECT_COMMANDO);
        else if (tr == TITLE_ACT_ATTRACT) enter_screen(STATE_HOW_TO_PLAY);
    } else if (g_scr == STATE_HOW_TO_PLAY) {
        u8 act = howto_anim_update_and_render(in);
        if (act == HOWTO_ACT_CONFIRM)           enter_screen(SCR_SELECT_COMMANDO);
        else if (act == HOWTO_ACT_ATTRACT_DONE) enter_screen(SCR_ATTRACT_HOSTAGES);
    } else if (g_scr == SCR_ATTRACT_HOSTAGES) {
        u8 hact = howto_hostages_update_and_render(in);
        if (hact == HTH_ACT_CONFIRM)            enter_screen(SCR_SELECT_COMMANDO);
        else if (hact == HTH_ACT_ATTRACT_DONE)  enter_screen(SCR_ATTRACT_RANK);
    } else if (g_scr == SCR_ATTRACT_RANK) {
        render_ranking_table(1u);
        if (start_or_ab != 0u) { sound_play_sfx(SND_SFX_UI_BLIP); enter_screen(SCR_SELECT_COMMANDO); }
        else if (g_scr_timer >= 360u) {
            squad_select_hero(HERO_BILLY);
            rpg_start_run(DIFF_COMMANDO); enter_screen(SCR_ATTRACT_DEMO); sound_play_bgm(BGM_JUNGLE);
            return UI_REQ_NEW_RUN;
        }
    } else if (g_scr == SCR_SELECT_COMMANDO) {
        static const u8  k_hero_map[4] = { HERO_BLAIN, HERO_BILLY, HERO_DILLON, HERO_DUTCH };
        static const u8  k_diff_map[4] = { DIFF_RECRUIT, DIFF_COMMANDO, DIFF_PREDATOR, DIFF_EXTREME };
        static const s16 k_col_x0[4]   = {  10,  86, 163, 239 };
        static const s16 k_col_x1[4]   = {  85, 162, 238, 315 };
        static const s16 k_col_cx[4]   = {  48, 124, 200, 277 };
        static const u8  k_idle_oct[4] = { OCT_S, OCT_SE, OCT_S, OCT_SW };
        static const u8  k_act_oct[4]  = { OCT_SE, OCT_E, OCT_SE, OCT_SW };
        static const char *const k_pv_str[4] = { "150", "100", "080", "060" };
        static const char k_host_ch[4] = { '3', '5', '7', '9' };
        s16 x0, x1, p;
        u8 col, step4;

        if (g_sel_confirm_timer == 0u && stick_edge_x(in->dx) != 0u) {
            g_diff_sel = (in->dx > 0) ? (u8)((g_diff_sel + 1u) & 3u) : (u8)((g_diff_sel + 3u) & 3u);
            sound_play_sfx(SND_SFX_UI_BLIP);
        }

        g_sel_idle_div++;
        if (g_sel_idle_div >= 12u) { g_sel_idle_div = 0u; g_sel_idle_step = (u8)((g_sel_idle_step + 1u) & 3u); }
        g_sel_act_div++;
        if (g_sel_act_div >= 4u) {
            g_sel_act_div = 0u;
            g_sel_step6 = (u8)((g_sel_step6 + 1u >= 6u) ? 0u : (g_sel_step6 + 1u));
        }
        step4 = (u8)((g_scr_timer >> 2) & 3u);

        /* 1. Châssis acier neutre hd_select_commando_clean (0=Blain, 1=Billy, 2=Dillon, 3=Dutch) */
        draw_fullscreen_320(CROM_ID_UI_SELECT_0);

        /* 2. Haut alcôve : Portrait Photo 48x48 (éclairé/assombri) + Bas alcôve : Sprite 32x32 animé */
        for (col = 0u; col < 4u; col++) {
            u8 hero = k_hero_map[col], hf = 0u, pal_ov = 0u;
            s16 cx = k_col_cx[col];
            u16 photo = (col == g_diff_sel) ? (u16)(CROM_ID_SEL_PHOTO_LIT_0 + col)
                                            : (u16)(CROM_ID_SEL_PHOTO_DIM_0 + col);
            u16 spr;
            (void)video_draw_asset(photo, (s16)(cx - 24), 85, 0u);
            if (col == g_diff_sel) {
                if (g_sel_confirm_timer > 0u) {
                    spr = ((g_sel_confirm_timer & 4u) != 0u) ? g_hero_defs[hero].spr_shoot_0 : g_hero_defs[hero].spr_shoot_1;
                    pal_ov = ((g_sel_confirm_timer & 4u) != 0u) ? 14u : 0u;
                } else {
                    u8 aoct = k_act_oct[(g_scr_timer >> 5) & 3u];
                    spr = player_get_hero_run_asset(hero, aoct, step4, g_sel_step6, &hf);
                }
            } else {
                u8 ph = (u8)((g_sel_idle_step + col) & 3u);
                spr = player_get_hero_run_asset(hero, k_idle_oct[ph], (u8)((ph & 1u) << 1), 0u, &hf);
            }
            (void)video_draw_asset(CROM_ID_FX_SHADOW_OVAL, (s16)(cx - 8), 163, 0u);
            (void)video_draw_asset_ex(spr, (s16)(cx - 16), 141, pal_ov, hf);
            if (col == g_diff_sel && g_sel_confirm_timer == 0u && (g_scr_timer & 7u) < 3u) {
                s16 spk_dx = (hf != 0u) ? -17 : 5;
                (void)video_draw_asset(CROM_ID_SPARK_0, (s16)(cx + spk_dx), 147, 0u);
            }
        }

        /* 3. Curseur jaune/or 100 % mobile en sprites LSPC2 autour de selected_col uniquement (+-1 px + pulse) */
        x0 = k_col_x0[g_diff_sel]; x1 = k_col_x1[g_diff_sel];
        p = ((g_scr_timer & 16u) != 0u) ? 1 : 0;
        video_set_pal_highlight(PAL_SEL_CURSOR, (u8)((g_scr_timer & 8u) != 0u));
        (void)video_draw_asset(CROM_ID_SEL_RAIL_H,    (s16)(x0 + 14),     (s16)(42 - p),  0u);
        (void)video_draw_asset(CROM_ID_SEL_RAIL_H,    (s16)(x0 + 14),     (s16)(200 + p), 0u);
        (void)video_draw_asset(CROM_ID_SEL_RAIL_V,    (s16)(x0 - p),      58,             0u);
        (void)video_draw_asset_ex(CROM_ID_SEL_RAIL_V, (s16)(x1 - 15 + p), 58,             0u, 1u);
        (void)video_draw_asset(CROM_ID_SEL_CORNER_TL, (s16)(x0 - p),      (s16)(42 - p),  0u);
        (void)video_draw_asset(CROM_ID_SEL_CORNER_TR, (s16)(x1 - 15 + p), (s16)(42 - p),  0u);
        (void)video_draw_asset(CROM_ID_SEL_CORNER_BL, (s16)(x0 - p),      (s16)(188 + p), 0u);
        (void)video_draw_asset(CROM_ID_SEL_CORNER_BR, (s16)(x1 - 15 + p), (s16)(188 + p), 0u);

        /* 4. Texte dynamique propre en bas à gauche (OTAGES : X   PV : YYY) */
        fix_hud_puts(2u, 25u, HUD_PAL_WHITE, "                       ");
        fix_hud_puts(2u, 26u, HUD_PAL_WHITE, "                       ");
        fix_hud_puts(3u, 26u, HUD_PAL_GOLD,  "OTAGES : ");
        fix_hud_put_tile(12u, 26u, HUD_PAL_CYAN, (u8)k_host_ch[g_diff_sel]);
        fix_hud_puts(16u, 26u, HUD_PAL_WHITE, "PV : ");
        fix_hud_puts(21u, 26u, HUD_PAL_GREEN, k_pv_str[g_diff_sel]);

        if (g_sel_confirm_timer > 0u) {
            g_sel_confirm_timer--;
            if (g_sel_confirm_timer == 0u) enter_screen(SCR_CONTROLS);
        } else if (g_scr_timer > 8u && start_or_ab != 0u) {
            sound_play_sfx((g_diff_sel <= 1u) ? SND_SFX_SHOT_HEAVY : SND_SFX_SHOT_M16);
            squad_select_hero(k_hero_map[g_diff_sel]);
            rpg_start_run(k_diff_map[g_diff_sel]);
            g_sel_confirm_timer = 25u;
        }
    } else if (g_scr == SCR_CONTROLS) {
        if (howto_anim_update_and_render(in) == HOWTO_ACT_CONFIRM) {
            enter_screen(SCR_MISSION_GOAL);
        }
    } else if (g_scr == SCR_QG_RPG) {
        if (stick_edge_y(in->dy) != 0u) { g_qg_branch = wrap3_move(g_qg_branch, in->dy); sound_play_sfx(SND_SFX_UI_BLIP); }
        if (stick_edge_x(in->dx) != 0u) { g_qg_tier   = wrap3_move(g_qg_tier,   in->dx); sound_play_sfx(SND_SFX_UI_BLIP); }
        if ((in->pressed & INPUT_BTN_A) != 0u) (void)rpg_buy_skill((u8)(g_qg_branch * 3u + g_qg_tier));
        render_qg_skill_tree();
        if ((in->sys_pressed & SYS_BTN_START) != 0u) { sound_play_sfx(SND_SFX_UI_BLIP); enter_screen(SCR_MISSION_GOAL); }
    } else if (g_scr == SCR_MISSION_GOAL) {
        if (howto_hostages_update_and_render(in) == HTH_ACT_CONFIRM) {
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
        fix_hud_puts(5u, 21u, HUD_PAL_GOLD,  "PLAQUES (PLQ)   :");
        fix_hud_put_u16(24u, 21u, HUD_PAL_GOLD, pl->dog_tags, 4u);
        fix_hud_puts(5u, 23u, HUD_PAL_STEEL, "AMÉLIORATIONS   :");
        fix_hud_put_u16(24u, 23u, HUD_PAL_GREEN, hunt_xp_get()->active_upg_count, 2u);
        fix_hud_puts(26u, 23u, HUD_PAL_WHITE, "/12 CONSERVÉES");
        fix_hud_puts_centered(25u, HUD_PAL_GREEN, "[A/START] BOUCLE +1   [B] CLASSEMENT");
        if (g_scr_timer > 20u) {
            if ((in->pressed & INPUT_BTN_B) != 0u) {
                g_init_pos = 0u;
                enter_screen((rpg_qualifies_highscore(pl->score) != 0u) ? SCR_NAME_ENTRY : SCR_RANKING);
            } else if (start_or_ab != 0u) {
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
        fix_hud_puts(7u, 23u, HUD_PAL_GOLD,  "PLAQUES (PLQ)   :");
        fix_hud_put_u16(25u, 23u, HUD_PAL_GOLD, pl->dog_tags, 4u);
        fix_hud_puts_centered(26u, HUD_PAL_GOLD, "[A / START] CONTINUER");
        if ((g_scr_timer > 20u && start_or_ab != 0u) || g_scr_timer >= 420u) {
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
