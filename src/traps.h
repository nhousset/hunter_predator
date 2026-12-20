/*
 * traps.h — Pièges Environnementaux Interactifs (traps[12]), Rondin 4 États, Hitstop & Shake
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#ifndef HUNTER_TRAPS_H
#define HUNTER_TRAPS_H

#include "neogeo_hw.h"

#define MAX_TRAPS               12u

#define TRAP_BARREL             0u
#define TRAP_PUNJI_PIT          1u
#define TRAP_DEADFALL_LOG       2u

#define TRAP_HITSTOP_FRAMES     4u
#define TRAP_SHAKE_FRAMES       10u

void traps_init(void);
void traps_update(void);
void traps_render(s16 cam_x, s16 cam_y);

u8   traps_try_context_trigger(s16 px, s16 py);
u8   traps_check_bullet_detonation(s16 bx, s16 by);

void traps_trigger_impact(u8 hitstop_f, u8 shake_f);
u8   traps_consume_hitstop(void);
void traps_get_camera_shake(s16 *out_dx, s16 *out_dy);
u8   traps_is_prompt_nearby(s16 px, s16 py);

#endif /* HUNTER_TRAPS_H */
