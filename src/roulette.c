/*
 * roulette.c — Quota Strict Têtes Predator (Max 2 en Diff 0..2, 0 en Extrême) & Roulette Trophée Xéno
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "roulette.h"
#include "deck.h"
#include "save_carryover.h"
#include "player.h"
#include "squad.h"
#include "director.h"
#include "proc_map.h"
#include "timed_bombs.h"
#include "math_rng.h"
#include "video.h"
#include "fix_hud.h"
#include "sound.h"
#include "crom_assets.h"

typedef struct {
    s16 wx, wy;
    u16 ttl;
    u8  variant, active;
} pred_head_drop_t;

static pred_head_drop_t g_heads[MAX_PRED_HEAD_DROPS];
static u16 g_drop_anim_tick;

static u8  g_roul_open, g_roul_just_opened;
static u8  g_roul_cur, g_roul_winner, g_roul_steps, g_roul_slide_px;
static u8  g_awarded_card, g_awarded_lv;
static u16 g_roul_timer;

static const char *const k_prize_titles[ROUL_PRIZE_COUNT] = {
    "AMELIORATION +1 NIVEAU GRATUIT",
    "CARTE SURPRISE DANS LE DECK   ",
    "SURCHARGE XENO (8S CADENCE X2)",
    "PLUIE DE 3 CHARGES C4 AUTO 2S ",
    "REGENERATION XENO SOIN +50 PV "
};

static const char *const k_prize_descs[ROUL_PRIZE_COUNT] = {
    "MONTE AU HASARD UNE CARTE LV+1 ",
    "AJOUTE UNE ARME OU UN PASSIF ! ",
    "TIR X2 + BOUCLIER INVINCIBLE 8S",
    "LANCE 3 C4 EXPLOSIFS SUR MEUTE ",
    "SOIGNE +50 PV & +2500 POINTS ! "
};

u8 roulette_get_max_heads(void) {
    /* En EXTRÊME / difficulté maximale (diff >= 3, Dutch & EXTRÊME+) : 0 Tête de Predator ! */
    return (save_carryover_get_active_diff() >= 3u) ? MAX_PREDATOR_HEADS_EXT : MAX_PREDATOR_HEADS_STD;
}

u8 roulette_count_heads_on_ground(void) {
    u8 i, cnt = 0u;
    for (i = 0u; i < MAX_PRED_HEAD_DROPS; i++) {
        if (g_heads[i].active != 0u) cnt++;
    }
    return cnt;
}

u8 roulette_can_drop_predator_head(void) {
    u8 max_h = roulette_get_max_heads();
    if (max_h == 0u) return 0u;
    return (u8)((deck_get()->phead_collected + roulette_count_heads_on_ground()) < max_h);
}

void roulette_reset_drops(void) {
    u8 i;
    for (i = 0u; i < MAX_PRED_HEAD_DROPS; i++) g_heads[i].active = 0u;
    g_drop_anim_tick = 0u;
}

void roulette_init(void) {
    roulette_reset_drops();
    g_roul_open = 0u; g_roul_just_opened = 0u;
    g_roul_cur = 0u; g_roul_winner = 0u; g_roul_steps = 0u; g_roul_slide_px = 0u;
    g_roul_timer = 0u; g_awarded_card = CARD_NONE; g_awarded_lv = 0u;
}

void roulette_spawn_predator_head(s16 wx, s16 wy, u8 is_boss) {
    u8 i;
    /* Quota strict : max 2 par niveau en FACILE/NORMAL/DIFFICILE, et 0 absolu en EXTRÊME ! */
    if (roulette_can_drop_predator_head() == 0u) return;

    if (wx < 48) wx = 48; else if (wx > (WORLD_WIDTH_PX - 48)) wx = (s16)(WORLD_WIDTH_PX - 48);
    if (wy < 48) wy = 48; else if (wy > (WORLD_HEIGHT_PX - 48)) wy = (s16)(WORLD_HEIGHT_PX - 48);

    for (i = 0u; i < MAX_PRED_HEAD_DROPS; i++) {
        if (g_heads[i].active == 0u) {
            g_heads[i].wx = wx;
            g_heads[i].wy = wy;
            g_heads[i].ttl = PRED_HEAD_TTL_FRAMES;
            g_heads[i].variant = (is_boss != 0u) ? 3u : (u8)(rng_u8() & 1u);
            g_heads[i].active = 1u;
            return;
        }
    }
}

static u8 pick_valid_random_prize(void) {
    u8 p = (u8)(rng_u8() & 7u);
    while (p >= ROUL_PRIZE_COUNT) p = (u8)(p - ROUL_PRIZE_COUNT);
    if (p == ROUL_PRIZE_SURPRISE) {
        const deck_state_t *dk = deck_get();
        if (dk->wpn_count >= DECK_MAX_WEAPONS && dk->pas_count >= DECK_MAX_PASSIVES) {
            p = ROUL_PRIZE_UPG_LV;
        }
    }
    return p;
}

static void apply_roulette_prize(u8 prize) {
    g_awarded_card = CARD_NONE; g_awarded_lv = 0u;
    if (prize == ROUL_PRIZE_UPG_LV) {
        if (deck_grant_random_level_up(&g_awarded_card, &g_awarded_lv) == 0u) {
            deck_trigger_xeno_surge(); g_roul_winner = ROUL_PRIZE_XENO_SURGE;
        }
    } else if (prize == ROUL_PRIZE_SURPRISE) {
        if (deck_grant_random_surprise_card(&g_awarded_card, &g_awarded_lv) == 0u) {
            deck_trigger_xeno_surge(); g_roul_winner = ROUL_PRIZE_XENO_SURGE;
        }
    } else if (prize == ROUL_PRIZE_XENO_SURGE) {
        deck_trigger_xeno_surge();
    } else if (prize == ROUL_PRIZE_C4_RAIN) {
        timed_bombs_spawn_c4_rain(3u);
    } else {
        squad_heal_all_living(5u);
        player_add_score(2500u);
    }
    sound_play_sfx(SND_SFX_LOG_EXPLODE);
}

void roulette_open_modal(void) {
    u8 win, offset = 2u;
    if (roulette_get_max_heads() == 0u) return;
    win = pick_valid_random_prize();
    g_roul_open = 1u; g_roul_just_opened = 1u; g_roul_winner = win;
    g_roul_cur = (win >= offset) ? (u8)(win - offset) : (u8)(win + ROUL_PRIZE_COUNT - offset);
    g_roul_steps = 12u; g_roul_slide_px = 0u; g_roul_timer = 0u;
    g_awarded_card = CARD_NONE; g_awarded_lv = 0u;

    video_set_bg_enabled(0u);
    video_set_thermal_flash(PAL_MODE_DAY);
    video_purge_all_sprites_and_cache();
    sound_push_overlay_bgm(BGM_ROULETTE);
}

static void close_roulette_to_gameplay(void) {
    const player_t *pl = player_get();
    g_roul_open = 0u;
    sound_pop_overlay_bgm();
    video_set_bg_enabled(1u);
    video_scroll_bg(pl->cam_x, pl->cam_y);
    video_set_thermal_flash(director_get_bg_pal_mode(0u));
    video_purge_all_sprites_and_cache();
    fix_hud_init_gameplay();
}

void roulette_update_drops(s16 pl_x, s16 pl_y) {
    u8 i, max_h = roulette_get_max_heads();
    s16 pull_r;

    if (max_h == 0u) {
        roulette_reset_drops();
        return;
    }
    pull_r = (s16)(44 + ((s16)deck_get_passive_level(CARD_PAS_MAGNET) << 4));
    g_drop_anim_tick++;
    for (i = 0u; i < MAX_PRED_HEAD_DROPS; i++) {
        pred_head_drop_t *h = &g_heads[i];
        s16 dx, dy, dist;
        if (h->active == 0u) continue;
        if (deck_get()->phead_collected >= max_h || h->ttl <= 1u) { h->active = 0u; continue; }
        h->ttl--;

        dx = (s16)(pl_x - h->wx); dy = (s16)(pl_y - h->wy);
        dist = manhattan16(dx, dy);
        if (dist <= pull_r) {
            h->wx = (s16)(h->wx + ((dx > 2) ? 3 : ((dx < -2) ? -3 : dx)));
            h->wy = (s16)(h->wy + ((dy > 2) ? 3 : ((dy < -2) ? -3 : dy)));
        }
        if (dist <= 28 && g_roul_open == 0u && deck_has_pending_draft() == 0u) {
            h->active = 0u;
            deck_add_phead();
            player_add_score(1000u);
            sound_play_sfx(SND_SFX_PREDATOR_CLICK);
            roulette_open_modal();
            return;
        }
    }
}

void roulette_render_drops(s16 cam_x, s16 cam_y) {
    u8 i;
    s16 bob = ((g_drop_anim_tick & 16u) != 0u) ? -2 : 0;
    if (roulette_get_max_heads() == 0u) return;
    for (i = 0u; i < MAX_PRED_HEAD_DROPS; i++) {
        const pred_head_drop_t *h = &g_heads[i];
        s16 sx, sy; u16 spr;
        if (h->active == 0u) continue;
        if (h->ttl < 120u && ((h->ttl & 4u) != 0u)) continue;
        sx = (s16)(h->wx - cam_x - 16);
        sy = (s16)(h->wy - cam_y - 24 + bob);
        if (sx <= -32 || sx >= SCREEN_W || sy <= -32 || sy >= SCREEN_H) continue;

        if (h->variant == 3u)      spr = CROM_ID_PHEAD_3;
        else if (h->variant == 0u) spr = ((g_drop_anim_tick & 16u) != 0u) ? CROM_ID_PHEAD_0 : CROM_ID_PHEAD_2;
        else                       spr = ((g_drop_anim_tick & 8u) != 0u)  ? CROM_ID_PHEAD_1 : CROM_ID_PHEAD_2;
        (void)video_draw_asset(CROM_ID_FX_SHADOW_OVAL, (s16)(sx + 8), (s16)(h->wy - cam_y - 4), 0u);
        (void)video_draw_asset(spr, sx, sy, 0u);
    }
}

u8 roulette_find_nearest_head(s16 px, s16 py, s16 *out_wx, s16 *out_wy) {
    u8 i, found = 0u; s16 best = 30000;
    if (roulette_get_max_heads() == 0u) return 0u;
    for (i = 0u; i < MAX_PRED_HEAD_DROPS; i++) {
        if (g_heads[i].active != 0u) {
            s16 d = manhattan16((s16)(g_heads[i].wx - px), (s16)(g_heads[i].wy - py));
            if (d < best) { best = d; *out_wx = g_heads[i].wx; *out_wy = g_heads[i].wy; found = 1u; }
        }
    }
    return found;
}

u8 roulette_is_open(void) { return g_roul_open; }

static u8 wrap_prize5(s16 v) {
    while (v < 0) v = (s16)(v + (s16)ROUL_PRIZE_COUNT);
    while (v >= (s16)ROUL_PRIZE_COUNT) v = (s16)(v - (s16)ROUL_PRIZE_COUNT);
    return (u8)v;
}

static void draw_prize_emblem(u8 prize, s16 cx, s16 cy) {
    if (prize == ROUL_PRIZE_UPG_LV) {
        u8 cid = (g_awarded_card < DECK_CARD_COUNT) ? g_awarded_card : deck_get()->wpn_id[0];
        (void)video_draw_asset(deck_get_big_asset(cid), (s16)(cx - 24), (s16)(cy - 32), 0u);
    } else if (prize == ROUL_PRIZE_SURPRISE) {
        u8 cid = (g_awarded_card < DECK_CARD_COUNT) ? g_awarded_card : CARD_WPN_FIREBALL;
        (void)video_draw_asset(deck_get_big_asset(cid), (s16)(cx - 24), (s16)(cy - 32), 0u);
    } else if (prize == ROUL_PRIZE_XENO_SURGE) {
        (void)video_draw_asset(CROM_ID_PHEAD_1, (s16)(cx - 16), (s16)(cy - 16), 0u);
    } else if (prize == ROUL_PRIZE_C4_RAIN) {
        (void)video_draw_asset(deck_get_big_asset(CARD_WPN_MORTAR), (s16)(cx - 24), (s16)(cy - 32), 0u);
    } else {
        (void)video_draw_asset(deck_get_big_asset(CARD_PAS_KEVLAR), (s16)(cx - 24), (s16)(cy - 32), 0u);
    }
}

u8 roulette_update_and_render(const arcade_input_t *in) {
    static const s8  k_off[5]     = { -2, -1, 0, 1, 2 };
    static const s16 k_base_cx[5] = { 44, 102, 160, 218, 276 };
    u8 i, landed, rf, focus;
    s16 slide_dx;

    if (g_roul_open == 0u) return 0u;
    g_roul_timer++;

    if (g_roul_just_opened != 0u) {
        g_roul_just_opened = 0u;
    } else if (g_roul_steps > 0u) {
        u8 spd = (g_roul_steps > 7u) ? 10u : ((g_roul_steps > 3u) ? 6u : 4u);
        g_roul_slide_px = (u8)(g_roul_slide_px + spd);
        if (g_roul_slide_px >= 58u) {
            g_roul_slide_px = 0u; g_roul_cur = wrap_prize5((s16)g_roul_cur + 1); g_roul_steps--;
            sound_play_sfx(SND_SFX_UI_BLIP);
            if (g_roul_steps == 0u) {
                g_roul_cur = g_roul_winner; apply_roulette_prize(g_roul_winner); g_roul_timer = 0u;
            }
        } else if (g_roul_timer > 16u &&
                   (((in->pressed & (INPUT_BTN_A | INPUT_BTN_B)) != 0u) || ((in->sys_pressed & SYS_BTN_START) != 0u))) {
            g_roul_steps = 0u; g_roul_slide_px = 0u; g_roul_cur = g_roul_winner;
            apply_roulette_prize(g_roul_winner); g_roul_timer = 0u;
        }
    } else if (g_roul_timer > 18u &&
               (((in->pressed & (INPUT_BTN_A | INPUT_BTN_B)) != 0u) ||
                ((in->sys_pressed & SYS_BTN_START) != 0u) || g_roul_timer >= 180u)) {
        close_roulette_to_gameplay();
        return 0u;
    }

    video_set_bg_enabled(0u);
    video_discard_world_and_hud();
    for (i = 0u; i < 5u; i++) (void)video_draw_asset((u16)(CROM_ID_UI_HQ_0 + i), (s16)((u16)i << 6), 0, 0u);
    (void)video_draw_asset(CROM_ID_PHEAD_1, 24, 15, 0u);

    landed = (u8)(g_roul_steps == 0u);
    rf = landed ? (((g_roul_timer & 4u) != 0u) ? 3u : 2u) : (u8)((g_roul_timer >> 2) & 3u);
    slide_dx = (s16)g_roul_slide_px;
    focus = (g_roul_slide_px >= 29u) ? wrap_prize5((s16)g_roul_cur + 1) : g_roul_cur;

    fix_hud_puts(9u, 2u, HUD_PAL_GREEN, "ROULETTE TROPHEE XENO");
    fix_hud_puts(10u, 4u, HUD_PAL_GOLD, "TETE PREDATOR ");
    fix_hud_put_tile(24u, 4u, HUD_PAL_CYAN, (u8)((u8)'0' + deck_get()->phead_collected));
    fix_hud_puts(25u, 4u, HUD_PAL_WHITE, "/2");

    for (i = 0u; i < 5u; i++) {
        u8 pid = wrap_prize5((s16)g_roul_cur + (s16)k_off[i]);
        s16 cx = (s16)(k_base_cx[i] - slide_dx);
        if (cx >= 36 && cx <= 284) draw_prize_emblem(pid, cx, 114);
    }
    (void)video_draw_asset((u16)(CROM_ID_ROUL_FRAME_0 + rf), 128, 82, 0u);
    (void)video_draw_asset(CROM_ID_HUD_ARR_S_GREEN, 152, 68, 0u);

    fix_hud_puts(3u, 19u, HUD_PAL_WHITE, "                                  ");
    fix_hud_puts(3u, 20u, HUD_PAL_WHITE, "                                  ");
    fix_hud_puts(3u, 22u, HUD_PAL_WHITE, "                                  ");
    fix_hud_puts_centered(19u, landed ? HUD_PAL_GREEN : HUD_PAL_WHITE, k_prize_titles[focus]);
    fix_hud_puts_centered(20u, landed ? HUD_PAL_GOLD  : HUD_PAL_STEEL, k_prize_descs[focus]);

    if (landed != 0u && g_awarded_card < DECK_CARD_COUNT) {
        fix_hud_puts(6u, 22u, HUD_PAL_CYAN, deck_get_card_name(g_awarded_card));
        fix_hud_puts(28u, 22u, HUD_PAL_GOLD, "-> LV.");
        fix_hud_put_tile(34u, 22u, HUD_PAL_GREEN, (u8)((u8)'0' + g_awarded_lv));
    } else if (landed != 0u) {
        fix_hud_puts_centered(22u, HUD_PAL_CYAN, "BONUS XENO ACTIF IMMEDIATEMENT !");
    } else {
        fix_hud_puts_centered(22u, ((g_roul_timer & 8u) != 0u) ? HUD_PAL_GOLD : HUD_PAL_GREEN,
                              "TIRAGE ALEATOIRE XENO...");
    }
    fix_hud_puts(3u, 25u, HUD_PAL_WHITE, "                                  ");
    fix_hud_puts_centered(25u, landed ? HUD_PAL_GOLD : HUD_PAL_STEEL,
                          landed ? "[A / B / START] REPRENDRE COMBAT" : "[A / B] ARRETER LA ROULETTE");
    return 1u;
}
