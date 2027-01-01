/*
 * villagers.c — Villageois Compact 32x32 @ 60 FPS : Disparition Instantanée + Geyser & Mare 16x16
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "villagers.h"
#include "biomes.h"
#include "gore_fx.h"
#include "player.h"
#include "physics.h"
#include "proc_map.h"
#include "weapons.h"
#include "math_rng.h"
#include "sound.h"
#include "video.h"
#include "crom_assets.h"

typedef struct {
    s32 x_fp, y_fp;
    s8  dir_x, dir_y;
    u8  hp, anim, active_pos, active;
} villager_t;

static villager_t g_villagers[MAX_VILLAGERS];
static u8         active_villager_ids[MAX_VILLAGERS];
static u8         g_active_villagers;
static u16        g_spawn_cd;

void villagers_init(void) {
    u8 i;
    for (i = 0u; i < MAX_VILLAGERS; i++) {
        g_villagers[i].active = 0u;
    }
    g_active_villagers = 0u;
    g_spawn_cd = 60u;
}

static void kill_villager_slot(u8 slot) {
    villager_t *v = &g_villagers[slot];
    u8 pos = v->active_pos;
    u8 last_slot;
    v->hp = 0u;
    v->active = 0u;
    g_active_villagers--;
    last_slot = active_villager_ids[g_active_villagers];
    if (pos < g_active_villagers) {
        active_villager_ids[pos] = last_slot;
        g_villagers[last_slot].active_pos = pos;
    }
}

static void try_spawn_villager(void) {
    const player_t *pl = player_get();
    u8 i;
    if (g_active_villagers >= MAX_VILLAGERS) return;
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
                g_villagers[i].active_pos = g_active_villagers;
                g_villagers[i].active = 1u;
                active_villager_ids[g_active_villagers++] = i;
            }
            return;
        }
    }
}

void villagers_update(void) {
    const player_t *pl = player_get();
    u8 k;
    if (biomes_get_current_zone() != BIOME_ZONE2_VILLAGE) return;
    if (g_spawn_cd > 0u) g_spawn_cd--;
    else {
        g_spawn_cd = 75u;
        try_spawn_villager();
    }

    for (k = g_active_villagers; k > 0u; ) {
        u8 slot;
        villager_t *v;
        s16 wx, wy, dx, dy, spd = 460;
        s32 vx_fp, vy_fp;
        u8 blk_x = 0u, blk_y = 0u;

        k--;
        slot = active_villager_ids[k];
        v = &g_villagers[slot];
        v->anim++;
        wx = FP_TO_PX(v->x_fp);
        wy = FP_TO_PX(v->y_fp);
        dx = (s16)(wx - pl->px);
        dy = (s16)(wy - pl->py);
        if (dx > 340 || dx < -340 || dy > 260 || dy < -260) {
            kill_villager_slot(slot);
            continue;
        }
        if ((v->anim & 31u) == 0u) v->dir_x = (dx >= 0) ? 1 : -1;
        if (v->dir_x != 0 && v->dir_y != 0) spd = (s16)(muls16(spd, 181) >> 8);
        vx_fp = (v->dir_x < 0) ? -(s32)spd : ((v->dir_x > 0) ? (s32)spd : 0);
        vy_fp = (v->dir_y < 0) ? -(s32)spd : ((v->dir_y > 0) ? (s32)spd : 0);
        physics_move_enemy_24_8(&v->x_fp, &v->y_fp, vx_fp, 0, &blk_x);
        physics_move_enemy_24_8(&v->x_fp, &v->y_fp, 0, vy_fp, &blk_y);
        if (blk_x != 0u) v->dir_x = (s8)-v->dir_x;
        if (blk_y != 0u) v->dir_y = (s8)-v->dir_y;
    }
}

void villagers_render(s16 cam_x, s16 cam_y) {
    u8 k;
    for (k = 0u; k < g_active_villagers; k++) {
        const villager_t *v = &g_villagers[active_villager_ids[k]];
        s16 sx = (s16)(FP_TO_PX(v->x_fp) - cam_x - 16);
        s16 sy = (s16)(FP_TO_PX(v->y_fp) - cam_y - 30);
        u16 spr;
        if (sx <= -32 || sx >= SCREEN_W || sy <= -32 || sy >= SCREEN_H) continue;
        spr = (u16)(CROM_ID_VILLAGER_0 + ((v->anim >> 2) & 3u));
        (void)video_draw_prop(spr, sx, sy, 0u, (u8)(v->dir_x < 0));
    }
}

u8 villagers_hit_point(s16 wx, s16 wy, s16 rad, u8 dmg) {
    u8 k;
    if (g_active_villagers == 0u) return 0u;
    for (k = 0u; k < g_active_villagers; k++) {
        u8 slot = active_villager_ids[k];
        villager_t *v = &g_villagers[slot];
        s16 vx = FP_TO_PX(v->x_fp);
        s16 vy = FP_TO_PX(v->y_fp);
        s16 dx = (s16)(wx - vx);
        s16 dy = (s16)(wy - (vy - 12));
        if (dx < 0) dx = (s16)-dx;
        if (dy < 0) dy = (s16)-dy;
        if (dx <= (s16)(rad + 9) && dy <= (s16)(rad + 13)) {
            if (v->hp > dmg) {
                v->hp = (u8)(v->hp - dmg);
                gore_fx_on_hit(vx, vy, (u8)(wx > vx), 0u);
            } else {
                /* Disparition immédiate à la même frame derrière le geyser + mare + plaque ! */
                gore_fx_on_kill(vx, vy, 0u, (u8)(dmg >= 5u));
                weapons_drop_dog_tag_ex(vx, vy, 0u);
                sound_play_sfx(SND_SFX_UI_BLIP);
                kill_villager_slot(slot);
            }
            return 1u;
        }
    }
    return 0u;
}
