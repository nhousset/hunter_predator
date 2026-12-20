/*
 * rpg_save.c — Neo Geo CD 8 KiB Backup RAM (0x800000 / BIOSF_CRDACCESS), 3x3 QG & Loops
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#include <ngdevkit/neogeo.h>
#include <ngdevkit/memory-card.h>
#include "rpg_save.h"
#include "squad.h"
#include "math_rng.h"
#include "sound.h"

/* SNK Neo Geo CD internal 8 KiB Backup RAM (odd bytes 0x800001..0x803FFF) */
#define NEOCD_BRAM_HDR_ODD  0x800041u
#define NEOCD_BRAM_RAW_ODD  0x803E01u
#define NEOCD_CARD_FCB_BCD  0x0202u
#define NEOCD_CARD_BYTES    128u

static u8         g_mc_buf[NEOCD_CARD_BYTES];
static u8         g_cd_save_mode; /* 0:RAM session, 1:BIOSF_CRDACCESS 8K, 2:Direct 8K BRAM */
static SaveData   g_save;
static run_meta_t g_run;
static u8         g_ap_shot_counter;

static const u16 k_tier_costs[3] = { 12u, 25u, 40u };

static const char *const k_skill_titles[SKILL_COUNT] = {
    "1.PEAU DE BOUE  ", "2.ROULADE CMD   ", "3.SANG FROID    ",
    "1.CHARGEUR ETND ", "2.BALLES PERFO  ", "3.REFROIDISSEUR ",
    "1.SAPEUR RAPIDE ", "2.REFLEXE LASER ", "3.MAITRE PIEGES "
};

static const char *const k_skill_descs[SKILL_COUNT] = {
    "BOUE DURE +3 SEC    ", "DASH +6F INVINCIBLE ", "EAU LAVE EN 2.0 SEC ",
    "CADENCE TIR +20%    ", "1 TIR/4 BRISE CAMOU ", "CHALEUR TIR -25%    ",
    "REARM PIEGES 2X VITE", "DELAI LOCK +20%     ", "PIEGES X2 DMG/+50%PT"
};

static const char *const k_card_titles[DROP_CARD_COUNT] = {
    "INCENDIARY AMMO ", "SWAMP BOOTS     ", "MOTION TRACKER  ",
    "REINFORCED ROPE ", "MEDEVAC RATION  "
};

static const char *const k_card_descs[DROP_CARD_COUNT] = {
    "+1 DMG + BLAST AOE  ", "+15% SPD +2S MUD    ", "+36 RANGE + RADAR   ",
    "-35% TRAP CD +30 OVR", "+4 HP/REVIVE +50 OVR"
};

static u16 compute_save_crc16(const SaveData *sv) {
    const u8 *bytes = (const u8 *)sv;
    u16 crc = 0xFFFFu;
    u16 i;
    u8 b;
    for (i = 4u; i < (u16)sizeof(SaveData); i++) {
        crc ^= (u16)((u16)bytes[i] << 8);
        for (b = 0u; b < 8u; b++) {
            crc = ((crc & 0x8000u) != 0u) ? (u16)((crc << 1) ^ 0x1021u) : (u16)(crc << 1);
        }
    }
    return crc;
}

static void load_default_save(void) {
    static const u32 def_scores[5] = { 50000u, 35000u, 25000u, 15000u, 10000u };
    static const char def_init[5][3] = {
        { 'D', 'U', 'T' }, { 'D', 'I', 'L' }, { 'B', 'L', 'A' },
        { 'B', 'I', 'L' }, { 'A', 'N', 'N' }
    };
    static const u8 def_loops[5] = { 3u, 2u, 2u, 1u, 1u };
    u8 i;

    g_save.magic = SAVE_MAGIC_HP;
    g_save.total_dog_tags = 15u;
    g_save.pad0 = 0u;
    for (i = 0u; i < SKILL_COUNT; i++) g_save.skills[i] = 0u;
    for (i = 0u; i < HIGHSCORE_COUNT; i++) {
        g_save.top5[i].score = def_scores[i];
        g_save.top5[i].initials[0] = def_init[i][0];
        g_save.top5[i].initials[1] = def_init[i][1];
        g_save.top5[i].initials[2] = def_init[i][2];
        g_save.top5[i].loop_reached = def_loops[i];
    }
    g_save.crc16 = compute_save_crc16(&g_save);
}

static u8 neocd_bram_is_bios_formatted(void) {
    return (u8)(*(const volatile u8 *)(NEOCD_BRAM_HDR_ODD + 0u) == (u8)'N' &&
                *(const volatile u8 *)(NEOCD_BRAM_HDR_ODD + 2u) == (u8)'E' &&
                *(const volatile u8 *)(NEOCD_BRAM_HDR_ODD + 4u) == (u8)'O');
}

static void neocd_run_card_cmd(u8 cmd) {
    bios_card_command = cmd;
    bios_card_fcb = NEOCD_CARD_FCB_BCD;
    bios_card_sub = 0u;
    bios_card_size = NEOCD_CARD_BYTES;
    bios_card_start = (u32)g_mc_buf;
    bios_card();
}

const char *rpg_get_storage_label(void) {
    return (g_cd_save_mode != 0u) ? "NEOCD BRAM 8K ACTIVE " : "NEOCD RAM SESSION RDY";
}

void rpg_save_flush(void) {
    const u8 *src = (const u8 *)&g_save;
    u16 i;

    g_save.magic = SAVE_MAGIC_HP;
    g_save.crc16 = compute_save_crc16(&g_save);

    if (g_cd_save_mode == 1u) {
        static const char k_mc_title[21] = "HUNTER PREDATOR     ";
        for (i = 0u; i < NEOCD_CARD_BYTES; i++) g_mc_buf[i] = 0u;
        for (i = 0u; i < 20u; i++) g_mc_buf[i] = (u8)k_mc_title[i];
        for (i = 0u; i < (u16)sizeof(SaveData); i++) g_mc_buf[20u + i] = src[i];
        neocd_run_card_cmd(MC_CMD_SAVE_DATA);
    } else if (!neocd_bram_is_bios_formatted()) {
        for (i = 0u; i < (u16)sizeof(SaveData); i++) {
            *(volatile u8 *)(NEOCD_BRAM_RAW_ODD + ((u32)i << 1)) = src[i];
        }
        g_cd_save_mode = (*(const volatile u8 *)NEOCD_BRAM_RAW_ODD == src[0]) ? 2u : 0u;
    }
}

void rpg_save_init(void) {
    SaveData cand;
    u8 *dst = (u8 *)&cand;
    u16 i;
    g_ap_shot_counter = 0u;
    g_cd_save_mode = 0u;

    neocd_run_card_cmd(MC_CMD_LOAD_DATA);
    if (bios_card_answer == MC_ERR_NOT_FORMATTED) {
        neocd_run_card_cmd(MC_CMD_FORMAT);
        if (bios_card_answer == MC_ERR_OK) g_cd_save_mode = 1u;
    } else if (bios_card_answer == MC_ERR_DATA_DOES_NOT_EXIST) {
        g_cd_save_mode = 1u;
    } else if (bios_card_answer == MC_ERR_OK) {
        g_cd_save_mode = 1u;
        for (i = 0u; i < (u16)sizeof(SaveData); i++) dst[i] = g_mc_buf[20u + i];
        if (cand.magic == SAVE_MAGIC_HP && cand.crc16 == compute_save_crc16(&cand)) {
            g_save = cand;
            rpg_start_run(DIFF_RECRUIT);
            return;
        }
    } else if (!neocd_bram_is_bios_formatted()) {
        for (i = 0u; i < (u16)sizeof(SaveData); i++) {
            dst[i] = *(const volatile u8 *)(NEOCD_BRAM_RAW_ODD + ((u32)i << 1));
        }
        if (cand.magic == SAVE_MAGIC_HP && cand.crc16 == compute_save_crc16(&cand)) {
            g_cd_save_mode = 2u;
            g_save = cand;
            rpg_start_run(DIFF_RECRUIT);
            return;
        }
    }

    load_default_save();
    rpg_save_flush();
    rpg_start_run(DIFF_RECRUIT);
}

static u8 calc_loop_mult(u8 loop_num) {
    if (loop_num <= 1u) return 1u;
    if (loop_num == 2u) return 2u;
    /* Loop 3 -> x4, Loop 4 -> x6, Loop 5 -> x8, Loop 6 -> x10... */
    return (u8)((loop_num - 1u) << 1);
}

void rpg_start_run(u8 difficulty) {
    u8 i;
    if (difficulty > DIFF_PREDATOR) difficulty = DIFF_PREDATOR;
    g_run.difficulty = difficulty;
    g_run.current_loop = (u8)(difficulty + 1u); /* Recruit=L1, Commando=L2, Predator=L3 */
    g_run.loop_mult = calc_loop_mult(g_run.current_loop);
    g_run.true_ending_seen = 0u;
    for (i = 0u; i < DROP_CARD_COUNT; i++) g_run.cards[i] = 0u;
    g_run.unbanked_tags = 0u;
    g_run.xp_tags_accum = 0u;
    g_run.xp_next_threshold = 12u;
    g_run.draft_pending = 0u;
    g_run.draft_choices[0] = 0u;
    g_run.draft_choices[1] = 1u;
    g_run.draft_choices[2] = 2u;
    g_ap_shot_counter = 0u;
}

void rpg_advance_next_loop(void) {
    rpg_bank_run_dog_tags();
    if (g_run.current_loop < 50u) g_run.current_loop++;
    g_run.loop_mult = calc_loop_mult(g_run.current_loop);
}

void rpg_queue_card_draft(void) {
    /* Pick 3 distinct cards using LFSR without modulo */
    static const u8 k_triplets[8][3] = {
        { 0u, 1u, 2u }, { 0u, 2u, 4u }, { 1u, 3u, 4u }, { 0u, 3u, 4u },
        { 1u, 2u, 3u }, { 0u, 1u, 4u }, { 2u, 3u, 4u }, { 0u, 1u, 3u }
    };
    u8 pick = (u8)(rng_u8() & 7u);
    g_run.draft_choices[0] = k_triplets[pick][0];
    g_run.draft_choices[1] = k_triplets[pick][1];
    g_run.draft_choices[2] = k_triplets[pick][2];
    g_run.draft_pending = 1u;
}

void rpg_on_dog_tags_gained(u16 count) {
    g_run.unbanked_tags = (u16)(g_run.unbanked_tags + count);
    g_run.xp_tags_accum = (u16)(g_run.xp_tags_accum + count);
    if (g_run.xp_tags_accum >= g_run.xp_next_threshold) {
        g_run.xp_next_threshold = (u16)(g_run.xp_next_threshold + 16u);
        rpg_queue_card_draft();
    }
}

void rpg_bank_run_dog_tags(void) {
    if (g_run.unbanked_tags > 0u) {
        u32 tot = (u32)g_save.total_dog_tags + (u32)g_run.unbanked_tags;
        g_save.total_dog_tags = (tot > 9999u) ? 9999u : (u16)tot;
        g_run.unbanked_tags = 0u;
        rpg_save_flush();
    }
}

void rpg_pick_draft_choice(u8 slot_0_2) {
    u8 card;
    if (slot_0_2 > 2u) slot_0_2 = 0u;
    card = g_run.draft_choices[slot_0_2];
    g_run.draft_pending = 0u;
    if (g_run.cards[card] < 9u) g_run.cards[card]++;

    if (card == CARD_PULLEYS) {
        squad_add_overdrive(30u);
    } else if (card == CARD_MEDEVAC) {
        squad_revive_or_heal_medevac(4u);
        squad_add_overdrive(50u);
    }
    sound_play_sfx(SND_SFX_UI_BLIP);
}

u8  rpg_has_pending_draft(void)       { return g_run.draft_pending; }
void rpg_mark_true_ending_seen(void)  { g_run.true_ending_seen = 1u; }
const SaveData   *rpg_get_save(void)  { return &g_save; }
const run_meta_t *rpg_get_run(void)   { return &g_run; }

u8 rpg_has_skill(u8 skill_id) {
    return (u8)(skill_id < SKILL_COUNT && g_save.skills[skill_id] != 0u);
}

u16 rpg_get_skill_cost(u8 skill_id) {
    /* Tier inside 3-skill branch without modulo: 0..2, 3..5, 6..8 */
    u8 tier = (skill_id >= 6u) ? (u8)(skill_id - 6u) : ((skill_id >= 3u) ? (u8)(skill_id - 3u) : skill_id);
    return (tier < 3u) ? k_tier_costs[tier] : 99u;
}

u8 rpg_can_buy_skill(u8 skill_id) {
    u8 tier;
    if (skill_id >= SKILL_COUNT || g_save.skills[skill_id] != 0u) return 0u;
    tier = (skill_id >= 6u) ? (u8)(skill_id - 6u) : ((skill_id >= 3u) ? (u8)(skill_id - 3u) : skill_id);
    if (tier > 0u && g_save.skills[skill_id - 1u] == 0u) return 0u;
    return (u8)(g_save.total_dog_tags >= k_tier_costs[tier]);
}

u8 rpg_buy_skill(u8 skill_id) {
    u16 cost;
    if (!rpg_can_buy_skill(skill_id)) return 0u;
    cost = rpg_get_skill_cost(skill_id);
    g_save.total_dog_tags = (u16)(g_save.total_dog_tags - cost);
    g_save.skills[skill_id] = 1u;
    rpg_save_flush();
    sound_play_sfx(SND_SFX_UI_BLIP);
    return 1u;
}

const char *rpg_get_skill_title(u8 id) { return (id < SKILL_COUNT) ? k_skill_titles[id] : ""; }
const char *rpg_get_skill_desc(u8 id)  { return (id < SKILL_COUNT) ? k_skill_descs[id]  : ""; }
const char *rpg_get_card_title(u8 id)  { return (id < DROP_CARD_COUNT) ? k_card_titles[id] : ""; }
const char *rpg_get_card_desc(u8 id)   { return (id < DROP_CARD_COUNT) ? k_card_descs[id]  : ""; }

u32 rpg_calc_score(u32 base_pts, u8 combo, u8 is_trap) {
    u32 pts = base_pts;
    if (is_trap != 0u && rpg_has_skill(SKILL_TRAP_MASTER) != 0u) {
        pts += (pts >> 1); /* +50% Trap-Kill score */
    }
    if (combo == 0u) combo = 1u;
    return pts * (u32)combo * (u32)g_run.loop_mult;
}

u8 rpg_get_loop_mult(void) { return g_run.loop_mult; }

u8 rpg_get_laser_lock_frames(void) {
    u8 base = (g_run.current_loop == 1u) ? 96u :
              ((g_run.current_loop == 2u) ? 66u : ((g_run.current_loop == 3u) ? 42u : 34u));
    if (rpg_has_skill(SKILL_LASER_REFLEX) != 0u) base = (u8)(base + (base >> 2));
    return base;
}

u16 rpg_get_hero_mud_frames(u8 is_dutch) {
    u16 base = (g_run.current_loop == 1u) ? 720u :
               ((g_run.current_loop == 2u) ? 540u : ((g_run.current_loop == 3u) ? 360u : 300u));
    if (is_dutch != 0u) base = (u16)(base + (base >> 1));
    if (rpg_has_skill(SKILL_MUD_SKIN) != 0u) base = (u16)(base + 180u);
    if (g_run.cards[CARD_SWAMP_BOOTS] > 0u)  base = (u16)(base + (u16)g_run.cards[CARD_SWAMP_BOOTS] * 120u);
    return base;
}

u8 rpg_get_cloak_level(void)       { return (g_run.current_loop <= 1u) ? 0u : ((g_run.current_loop == 2u) ? 1u : 2u); }
u8 rpg_get_dash_frames(void)       { return (rpg_has_skill(SKILL_CMD_ROLL) != 0u) ? 21u : 15u; }
u8 rpg_get_water_wash_frames(void) { return (rpg_has_skill(SKILL_COLD_BLOOD) != 0u) ? 120u : 0u; }

u8 rpg_modify_fire_cd(u8 base_cd) {
    u8 cd = (rpg_has_skill(SKILL_EXT_MAG) != 0u) ? (u8)(base_cd - (base_cd >> 2)) : base_cd;
    return (cd < 2u) ? 2u : cd;
}

u8 rpg_modify_heat(u8 base_heat) {
    return (rpg_has_skill(SKILL_COOLING) != 0u && base_heat > 1u)
        ? (u8)(base_heat - ((base_heat + 2u) >> 2)) : base_heat;
}

u8 rpg_roll_ap_reveal(void) {
    if (rpg_has_skill(SKILL_AP_ROUNDS) == 0u) return 0u;
    g_ap_shot_counter++;
    return (u8)((g_ap_shot_counter & 3u) == 0u);
}

u16 rpg_modify_trap_cooldown(u16 base_cd) {
    u16 cd = (rpg_has_skill(SKILL_SAPPER) != 0u) ? (u16)(base_cd >> 1) : base_cd;
    if (g_run.cards[CARD_PULLEYS] > 0u) cd = (u16)(cd - (cd >> 2));
    return (cd < 120u) ? 120u : cd;
}

u8 rpg_modify_trap_damage(u8 base_dmg) {
    if (rpg_has_skill(SKILL_TRAP_MASTER) == 0u) return base_dmg;
    return (base_dmg > 120u) ? 240u : (u8)(base_dmg << 1);
}

u16 rpg_modify_walk_speed(u16 spd) { return (g_run.cards[CARD_SWAMP_BOOTS] > 0u) ? (u16)(spd + (spd >> 3)) : spd; }
s16 rpg_get_bonus_range(void)      { return (s16)((s16)g_run.cards[CARD_MOTION_TRACKER] * 36); }
u8  rpg_get_bonus_bullet_dmg(void) { return g_run.cards[CARD_INCENDIARY]; }
u32 rpg_get_high_score(void)       { return g_save.top5[0].score; }
u8  rpg_qualifies_highscore(u32 s) { return (u8)(s > g_save.top5[HIGHSCORE_COUNT - 1u].score); }

void rpg_insert_highscore(u32 score, const char initials[3], u8 loop_reached) {
    u8 pos = HIGHSCORE_COUNT, j, i;
    for (i = 0u; i < HIGHSCORE_COUNT; i++) {
        if (score > g_save.top5[i].score) { pos = i; break; }
    }
    if (pos >= HIGHSCORE_COUNT) return;
    for (j = (u8)(HIGHSCORE_COUNT - 1u); j > pos; j--) g_save.top5[j] = g_save.top5[j - 1u];
    g_save.top5[pos].score = score;
    g_save.top5[pos].initials[0] = initials[0];
    g_save.top5[pos].initials[1] = initials[1];
    g_save.top5[pos].initials[2] = initials[2];
    g_save.top5[pos].loop_reached = loop_reached;
    rpg_save_flush();
}
