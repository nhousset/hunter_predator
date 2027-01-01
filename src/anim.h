/*
 * anim.h — États d'Animation Complets Style Shock Troopers (32x48 & 48x48, Pieds Verrouillés Y=46)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_ANIM_H
#define HUNTER_ANIM_H

#include "neogeo_hw.h"

/* États d'animation des 4 Commandos (0=Blain, 1=Billy, 2=Dillon, 3=Dutch) */
#define HERO_ANIM_IDLE          0u
#define HERO_ANIM_RUN           1u
#define HERO_ANIM_FIRE          2u
#define HERO_ANIM_ROLL          3u
#define HERO_ANIM_MELEE         4u
#define HERO_ANIM_HIT           5u

/* 5 Classes de Troupes Ennemies Humaines (hd_enemy_animations) */
#define EN_CLASS_GUERRILLA      0u  /* Éclaireur chapeau conique */
#define EN_CLASS_MACHETE        1u  /* Chargeur machette         */
#define EN_CLASS_SOLDIER        2u  /* Soldat casqué             */
#define EN_CLASS_OFFICER        3u  /* Officier béret rouge      */
#define EN_CLASS_HEAVY          4u  /* Unité lourde              */
#define EN_HUMAN_CLASS_COUNT    5u

/* États d'animation Ennemis Humains */
#define EN_ANIM_PATROL          0u
#define EN_ANIM_RUN             1u
#define EN_ANIM_MELEE_CHARGE    2u
#define EN_ANIM_HIT             3u

/* États d'animation Predators (Bio-Mask Hunter & Berserker) */
#define PRED_ANIM_IDLE          0u
#define PRED_ANIM_RUN           1u
#define PRED_ANIM_SLASH         2u
#define PRED_ANIM_LEAP          3u
#define PRED_ANIM_CLOAK         4u
#define PRED_ANIM_HIT           5u

/* États d'animation Boss Elder Predator (Cape + Combi-Staff + Ground Slam) */
#define ELDER_ANIM_IDLE         0u
#define ELDER_ANIM_WALK         1u
#define ELDER_ANIM_SWEEP        2u
#define ELDER_ANIM_SLAM         3u
#define ELDER_ANIM_DEFEAT       4u

u16  anim_get_hero_frame(u8 hero_0_3, u8 anim_state, u8 frame_idx);
u16  anim_get_human_enemy_frame(u8 en_class_0_4, u8 anim_state, u8 frame_idx);
u16  anim_get_predator_frame(u8 is_berserker, u8 anim_state, u8 frame_idx);
u16  anim_get_elder_boss_frame(u8 anim_state, u8 frame_idx);

void anim_calc_foot_xy(u16 asset_id, s16 foot_sx, s16 foot_sy, s16 *out_sx, s16 *out_sy);

#endif /* HUNTER_ANIM_H */
