/*
 * deck.c — Deck-Builder Rogue-lite 4+4 Cartes, Pioche Intelligente, Synergies LV.5 & Injection Carryover
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "deck.h"
#include "squad.h"
#include "player.h"
#include "math_rng.h"
#include "sound.h"

static deck_state_t g_deck;

/* Seuils progressifs de la jauge de Médailles : 100, 180, 280, 400, 540, 700, 880, 1080... */
static const u16 k_medal_thresholds[10] = {
    100u, 180u, 280u, 400u, 540u, 700u, 880u, 1080u, 1300u, 1540u
};

/* Arme signature (slot 0) associée à chaque difficulté / commando */
static const u8 k_hero_signature[HERO_COUNT] = {
    CARD_WPN_RIFLE,     /* Diff 0 FACILE    : BLAIN  -> Minigun M134   */
    CARD_WPN_MACHETE,   /* Diff 1 NORMAL    : BILLY  -> Machette       */
    CARD_WPN_PLASMA,    /* Diff 2 DIFFICILE : DILLON -> Laser Plasma   */
    CARD_WPN_MORTAR,    /* Diff 3 EXTREME   : DUTCH  -> Mortier M203   */
    CARD_WPN_RIFLE      /* ANNA fallback                               */
};

/* Passif partenaire déclenchant le bonus de Synergie quand l'arme atteint LV.5 */
static const u8 k_wpn_synergy_pas[DECK_WEAPON_KINDS] = {
    CARD_PAS_AMMO,      /* 0 Minigun  + 9 Munitions -> Double Rafale Perforante */
    CARD_PAS_BOOTS,     /* 1 Machette + 7 Bottes    -> Croissant Géant +40%     */
    CARD_PAS_KEVLAR,    /* 2 Feu      + 8 Kevlar    -> Nova Explosive +50%      */
    CARD_PAS_MAGNET,    /* 3 Plasma   + 6 Aimant    -> +2 Rebonds Électriques   */
    CARD_PAS_BOOTS,     /* 4 Couteaux + 7 Bottes    -> +1 Lame & Rotation x1.5  */
    CARD_PAS_AMMO       /* 5 Mortier  + 9 Munitions -> +1 Obus & Rayon +25%     */
};

static const char *const k_card_names[11] = {
    "MINIGUN COMMANDO", "MACHETTE JUNGLE ", "BOULES DE FEU   ",
    "LASER PLASMA    ", "COUTEAUX ORBIT. ", "MORTIER AUTO    ",
    "AIMANT MEDAILLES", "BOTTES VITESSE  ", "KEVLAR BLINDE   ",
    "MUNITIONS CHOC  ", "RATION SOIN +30 "
};

static const char *const k_card_shorts[11] = {
    "MINIGUN ", "MACHETTE", "FEU     ", "PLASMA  ", "COUTEAUX",
    "MORTIER ", "AIMANT  ", "BOTTES  ", "KEVLAR  ", "MUNITION", "SOIN+30 "
};

static const char *const k_card_descs[11] = {
    "RAFALE AUTO +CADENCE & EVENTAIL",
    "TAILLADE G/D CORPS-A-CORPS +DEG",
    "CONE DE BOULES DE FEU EXPLOSIF ",
    "RAYON CYAN RICOCHET SUR ECRAN  ",
    "LAMES TOURNANTES ANTI-HORDE    ",
    "SALVE D'OBUS LOURDS EN CLOCHE  ",
    "RAYON AIMANT +44PX & +MEDAILLES",
    "VITESSE COURSE +10% & ROULADE  ",
    "PV MAX +20, SOIN +20 & BLINDAGE",
    "CADENCE DE TIR +15% & +PUISS.  ",
    "RESTAURE +30 PV & +5000 POINTS "
};

u8 deck_signature_for_diff(u8 diff_0_3) { return (diff_0_3 < 4u) ? k_hero_signature[diff_0_3] : CARD_WPN_MORTAR; }

static void recompute_synergies(void) {
    u8 mask = 0u, w;
    for (w = 0u; w < DECK_WEAPON_KINDS; w++) {
        if (deck_get_weapon_level(w) >= DECK_MAX_LV && deck_get_passive_level(k_wpn_synergy_pas[w]) > 0u)
            mask |= (u8)(1u << w);
    }
    g_deck.synergy_mask = mask;
}

void deck_init_for_hero(u8 hero_idx) {
    u8 i, sig = (hero_idx < HERO_COUNT) ? k_hero_signature[hero_idx] : CARD_WPN_RIFLE;
    for (i = 0u; i < DECK_MAX_WEAPONS; i++)  { g_deck.wpn_id[i] = CARD_NONE; g_deck.wpn_lv[i] = 0u; }
    for (i = 0u; i < DECK_MAX_PASSIVES; i++) { g_deck.pas_id[i] = CARD_NONE; g_deck.pas_lv[i] = 0u; }
    for (i = 0u; i < DECK_HAND_SIZE; i++) {
        g_deck.hand_card[i] = CARD_RESCUE_HEAL; g_deck.hand_next_lv[i] = 1u; g_deck.hand_is_new[i] = 0u;
    }
    g_deck.wpn_id[0] = sig; g_deck.wpn_lv[0] = 1u; g_deck.wpn_count = 1u; g_deck.pas_count = 0u;
    g_deck.signature_id = sig; g_deck.synergy_mask = 0u; g_deck.medal_cur = 0u;
    g_deck.medal_next = k_medal_thresholds[0]; g_deck.draft_tier = 0u; g_deck.draft_pending = 0u;
    g_deck.reroll_avail = 1u; g_deck.xeno_surge_timer = 0u; g_deck.kevlar_shield_cd = 0u;
    g_deck.phead_collected = 0u; g_deck.bonus_max_hp = 0u;
}

void deck_tick_frame(void) {
    if (g_deck.xeno_surge_timer > 0u) g_deck.xeno_surge_timer--;
    if (g_deck.kevlar_shield_cd > 0u) g_deck.kevlar_shield_cd--;
}

u8 deck_get_weapon_level(u8 wpn_card_0_5) {
    u8 i;
    if (wpn_card_0_5 < DECK_WEAPON_KINDS)
        for (i = 0u; i < DECK_MAX_WEAPONS; i++) if (g_deck.wpn_id[i] == wpn_card_0_5) return g_deck.wpn_lv[i];
    return 0u;
}

u8 deck_get_passive_level(u8 pas_card_6_9) {
    u8 i;
    if (pas_card_6_9 >= CARD_PAS_MAGNET && pas_card_6_9 < DECK_CARD_COUNT)
        for (i = 0u; i < DECK_MAX_PASSIVES; i++) if (g_deck.pas_id[i] == pas_card_6_9) return g_deck.pas_lv[i];
    return 0u;
}

u8 deck_get_card_level(u8 cid) { return (cid < DECK_WEAPON_KINDS) ? deck_get_weapon_level(cid) : deck_get_passive_level(cid); }
u8 deck_has_synergy(u8 w) { return (u8)(w < DECK_WEAPON_KINDS && ((g_deck.synergy_mask & (1u << w)) != 0u)); }

static void apply_kevlar_hp_gain(u8 delta_lv) {
    u8 gain = (u8)(delta_lv << 1); /* +2 PV internes = +20 PV affichés par niveau */
    g_deck.bonus_max_hp = (u8)(g_deck.bonus_max_hp + gain);
    squad_heal_all_living(gain);
}

u8 deck_apply_card_direct(u8 card_id, u8 target_lv) {
    u8 i;
    if (card_id == CARD_RESCUE_HEAL) {
        squad_heal_all_living(3u); /* +30 PV */
        player_add_score(5000u);
        return 1u;
    }
    if (card_id >= DECK_CARD_COUNT) return 0u;
    if (target_lv > DECK_MAX_LV) target_lv = DECK_MAX_LV;
    if (target_lv == 0u) target_lv = 1u;

    if (card_id < DECK_WEAPON_KINDS) {
        for (i = 0u; i < DECK_MAX_WEAPONS; i++) {
            if (g_deck.wpn_id[i] == card_id) {
                if (target_lv > g_deck.wpn_lv[i]) g_deck.wpn_lv[i] = target_lv;
                else if (g_deck.wpn_lv[i] < DECK_MAX_LV) g_deck.wpn_lv[i]++;
                recompute_synergies();
                return g_deck.wpn_lv[i];
            }
        }
        for (i = 0u; i < DECK_MAX_WEAPONS; i++) {
            if (g_deck.wpn_id[i] == CARD_NONE) {
                g_deck.wpn_id[i] = card_id;
                g_deck.wpn_lv[i] = target_lv;
                g_deck.wpn_count++;
                recompute_synergies();
                return target_lv;
            }
        }
    } else {
        for (i = 0u; i < DECK_MAX_PASSIVES; i++) {
            if (g_deck.pas_id[i] == card_id) {
                u8 old_lv = g_deck.pas_lv[i];
                u8 new_lv = (target_lv > old_lv) ? target_lv : (u8)((old_lv < DECK_MAX_LV) ? (old_lv + 1u) : old_lv);
                g_deck.pas_lv[i] = new_lv;
                if (card_id == CARD_PAS_KEVLAR && new_lv > old_lv) apply_kevlar_hp_gain((u8)(new_lv - old_lv));
                recompute_synergies();
                return new_lv;
            }
        }
        for (i = 0u; i < DECK_MAX_PASSIVES; i++) {
            if (g_deck.pas_id[i] == CARD_NONE) {
                g_deck.pas_id[i] = card_id;
                g_deck.pas_lv[i] = target_lv;
                g_deck.pas_count++;
                if (card_id == CARD_PAS_KEVLAR) apply_kevlar_hp_gain(target_lv);
                recompute_synergies();
                return target_lv;
            }
        }
    }
    return 0u;
}

void deck_inject_carryover(const u8 card_ids[3], const u8 card_lvs[3]) {
    u8 i;
    for (i = 0u; i < 3u; i++) {
        u8 cid = card_ids[i], clv = card_lvs[i];
        if (cid >= DECK_CARD_COUNT || clv == 0u) continue;
        if (clv > DECK_MAX_LV) clv = DECK_MAX_LV;
        /* Si l'arme conservée correspond à l'arme signature du nouveau commando, fusionne/conserve son LV ! */
        if (cid == g_deck.wpn_id[0]) {
            u8 merged = (clv > g_deck.wpn_lv[0]) ? clv : (u8)(g_deck.wpn_lv[0] + 1u);
            if (merged > DECK_MAX_LV) merged = DECK_MAX_LV;
            g_deck.wpn_lv[0] = merged;
            recompute_synergies();
        } else {
            (void)deck_apply_card_direct(cid, clv);
        }
    }
}

void deck_draw_hand(u8 is_reroll) {
    u8 new_pool[DECK_CARD_COUNT], upg_pool[DECK_CARD_COUNT];
    u8 prev0 = g_deck.hand_card[0];
    u8 n_new = 0u, n_upg = 0u, picked_mask = 0u, c, i;

    for (c = 0u; c < DECK_CARD_COUNT; c++) {
        u8 lv = deck_get_card_level(c);
        if (lv > 0u) {
            if (lv < DECK_MAX_LV) upg_pool[n_upg++] = c;
        } else if (c < DECK_WEAPON_KINDS) {
            if (g_deck.wpn_count < DECK_MAX_WEAPONS) new_pool[n_new++] = c;
        } else {
            if (g_deck.pas_count < DECK_MAX_PASSIVES) new_pool[n_new++] = c;
        }
    }

    /* Mélange Fisher-Yates sans division ni modulo (masque & 7 / comparaison) */
    for (i = 0u; i < n_new; i++) {
        u8 j = (u8)(rng_u8() & 7u);
        if (j < n_new) { u8 t = new_pool[i]; new_pool[i] = new_pool[j]; new_pool[j] = t; }
    }
    for (i = 0u; i < n_upg; i++) {
        u8 j = (u8)(rng_u8() & 7u);
        if (j < n_upg) { u8 t = upg_pool[i]; upg_pool[i] = upg_pool[j]; upg_pool[j] = t; }
    }
    if (is_reroll != 0u && n_new > 1u && new_pool[0] == prev0) {
        u8 t = new_pool[0]; new_pool[0] = new_pool[n_new - 1u]; new_pool[n_new - 1u] = t;
    }

    /* Mix intelligent : Nouvelles Cartes + Upgrades LV+1 tant que des slots sont libres */
    {
        u8 in_new = 0u, in_upg = 0u;
        for (i = 0u; i < DECK_HAND_SIZE; i++) {
            u8 pick = CARD_RESCUE_HEAL;
            u8 want_upg = (u8)((n_new == 0u) || (i == 1u && in_upg < n_upg) || (i == 3u && in_upg < n_upg && ((rng_u8() & 1u) != 0u)));
            if (want_upg != 0u && in_upg < n_upg) {
                while (in_upg < n_upg && ((picked_mask & (1u << upg_pool[in_upg])) != 0u)) in_upg++;
                if (in_upg < n_upg) pick = upg_pool[in_upg++];
            }
            if (pick == CARD_RESCUE_HEAL && in_new < n_new) {
                while (in_new < n_new && ((picked_mask & (1u << new_pool[in_new])) != 0u)) in_new++;
                if (in_new < n_new) pick = new_pool[in_new++];
            }
            if (pick == CARD_RESCUE_HEAL && in_upg < n_upg) {
                while (in_upg < n_upg && ((picked_mask & (1u << upg_pool[in_upg])) != 0u)) in_upg++;
                if (in_upg < n_upg) pick = upg_pool[in_upg++];
            }
            g_deck.hand_card[i] = pick;
            if (pick < DECK_CARD_COUNT) {
                u8 cur = deck_get_card_level(pick);
                picked_mask |= (u8)(1u << pick);
                g_deck.hand_is_new[i] = (u8)(cur == 0u);
                g_deck.hand_next_lv[i] = (u8)(cur + 1u);
            } else {
                g_deck.hand_is_new[i] = 0u;
                g_deck.hand_next_lv[i] = 1u;
            }
        }
    }
}

u8 deck_reroll_hand(void) {
    if (g_deck.reroll_avail == 0u) return 0u;
    g_deck.reroll_avail = 0u;
    deck_draw_hand(1u);
    sound_play_sfx(SND_SFX_UI_BLIP);
    return 1u;
}

void deck_pick_hand_slot(u8 hand_idx) {
    u8 cid, nlv;
    if (hand_idx >= DECK_HAND_SIZE) hand_idx = 0u;
    cid = g_deck.hand_card[hand_idx];
    nlv = g_deck.hand_next_lv[hand_idx];
    (void)deck_apply_card_direct(cid, nlv);
    g_deck.draft_pending = 0u;
}

void deck_close_draft(void) { g_deck.draft_pending = 0u; }
u8   deck_has_pending_draft(void) { return g_deck.draft_pending; }

void deck_add_medal_points(u16 pts) {
    u8 mag_lv = deck_get_passive_level(CARD_PAS_MAGNET);
    if (mag_lv >= 3u) pts = (u16)(pts + (pts >> 2));
    g_deck.medal_cur = (u16)(g_deck.medal_cur + pts);
    if (g_deck.draft_pending == 0u && g_deck.medal_cur >= g_deck.medal_next) {
        g_deck.medal_cur = (u16)(g_deck.medal_cur - g_deck.medal_next);
        g_deck.draft_tier++;
        g_deck.medal_next = (g_deck.draft_tier < 10u)
            ? k_medal_thresholds[g_deck.draft_tier]
            : (u16)(1540u + ((u16)(g_deck.draft_tier - 9u) << 8));
        g_deck.reroll_avail = 1u;
        deck_draw_hand(0u);
        g_deck.draft_pending = 1u;
    }
}

u8 deck_get_medal_gauge_pct(void) {
    u16 cur = g_deck.medal_cur, nxt = g_deck.medal_next;
    u8 pct = 0u;
    if (nxt == 0u || cur >= nxt) return 100u;
    /* Approximation rapide 0..100 en 7 paliers binaires (0 division !) */
    {
        u16 rem = cur, half = (u16)(nxt >> 1), step = 50u;
        while (step > 0u && half > 0u) {
            if (rem >= half) { rem = (u16)(rem - half); pct = (u8)(pct + step); }
            half >>= 1;
            step >>= 1;
        }
    }
    return (pct > 100u) ? 100u : pct;
}

void deck_add_phead(void) {
    if (g_deck.phead_collected < 99u) g_deck.phead_collected++;
}

u8 deck_grant_random_level_up(u8 *out_card_id, u8 *out_new_lv) {
    u8 cands[8], n = 0u, i;
    for (i = 0u; i < DECK_MAX_WEAPONS; i++)
        if (g_deck.wpn_id[i] < DECK_CARD_COUNT && g_deck.wpn_lv[i] < DECK_MAX_LV) cands[n++] = g_deck.wpn_id[i];
    for (i = 0u; i < DECK_MAX_PASSIVES; i++)
        if (g_deck.pas_id[i] < DECK_CARD_COUNT && g_deck.pas_lv[i] < DECK_MAX_LV) cands[n++] = g_deck.pas_id[i];
    if (n == 0u) return 0u;
    {
        u8 idx = (u8)(rng_u8() & 7u);
        while (idx >= n) idx = (u8)(idx - n);
        *out_card_id = cands[idx];
        *out_new_lv = deck_apply_card_direct(cands[idx], (u8)(deck_get_card_level(cands[idx]) + 1u));
    }
    return 1u;
}

u8 deck_grant_random_surprise_card(u8 *out_card_id, u8 *out_new_lv) {
    u8 cands[DECK_CARD_COUNT], n = 0u, c;
    for (c = 0u; c < DECK_CARD_COUNT; c++) {
        if (deck_get_card_level(c) == 0u) {
            if ((c < DECK_WEAPON_KINDS && g_deck.wpn_count < DECK_MAX_WEAPONS) ||
                (c >= DECK_WEAPON_KINDS && g_deck.pas_count < DECK_MAX_PASSIVES)) cands[n++] = c;
        }
    }
    if (n == 0u) return deck_grant_random_level_up(out_card_id, out_new_lv);
    {
        u8 idx = (u8)(rng_u8() & 15u);
        while (idx >= n) idx = (u8)(idx - n);
        *out_card_id = cands[idx];
        *out_new_lv = deck_apply_card_direct(cands[idx], 1u);
    }
    return 1u;
}

void deck_trigger_xeno_surge(void) {
    g_deck.xeno_surge_timer = XENO_SURGE_FRAMES;
    player_grant_invuln(180u);
}

u8 deck_try_absorb_kevlar_hit(void) {
    u8 lv = deck_get_passive_level(CARD_PAS_KEVLAR);
    if (lv == 0u || g_deck.kevlar_shield_cd > 0u) return 0u;
    g_deck.kevlar_shield_cd = (u16)(660u - ((u16)lv << 6)); /* Bouclier 1 coup toutes les ~10s -> ~5.5s */
    return 1u;
}

u8 deck_collect_earned_cards(u8 out_ids[8], u8 out_lvs[8]) {
    u8 n = 0u, i;
    for (i = 0u; i < DECK_MAX_WEAPONS; i++) {
        u8 cid = g_deck.wpn_id[i], clv = g_deck.wpn_lv[i];
        if (cid >= DECK_CARD_COUNT || clv == 0u) continue;
        /* Exclut l'arme native de départ LV.1 si elle n'a pas été améliorée pendant la run */
        if (i == 0u && cid == g_deck.signature_id && clv <= 1u) continue;
        out_ids[n] = cid; out_lvs[n] = clv; n++;
    }
    for (i = 0u; i < DECK_MAX_PASSIVES; i++) {
        u8 cid = g_deck.pas_id[i], clv = g_deck.pas_lv[i];
        if (cid >= DECK_CARD_COUNT || clv == 0u) continue;
        out_ids[n] = cid; out_lvs[n] = clv; n++;
    }
    return n;
}

const deck_state_t *deck_get(void) { return &g_deck; }
const char *deck_get_card_name(u8 card_id)  { return (card_id <= 10u) ? k_card_names[card_id]  : ""; }
const char *deck_get_card_short(u8 card_id) { return (card_id <= 10u) ? k_card_shorts[card_id] : ""; }
const char *deck_get_card_desc(u8 card_id, u8 next_lv) {
    if (card_id < DECK_WEAPON_KINDS && next_lv >= DECK_MAX_LV &&
        deck_get_passive_level(k_wpn_synergy_pas[card_id]) > 0u) {
        return "LV.5 MAX + SYNERGIE PASSIVE !! ";
    }
    return (card_id <= 10u) ? k_card_descs[card_id] : "";
}
