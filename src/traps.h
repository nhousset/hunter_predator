/*
 * traps.h — Interactive Environmental Traps (traps[12]), Hitstop & Screen Shake
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#ifndef HUNTER_TRAPS_H
#define HUNTER_TRAPS_H

#include <ngdevkit/types.h>

#define MAX_TRAPS               12u

#define TRAP_BARREL             0u  /* Shot near enemy or B trigger -> AoE blast + decloak */
#define TRAP_PUNJI_PIT          1u  /* B trigger -> heavy damage + 60f immobilization */
#define TRAP_DEADFALL_LOG       2u  /* Crater/Ravine Giant Suspended Log -> crushes Boss! */

#define TRAP_HITSTOP_FRAMES     4u
#define TRAP_SHAKE_FRAMES       10u

void traps_init(void);
void traps_update(void);
void traps_render(s16 cam_x, s16 cam_y);

/*
 * Contextual Button B priority outside mud:
 * If player is < 24 px from an armed trap trigger, activates the trap immediately
 * and returns 1 (suppressing Mud Dash). Otherwise returns 0.
 */
u8   traps_try_context_trigger(s16 px, s16 py);

/* Returns 1 if an armed TRAP_BARREL at (bx, by) was detonated by player auto-fire */
u8   traps_check_bullet_detonation(s16 bx, s16 by);

/* Arcade Game Feel: Hitstop (freezes entity physics) & Camera Screen Shake (+-2 px) */
void traps_trigger_impact(u8 hitstop_f, u8 shake_f);
u8   traps_consume_hitstop(void);
void traps_get_camera_shake(s16 *out_dx, s16 *out_dy);

/* Returns 1 if player is < 24 px from an armed trap trigger (for HUD prompt) */
u8   traps_is_prompt_nearby(s16 px, s16 py);

#endif /* HUNTER_TRAPS_H */
