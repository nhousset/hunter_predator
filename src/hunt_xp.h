/*
 * hunt_xp.h — 12 Médaillons Cumulables (LV.1..5), Trophées Predator, Roulette & 6 Capsules Dorées
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_HUNT_XP_H
#define HUNTER_HUNT_XP_H

#include "neogeo_hw.h"
#include "input.h"

#define UPG_SALVO           0u  /* Arme 2 : Tir Fusil Auto (5->3f, Simple->Eventail+Dos)  */
#define UPG_PIERCE          1u  /* Arme 1 : Taillade Machette Auto (36->16f, G/D Cumulé)  */
#define UPG_MACHETE         UPG_PIERCE
#define UPG_GATLING         2u  /* Arme 4 : Laser Plasma Ricochet (11 px/f, 2..6 Rebonds) */
#define UPG_PLASMA          UPG_GATLING
#define UPG_GRENADE         3u  /* Arme 6 : Mortier Auto Ciblé (1..4 Réticules + Cloche)  */
#define UPG_MORTAR          UPG_GRENADE
#define UPG_BOOTS           4u  /* Bottes de Marais (+Vitesse & Traversée Fluide)         */
#define UPG_ROLL            5u  /* Roulade Commando (+Invulnérabilité & Recharge)         */
#define UPG_MUD_ARMOR       6u  /* Armure de Boue (+Durée Couvert & Embuscade +50%)       */
#define UPG_MEDKIT          7u  /* Trousse Médicale (Soin/Réanimation & Régénération)     */
#define UPG_RADAR           8u  /* Radar Thermique (+Portée Auto & Alerte Laser)          */
#define UPG_MINES           9u  /* Arme 5 : Couteaux Orbitaux (1..5 Lames Rotatives)      */
#define UPG_KNIVES          UPG_MINES
#define UPG_FIREBALL        10u /* Arme 3 : Salve Boules de Feu (3..5 Perforantes + Onde) */
#define UPG_MAGNET          11u /* Aimant Permanent (+Rayon Aimant & +25% XP Chasse)      */
#define UPG_COUNT           12u
#define UPG_MAX_LV          5u

#define TROPHY_SHARD        0u  /* +5   pts chasse (Ennemis mineurs)     */
#define TROPHY_CORE         1u  /* +50  pts chasse (Coeur Plasma)        */
#define TROPHY_MASK         2u  /* +100 pts chasse (Bio-Masque Predator) */
#define TROPHY_BLADES       3u  /* +120 pts chasse (Lames de Poignet)    */
#define TROPHY_SKULL        4u  /* +250 pts chasse (Crâne d'Or Elder)    */
#define DROP_CAP_GOLD       5u  /* Capsule Dorée rare (6 max par carte)  */
#define DROP_CAP_MED        6u  /* Capsule Médicale verte (+3 PV)        */

#define MODAL_NONE          0u
#define MODAL_ROULETTE      1u
#define MODAL_CAPSULE_3     2u

typedef struct {
    u8  levels[UPG_COUNT];
    u8  active_upg_count;
    u8  threat_skulls;      /* 1..5 crânes rouges au HUD */
    u16 predator_kills;
    u16 xp_cur;
    u16 xp_next;
    u8  tier_num;
    u8  gold_spawned;       /* Strictement <= 6 par carte */
    u8  modal_mode;         /* MODAL_NONE, MODAL_ROULETTE, MODAL_CAPSULE_3 */
    u16 roul_timer;
    u8  roul_cur_icon;
    u8  roul_winner;
    u8  roul_steps_left;
    u8  roul_slide_px;
    u8  cap_choices[3];
    u8  cap_sel;
} hunt_state_t;

void hunt_xp_init_run(void);
void hunt_xp_reset_map_caches(void);
void hunt_xp_update_drops(s16 pl_x, s16 pl_y, u8 magnet_held);
void hunt_xp_render_drops(s16 cam_x, s16 cam_y);

void hunt_xp_spawn_trophy(u8 kind, s16 wx, s16 wy);
void hunt_xp_spawn_golden_capsule(s16 wx, s16 wy);
void hunt_xp_spawn_med_capsule(s16 wx, s16 wy);
void hunt_xp_on_predator_killed(u8 is_elite, u8 is_boss, s16 wx, s16 wy);
void hunt_xp_grant_dogtag(void);

u8   hunt_xp_is_modal_active(void);
u8   hunt_xp_update_modal(const arcade_input_t *in);

u8   hunt_xp_get_level(u8 upg_id);
u8   hunt_xp_get_threat_skulls(void);
u8   hunt_xp_get_gauge_pct(void);
u8   hunt_xp_find_nearest_loot(s16 px, s16 py, s16 *out_wx, s16 *out_wy);

const hunt_state_t *hunt_xp_get(void);
const char *hunt_xp_get_title(u8 upg_id);
const char *hunt_xp_get_desc(u8 upg_id);

#endif /* HUNTER_HUNT_XP_H */
