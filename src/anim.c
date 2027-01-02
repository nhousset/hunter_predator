/*
 * anim.c — Tables d'Animations Complètes Shock Troopers (Commandos, 7 Troupes, Molosses, 4 Predators & Elder)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "anim.h"
#include "player.h"
#include "crom_assets.h"

typedef struct {
    u16 idle0, run0, fire0, roll0, melee0, hit0;
} hero_anim_bank_t;

/* Ordre verrouillé : 0=Blain, 1=Billy, 2=Dillon, 3=Dutch */
static const hero_anim_bank_t k_hero_banks[4] = {
    { CROM_ID_ST_BLAIN_IDLE_0,  CROM_ID_ST_BLAIN_RUN_0,  CROM_ID_ST_BLAIN_FIRE_0,
      CROM_ID_ST_BLAIN_ROLL_0,  CROM_ID_ST_BLAIN_MELEE_0, CROM_ID_ST_BLAIN_HIT_0 },
    { CROM_ID_ST_BILLY_IDLE_0,  CROM_ID_ST_BILLY_RUN_0,  CROM_ID_ST_BILLY_FIRE_0,
      CROM_ID_ST_BILLY_ROLL_0,  CROM_ID_ST_BILLY_MELEE_0, CROM_ID_ST_BILLY_HIT_0 },
    { CROM_ID_ST_DILLON_IDLE_0, CROM_ID_ST_DILLON_RUN_0, CROM_ID_ST_DILLON_FIRE_0,
      CROM_ID_ST_DILLON_ROLL_0, CROM_ID_ST_DILLON_MELEE_0, CROM_ID_ST_DILLON_HIT_0 },
    { CROM_ID_ST_DUTCH_IDLE_0,  CROM_ID_ST_DUTCH_RUN_0,  CROM_ID_ST_DUTCH_FIRE_0,
      CROM_ID_ST_DUTCH_ROLL_0,  CROM_ID_ST_DUTCH_MELEE_0, CROM_ID_ST_DUTCH_HIT_0 }
};

static inline u8 clamp_mod3(u8 f) { return (f < 3u) ? f : (u8)(f & 1u); }
static inline u8 clamp_mod5(u8 f) { return (f < 5u) ? f : (u8)(f & 3u); }
static inline u8 clamp_mod6(u8 f) { return (f < 6u) ? f : (u8)(f & 3u); }

u16 anim_get_hero_frame(u8 hero_0_3, u8 anim_state, u8 frame_idx) {
    const hero_anim_bank_t *b = &k_hero_banks[hero_0_3 & 3u];
    switch (anim_state) {
        case HERO_ANIM_RUN:   return (u16)(b->run0 + ((frame_idx < 6u) ? frame_idx : 0u));
        case HERO_ANIM_FIRE:  return (u16)(b->fire0 + (frame_idx & 3u));
        case HERO_ANIM_ROLL:  return (u16)(b->roll0 + (frame_idx & 3u));
        case HERO_ANIM_MELEE: return (u16)(b->melee0 + ((frame_idx < 3u) ? frame_idx : 2u));
        case HERO_ANIM_HIT:   return (u16)(b->hit0 + (frame_idx & 1u));
        default:              return (u16)(b->idle0 + (frame_idx & 1u));
    }
}

u16 anim_get_human_enemy_frame(u8 en_class, u8 anim_state, u8 frame_idx) {
    u8 f6 = clamp_mod6(frame_idx), f3 = clamp_mod3(frame_idx);
    switch (en_class) {
        case EN_CLASS_MACHETE:
            if (anim_state == EN_ANIM_HIT)          return (u16)(CROM_ID_EN_GUER_HIT_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_MELEE_CHARGE) return (u16)(CROM_ID_EN_MACH_CHG_1 + ((frame_idx < 3u) ? frame_idx : 1u));
            if (anim_state == EN_ANIM_PATROL)       return (u16)(CROM_ID_EN_MACH_CHG_0 + (frame_idx & 1u));
            return (u16)(CROM_ID_EN_MACH_CHG_0 + ((frame_idx & 1u) ? 3u : 0u));

        case EN_CLASS_SOLDIER:
            if (anim_state == EN_ANIM_HIT)          return (u16)(CROM_ID_EN_SOLD_HIT_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_PATROL)       return (u16)(CROM_ID_EN_SOLD_PAT_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_MELEE_CHARGE || anim_state == EN_ANIM_SPECIAL)
                return (u16)(CROM_ID_EN_SOLD_ATK_0 + f3);
            return (u16)(CROM_ID_EN_SOLD_RUN_0 + f6);

        case EN_CLASS_OFFICER:
            if (anim_state == EN_ANIM_HIT)          return (u16)(CROM_ID_EN_OFF_HIT_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_PATROL || anim_state == EN_ANIM_SPECIAL)
                return (u16)(CROM_ID_EN_OFF_CMD_0 + f3);
            if (anim_state == EN_ANIM_MELEE_CHARGE) return (u16)(CROM_ID_EN_OFF_ATK_0 + (frame_idx & 3u));
            return (u16)(CROM_ID_EN_OFF_PAT_0 + (frame_idx & 3u));

        case EN_CLASS_HEAVY:
            if (anim_state == EN_ANIM_HIT)          return (u16)(CROM_ID_EN_HVY_HIT_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_PATROL || anim_state == EN_ANIM_SPECIAL)
                return (u16)(CROM_ID_EN_HVY_BRC_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_MELEE_CHARGE) return (u16)(CROM_ID_EN_HVY_ATK_0 + (frame_idx & 1u));
            return (u16)(CROM_ID_EN_HVY_WLK_0 + (frame_idx & 3u));

        case EN_CLASS_COMMANDO:
            if (anim_state == EN_ANIM_HIT)          return (u16)(CROM_ID_EN_CMD_HIT_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_PATROL)       return (u16)(CROM_ID_EN_CMD_IDL_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_SPECIAL)      return (u16)(CROM_ID_EN_CMD_ROL_0 + f3);
            if (anim_state == EN_ANIM_MELEE_CHARGE) return (u16)(CROM_ID_EN_CMD_ATK_0 + f3);
            return (u16)(CROM_ID_EN_CMD_RUN_0 + (frame_idx & 3u));

        case EN_CLASS_FLAMER:
            if (anim_state == EN_ANIM_HIT)          return (u16)(CROM_ID_EN_FLM_HIT_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_PATROL || anim_state == EN_ANIM_SPECIAL)
                return (u16)(CROM_ID_EN_FLM_BRC_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_MELEE_CHARGE) return (u16)(CROM_ID_EN_FLM_ATK_0 + (frame_idx & 3u));
            return (u16)(CROM_ID_EN_FLM_WLK_0 + (frame_idx & 3u));

        default: /* EN_CLASS_GUERRILLA */
            if (anim_state == EN_ANIM_HIT)          return (u16)(CROM_ID_EN_GUER_HIT_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_PATROL)       return (u16)(CROM_ID_EN_GUER_PAT_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_SPECIAL)      return (u16)(CROM_ID_EN_GUER_BRC_0 + (frame_idx & 1u));
            if (anim_state == EN_ANIM_MELEE_CHARGE) return (u16)(CROM_ID_EN_GUER_ATK_0 + (frame_idx & 1u));
            return (u16)(CROM_ID_EN_GUER_RUN_0 + f6);
    }
}

u16 anim_get_human_enemy_dir_frame(u8 en_class, u8 anim_state, u8 octant, u8 frame_idx, u8 *io_hflip) {
    u8 oct = (u8)(octant & 7u);
    if (oct >= OCT_SW) *io_hflip = 1u;
    else if (oct >= OCT_NE && oct <= OCT_SE) *io_hflip = 0u;

    if (en_class == EN_CLASS_GUERRILLA && anim_state == EN_ANIM_RUN) {
        u8 f4 = (u8)(frame_idx & 3u);
        if (oct == OCT_S) { *io_hflip = 0u; return (u16)(CROM_ID_EN_GUER_S_0 + f4); }
        if (oct == OCT_N) { *io_hflip = 0u; return (u16)(CROM_ID_EN_GUER_N_0 + f4); }
        if (oct == OCT_SE || oct == OCT_SW) return (u16)(CROM_ID_EN_GUER_SE_0 + f4);
    }
    return anim_get_human_enemy_frame(en_class, anim_state, frame_idx);
}

u16 anim_get_hound_frame(u8 anim_state, u8 frame_idx) {
    switch (anim_state) {
        case HOUND_ANIM_IDLE:   return (u16)(CROM_ID_XHOUND_IDL_0 + (frame_idx & 1u));
        case HOUND_ANIM_POUNCE: return (u16)(CROM_ID_XHOUND_PNC_0 + clamp_mod3(frame_idx));
        case HOUND_ANIM_HIT:    return (u16)(CROM_ID_XHOUND_HIT_0 + (frame_idx & 1u));
        default:                return (u16)(CROM_ID_XHOUND_RUN_0 + (frame_idx & 3u));
    }
}

u16 anim_get_predator_frame(u8 caste_0_3, u8 anim_state, u8 frame_idx) {
    u8 f6 = clamp_mod6(frame_idx), f3 = clamp_mod3(frame_idx);
    if (anim_state == PRED_ANIM_CLOAK) {
        return (u16)(CROM_ID_PR_HUNT_CLOAK_0 + (frame_idx & 3u));
    }
    switch (caste_0_3 & 3u) {
        case PR_CASTE_BERSERKER:
            if (anim_state == PRED_ANIM_HIT)  return (u16)(CROM_ID_PR_HUNT_HIT_0 + (frame_idx & 1u));
            if (anim_state == PRED_ANIM_SLASH || anim_state == PRED_ANIM_LEAP)
                return (u16)(CROM_ID_PR_BERZ_SLASH_0 + (frame_idx & 3u));
            if (anim_state == PRED_ANIM_IDLE) return (u16)(CROM_ID_PR_BERZ_ROAR_0 + (frame_idx & 1u));
            return (u16)(CROM_ID_PR_BERZ_RUN_0 + f6);

        case PR_CASTE_SPEAR:
            if (anim_state == PRED_ANIM_HIT)  return (u16)(CROM_ID_PR_SPR_HIT_0 + (frame_idx & 1u));
            if (anim_state == PRED_ANIM_SLASH || anim_state == PRED_ANIM_LEAP)
                return (u16)(CROM_ID_PR_SPR_ATK_0 + ((frame_idx < 3u) ? frame_idx : 2u));
            if (anim_state == PRED_ANIM_IDLE) return (u16)(CROM_ID_PR_SPR_IDL_0 + (frame_idx & 1u));
            return (u16)(CROM_ID_PR_SPR_RUN_0 + clamp_mod5(frame_idx));

        case PR_CASTE_SHADOW:
            if (anim_state == PRED_ANIM_HIT)   return (u16)(CROM_ID_PR_SHD_HIT_0 + (frame_idx & 1u));
            if (anim_state == PRED_ANIM_LEAP)  return (u16)(CROM_ID_PR_SHD_DSH_0 + (frame_idx & 1u));
            if (anim_state == PRED_ANIM_SLASH) return (u16)(CROM_ID_PR_SHD_ATK_0 + f3);
            if (anim_state == PRED_ANIM_IDLE)  return (u16)(CROM_ID_PR_SHD_IDL_0 + (frame_idx & 1u));
            return (u16)(CROM_ID_PR_SHD_RUN_0 + (frame_idx & 3u));

        default: /* PR_CASTE_HUNTER */
            if (anim_state == PRED_ANIM_HIT)   return (u16)(CROM_ID_PR_HUNT_HIT_0 + (frame_idx & 1u));
            if (anim_state == PRED_ANIM_SLASH) return (u16)(CROM_ID_PR_HUNT_SLASH_0 + (frame_idx & 3u));
            if (anim_state == PRED_ANIM_LEAP)  return (u16)(CROM_ID_PR_HUNT_LEAP_0 + ((frame_idx < 3u) ? frame_idx : 2u));
            if (anim_state == PRED_ANIM_IDLE)  return (u16)(CROM_ID_PR_HUNT_IDLE_0 + (frame_idx & 1u));
            return (u16)(CROM_ID_PR_HUNT_RUN_0 + f6);
    }
}

u16 anim_get_predator_dir_frame(u8 caste_0_3, u8 anim_state, u8 octant, u8 frame_idx, u8 *io_hflip) {
    u8 oct = (u8)(octant & 7u);
    if (oct >= OCT_SW) *io_hflip = 1u;
    else if (oct >= OCT_NE && oct <= OCT_SE) *io_hflip = 0u;

    if ((caste_0_3 & 3u) == PR_CASTE_HUNTER && anim_state == PRED_ANIM_RUN) {
        u8 f4 = (u8)(frame_idx & 3u);
        if (oct == OCT_S) { *io_hflip = 0u; return (u16)(CROM_ID_PR_HUNT_S_0 + f4); }
        if (oct == OCT_N) { *io_hflip = 0u; return (u16)(CROM_ID_PR_HUNT_N_0 + f4); }
        if (oct == OCT_SE || oct == OCT_SW) return (u16)(CROM_ID_PR_HUNT_SE_0 + f4);
    }
    return anim_get_predator_frame(caste_0_3, anim_state, frame_idx);
}

u16 anim_get_elder_boss_frame(u8 anim_state, u8 frame_idx) {
    switch (anim_state) {
        case ELDER_ANIM_WALK:   return (u16)(CROM_ID_PR_ELDER_WALK_0 + ((frame_idx < 5u) ? frame_idx : 0u));
        case ELDER_ANIM_SWEEP:  return (u16)(CROM_ID_PR_ELDER_SWP_0 + ((frame_idx < 3u) ? frame_idx : 2u));
        case ELDER_ANIM_SLAM:   return (u16)(CROM_ID_PR_ELDER_SLM_0 + (frame_idx & 3u));
        case ELDER_ANIM_DEFEAT: return (u16)(CROM_ID_PR_ELDER_DEF_0 + ((frame_idx < 3u) ? frame_idx : 2u));
        default:                return (u16)(CROM_ID_PR_ELDER_IDLE_0 + (frame_idx & 1u));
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
