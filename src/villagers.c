/*
 * villagers.c — Villageois Vietnamiens en Fuite (Physique 24.8 Normalisée & Y-Sort y_feet)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "villagers.h"
#include "player.h"
#include "physics.h"
#include "proc_map.h"
#include "hunt_xp.h"
#include "weapons.h"
#include "math_rng.h"
#include "sound.h"
#include "render_sort.h"
#include "crom_assets.h"

typedef struct {
    s32 x_fp, y_fp;
    s8  dir_x, dir_y;
    u8  hp, anim, active;
} villager_t;

static villager_t g_villagers[MAX_VILLAGERS];
static u16 g_spawn_cd;

void villagers_init(void) {
    u8 i;
    for (i = 0u; i < MAX_VILLAGERS; i++) g_villagers[i].active = 0u;
    g_spawn_cd = 60u;
}

static void try_spawn_villager(void) {
    const player_t *pl = player_get();
    u8 i;
    for (i = 0u; i < MAX_VILLAGERS; i++) {
        if (g_villagers[i].active == 0u) {
            s16 sx = (s16)(pl->px + (((rng_u8() & 1u) != 0u) ? 168 : -168));
            s16 sy = (s16)(pl->py + (s16)((s8)(rng_u8() & 127u) - 64));
            if (sx > 64 && sx < (WORLD_WIDTH_PX - 64) && sy > 64 && sy < (WORLD_HEIGHT_PX - 64) &&
                map_blocks_move_px(sx, sy) == 0u) {
                g_villagers[i].x_fp = PX_TO_FP(sx);
                g_villagers[i].y_fp = PX_TO_FP(sy);
                g_villagers[i].dir_x = (sx > pl->px) ? 1 : -1;
                g_villagers[i].dir_y = ((rng_u8() & 1u) != 0u) ? 1 : -1;
                g_villagers[i].hp = 2u;
                g_villagers[i].anim = (u8)(rng_u8() & 15u);
                g_villagers[i].active = 1u;
            }
            return;
        }
    }
}

void villagers_update(void) {
    const player_t *pl = player_get();
    u8 i;
    if (g_spawn_cd > 0u) g_spawn_cd--;
    else {
        g_spawn_cd = 150u;
        try_spawn_villager();
    }

    for (i = 0u; i < MAX_VILLAGERS; i++) {
        villager_t *v = &g_villagers[i];
        s16 wx, wy, dx, dy;
        s32 spd = 290, vx_fp, vy_fp;
        u8 blk_x = 0u, blk_y = 0u;
        if (v->active == 0u) continue;
        v->anim++;
        wx = FP_TO_PX(v->x_fp);
        wy = FP_TO_PX(v->y_fp);
        dx = (s16)(wx - pl->px);
        dy = (s16)(wy - pl->py);
        if (dx > 340 || dx < -340 || dy > 260 || dy < -260) {
            v->active = 0u;
            continue;
        }
        if ((v->anim & 31u) == 0u) {
            v->dir_x = (dx >= 0) ? 1 : -1;
        }
        if (v->dir_x != 0 && v->dir_y != 0) spd = (spd * 181) >> 8;
        vx_fp = (s32)v->dir_x * spd;
        vy_fp = (s32)v->dir_y * spd;
        physics_move_enemy_24_8(&v->x_fp, &v->y_fp, vx_fp, 0, &blk_x);
        physics_move_enemy_24_8(&v->x_fp, &v->y_fp, 0, vy_fp, &blk_y);
        if (blk_x != 0u) v->dir_x = (s8)-v->dir_x;
        if (blk_y != 0u) v->dir_y = (s8)-v->dir_y;
    }
}

void villagers_render(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < MAX_VILLAGERS; i++) {
        const villager_t *v = &g_villagers[i];
        s16 wx, wy, y_feet;
        u16 spr;
        if (v->active == 0u) continue;
        wx = FP_TO_PX(v->x_fp);
        wy = FP_TO_PX(v->y_fp);
        y_feet = (s16)(wy - cam_y);
        spr = (u16)(CROM_ID_VILLAGER_0 + ((v->anim >> 2) & 3u));
        render_sort_add(spr, (s16)(wx - cam_x - 24), (s16)(y_feet - 46),
                        y_feet, 0u, (u8)(v->dir_x < 0));
    }
}

u8 villagers_hit_point(s16 wx, s16 wy, s16 rad, u8 dmg) {
    u8 i;
    for (i = 0u; i < MAX_VILLAGERS; i++) {
        villager_t *v = &g_villagers[i];
        s16 vx, vy, dx, dy;
        if (v->active == 0u) continue;
        vx = FP_TO_PX(v->x_fp);
        vy = FP_TO_PX(v->y_fp);
        dx = (s16)(wx - vx); if (dx < 0) dx = (s16)-dx;
        dy = (s16)(wy - (vy - 14)); if (dy < 0) dy = (s16)-dy;
        if (dx <= (s16)(rad + 10) && dy <= (s16)(rad + 16)) {
            if (v->hp > dmg) {
                v->hp = (u8)(v->hp - dmg);
            } else {
                v->active = 0u;
                hunt_xp_spawn_trophy(TROPHY_SHARD, vx, vy);
                weapons_drop_dog_tag(vx, vy, 6);
                sound_play_sfx(SND_SFX_UI_BLIP);
            }
            return 1u;
        }
    }
    return 0u;
}
