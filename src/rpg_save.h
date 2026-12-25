/*
 * rpg_save.h — Sauvegarde Interne Neo Geo CD 8 Ko (0x800000 / BIOSF_CRDACCESS), QG 3x3 & Boucles
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_RPG_SAVE_H
#define HUNTER_RPG_SAVE_H

#include "neogeo_hw.h"

#define SAVE_MAGIC_HP           0x4850u /* "HP" */
#define HIGHSCORE_COUNT         5u
#define SKILL_COUNT             9u
#define DROP_CARD_COUNT         5u

/* Difficulté initiale = Boucle de départ (RECRUE / COMMANDO / PRÉDATEUR) */
#define DIFF_RECRUIT            0u
#define DIFF_COMMANDO           1u
#define DIFF_PREDATOR           2u
#define DIFF_EXTREME            3u

/* 3 Branches x 3 Niveaux de Compétences Permanentes au QG */
#define SKILL_MUD_SKIN          0u      /* Survie 1   : Peau de Boue (+3s durée boue) */
#define SKILL_CMD_ROLL          1u      /* Survie 2   : Roulade Commando (+6f invincible) */
#define SKILL_COLD_BLOOD        2u      /* Survie 3   : Sang-Froid (eau lave en 2s) */
#define SKILL_EXT_MAG           3u      /* Arsenal 1  : Chargeur Étendu (+20% cadence) */
#define SKILL_AP_ROUNDS         4u      /* Arsenal 2  : Balles Perforantes (1/4 brise camou) */
#define SKILL_COOLING           5u      /* Arsenal 3  : Refroidissement (-25% chaleur) */
#define SKILL_SAPPER            6u      /* Guérilla 1 : Sapeur (pièges réarmés 2x vite) */
#define SKILL_LASER_REFLEX      7u      /* Guérilla 2 : Réflexe Laser (+20% délai lock) */
#define SKILL_TRAP_MASTER       8u      /* Guérilla 3 : Maître des Pièges (x2 dégâts / +50%) */

/* Cartes de Largage en Mission (1 choix sur 3) */
#define CARD_INCENDIARY         0u      /* Munitions Incendiaires */
#define CARD_SWAMP_BOOTS        1u      /* Bottes de Marais */
#define CARD_MOTION_TRACKER     2u      /* Détecteur Thermique */
#define CARD_PULLEYS            3u      /* Poulies Renforcées */
#define CARD_MEDEVAC            4u      /* Ration Médicale */

typedef struct {
    u32  score;
    char initials[3];
    u8   loop_reached;
} highscore_entry_t;

typedef struct {
    u16               magic;
    u16               crc16;
    u16               total_dog_tags;
    u8                skills[SKILL_COUNT];
    u8                pad0;
    highscore_entry_t top5[HIGHSCORE_COUNT];
} SaveData;

typedef struct {
    u8  difficulty;
    u8  current_loop;
    u8  loop_mult;
    u8  true_ending_seen;
    u8  cards[DROP_CARD_COUNT];
    u16 unbanked_tags;
    u16 xp_tags_accum;
    u16 xp_next_threshold;
    u8  draft_pending;
    u8  draft_choices[3];
} run_meta_t;

void rpg_save_init(void);
void rpg_save_flush(void);
const SaveData   *rpg_get_save(void);
const run_meta_t *rpg_get_run(void);
const char       *rpg_get_storage_label(void);

u8   rpg_has_skill(u8 skill_id);
u16  rpg_get_skill_cost(u8 skill_id);
u8   rpg_can_buy_skill(u8 skill_id);
u8   rpg_buy_skill(u8 skill_id);
const char *rpg_get_skill_title(u8 skill_id);
const char *rpg_get_skill_desc(u8 skill_id);

void rpg_start_run(u8 difficulty);
void rpg_advance_next_loop(void);
void rpg_on_dog_tags_gained(u16 count);
void rpg_bank_run_dog_tags(void);
void rpg_queue_card_draft(void);
u8   rpg_has_pending_draft(void);
void rpg_pick_draft_choice(u8 slot_0_2);
void rpg_mark_true_ending_seen(void);
const char *rpg_get_card_title(u8 card_id);
const char *rpg_get_card_desc(u8 card_id);

u32  rpg_calc_score(u32 base_pts, u8 combo, u8 is_trap);
u8   rpg_get_loop_mult(void);
u8   rpg_get_laser_lock_frames(void);
u16  rpg_get_hero_mud_frames(u8 is_dutch);
u8   rpg_get_cloak_level(void);
u8   rpg_get_dash_frames(void);
u8   rpg_get_water_wash_frames(void);
u8   rpg_modify_fire_cd(u8 base_cd);
u8   rpg_modify_heat(u8 base_heat);
u8   rpg_roll_ap_reveal(void);
u16  rpg_modify_trap_cooldown(u16 base_cd);
u8   rpg_modify_trap_damage(u8 base_dmg);
u16  rpg_modify_walk_speed(u16 base_speed_fp);
s16  rpg_get_bonus_range(void);
u8   rpg_get_bonus_bullet_dmg(void);

u32  rpg_get_high_score(void);
u8   rpg_qualifies_highscore(u32 score);
void rpg_insert_highscore(u32 score, const char initials[3], u8 loop_reached);

#endif /* HUNTER_RPG_SAVE_H */
