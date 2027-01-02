/*
 * enemies_priv.h — Slot 32 Octets Aligné MC68000 (lsl #5), États Tactiques & Grille 64x64 O(1)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_ENEMIES_PRIV_H
#define HUNTER_ENEMIES_PRIV_H

#include "enemies.h"

/* Grille spatiale O(1) de cellules 64x64 px (64x32 = 2048 cellules couvrant 3072x2048 sans collision) */
#define ENEMY_SPATIAL_COLS      64u
#define ENEMY_SPATIAL_ROWS      32u
#define ENEMY_SPATIAL_CELLS     2048u
#define ENEMY_SPATIAL_NONE      0xFFu
#define ENEMY_SPATIAL_IDX(wx, wy) \
    ((u16)(((((u16)(wy) >> 6) & 31u) << 6) | (((u16)(wx) >> 6) & 63u)))

#define EF_KIND_MASK            0x03u
#define EF_WANDER               0x04u
#define EF_ELITE                0x08u
#define EF_HIT_SHIFT            4u
#define EF_HIT_MASK             0x30u
#define EF_RALLIED              0x40u   /* Boost d'adrénaline donné par l'Officier Béret Rouge */
#define EF_ACTIVE               0x80u

/* Manœuvres tactiques stockées dans wander_dir lorsque EF_WANDER == 0 (0 octet ajouté !) */
#define EMOVE_CHASE             0u
#define EMOVE_FLANK_L           1u
#define EMOVE_FLANK_R           2u
#define EMOVE_ROLL_DODGE        3u      /* Roulade Commando Ghillie / Pas d'Ombre Predator Fantôme */
#define EMOVE_BRACE_WINDUP      4u      /* Garde Blindée Heavy / Élan Molosse / Pression Pyromane  */
#define EMOVE_LEAP_LUNGE        5u      /* Bond Molosse / Saut Hunter / Fente Lance Royale         */
#define EMOVE_RALLY_CMD         6u      /* Ordre Radio d'Officier accélérant le peloton            */

/* Structure strictement de 32 octets : indexation g_enemy_pool[idx] en 1 seul décalage (idx << 5) ! */
typedef struct {
    s32 x_fp, y_fp;
    s16 vx_fp, vy_fp;
    s16 push_vx_fp, push_vy_fp;
    u16 spatial_cell;
    u8  decloak2;               /* Timer decloak par pas de 2 frames (150 = 300 frames) */
    u8  active_pos;
    u8  next_spatial;
    s8  facing_x;
    u8  wander_dir;             /* EF_WANDER=1: octant 0..7 ; EF_WANDER=0: EMOVE_*      */
    u8  wander_timer;           /* Timer de patrouille ou durée de la manœuvre EMOVE_*  */
    u8  octants;                /* bits 0..2: move_octant, bits 4..6: target_octant     */
    u8  sub_class;              /* Humain: EN_CLASS_0..6 ; Hound: 0..1 ; Pred: 0..3     */
    u8  stun_timer;
    u8  prof_frame;
    u8  anim_phase;
    u8  attack_cd;
    u8  hp;
    u8  flags;
} enemy_slot_t;

typedef char enemy_slot_size_32_check[(sizeof(enemy_slot_t) == 32u) ? 1 : -1];

extern enemy_slot_t g_enemy_pool[MAX_ENEMIES];
extern u8           active_enemy_ids[MAX_ENEMIES];
extern u8           g_active_enemies;
extern u8           g_enemy_spatial_head[ENEMY_SPATIAL_CELLS];
extern u8           g_enemy_frame_tick;

static inline u8 enemy_is_active(const enemy_slot_t *e)  { return (u8)((e->flags & EF_ACTIVE) != 0u); }
static inline u8 enemy_kind(const enemy_slot_t *e)       { return (u8)(e->flags & EF_KIND_MASK); }
static inline u8 enemy_is_elite(const enemy_slot_t *e)   { return (u8)((e->flags & EF_ELITE) != 0u); }
static inline u8 enemy_is_rallied(const enemy_slot_t *e) { return (u8)((e->flags & EF_RALLIED) != 0u); }
static inline u8 enemy_hit_flash(const enemy_slot_t *e)  { return (u8)((e->flags & EF_HIT_MASK) >> EF_HIT_SHIFT); }
static inline u8 enemy_move_mode(const enemy_slot_t *e)  {
    return ((e->flags & EF_WANDER) != 0u) ? EMOVE_CHASE : e->wander_dir;
}

void enemy_spawn_at(u8 kind, s16 wx, s16 wy, u8 is_elite);
void enemy_kill_slot(u8 idx);
void enemy_steer_tactical_ai(u8 idx, enemy_slot_t *e, u8 kind, s16 ex, s16 ey, s16 dx, s16 dy, s16 dist_m, u8 loop);
void enemy_apply_damage_ex(u8 idx, u8 dmg, u8 is_reveal, u8 is_trap, u8 heavy_gore, u8 shot_hflip);

#endif /* HUNTER_ENEMIES_PRIV_H */
