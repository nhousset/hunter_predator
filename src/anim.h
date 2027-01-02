/*
 * anim.h — États d'Animation Complets Style Shock Troopers (7 Troupes, Molosses, 4 Castes Predator & Elder)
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

/* 7 Classes de Troupes Ennemies Humaines (hd_enemy_animations + hd_enemy_elites_v2) */
#define EN_CLASS_GUERRILLA      0u  /* Éclaireur chapeau conique (8-voies + baïonnette) */
#define EN_CLASS_MACHETE        1u  /* Écorcheur machette (charge + taillade argent)    */
#define EN_CLASS_SOLDIER        2u  /* Soldat d'assaut casqué                           */
#define EN_CLASS_OFFICER        3u  /* Officier béret rouge (ralliement radio + esquive)*/
#define EN_CLASS_HEAVY          4u  /* Artilleur blindé (garde accroupie + coup bélier) */
#define EN_CLASS_COMMANDO       5u  /* Traqueur Ghillie (roulade d'esquive + 2 dagues)  */
#define EN_CLASS_FLAMER         6u  /* Sapeur Pyromane (torche ardente + cuve explosive)*/
#define EN_HUMAN_CLASS_COUNT    7u

/* États d'animation Ennemis Humains */
#define EN_ANIM_PATROL          0u
#define EN_ANIM_RUN             1u
#define EN_ANIM_MELEE_CHARGE    2u
#define EN_ANIM_HIT             3u
#define EN_ANIM_SPECIAL         4u  /* Roulade Commando / Garde Blindé / Radio Officier */

/* États d'animation Xéno-Molosses 48x48 (hd_enemy_elites_v2) */
#define HOUND_ANIM_IDLE         0u
#define HOUND_ANIM_RUN          1u
#define HOUND_ANIM_POUNCE       2u
#define HOUND_ANIM_HIT          3u

/* 4 Castes Predator (hd_predator_animations + hd_enemy_elites_v2) */
#define PR_CASTE_HUNTER         0u  /* Chasseur Bio-Mask (8-voies + camouflage optique) */
#define PR_CASTE_BERSERKER      1u  /* Berserker démasqué (rugissement + ruée furieuse) */
#define PR_CASTE_SPEAR          2u  /* Garde Lancier Royal (armure rouge/or + lance)    */
#define PR_CASTE_SHADOW         3u  /* Assassin Fantôme (pas d'ombre cyan + cimeterres) */
#define PR_CASTE_COUNT          4u

/* États d'animation Predators */
#define PRED_ANIM_IDLE          0u
#define PRED_ANIM_RUN           1u
#define PRED_ANIM_SLASH         2u
#define PRED_ANIM_LEAP          3u  /* Bond d'assaut / Fente Lance / Pas d'Ombre Cyan   */
#define PRED_ANIM_CLOAK         4u
#define PRED_ANIM_HIT           5u

/* États d'animation Boss Elder Predator (Cape + Combi-Staff + Ground Slam) */
#define ELDER_ANIM_IDLE         0u
#define ELDER_ANIM_WALK         1u
#define ELDER_ANIM_SWEEP        2u
#define ELDER_ANIM_SLAM         3u
#define ELDER_ANIM_DEFEAT       4u

u16  anim_get_hero_frame(u8 hero_0_3, u8 anim_state, u8 frame_idx);
u16  anim_get_human_enemy_frame(u8 en_class, u8 anim_state, u8 frame_idx);
u16  anim_get_human_enemy_dir_frame(u8 en_class, u8 anim_state, u8 octant, u8 frame_idx, u8 *io_hflip);
u16  anim_get_hound_frame(u8 anim_state, u8 frame_idx);
u16  anim_get_predator_frame(u8 caste_0_3, u8 anim_state, u8 frame_idx);
u16  anim_get_predator_dir_frame(u8 caste_0_3, u8 anim_state, u8 octant, u8 frame_idx, u8 *io_hflip);
u16  anim_get_elder_boss_frame(u8 anim_state, u8 frame_idx);

void anim_calc_foot_xy(u16 asset_id, s16 foot_sx, s16 foot_sy, s16 *out_sx, s16 *out_sy);

#endif /* HUNTER_ANIM_H */
