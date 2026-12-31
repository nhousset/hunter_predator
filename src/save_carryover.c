/*
 * save_carryover.c — Écran DIFFICULTE SUIVANTE (Max 3 Bonus) & Sauvegarde 16 Octets BIOS Neo Geo CD
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "save_carryover.h"
#include "deck.h"
#include "squad.h"
#include "player.h"
#include "rpg_save.h"
#include "video.h"
#include "fix_hud.h"
#include "sound.h"
#include "crom_assets.h"

#define NEOCD_BRAM_HDR_ODD      0x800041u
#define NEOCD_CARRY_RAW_ODD     0x803F81u
#define NEOCD_CARRY_FCB_BCD     0x0202u
#define NEOCD_CARRY_SUB_SLOT    1u
#define NEOCD_CARRY_BUF_BYTES   128u

static u8                 g_card_buf[NEOCD_CARRY_BUF_BYTES];
static carryover_save16_t g_saved;
static u8                 g_has_valid_save;

static u8 g_active_diff;
static u8 g_active_loop_rank;
static u8 g_pending_inject;
static u8 g_inject_ids[CARRY_MAX_KEPT];
static u8 g_inject_lvs[CARRY_MAX_KEPT];

/* État interactif de l'écran DIFFICULTE SUIVANTE */
static u8  g_earn_ids[8], g_earn_lvs[8], g_earn_sel[8];
static u8  g_earn_count, g_kept_ids[3], g_kept_lvs[3], g_kept_count;
static u8  g_cur_notch, g_next_diff, g_next_rank, g_refuse_flash;
static u16 g_ui_tick;
static s8  g_prev_dx;

static const s16 k_top_notch_cx[8] = { 37, 72, 107, 142, 176, 211, 246, 281 };
static const u8  k_top_notch_tx[8] = { 4u, 8u, 13u, 17u, 21u, 26u, 30u, 34u };
static const s16 k_keep_slot_cx[3] = { 102, 163, 224 };
static const u8  k_keep_slot_tx[3] = { 11u, 19u, 27u };
static const u8  k_diff_to_hero[4] = { HERO_BLAIN, HERO_BILLY, HERO_DILLON, HERO_DUTCH };
static const char k_code32[33]     = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";

static u8 compute_crc8(const u8 *data, u8 len) {
    u8 crc = 0x5Au, i, b;
    for (i = 0u; i < len; i++) {
        crc ^= data[i];
        for (b = 0u; b < 8u; b++) {
            crc = ((crc & 0x80u) != 0u) ? (u8)((crc << 1) ^ 0x07u) : (u8)(crc << 1);
        }
    }
    return crc;
}

static u8 validate_record(const carryover_save16_t *rec) {
    if (rec->magic[0] != (u8)'H' || rec->magic[1] != (u8)'P' ||
        rec->magic[2] != (u8)'S' || rec->magic[3] != (u8)'V') return 0u;
    if (rec->target_difficulty > 3u) return 0u;
    return (u8)(rec->crc8 == compute_crc8((const u8 *)rec, 15u));
}

static u8 bram_is_bios_formatted(void) {
    return (u8)(*(const vu8 *)(NEOCD_BRAM_HDR_ODD + 0u) == (u8)'N' &&
                *(const vu8 *)(NEOCD_BRAM_HDR_ODD + 2u) == (u8)'E' &&
                *(const vu8 *)(NEOCD_BRAM_HDR_ODD + 4u) == (u8)'O');
}

static void run_bios_card_hunter_p(u8 cmd) {
    bios_card_command = cmd;
    bios_card_fcb = NEOCD_CARRY_FCB_BCD;
    bios_card_sub = NEOCD_CARRY_SUB_SLOT;
    bios_card_size = NEOCD_CARRY_BUF_BYTES;
    bios_card_start = (u32)g_card_buf;
    neocd_bios_card();
}

static void write_record_to_bram(const carryover_save16_t *rec) {
    static const char k_file_title[21] = "HUNTER_P            ";
    const u8 *src = (const u8 *)rec;
    u16 i;

    for (i = 0u; i < NEOCD_CARRY_BUF_BYTES; i++) g_card_buf[i] = 0u;
    for (i = 0u; i < 20u; i++) g_card_buf[i] = (u8)k_file_title[i];
    for (i = 0u; i < 16u; i++) g_card_buf[20u + i] = src[i];

    run_bios_card_hunter_p(MC_CMD_SAVE_DATA);
    if (bios_card_answer == MC_ERR_NOT_FORMATTED) {
        run_bios_card_hunter_p(MC_CMD_FORMAT);
        if (bios_card_answer == MC_ERR_OK) run_bios_card_hunter_p(MC_CMD_SAVE_DATA);
    }
    if (bios_card_answer != MC_ERR_OK && bram_is_bios_formatted() == 0u) {
        for (i = 0u; i < 16u; i++) {
            *(vu8 *)(NEOCD_CARRY_RAW_ODD + ((u32)i << 1)) = src[i];
        }
    }
}

void save_carryover_init(void) {
    carryover_save16_t cand;
    u8 *dst = (u8 *)&cand;
    u16 i;

    g_has_valid_save = 0u;
    g_active_diff = 1u;
    g_active_loop_rank = 0u;
    g_pending_inject = 0u;
    for (i = 0u; i < CARRY_MAX_KEPT; i++) { g_inject_ids[i] = CARD_NONE; g_inject_lvs[i] = 0u; }

    run_bios_card_hunter_p(MC_CMD_LOAD_DATA);
    if (bios_card_answer == MC_ERR_OK) {
        for (i = 0u; i < 16u; i++) dst[i] = g_card_buf[20u + i];
        if (validate_record(&cand) != 0u) {
            g_saved = cand;
            g_has_valid_save = 1u;
            return;
        }
    }
    if (bram_is_bios_formatted() == 0u) {
        for (i = 0u; i < 16u; i++) dst[i] = *(const vu8 *)(NEOCD_CARRY_RAW_ODD + ((u32)i << 1));
        if (validate_record(&cand) != 0u) {
            g_saved = cand;
            g_has_valid_save = 1u;
        }
    }
}

u8 save_carryover_has_valid(void) { return g_has_valid_save; }
const carryover_save16_t *save_carryover_get(void) { return &g_saved; }
u8 save_carryover_get_active_diff(void) { return g_active_diff; }
u8 save_carryover_get_active_loop_rank(void) { return g_active_loop_rank; }

u8 save_carryover_count_kept(void) {
    u8 i, n = 0u;
    if (g_has_valid_save == 0u) return 0u;
    for (i = 0u; i < CARRY_MAX_KEPT; i++) {
        if (g_saved.kept_card_id[i] < DECK_CARD_COUNT && g_saved.kept_card_lvl[i] > 0u) n++;
    }
    return n;
}

void save_carryover_format_code(char out_code7[7]) {
    const carryover_save16_t *s = &g_saved;
    u8 c0 = (u8)(((s->target_difficulty & 3u) << 3) | (s->loop_rank & 7u));
    u8 c1 = (u8)((s->kept_card_id[0] < 10u) ? ((s->kept_card_id[0] << 1) | ((s->kept_card_lvl[0] >> 2) & 1u)) : 31u);
    u8 c2 = (u8)((s->kept_card_id[1] < 10u) ? ((s->kept_card_id[1] << 1) | ((s->kept_card_lvl[1] >> 2) & 1u)) : 31u);
    u8 c3 = (u8)((s->kept_card_id[2] < 10u) ? ((s->kept_card_id[2] << 1) | ((s->kept_card_lvl[2] >> 2) & 1u)) : 31u);
    u8 c4 = (u8)(((s->kept_card_lvl[0] & 3u) << 3) | ((s->kept_card_lvl[1] & 3u) << 1) | (s->kept_card_lvl[2] & 1u));
    u8 c5 = (u8)(s->crc8 & 31u);
    out_code7[0] = k_code32[c0 & 31u];
    out_code7[1] = k_code32[c1 & 31u];
    out_code7[2] = k_code32[c2 & 31u];
    out_code7[3] = k_code32[c3 & 31u];
    out_code7[4] = k_code32[c4 & 31u];
    out_code7[5] = k_code32[c5 & 31u];
    out_code7[6] = '\0';
}

const char *save_carryover_diff_label(u8 diff_0_3, u8 loop_rank) {
    static const char *const k_lbl[4] = { "FACILE", "NORMAL", "DIFFICILE", "EXTREME" };
    if (diff_0_3 >= 3u && loop_rank > 0u) return "EXTREME+";
    return (diff_0_3 < 4u) ? k_lbl[diff_0_3] : "EXTREME";
}

void save_carryover_prepare_fresh_run(u8 diff_0_3) {
    u8 i;
    if (diff_0_3 > 3u) diff_0_3 = 3u;
    g_active_diff = diff_0_3;
    g_active_loop_rank = 0u;
    g_pending_inject = 0u;
    for (i = 0u; i < CARRY_MAX_KEPT; i++) { g_inject_ids[i] = CARD_NONE; g_inject_lvs[i] = 0u; }
    squad_select_hero(k_diff_to_hero[diff_0_3]);
    rpg_start_run(diff_0_3);
}

void save_carryover_prepare_from_saved(void) {
    u8 i;
    if (g_has_valid_save == 0u) {
        save_carryover_prepare_fresh_run(1u);
        return;
    }
    g_active_diff = (g_saved.target_difficulty <= 3u) ? g_saved.target_difficulty : 3u;
    g_active_loop_rank = g_saved.loop_rank;
    g_pending_inject = 1u;
    for (i = 0u; i < CARRY_MAX_KEPT; i++) {
        g_inject_ids[i] = g_saved.kept_card_id[i];
        g_inject_lvs[i] = g_saved.kept_card_lvl[i];
    }
    squad_select_hero(k_diff_to_hero[g_active_diff]);
    rpg_start_run(g_active_diff);
    for (i = 0u; i < g_active_loop_rank; i++) rpg_advance_next_loop();
}

void save_carryover_apply_to_new_deployment(void) {
    deck_init_for_hero(squad_get()->active_idx);
    if (g_pending_inject != 0u) {
        deck_inject_carryover(g_inject_ids, g_inject_lvs);
        g_pending_inject = 0u;
    }
}

static void rebuild_kept_compact(void) {
    u8 i;
    g_kept_count = 0u;
    for (i = 0u; i < CARRY_MAX_KEPT; i++) { g_kept_ids[i] = CARD_NONE; g_kept_lvs[i] = 0u; }
    for (i = 0u; i < g_earn_count && g_kept_count < CARRY_MAX_KEPT; i++) {
        if (g_earn_sel[i] != 0u) {
            g_kept_ids[g_kept_count] = g_earn_ids[i];
            g_kept_lvs[g_kept_count] = g_earn_lvs[i];
            g_kept_count++;
        }
    }
}

void save_carryover_open_screen(void) {
    u8 i;
    g_ui_tick = 0u;
    g_prev_dx = 0;
    g_cur_notch = 0u;
    g_refuse_flash = 0u;

    if (g_active_diff < 3u) {
        g_next_diff = (u8)(g_active_diff + 1u);
        g_next_rank = 0u;
    } else {
        g_next_diff = 3u;
        g_next_rank = (u8)((g_active_loop_rank < 99u) ? (g_active_loop_rank + 1u) : 99u);
    }

    for (i = 0u; i < 8u; i++) { g_earn_ids[i] = CARD_NONE; g_earn_lvs[i] = 0u; g_earn_sel[i] = 0u; }
    g_earn_count = deck_collect_earned_cards(g_earn_ids, g_earn_lvs);

    /* Pré-sélection automatique si le joueur a gagné <= 3 bonus (modifiable librement avec A) */
    if (g_earn_count <= CARRY_MAX_KEPT) {
        for (i = 0u; i < g_earn_count; i++) g_earn_sel[i] = 1u;
    }
    rebuild_kept_compact();

    video_set_bg_enabled(0u);
    video_set_thermal_flash(PAL_MODE_DAY);
    video_purge_all_sprites_and_cache();
}

static void lock_and_commit_save(void) {
    u32 prev_best = ((u32)g_saved.best_score24[0] << 19) | ((u32)g_saved.best_score24[1] << 11) | ((u32)g_saved.best_score24[2] << 3);
    u32 cur_sc = player_get()->score;
    u32 best_s8 = ((cur_sc > prev_best || g_has_valid_save == 0u) ? cur_sc : prev_best) >> 3;
    u8 i;

    if (best_s8 > 0xFFFFFFu) best_s8 = 0xFFFFFFu;
    g_saved.magic[0] = (u8)'H'; g_saved.magic[1] = (u8)'P';
    g_saved.magic[2] = (u8)'S'; g_saved.magic[3] = (u8)'V';
    g_saved.target_difficulty = g_next_diff;
    g_saved.loop_rank = g_next_rank;
    for (i = 0u; i < CARRY_MAX_KEPT; i++) {
        g_saved.kept_card_id[i] = g_kept_ids[i];
        g_saved.kept_card_lvl[i] = g_kept_lvs[i];
    }
    g_saved.best_score24[0] = (u8)((best_s8 >> 16) & 0xFFu);
    g_saved.best_score24[1] = (u8)((best_s8 >> 8) & 0xFFu);
    g_saved.best_score24[2] = (u8)(best_s8 & 0xFFu);
    g_saved.crc8 = compute_crc8((const u8 *)&g_saved, 15u);
    g_has_valid_save = 1u;

    write_record_to_bram(&g_saved);
    save_carryover_prepare_from_saved();
}

u8 save_carryover_update_and_render(const arcade_input_t *in) {
    static const char *const k_trans_banners[4] = {
        "FACILE TERMINE -> VERS NORMAL (BILLY)",
        "NORMAL TERMINE -> DIFFICILE (DILLON) ",
        "DIFFICILE TERMINE -> EXTREME (DUTCH) ",
        "EXTREME TERMINE -> EXTREME+ (DUTCH)  "
    };
    u8 i, next_sig = deck_signature_for_diff(g_next_diff);
    char code7[7];

    g_ui_tick++;
    if (g_refuse_flash > 0u) g_refuse_flash--;

    if (g_earn_count > 0u && in->dx != 0 && in->dx != g_prev_dx) {
        if (in->dx > 0) g_cur_notch = (u8)((g_cur_notch + 1u >= g_earn_count) ? 0u : (g_cur_notch + 1u));
        else            g_cur_notch = (u8)((g_cur_notch == 0u) ? (g_earn_count - 1u) : (g_cur_notch - 1u));
        sound_play_sfx(SND_SFX_UI_BLIP);
    }
    g_prev_dx = in->dx;

    if (g_ui_tick > 8u && (in->pressed & INPUT_BTN_A) != 0u && g_earn_count > 0u) {
        if (g_earn_sel[g_cur_notch] != 0u) {
            g_earn_sel[g_cur_notch] = 0u;
            rebuild_kept_compact();
            sound_play_sfx(SND_SFX_UI_BLIP);
        } else if (g_kept_count < CARRY_MAX_KEPT) {
            g_earn_sel[g_cur_notch] = 1u;
            rebuild_kept_compact();
            sound_play_sfx(SND_SFX_SHOT_HEAVY);
        } else {
            g_refuse_flash = 24u;
            sound_play_sfx(SND_SFX_PREDATOR_CLICK);
        }
    } else if (g_ui_tick > 12u && (in->sys_pressed & SYS_BTN_START) != 0u) {
        lock_and_commit_save();
        sound_play_sfx(SND_SFX_LOG_EXPLODE);
        return CARRY_ACT_LAUNCH_NEXT;
    }

    for (i = 0u; i < 5u; i++) {
        (void)video_draw_asset((u16)(CROM_ID_UI_CARRYOVER_0 + i), (s16)((u16)i << 6), 0, 0u);
    }

    /* 1. Bandeau de transition de difficulté (canal acier ty=11) */
    fix_hud_puts_centered(11u, HUD_PAL_GOLD, k_trans_banners[g_active_diff & 3u]);

    /* 2. Rangée supérieure des 8 encoches 16x16 : UNIQUEMENT deck_get_mini_asset (1x1 tuile, zéro '--') */
    for (i = 0u; i < 8u; i++) {
        u8 tx = k_top_notch_tx[i];
        if (i < g_earn_count) {
            u8 cid = g_earn_ids[i], clv = g_earn_lvs[i];
            (void)video_draw_asset(deck_get_mini_asset(cid), (s16)(k_top_notch_cx[i] - 8), 64, 0u);
            if (g_earn_sel[i] != 0u) {
                (void)video_draw_asset(CROM_ID_DECK_NOTCH_CHK, (s16)(k_top_notch_cx[i] - 6), 60, 0u);
            }
            fix_hud_put_tile(tx, 10u, (g_earn_sel[i] != 0u) ? HUD_PAL_GREEN : HUD_PAL_STEEL, (u8)'L');
            fix_hud_put_tile((u8)(tx + 1u), 10u, HUD_PAL_GOLD, (u8)((u8)'0' + clv));
        } else {
            fix_hud_puts(tx, 10u, HUD_PAL_WHITE, "  ");
        }
    }
    if (g_earn_count > 0u) {
        video_set_pal_highlight(101u, (u8)((g_ui_tick & 8u) != 0u));
        (void)video_draw_asset(CROM_ID_DECK_NOTCH_CUR, (s16)(k_top_notch_cx[g_cur_notch] - 16), 56, 0u);
    }

    /* 3. Les 3 grands emplacements blindés centraux : UNIQUEMENT deck_get_big_asset (48x64 = 3x4 tuiles) */
    for (i = 0u; i < CARRY_MAX_KEPT; i++) {
        u8 tx = k_keep_slot_tx[i];
        if (i < g_kept_count && g_kept_ids[i] < DECK_CARD_COUNT) {
            u8 cid = g_kept_ids[i], clv = g_kept_lvs[i];
            u8 merges = (u8)(cid == next_sig);
            (void)video_draw_asset(deck_get_big_asset(cid), (s16)(k_keep_slot_cx[i] - 24), 117, 0u);
            fix_hud_puts(tx, 22u, merges ? HUD_PAL_CYAN : HUD_PAL_GREEN, merges ? "FUS." : "LV. ");
            fix_hud_put_tile((u8)(tx + 3u), 22u, HUD_PAL_GOLD, (u8)((u8)'0' + clv));
        } else {
            fix_hud_puts(tx, 22u, HUD_PAL_DIM, "VIDE");
        }
    }

    /* 4. Flancs gauche/droit + Aperçu Code Tactique 6 lettres & détail de la carte survolée */
    fix_hud_puts(1u, 15u, HUD_PAL_STEEL, "GARDES");
    fix_hud_put_tile(2u, 17u, (g_refuse_flash != 0u) ? HUD_PAL_RED : HUD_PAL_GREEN, (u8)((u8)'0' + g_kept_count));
    fix_hud_puts(3u, 17u, HUD_PAL_WHITE, "/3");

    {
        carryover_save16_t preview = g_saved;
        g_saved.magic[0] = (u8)'H'; g_saved.target_difficulty = g_next_diff; g_saved.loop_rank = g_next_rank;
        for (i = 0u; i < 3u; i++) { g_saved.kept_card_id[i] = g_kept_ids[i]; g_saved.kept_card_lvl[i] = g_kept_lvs[i]; }
        g_saved.crc8 = compute_crc8((const u8 *)&g_saved, 15u);
        save_carryover_format_code(code7);
        g_saved = preview;
    }
    fix_hud_puts(33u, 15u, HUD_PAL_STEEL, "CODE :");
    fix_hud_puts(33u, 17u, HUD_PAL_CYAN, code7);

    fix_hud_puts(3u, 24u, HUD_PAL_WHITE, "                                  ");
    if (g_refuse_flash != 0u) {
        fix_hud_puts_centered(24u, HUD_PAL_RED, "MAXIMUM 3 BONUS CONSERVES ! (A=RETIRER)");
    } else if (g_earn_count > 0u) {
        u8 hc = g_earn_ids[g_cur_notch], hl = g_earn_lvs[g_cur_notch];
        if (hc == next_sig) {
            fix_hud_puts_centered(24u, HUD_PAL_CYAN, "ARME SIGNATURE SUIVANTE : FUSION LV !");
        } else {
            fix_hud_puts(6u, 24u, HUD_PAL_GOLD, deck_get_card_name(hc));
            fix_hud_puts(24u, 24u, HUD_PAL_GREEN, "ACQUIS LV.");
            fix_hud_put_tile(34u, 24u, HUD_PAL_GOLD, (u8)((u8)'0' + hl));
        }
    } else {
        fix_hud_puts_centered(24u, HUD_PAL_STEEL, "AUCUN BONUS EXTRA - START POUR CONTINUER");
    }
    return CARRY_ACT_NONE;
}
