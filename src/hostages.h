/*
 * hostages.h — Otages Alliés POW, Cages Bambou (8 PV), Radar 56x36 & Verrou du Pont
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_HOSTAGES_H
#define HUNTER_HOSTAGES_H

#include "neogeo_hw.h"

#define MAX_HOSTAGES        9u
#define HOSTAGE_CAGE_HP     8u

#define HOST_STATE_CAGED    0u
#define HOST_STATE_SALUTE   1u
#define HOST_STATE_CLIMB    2u
#define HOST_STATE_RESCUED  3u

typedef struct {
    s16 wx, wy;
    u8  hp;
    u8  state;
    u8  timer;
} hostage_t;

void hostages_init(u8 hero_idx);
void hostages_update(void);
void hostages_render(s16 cam_x, s16 cam_y);
u8   hostages_damage_at(s16 wx, s16 wy, u8 dmg);
u8   hostages_is_bridge_locked(void);
u8   hostages_get_rescued(void);
u8   hostages_get_required(void);
u8   hostages_get_open_banner_timer(void);
u8   hostages_find_nearest(s16 px, s16 py, s16 *out_x, s16 *out_y);
u8   hostages_get_caged_pos(u8 idx, s16 *out_x, s16 *out_y);
u8   hostages_aabb_hits_cages(s16 left, s16 top, s16 right, s16 bottom);
void hostages_push_circle(s32 *io_fx_fp, s32 *io_fy_fp, s16 rad_px);
void hostages_render_radar(s16 rx, s16 ry);

#endif /* HUNTER_HOSTAGES_H */
