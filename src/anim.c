/*
 * anim.c — Tables d'Animations Complètes Shock Troopers (Commandos, Troupes, Predators & Boss Elder)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "anim.h"
#include "crom_assets.h"

typedef struct {
    u16 idle0;
    u16 run0;
    u16 fire0;
    u16 roll0;
    u16 melee0;
    u16 hit0;
} hero_anim_bank_t;

/* Ordre verrouillé : 0=Blain, 1=Billy, 2=Dillon, 3=Dutch */
static const hero_anim_bank_t k_hero_banks[4] = {
    {
        CROM_ID_ST_BLAIN_IDLE_0, CROM_ID_ST_BLAIN_RUN_0, CROM_ID_ST_BLAIN_FIRE_0,
        CROM_ID_ST_BLAIN_ROLL_0, CROM_ID_ST_BLAIN_MELEE_0, CROM_ID_ST_BLAIN_HIT_0
    },
    {
        CROM_ID_ST_BILLY_IDLE_0, CROM_ID_ST_BILLY_RUN_0, CROM_ID_ST_BILLY_FIRE_0,
        CROM_ID_ST_BILLY_ROLL_0, CROM_ID_ST_BILLY_MELEE_0, CROM_ID_ST_BILLY_HIT_0
    },
    {
        CROM_ID_ST_DILLON_IDLE_0, CROM_ID_ST_DILLON_RUN_0, CROM_ID_ST_DILLON_FIRE_0,
        CROM_ID_ST_DILLON_ROLL_0, CROM_ID_ST_DILLON_MELEE_0, CROM_ID_ST_DILLON_HIT_0
    },
    {
        CROM_ID_ST_DUTCH_IDLE_0, CROM_ID_ST_DUTCH_RUN_0, CROM_ID_ST_DUTCH_FIRE_0,
        CROM_ID_ST_DUTCH_ROLL_0, CROM_ID_ST_DUTCH_MELEE_0, CROM_ID_ST_DUTCH_HIT_0
    }
};

u16 anim_get_hero_frame(u8 hero_0_3, u8 anim_state, u8 frame_idx) {
    const hero_anim_bank_t *b = &k_hero_banks[hero_0_3 & 3u];
    switch (anim_state) {
        case HERO_ANIM_RUN:
            return (u16)(b->run0 + ((frame_idx < 6u) ? frame_idx : 0u));
        case HERO_ANIM_FIRE:
            return (u16)(b->fire0 + (frame_idx & 3u));
        case HERO_ANIM_ROLL:
            return (u16)(b->roll0 + (frame_idx & 3u));
        case HERO_ANIM_MELEE:
            return (u16)(b->melee0 + ((frame_idx < 3u) ? frame_idx : 2u));
        case HERO_ANIM_HIT:
            return (u16)(b->hit0 + (frame_idx & 1u));
        default:
            return (u16)(b->idle0 + (frame_idx & 1u));
    }
}

u16 anim_get_human_enemy_frame(u8 en_class_0_4, u8 anim_state, u8 frame_idx) {
    u8 f6 = (frame_idx < 6u) ? frame_idx : (u8)(frame_idx & 3u);
    switch (en_class_0_4) {
        case EN_CLASS_MACHETE:
            if (anim_state == EN_ANIM_HIT) return (u16)(CROM_ID_EN_GUER_HIT_0 + (frame_idx & 1u));
            return (u16)(CROM_ID_EN_MACH_CHG_0 + (frame_idx & 3u));
        case EN_CLASS_SOLDIER:
            if (anim_state == EN_ANIM_HIT) return (u16)(CROM_ID_EN_SOLD_HIT_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_PATROL) return (u16)(CROM_ID_EN_SOLD_PAT_0 + (frame_idx & 1u));
            return (u16)(CROM_ID_EN_SOLD_RUN_0 + f6);
        case EN_CLASS_OFFICER:
            if (anim_state == EN_ANIM_HIT) return (u16)(CROM_ID_EN_OFF_HIT_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_PATROL) {
                u8 f3 = (frame_idx < 3u) ? frame_idx : (u8)(frame_idx & 1u);
                return (u16)(CROM_ID_EN_OFF_CMD_0 + f3);
            }
            return (u16)(CROM_ID_EN_OFF_PAT_0 + (frame_idx & 3u));
        case EN_CLASS_HEAVY:
            if (anim_state == EN_ANIM_HIT) return (u16)(CROM_ID_EN_SOLD_HIT_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_PATROL) return (u16)(CROM_ID_EN_HVY_BRC_0 + (frame_idx & 1u));
            return (u16)(CROM_ID_EN_HVY_WLK_0 + (frame_idx & 3u));
        default:
            if (anim_state == EN_ANIM_HIT) return (u16)(CROM_ID_EN_GUER_HIT_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_PATROL) return (u16)(CROM_ID_EN_GUER_PAT_0 + (frame_idx & 1u));
            return (u16)(CROM_ID_EN_GUER_RUN_0 + f6);
    }
}

u16 anim_get_predator_frame(u8 is_berserker, u8 anim_state, u8 frame_idx) {
    u8 f6 = (frame_idx < 6u) ? frame_idx : (u8)(frame_idx & 3u);
    if (anim_state == PRED_ANIM_HIT) {
        return (u16)(CROM_ID_PR_HUNT_HIT_0 + (frame_idx & 1u));
    }
    if (anim_state == PRED_ANIM_CLOAK) {
        return (u16)(CROM_ID_PR_HUNT_CLOAK_0 + (frame_idx & 3u));
    }
    if (is_berserker != 0u) {
        if (anim_state == PRED_ANIM_SLASH || anim_state == PRED_ANIM_LEAP) {
            return (u16)(CROM_ID_PR_BERZ_SLASH_0 + (frame_idx & 3u));
        }
        if (anim_state == PRED_ANIM_IDLE) {
            return (u16)(CROM_ID_PR_BERZ_ROAR_0 + (frame_idx & 1u));
        }
        return (u16)(CROM_ID_PR_BERZ_RUN_0 + f6);
    }
    switch (anim_state) {
        case PRED_ANIM_SLASH:
            return (u16)(CROM_ID_PR_HUNT_SLASH_0 + (frame_idx & 3u));
        case PRED_ANIM_LEAP:
            return (u16)(CROM_ID_PR_HUNT_LEAP_0 + ((frame_idx < 3u) ? frame_idx : 2u));
        case PRED_ANIM_IDLE:
            return (u16)(CROM_ID_PR_HUNT_IDLE_0 + (frame_idx & 1u));
        default:
            return (u16)(CROM_ID_PR_HUNT_RUN_0 + f6);
    }
}

u16 anim_get_elder_boss_frame(u8 anim_state, u8 frame_idx) {
    switch (anim_state) {
        case ELDER_ANIM_WALK:
            return (u16)(CROM_ID_PR_ELDER_WALK_0 + ((frame_idx < 5u) ? frame_idx : 0u));
        case ELDER_ANIM_SWEEP:
            return (u16)(CROM_ID_PR_ELDER_SWP_0 + ((frame_idx < 3u) ? frame_idx : 2u));
        case ELDER_ANIM_SLAM:
            return (u16)(CROM_ID_PR_ELDER_SLM_0 + (frame_idx & 3u));
        case ELDER_ANIM_DEFEAT:
            return (u16)(CROM_ID_PR_ELDER_DEF_0 + ((frame_idx < 3u) ? frame_idx : 2u));
        default:
            return (u16)(CROM_ID_PR_ELDER_IDLE_0 + (frame_idx & 1u));
    }
}

void anim_calc_foot_xy(u16 asset_id, s16 foot_sx, s16 foot_sy, s16 *out_sx, s16 *out_sy) {
    if (asset_id < CROM_ASSET_COUNT) {
        const crom_asset_t *a = &g_crom_assets[asset_id];
        *out_sx = (s16)(foot_sx - ((s16)a->logical_w >> 1));
        *out_sy = (s16)(foot_sy - ((a->logical_h >= 48u) ? 46 : 30));
    } else {
        *out_sx = (s16)(foot_sx - 16);
        *out_sy = (s16)(foot_sy - 46);
    }
}
