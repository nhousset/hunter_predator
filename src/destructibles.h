/*
 * destructibles.h — ~25 Structures Destructibles (4 Capsules Dorées) & Pièges Interactifs
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_DESTRUCTIBLES_H
#define HUNTER_DESTRUCTIBLES_H

#include "neogeo_hw.h"

#define MAX_DESTRUCT_PROPS      25u
#define MAX_ACTIVE_EXPLOSIONS   8u
#define MAX_TRAPS               12u

#define PROP_CRATE              0u
#define PROP_CHEST              1u
#define PROP_JEEP               2u
#define PROP_HELI_WRECK         3u
#define PROP_BAMBOO_HUT         4u

#define TRAP_BARREL             0u
#define TRAP_PUNJI_PIT          1u
#define TRAP_DEADFALL_LOG       2u

#define TRAP_HITSTOP_FRAMES     3u
#define TRAP_SHAKE_FRAMES       10u

void destructibles_init(void);
void destructibles_update(void);
void destructibles_render_ground(s16 cam_x, s16 cam_y);
void destructibles_render(s16 cam_x, s16 cam_y);
void destructibles_render_fx(s16 cam_x, s16 cam_y);

u8   destructibles_aabb_hits_solid(s16 left, s16 top, s16 right, s16 bottom);
void destructibles_push_circle(s32 *io_fx_fp, s32 *io_fy_fp, s16 rad_px);
void destructibles_spawn_explosion(s16 wx, s16 wy);
u8   destructibles_hit_bullet(s16 bx, s16 by, u8 dmg);
void destructibles_blast_aoe(s16 cx, s16 cy, s16 radius_m, u8 dmg);

/* Interactive Traps, Hitstop & Screen Shake API (replaces legacy traps.h) */
u8   traps_try_context_trigger(s16 px, s16 py);
u8   traps_is_prompt_nearby(s16 px, s16 py);
void traps_trigger_impact(u8 hitstop_f, u8 shake_f);
u8   traps_consume_hitstop(void);
void traps_get_camera_shake(s16 *out_dx, s16 *out_dy);

#endif /* HUNTER_DESTRUCTIBLES_H */
