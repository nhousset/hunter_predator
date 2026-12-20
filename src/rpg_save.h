/*
 * rpg_save.h — Neo Geo CD 8 KiB Backup RAM (0x800000 / BIOSF_CRDACCESS), 3x3 QG & Loops
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#ifndef HUNTER_RPG_SAVE_H
#define HUNTER_RPG_SAVE_H

#include <ngdevkit/types.h>

#define SAVE_MAGIC_HP           0x4850u /* "HP" */
#define HIGHSCORE_COUNT         5u
#define SKILL_COUNT             9u
#define DROP_CARD_COUNT         5u

/* Starting Difficulty = Starting Loop */
#define DIFF_RECRUIT            0u      /* Loop 1: x1, lock 96f, mud 720f, light cloak */
#define DIFF_COMMANDO           1u      /* Loop 2: x2, lock 66f, mud 540f, +25% horde  */
#define DIFF_PREDATOR           2u      /* Loop 3: x4, lock 42f, mud 360f, total cloak */

/* 3 Branches x 3 Tiers Permanent QG Skills */
#define SKILL_MUD_SKIN          0u      /* Survie 1  : +3s (+180f) mud duration */
#define SKILL_CMD_ROLL          1u      /* Survie 2  : +6f Mud Dash invincibility */
#define SKILL_COLD_BLOOD        2u      /* Survie 3  : Water takes 2s (120f) to wash mud */
#define SKILL_EXT_MAG           3u      /* Arsenal 1 : +20% auto-fire rate */
#define SKILL_AP_ROUNDS         4u      /* Arsenal 2 : 1 shot in 4 breaks Predator cloak */
#define SKILL_COOLING           5u      /* Arsenal 3 : -25% Heat per burst */
#define SKILL_SAPPER            6u      /* Guerilla 1: Traps rearm 2x faster */
#define SKILL_LASER_REFLEX      7u      /* Guerilla 2: +20% Predator laser lock delay */
#define SKILL_TRAP_MASTER       8u      /* Guerilla 3: Trap damage x2 & Trap score +50% */

/* In-Run Rogue-lite Drop Cards */
#define CARD_INCENDIARY         0u      /* +1 Bullet DMG & wider M203 AoE */
#define CARD_SWAMP_BOOTS        1u      /* +15% Walk speed & +2s Mud timer */
#define CARD_MOTION_TRACKER     2u      /* +36px Auto-fire range & close radar decloak */
#define CARD_PULLEYS            3u      /* -35% Trap cooldown & +30 Overdrive */
#define CARD_MEDEVAC            4u      /* Heal squad +4 HP (revives 1 KO) & +50 Overdrive */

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
    u8  difficulty;                     /* DIFF_RECRUIT / COMMANDO / PREDATOR */
    u8  current_loop;                   /* 1, 2, 3, 4... (Endless Loops) */
    u8  loop_mult;                      /* x1, x2, x4, x6, x8, x10... */
    u8  true_ending_seen;               /* 1 once S-Rank True Ending shown in run */
    u8  cards[DROP_CARD_COUNT];         /* Stack count per Drop Card in active run */
    u16 unbanked_tags;                  /* Run tags waiting to be banked to Backup RAM */
    u16 xp_tags_accum;                  /* Run XP progress toward next Drop Card */
    u16 xp_next_threshold;              /* Next Dog Tag milestone for in-run draft */
    u8  draft_pending;                  /* 1 when 3-card choice modal is active */
    u8  draft_choices[3];               /* 3 distinct CARD_* IDs offered */
} run_meta_t;

void rpg_save_init(void);
void rpg_save_flush(void);
const SaveData   *rpg_get_save(void);
const run_meta_t *rpg_get_run(void);
const char       *rpg_get_storage_label(void);

/* QG Skill Tree queries & purchase (returns 1 if bought & saved to Neo Geo CD BRAM) */
u8   rpg_has_skill(u8 skill_id);
u16  rpg_get_skill_cost(u8 skill_id);
u8   rpg_can_buy_skill(u8 skill_id);
u8   rpg_buy_skill(u8 skill_id);
const char *rpg_get_skill_title(u8 skill_id);
const char *rpg_get_skill_desc(u8 skill_id);

/* Run / Loop lifecycle & Rogue-lite Drop Card draft */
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

/* Unified Arcade Score & Loop/RPG gameplay modifiers */
u32  rpg_calc_score(u32 base_pts, u8 combo, u8 is_trap);
u8   rpg_get_loop_mult(void);
u8   rpg_get_laser_lock_frames(void);
u16  rpg_get_hero_mud_frames(u8 is_dutch);
u8   rpg_get_cloak_level(void);         /* 0:light, 1:normal, 2:total Predator cloak */
u8   rpg_get_dash_frames(void);
u8   rpg_get_water_wash_frames(void);   /* 0:instant, 120:2s Sang Froid */
u8   rpg_modify_fire_cd(u8 base_cd);
u8   rpg_modify_heat(u8 base_heat);
u8   rpg_roll_ap_reveal(void);
u16  rpg_modify_trap_cooldown(u16 base_cd);
u8   rpg_modify_trap_damage(u8 base_dmg);
u16  rpg_modify_walk_speed(u16 base_speed_fp);
s16  rpg_get_bonus_range(void);
u8   rpg_get_bonus_bullet_dmg(void);

/* Top 5 Arcade High-Score Ranking */
u32  rpg_get_high_score(void);
u8   rpg_qualifies_highscore(u32 score);
void rpg_insert_highscore(u32 score, const char initials[3], u8 loop_reached);

#endif /* HUNTER_RPG_SAVE_H */
