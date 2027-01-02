/*
 * gore_fx.c — Ring-Buffers O(1) Sans Cadavres : Geysers Létaux & 16 Mares 16x16 en Slots Fixes
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "gore_fx.h"
#include "video.h"
#include "math_rng.h"
#include "crom_assets.h"

typedef struct {
    s16 wx, wy;
    u16 ttl;
    u16 spr_id;
    u8  is_fresh_crimson, active;
} blood_puddle_t;

typedef struct {
    s16 wx, wy;
    u16 base_spr;
    s8  ox, oy;
    u8  n_frames, tick, delay, hflip, active;
} blood_burst_t;

static blood_puddle_t blood_puddles[GORE_MAX_PUDDLES];
static blood_burst_t  blood_bursts[GORE_MAX_BURSTS];
static u8             active_burst_ids[GORE_MAX_BURSTS];
static u8             g_puddle_head;
static u8             g_burst_head;
static u8             g_active_puddles;
static u8             g_active_bursts;

void gore_fx_init(void) {
    u8 i;
    for (i = 0u; i < GORE_MAX_PUDDLES; i++) blood_puddles[i].active = 0u;
    for (i = 0u; i < GORE_MAX_BURSTS; i++)  blood_bursts[i].active = 0u;
    g_puddle_head = 0u;
    g_burst_head = 0u;
    g_active_puddles = 0u;
    g_active_bursts = 0u;
}

static void push_puddle(s16 wx, s16 wy, u16 spr_id, u8 is_fresh_crimson) {
    blood_puddle_t *p = &blood_puddles[g_puddle_head];
    g_puddle_head = (u8)((g_puddle_head + 1u) & 15u);
    if (p->active == 0u) g_active_puddles++;

    p->wx = wx;
    p->wy = wy;
    p->ttl = GORE_PUDDLE_TTL;
    p->spr_id = spr_id;
    p->is_fresh_crimson = is_fresh_crimson;
    p->active = 1u;
}

static void push_burst(s16 wx, s16 wy, u16 base_spr, u8 n_frames, s8 ox, s8 oy, u8 hflip, u8 delay) {
    u8 slot = g_burst_head;
    blood_burst_t *b = &blood_bursts[slot];
    g_burst_head = (u8)((g_burst_head + 1u) & 15u);
    if (b->active == 0u) {
        active_burst_ids[g_active_bursts++] = slot;
    }

    b->wx = wx;
    b->wy = wy;
    b->base_spr = base_spr;
    b->n_frames = n_frames;
    b->ox = ox;
    b->oy = oy;
    b->tick = 0u;
    b->delay = delay;
    b->hflip = hflip;
    b->active = 1u;
}

void gore_fx_on_hit(s16 wx, s16 wy, u8 hflip, u8 is_alien) {
    s16 dx = (hflip != 0u) ? -5 : 5;
    u16 spr = (is_alien != 0u) ? CROM_ID_GORE_ALIEN_SP_0 : CROM_ID_GORE_SPRAY_0;
    u8  nf  = (is_alien != 0u) ? 4u : 5u;
    push_burst((s16)(wx + dx), (s16)(wy - 14), spr, nf, -8, -8, hflip, 0u);
}

void gore_fx_on_kill(s16 wx, s16 wy, u8 is_alien, u8 is_heavy_gore) {
    u8 r = rng_u8();
    if (is_alien != 0u) {
        u16 pl_spr = ((r & 1u) != 0u) ? CROM_ID_GORE_ALIEN_PL_1 : CROM_ID_GORE_ALIEN_PL_0;
        push_puddle(wx, wy, pl_spr, 0u);
        push_burst((s16)(wx + 4), (s16)(wy - 15), CROM_ID_GORE_ALIEN_SP_0, 4u, -8, -8, 0u, 0u);
        push_burst((s16)(wx - 5), (s16)(wy - 12), CROM_ID_GORE_ALIEN_SP_0, 4u, -8, -8, 1u, 4u);
    } else {
        /* 1. Gros Geyser Vertical de Sang Rouge Cramoisi (32x32, 5 frames) masquant la disparition */
        push_burst(wx, (s16)(wy - 2), CROM_ID_GORE_GEYSER_0, 5u, -16, -30, (u8)(r & 1u), 0u);
        /* 2. Gerbe latérale vive d'impact fatal */
        push_burst((s16)(wx + (((r & 2u) != 0u) ? 6 : -6)), (s16)(wy - 12),
                   CROM_ID_GORE_SPRAY_0, 5u, -8, -8, (u8)((r >> 1) & 1u), 0u);
        if (is_heavy_gore != 0u) {
            push_burst((s16)(wx - (((r & 2u) != 0u) ? 6 : -6)), (s16)(wy - 10),
                       CROM_ID_GORE_SPRAY_0, 5u, -8, -8, (u8)(!(r & 2u)), 5u);
            push_puddle(wx, wy, CROM_ID_GORE_POOL_BIG, 0u);
        } else {
            u8 v = (u8)(r & 3u);
            u16 pspr = (v == 0u) ? CROM_ID_GORE_POOL_0 : ((v <= 2u) ? CROM_ID_GORE_POOL_1 : CROM_ID_GORE_POOL_2);
            push_puddle(wx, wy, pspr, (u8)(v <= 2u));
        }
    }
}

void gore_fx_update(void) {
    u8 i;
    if (g_active_puddles > 0u) {
        for (i = 0u; i < GORE_MAX_PUDDLES; i++) {
            blood_puddle_t *p = &blood_puddles[i];
            if (p->active == 0u) continue;
            if (p->ttl > 1u) {
                p->ttl--;
                if (p->ttl == 64u && p->is_fresh_crimson != 0u) {
                    p->spr_id = CROM_ID_GORE_POOL_2;
                }
            } else {
                p->ttl = 0u;
                p->active = 0u;
                g_active_puddles--;
            }
        }
    }

    for (i = g_active_bursts; i > 0u; ) {
        blood_burst_t *b;
        u8 slot;
        i--;
        slot = active_burst_ids[i];
        b = &blood_bursts[slot];
        if (b->delay > 0u) {
            b->delay--;
            continue;
        }
        b->tick++;
        if ((u8)(b->tick >> 1) >= b->n_frames) {
            b->active = 0u;
            g_active_bursts--;
            active_burst_ids[i] = active_burst_ids[g_active_bursts];
        }
    }
}

void gore_fx_render_puddles(s16 cam_x, s16 cam_y) {
    u8 i;
    if (g_active_puddles == 0u) return;
    for (i = 0u; i < GORE_MAX_PUDDLES; i++) {
        const blood_puddle_t *p = &blood_puddles[i];
        s16 sx, sy;
        if (p->active == 0u) continue;
        if (p->ttl < 16u && ((p->ttl & 2u) != 0u)) continue;
        sx = (s16)(p->wx - cam_x - 8);
        sy = (s16)(p->wy - cam_y - 8);
        if (sx <= (VP_PLAY_X0 - 16) || sx >= VP_PLAY_X1 || sy <= (VP_PLAY_Y0 - 16) || sy >= VP_PLAY_Y1) continue;
        video_stage_fixed_1x1((u16)(NEO_PUDDLE_FIRST_SLOT + i), p->spr_id, sx, sy);
    }
}

void gore_fx_render_bursts(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < g_active_bursts; i++) {
        const blood_burst_t *b = &blood_bursts[active_burst_ids[i]];
        u8 frame;
        s16 sx, sy;
        if (b->delay > 0u) continue;
        frame = (u8)(b->tick >> 1);
        sx = (s16)(b->wx - cam_x + (s16)b->ox);
        sy = (s16)(b->wy - cam_y + (s16)b->oy);
        if (sx <= (VP_PLAY_X0 - 32) || sx >= VP_PLAY_X1 || sy <= (VP_PLAY_Y0 - 32) || sy >= VP_PLAY_Y1) continue;
        (void)video_draw_asset_ex((u16)(b->base_spr + frame), sx, sy, 0u, b->hflip);
    }
}
