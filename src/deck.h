/*
 * deck.h — Table Verrouillée g_card_defs[10] (CARD_BIG_TILE 48x64 vs CARD_MINI_TILE 16x16) & Deck 4+4
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_DECK_H
#define HUNTER_DECK_H

#include "neogeo_hw.h"

/* Ligne 2 de hd_predator_heads_deck_cards (Armes Actives 0..5, de gauche à droite) */
#define CARD_WPN_RIFLE      0u  /* 0: Arme Commando / Minigun (RAFALE COMMANDO)       */
#define CARD_WPN_MACHETE    1u  /* 1: Machette (TAILLADE MACHETTE)                    */
#define CARD_WPN_FIREBALL   2u  /* 2: Triple Boule de Feu (SALVE BOULES DE FEU)       */
#define CARD_WPN_PLASMA     3u  /* 3: Fusil Laser Cyan (LASER PLASMA RICOCHET)        */
#define CARD_WPN_KNIVES     4u  /* 4: 5 Couteaux en étoile (COUTEAUX ORBITAUX)        */
#define CARD_WPN_MORTAR     5u  /* 5: Obus de Mortier (MORTIER AUTOMATIQUE)           */
#define DECK_WEAPON_KINDS   6u

/* Ligne 3 de hd_predator_heads_deck_cards (Passifs 6..9, de gauche à droite) */
#define CARD_PAS_MAGNET     6u  /* 6: Aimant + Plaques (AIMANT A MEDAILLES)           */
#define CARD_PAS_BOOTS      7u  /* 7: Bottes ailées (BOTTES COMMANDO)                 */
#define CARD_PAS_KEVLAR     8u  /* 8: Gilet pare-balles (GILET KEVLAR)                */
#define CARD_PAS_AMMO       9u  /* 9: Caisse rouge munitions (MUNITIONS LOURDES)      */
#define DECK_CARD_COUNT     10u

/* Carte de secours quand les 8 slots sont pleins à LV.5 */
#define CARD_RESCUE_HEAL    10u /* Soin +30 PV & +5000 Score                          */
#define CARD_NONE           0xFFu

#define DECK_MAX_WEAPONS    4u
#define DECK_MAX_PASSIVES   4u
#define DECK_HAND_SIZE      4u
#define DECK_MAX_LV         5u

#define XENO_SURGE_FRAMES   480u /* 8.0 s : cadence x2 + bouclier xéno                */

typedef struct {
    u8          id;
    u8          palette_id;
    u16         big_asset_id;   /* 48x64 (3x4 tuiles) : UNIQUEMENT grands cadres haut/centre */
    u16         mini_asset_id;  /* 16x16 (1x1 tuile)  : UNIQUEMENT encoches 16x16 & Rack HUD */
    const char *name;
    const char *desc;
} card_def_t;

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

extern const card_def_t g_card_defs[DECK_CARD_COUNT];
extern const u16        CARD_BIG_TILE[DECK_CARD_COUNT];
extern const u16        CARD_MINI_TILE[DECK_CARD_COUNT];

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

u16  deck_get_big_asset(u8 card_id);
u16  deck_get_mini_asset(u8 card_id);
const card_def_t   *deck_get_card_def(u8 card_id);
const deck_state_t *deck_get(void);
const char *deck_get_card_name(u8 card_id);
const char *deck_get_card_desc(u8 card_id, u8 next_lv);

#endif /* HUNTER_DECK_H */
