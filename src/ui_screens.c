/*
 * ui_screens.c — Title Screen, Attract Mode, Difficulty, QG RPG Tree, Cutscenes & Ranking
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#include <ngdevkit/neogeo.h>
#include "ui_screens.h"
#include "tate_video.h"
#include "fix_hud.h"
#include "rpg_save.h"
#include "player.h"
#include "squad.h"
#include "director.h"
#include "sound.h"
#include "crom_assets.h"

static u8   g_scr;
static u16  g_scr_timer;
static s8   g_prev_dx, g_prev_dy;
static u8   g_diff_sel, g_qg_branch, g_qg_tier, g_draft_sel, g_init_pos;
static char g_initials[3];

static u8 stick_edge_y(s8 dy) { u8 h = (u8)(dy != 0 && dy != g_prev_dy); g_prev_dy = dy; return h; }
static u8 stick_edge_x(s8 dx) { u8 h = (u8)(dx != 0 && dx != g_prev_dx); g_prev_dx = dx; return h; }
static u8 wrap3_move(u8 v, s8 d) { return (d < 0) ? ((v == 0u) ? 2u : (u8)(v - 1u)) : ((v >= 2u) ? 0u : (u8)(v + 1u)); }

static void enter_screen(u8 next_scr) {
    g_scr = next_scr;
    g_scr_timer = 0u;
    if (next_scr != SCR_GAMEPLAY && next_scr != SCR_ATTRACT_DEMO) {
        tate_video_set_bg_enabled(0u);
        tate_video_set_thermal_flash(PAL_MODE_DAY);
        fix_hud_clear();
    }
    if (next_scr == SCR_TITLE || next_scr == SCR_ATTRACT_RANK) sound_play_bgm(SND_BGM_TITLE);
    else if (next_scr == SCR_CUT_GAMEOVER) { sound_play_bgm(SND_BGM_STOP); sound_play_sfx(SND_SFX_LOG_EXPLODE); }
    else if (next_scr == SCR_CUT_TRUE_END || next_scr == SCR_LOOP_CLEAR) sound_play_bgm(SND_BGM_VICTORY);
}

void ui_screens_init(void) {
    g_diff_sel = DIFF_RECRUIT;
    g_qg_branch = 0u; g_qg_tier = 0u; g_draft_sel = 0u; g_init_pos = 0u;
    g_initials[0] = 'D'; g_initials[1] = 'U'; g_initials[2] = 'T';
    g_prev_dx = 0; g_prev_dy = 0;
    enter_screen(SCR_TITLE);
}

u8 ui_screens_get_state(void) { return g_scr; }

static void draw_title_banner(void) {
    static const s16 xs[4] = { 0, 64, 128, 192 };
    u8 i;
    for (i = 0u; i < 4u; i++) {
        (void)tate_video_draw_asset((u8)(CROM_ID_UI_TITLE_TOP_0 + i), xs[i], 34, 0u);
        (void)tate_video_draw_asset((u8)(CROM_ID_UI_TITLE_BOT_0 + i), xs[i], 146, 0u);
    }
}

static void draw_cutscene_vignette(u8 base_id) {
    (void)tate_video_draw_asset(base_id,             16, 44, 0u);
    (void)tate_video_draw_asset((u8)(base_id + 1u),  80, 44, 0u);
    (void)tate_video_draw_asset((u8)(base_id + 2u), 144, 44, 0u);
}

static void render_ranking_table(u8 is_attract) {
    const SaveData *sv = rpg_get_save();
    u8 i;
    fix_hud_draw_box(1u, 3u, 26u, 24u, HUD_PAL_GOLD);
    fix_hud_puts_centered(5u, HUD_PAL_GOLD, "PREDATOR HALL OF FAME");
    fix_hud_puts(3u, 8u, HUD_PAL_STEEL, "RK NAME   SCORE   LOOP");
    for (i = 0u; i < HIGHSCORE_COUNT; i++) {
        u8 ry = (u8)(10u + (i << 1));
        u8 pal = (i == 0u) ? HUD_PAL_GOLD : ((i == 1u) ? HUD_PAL_GREEN : HUD_PAL_WHITE);
        char ini[4] = { sv->top5[i].initials[0], sv->top5[i].initials[1], sv->top5[i].initials[2], '\0' };
        fix_hud_put_tile(3u, ry, pal, (u8)((u8)'1' + i));
        fix_hud_put_tile(4u, ry, pal, (u8)'.');
        fix_hud_puts(6u, ry, pal, ini);
        fix_hud_put_u32_7(11u, ry, pal, sv->top5[i].score);
        fix_hud_puts(20u, ry, pal, "LP");
        fix_hud_put_u16(22u, ry, pal, sv->top5[i].loop_reached, 2u);
    }
    fix_hud_puts(3u, 23u, HUD_PAL_GREEN, "BANKED TAGS:");
    fix_hud_put_u16(16u, 23u, HUD_PAL_GOLD, sv->total_dog_tags, 4u);
    if (is_attract != 0u) {
        fix_hud_puts_centered(31u, ((g_scr_timer & 16u) != 0u) ? HUD_PAL_GOLD : HUD_PAL_RED, "PRESS START BUTTON");
    } else {
        fix_hud_puts_centered(30u, HUD_PAL_GREEN, "[A] QG SKILL TREE UPGRADE");
        fix_hud_puts_centered(32u, HUD_PAL_GOLD,  "[START] TITLE SCREEN");
    }
}

static void render_qg_skill_tree(void) {
    static const char *const br_names[3] = { "SURVIE  ", "ARSENAL ", "GUERILLA" };
    const SaveData *sv = rpg_get_save();
    const run_meta_t *rm = rpg_get_run();
    u8 b, t, sel_id = (u8)(g_qg_branch * 3u + g_qg_tier);

    fix_hud_puts_centered(2u, HUD_PAL_GOLD, "QG COMMANDO - META RPG");
    fix_hud_puts(2u, 4u, HUD_PAL_GREEN, "DOG TAGS:");
    fix_hud_put_u16(12u, 4u, HUD_PAL_GOLD, sv->total_dog_tags, 4u);
    fix_hud_puts(18u, 4u, HUD_PAL_WHITE, "LP  X");
    fix_hud_put_u16(20u, 4u, HUD_PAL_GREEN, rm->current_loop, 1u);
    fix_hud_put_u16(23u, 4u, HUD_PAL_GOLD, rm->loop_mult, 2u);

    fix_hud_draw_box(1u, 6u, 26u, 15u, HUD_PAL_STEEL);
    fix_hud_puts(11u, 8u, HUD_PAL_STEEL, "T1:12 T2:25 T3:40");
    for (b = 0u; b < 3u; b++) {
        u8 ry = (u8)(11u + (b * 3u));
        fix_hud_puts(2u, ry, (b == g_qg_branch) ? HUD_PAL_GOLD : HUD_PAL_WHITE, br_names[b]);
        for (t = 0u; t < 3u; t++) {
            u8 sid = (u8)(b * 3u + t), owned = rpg_has_skill(sid);
            u8 is_cur = (u8)(b == g_qg_branch && t == g_qg_tier);
            u8 pal = is_cur ? HUD_PAL_GOLD : (owned ? HUD_PAL_GREEN : HUD_PAL_STEEL);
            fix_hud_puts((u8)(11u + (t * 6u)), ry, pal,
                         is_cur ? (owned ? ">OK!<" : ">BUY<") : (owned ? "[OK] " : "[--] "));
        }
    }

    fix_hud_draw_box(1u, 22u, 26u, 9u, HUD_PAL_GOLD);
    fix_hud_puts(3u, 24u, HUD_PAL_GOLD,  rpg_get_skill_title(sel_id));
    fix_hud_puts(3u, 26u, HUD_PAL_WHITE, rpg_get_skill_desc(sel_id));
    if (rpg_has_skill(sel_id) != 0u)        fix_hud_puts(3u, 28u, HUD_PAL_GREEN, "STATUS: UNLOCKED (SAVED)");
    else if (rpg_can_buy_skill(sel_id) != 0u) fix_hud_puts(3u, 28u, HUD_PAL_GOLD, "[BTN A] UNLOCK SKILL NOW");
    else                                    fix_hud_puts(3u, 28u, HUD_PAL_RED,   "NEED PREV TIER / TAGS   ");
    fix_hud_puts_centered(33u, ((g_scr_timer & 16u) != 0u) ? HUD_PAL_GREEN : HUD_PAL_GOLD, "[START] DEPLOY TO JUNGLE");
}

static void draw_draft_cards_box(u8 top_ty, const char *hdr) {
    const run_meta_t *rm = rpg_get_run();
    static const char keys[3] = { 'A', 'B', 'C' };
    u8 i;
    fix_hud_draw_box(1u, top_ty, 26u, 15u, HUD_PAL_GOLD);
    fix_hud_puts_centered((u8)(top_ty + 1u), HUD_PAL_GOLD, hdr);
    for (i = 0u; i < 3u; i++) {
        u8 cid = rm->draft_choices[i], ry = (u8)(top_ty + 3u + (i << 2)), sel = (u8)(i == g_draft_sel);
        u8 pal = sel ? HUD_PAL_GREEN : HUD_PAL_GOLD;
        fix_hud_put_tile(2u, ry, pal, sel ? HUD_GLYPH_ARR_RIGHT : (u8)'[');
        fix_hud_put_tile(3u, ry, pal, (u8)keys[i]);
        fix_hud_put_tile(4u, ry, pal, (u8)']');
        fix_hud_puts(6u, ry, pal, rpg_get_card_title(cid));
        fix_hud_puts(4u, (u8)(ry + 1u), HUD_PAL_WHITE, rpg_get_card_desc(cid));
    }
}

u8 ui_screens_handle_draft_modal(const arcade_input_t *in) {
    if (rpg_has_pending_draft() == 0u) return 0u;
    if (stick_edge_y(in->dy) != 0u) { g_draft_sel = wrap3_move(g_draft_sel, in->dy); sound_play_sfx(SND_SFX_UI_BLIP); }
    draw_draft_cards_box(12u, "ROGUE DROP CARD [A/B/C]");
    if ((in->pressed & INPUT_BTN_B) != 0u)      { rpg_pick_draft_choice(1u); fix_hud_init_gameplay(); }
    else if ((in->pressed & INPUT_BTN_C) != 0u) { rpg_pick_draft_choice(2u); fix_hud_init_gameplay(); }
    else if ((in->pressed & INPUT_BTN_A) != 0u || (in->sys_pressed & SYS_BTN_START) != 0u) {
        rpg_pick_draft_choice(g_draft_sel);
        fix_hud_init_gameplay();
    }
    return 1u;
}

void ui_screens_on_loop_victory(void) {
    rpg_bank_run_dog_tags();
    rpg_queue_card_draft();
    g_draft_sel = 0u;
    if (rpg_get_run()->current_loop >= 3u && rpg_get_run()->true_ending_seen == 0u) {
        rpg_mark_true_ending_seen();
        player_add_score32(rpg_calc_score(25000u, 1u, 0u));
        enter_screen(SCR_CUT_TRUE_END);
    } else {
        enter_screen(SCR_LOOP_CLEAR);
    }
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
        enter_screen(SCR_DIFFICULTY);
        return 1u;
    }
    if (g_scr_timer >= 540u) { enter_screen(SCR_TITLE); return 1u; }
    seg = (u8)((g_scr_timer >> 6) & 7u);
    out_ai_in->dx = pat_dx[seg]; out_ai_in->dy = pat_dy[seg];
    out_ai_in->held = ((g_scr_timer & 127u) > 104u) ? INPUT_BTN_A : 0u;
    out_ai_in->pressed = ((g_scr_timer & 63u) == 32u) ? INPUT_BTN_B : 0u;
    out_ai_in->sys_held = 0u; out_ai_in->sys_pressed = 0u;
    return 0u;
}

void ui_screens_draw_attract_overlay(void) {
    fix_hud_puts_centered(35u, ((g_scr_timer & 16u) != 0u) ? HUD_PAL_RED : HUD_PAL_GOLD, "ATTRACT DEMO - PRESS START");
}

u8 ui_screens_update_and_render(const arcade_input_t *in) {
    u8 start_or_a = (u8)(((in->sys_pressed & SYS_BTN_START) != 0u) || ((in->pressed & INPUT_BTN_A) != 0u));
    g_scr_timer++;

    if (g_scr == SCR_TITLE) {
        draw_title_banner();
        fix_hud_puts(1u, 1u, HUD_PAL_STEEL, "TOP:");
        fix_hud_put_u32_7(5u, 1u, HUD_PAL_GOLD, rpg_get_high_score());
        fix_hud_puts(15u, 1u, HUD_PAL_GREEN, "TAGS:");
        fix_hud_put_u16(21u, 1u, HUD_PAL_GOLD, rpg_get_save()->total_dog_tags, 4u);
        fix_hud_puts_centered(32u, HUD_PAL_GOLD, ((g_scr_timer & 16u) == 0u) ? "PRESS START BUTTON" : "                  ");
        fix_hud_puts_centered(35u, HUD_PAL_GREEN, rpg_get_storage_label());
        fix_hud_puts(1u, 37u, HUD_PAL_WHITE, "CREDIT 02   COMMANDO TEAM");

        if (start_or_a != 0u) { sound_play_sfx(SND_SFX_UI_BLIP); enter_screen(SCR_DIFFICULTY); }
        else if (g_scr_timer >= 600u) enter_screen(SCR_ATTRACT_RANK);
    } else if (g_scr == SCR_ATTRACT_RANK) {
        render_ranking_table(1u);
        if (start_or_a != 0u) { sound_play_sfx(SND_SFX_UI_BLIP); enter_screen(SCR_DIFFICULTY); }
        else if (g_scr_timer >= 360u) {
            rpg_start_run(DIFF_COMMANDO);
            enter_screen(SCR_ATTRACT_DEMO);
            sound_play_bgm(SND_BGM_JUNGLE);
            return UI_REQ_NEW_RUN;
        }
    } else if (g_scr == SCR_DIFFICULTY) {
        static const char *const d_titles[3] = {
            "RECRUIT  (LOOP 1 - X1)", "COMMANDO (LOOP 2 - X2)", "PREDATOR (LOOP 3 - X4)"
        };
        static const char *const d_sub[3] = {
            "LOCK 1.6S | MUD 12S | LIGHT", "LOCK 1.1S | MUD  9S | +25% ", "LOCK 0.7S | MUD  6S | S-END"
        };
        u8 i;
        if (stick_edge_y(in->dy) != 0u) { g_diff_sel = wrap3_move(g_diff_sel, in->dy); sound_play_sfx(SND_SFX_UI_BLIP); }
        fix_hud_draw_box(1u, 4u, 26u, 26u, HUD_PAL_GOLD);
        fix_hud_puts_centered(6u, HUD_PAL_GOLD, "SELECT MISSION DIFFICULTY");
        for (i = 0u; i < 3u; i++) {
            u8 ry = (u8)(10u + (i * 6u)), sel = (u8)(i == g_diff_sel);
            fix_hud_put_tile(2u, ry, HUD_PAL_GREEN, sel ? HUD_GLYPH_ARR_RIGHT : (u8)' ');
            fix_hud_puts(4u, ry, sel ? HUD_PAL_GREEN : HUD_PAL_WHITE, d_titles[i]);
            fix_hud_puts(3u, (u8)(ry + 2u), sel ? HUD_PAL_GOLD : HUD_PAL_STEEL, d_sub[i]);
        }
        fix_hud_puts_centered(33u, HUD_PAL_GREEN, "[A / START] CONFIRM");
        if (start_or_a != 0u) { sound_play_sfx(SND_SFX_UI_BLIP); rpg_start_run(g_diff_sel); enter_screen(SCR_QG_RPG); }
    } else if (g_scr == SCR_QG_RPG) {
        if (stick_edge_y(in->dy) != 0u) { g_qg_branch = wrap3_move(g_qg_branch, in->dy); sound_play_sfx(SND_SFX_UI_BLIP); }
        if (stick_edge_x(in->dx) != 0u) { g_qg_tier   = wrap3_move(g_qg_tier,   in->dx); sound_play_sfx(SND_SFX_UI_BLIP); }
        if ((in->pressed & INPUT_BTN_A) != 0u) (void)rpg_buy_skill((u8)(g_qg_branch * 3u + g_qg_tier));
        render_qg_skill_tree();
        if ((in->sys_pressed & SYS_BTN_START) != 0u) { sound_play_sfx(SND_SFX_UI_BLIP); enter_screen(SCR_CUT_BRIEFING); }
    } else if (g_scr == SCR_CUT_BRIEFING) {
        draw_cutscene_vignette(CROM_ID_UI_CUT_BRIEF_0);
        fix_hud_puts_centered(3u, HUD_PAL_GOLD, "MISSION BRIEFING");
        fix_hud_draw_box(1u, 19u, 26u, 10u, HUD_PAL_GREEN);
        fix_hud_puts(3u, 21u, HUD_PAL_GREEN, "GENERAL:");
        fix_hud_puts(3u, 23u, HUD_PAL_WHITE, "HOSTAGES IN THE JUNGLE.");
        fix_hud_puts(3u, 24u, HUD_PAL_WHITE, "USE MUD TO HIDE HEAT &");
        fix_hud_puts(3u, 25u, HUD_PAL_WHITE, "CRUSH HIM WITH TRAPS!");
        fix_hud_puts_centered(32u, HUD_PAL_GOLD, "[START / A] INSERT SQUAD");
        if ((g_scr_timer > 12u && start_or_a != 0u) || g_scr_timer >= 420u) {
            enter_screen(SCR_GAMEPLAY);
            sound_play_bgm(SND_BGM_JUNGLE);
            return UI_REQ_NEW_RUN;
        }
    } else if (g_scr == SCR_CUT_TRUE_END) {
        draw_cutscene_vignette(CROM_ID_UI_CUT_TRUE_0);
        fix_hud_puts_centered(3u, HUD_PAL_GOLD, "S-RANK TRUE ENDING!!");
        fix_hud_draw_box(1u, 19u, 26u, 11u, HUD_PAL_GOLD);
        fix_hud_puts_centered(21u, HUD_PAL_GREEN, "ULTIMATE PREDATOR SLAYER");
        fix_hud_puts_centered(23u, HUD_PAL_WHITE, "DUTCH LIGHTS HIS CIGAR");
        fix_hud_puts_centered(24u, HUD_PAL_WHITE, "OVER CENTRAL AMERICA.");
        fix_hud_puts_centered(26u, HUD_PAL_GOLD,  "TROPHY BONUS +25000 X LP!");
        fix_hud_puts_centered(33u, HUD_PAL_GREEN, "[START/A] ENDLESS LOOP +1");
        if (g_scr_timer > 20u && start_or_a != 0u) enter_screen(SCR_LOOP_CLEAR);
    } else if (g_scr == SCR_LOOP_CLEAR) {
        const player_t *pl = player_get();
        draw_cutscene_vignette(CROM_ID_UI_CUT_CHOP_0);
        fix_hud_puts_centered(2u, HUD_PAL_GREEN, "STAGE CLEAR - EXTRACTED!");
        fix_hud_puts(2u, 18u, HUD_PAL_WHITE, "SCORE:");
        fix_hud_put_u32_7(9u, 18u, HUD_PAL_GOLD, pl->score);
        fix_hud_puts(18u, 18u, HUD_PAL_GREEN, "LP");
        fix_hud_put_u16(21u, 18u, HUD_PAL_GOLD, rpg_get_run()->current_loop, 2u);

        if (stick_edge_y(in->dy) != 0u) g_draft_sel = wrap3_move(g_draft_sel, in->dy);
        draw_draft_cards_box(20u, "PICK BONUS FOR LOOP +1");
        if (g_scr_timer > 15u) {
            u8 picked = ((in->pressed & INPUT_BTN_B) != 0u) ? 1u :
                        (((in->pressed & INPUT_BTN_C) != 0u) ? 2u : ((start_or_a != 0u) ? g_draft_sel : 0xFFu));
            if (picked != 0xFFu) {
                rpg_pick_draft_choice(picked);
                rpg_advance_next_loop();
                enter_screen(SCR_GAMEPLAY);
                sound_play_bgm(SND_BGM_JUNGLE);
                return UI_REQ_NEXT_LOOP;
            }
        }
    } else if (g_scr == SCR_CUT_GAMEOVER) {
        const player_t *pl = player_get();
        draw_cutscene_vignette(CROM_ID_UI_CUT_NUKE_0);
        fix_hud_puts_centered(3u, HUD_PAL_RED, "GAME OVER - HUNTED");
        fix_hud_draw_box(1u, 19u, 26u, 10u, HUD_PAL_RED);
        fix_hud_puts_centered(21u, HUD_PAL_RED, "PREDATOR LAUGHTER ECHOES");
        fix_hud_puts(4u, 24u, HUD_PAL_WHITE, "FINAL SCORE:");
        fix_hud_put_u32_7(17u, 24u, HUD_PAL_GOLD, pl->score);
        fix_hud_puts(4u, 26u, HUD_PAL_GREEN, "TAGS SAVED :");
        fix_hud_put_u16(17u, 26u, HUD_PAL_GOLD, pl->dog_tags, 4u);
        fix_hud_puts_centered(32u, HUD_PAL_GOLD, "[START / A] CONTINUE");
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
        fix_hud_draw_box(2u, 8u, 24u, 18u, HUD_PAL_GOLD);
        fix_hud_puts_centered(10u, HUD_PAL_GOLD,  "NEW TOP 5 HIGH SCORE!");
        fix_hud_put_u32_7(10u, 13u, HUD_PAL_GREEN, player_get()->score);
        fix_hud_puts_centered(16u, HUD_PAL_WHITE, "ENTER YOUR INITIALS:");
        for (i = 0u; i < 3u; i++) {
            u8 tx = (u8)(11u + (i * 3u)), pal = (i == g_init_pos) ? HUD_PAL_GOLD : HUD_PAL_WHITE;
            fix_hud_put_tile(tx, 19u, pal, (u8)g_initials[i]);
            fix_hud_put_tile(tx, 20u, pal, (i == g_init_pos) ? HUD_GLYPH_ARR_UP : (u8)'-');
        }
        fix_hud_puts_centered(23u, HUD_PAL_GREEN, "[A] NEXT  [START] SAVE");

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
        if ((in->pressed & INPUT_BTN_A) != 0u)      { sound_play_sfx(SND_SFX_UI_BLIP); enter_screen(SCR_QG_RPG); }
        else if ((in->sys_pressed & SYS_BTN_START) != 0u) { sound_play_sfx(SND_SFX_UI_BLIP); enter_screen(SCR_TITLE); }
    }
    return UI_REQ_NONE;
}
