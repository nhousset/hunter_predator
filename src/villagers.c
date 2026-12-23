/*
 * villagers.c — Villageois Vietnamiens en Fuite & Pluie de Plaques de Soldat
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "villagers.h"
#include "player.h"
#include "proc_map.h"
#include "hunt_xp.h"
#include "destructibles.h"
#include "math_rng.h"
#include "sound.h"
#include "video.h"
#include "crom_assets.h"

typedef struct {
    s16 wx, wy;
    s8  vx, vy;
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
                g_villagers[i].wx = sx;
                g_villagers[i].wy = sy;
                g_villagers[i].vx = (sx > pl->px) ? 1 : -1;
                g_villagers[i].vy = ((rng_u8() & 1u) != 0u) ? 1 : -1;
                g_villagers[i].hp = 3u;
                g_villagers[i].anim = (u8)(rng_u8() & 3u);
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
        s16 nx, ny, dx, dy;
        if (v->active == 0u) continue;
        v->anim++;
        dx = (s16)(v->wx - pl->px);
        dy = (s16)(v->wy - pl->py);
        if (dx > 340 || dx < -340 || dy > 260 || dy < -260) {
            v->active = 0u;
            continue;
        }
        if ((v->anim & 31u) == 0u) {
            v->vx = (dx >= 0) ? 1 : -1;
        }
        nx = (s16)(v->wx + (s16)v->vx);
        ny = (s16)(v->wy + (s16)v->vy);
        if (map_blocks_move_px(nx, v->wy) == 0u) v->wx = nx; else v->vx = (s8)-v->vx;
        if (map_blocks_move_px(v->wx, ny) == 0u) v->wy = ny; else v->vy = (s8)-v->vy;
    }
}

void villagers_render(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < MAX_VILLAGERS; i++) {
        const villager_t *v = &g_villagers[i];
        s16 sx, sy;
        u16 spr;
        if (v->active == 0u) continue;
        sx = (s16)(v->wx - cam_x - 16);
        sy = (s16)(v->wy - cam_y - 34);
        spr = (u16)(CROM_ID_VILLAGER_0 + ((v->anim >> 3) & 3u));
        (void)video_draw_asset_ex(spr, sx, sy, 0u, (u8)(v->vx < 0));
    }
}

u8 villagers_hit_point(s16 wx, s16 wy, s16 rad, u8 dmg) {
    u8 i;
    for (i = 0u; i < MAX_VILLAGERS; i++) {
        villager_t *v = &g_villagers[i];
        s16 dx, dy;
        if (v->active == 0u) continue;
        dx = (s16)(wx - v->wx); if (dx < 0) dx = (s16)-dx;
        dy = (s16)(wy - v->wy); if (dy < 0) dy = (s16)-dy;
        if (dx <= (s16)(rad + 10) && dy <= (s16)(rad + 14)) {
            if (v->hp > dmg) {
                v->hp = (u8)(v->hp - dmg);
            } else {
                v->active = 0u;
                destructibles_spawn_explosion(v->wx, v->wy);
                hunt_xp_spawn_trophy(TROPHY_SHARD, v->wx, v->wy);
                player_add_dog_tag();
                sound_play_sfx(SND_SFX_UI_BLIP);
            }
            return 1u;
        }
    }
    return 0u;
}
