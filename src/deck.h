/*
 * deck.h — Structure Deck-Builder Rogue-lite (4 Armes Actives + 4 Passifs, LV.1..5 & Synergies)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_DECK_H
#define HUNTER_DECK_H

#include "neogeo_hw.h"

/* 6 Cartes d'Armes Actives (Ligne 2 de hd_predator_heads_deck_cards) */
#define CARD_WPN_RIFLE      0u  /* Arme Commando / Minigun M134 */
#define CARD_WPN_MACHETE    1u  /* Taillade Machette Jungle     */
#define CARD_WPN_FIREBALL   2u  /* Salve Boules de Feu          */
#define CARD_WPN_PLASMA     3u  /* Laser Plasma Ricochet        */
#define CARD_WPN_KNIVES     4u  /* Couteaux Orbitaux            */
#define CARD_WPN_MORTAR     5u  /* Mortier Automatique          */
#define DECK_WEAPON_KINDS   6u

/* 4 Cartes d'Atouts Passifs (Ligne 3 de hd_predator_heads_deck_cards) */
#define CARD_PAS_MAGNET     6u  /* Aimant Médailles (+Rayon & +Jauge) */
#define CARD_PAS_BOOTS      7u  /* Bottes Vitesse (+Course & Roulade) */
#define CARD_PAS_KEVLAR     8u  /* Kevlar (+20 PV Max/LV & Blindage)  */
#define CARD_PAS_AMMO       9u  /* Munitions (+Cadence & +Dégâts)     */
#define DECK_CARD_COUNT     10u

/* Carte de secours quand les 8 slots sont pleins à LV.5 */
#define CARD_RESCUE_HEAL    10u /* Soin +30 PV & +5000 Score          */
#define CARD_NONE           0xFFu

#define DECK_MAX_WEAPONS    4u
#define DECK_MAX_PASSIVES   4u
#define DECK_HAND_SIZE      4u
#define DECK_MAX_LV         5u

#define XENO_SURGE_FRAMES   480u /* 8.0 s : cadence x2 + bouclier xéno */

typedef struct {
    u8  wpn_id[DECK_MAX_WEAPONS];
    u8  wpn_lv[DECK_MAX_WEAPONS];
    u8  pas_id[DECK_MAX_PASSIVES];
    u8  pas_lv[DECK_MAX_PASSIVES];
    u8  wpn_count;
    u8  pas_count;
    u8  signature_id;
    u8  synergy_mask;
    u16 medal_cur;
    u16 medal_next;
    u8  draft_tier;
    u8  draft_pending;
    u8  reroll_avail;
    u8  hand_card[DECK_HAND_SIZE];
    u8  hand_next_lv[DECK_HAND_SIZE];
    u8  hand_is_new[DECK_HAND_SIZE];
    u16 xeno_surge_timer;
    u16 kevlar_shield_cd;
    u8  phead_collected;
    u8  bonus_max_hp;
} deck_state_t;

void deck_init_for_hero(u8 hero_idx);
void deck_tick_frame(void);
void deck_inject_carryover(const u8 card_ids[3], const u8 card_lvs[3]);

void deck_add_medal_points(u16 pts);
u8   deck_get_medal_gauge_pct(void);
void deck_add_phead(void);

u8   deck_has_pending_draft(void);
void deck_draw_hand(u8 is_reroll);
u8   deck_reroll_hand(void);
void deck_pick_hand_slot(u8 hand_idx);
void deck_close_draft(void);

u8   deck_apply_card_direct(u8 card_id, u8 target_lv);
u8   deck_grant_random_level_up(u8 *out_card_id, u8 *out_new_lv);
u8   deck_grant_random_surprise_card(u8 *out_card_id, u8 *out_new_lv);
void deck_trigger_xeno_surge(void);
u8   deck_try_absorb_kevlar_hit(void);

u8   deck_get_card_level(u8 card_id);
u8   deck_get_weapon_level(u8 wpn_card_0_5);
u8   deck_get_passive_level(u8 pas_card_6_9);
u8   deck_has_synergy(u8 wpn_card_0_5);
u8   deck_signature_for_diff(u8 diff_0_3);
u8   deck_collect_earned_cards(u8 out_ids[8], u8 out_lvs[8]);

const deck_state_t *deck_get(void);
const char *deck_get_card_name(u8 card_id);
const char *deck_get_card_short(u8 card_id);
const char *deck_get_card_desc(u8 card_id, u8 next_lv);

#endif /* HUNTER_DECK_H */
