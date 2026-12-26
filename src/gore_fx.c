/*
 * gore_fx.c — Ring Buffers Statiques O(1) : Gerbes d'Impact, Geysers Létaux & Mares Rouge/Vert Fluo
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
    s8  ox, oy;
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
static u8             g_puddle_head;
static u8             g_burst_head;

void gore_fx_init(void) {
    u8 i;
    for (i = 0u; i < GORE_MAX_PUDDLES; i++) blood_puddles[i].active = 0u;
    for (i = 0u; i < GORE_MAX_BURSTS; i++)  blood_bursts[i].active = 0u;
    g_puddle_head = 0u;
    g_burst_head = 0u;
}

static void push_puddle(s16 wx, s16 wy, u16 spr_id, s8 ox, s8 oy, u8 is_fresh_crimson) {
    blood_puddle_t *p = &blood_puddles[g_puddle_head];
    g_puddle_head++;
    if (g_puddle_head >= GORE_MAX_PUDDLES) g_puddle_head = 0u;

    p->wx = wx;
    p->wy = wy;
    p->ttl = GORE_PUDDLE_TTL;
    p->spr_id = spr_id;
    p->ox = ox;
    p->oy = oy;
    p->is_fresh_crimson = is_fresh_crimson;
    p->active = 1u;
}

static void push_burst(s16 wx, s16 wy, u16 base_spr, u8 n_frames, s8 ox, s8 oy, u8 hflip, u8 delay) {
    blood_burst_t *b = &blood_bursts[g_burst_head];
    g_burst_head++;
    if (g_burst_head >= GORE_MAX_BURSTS) g_burst_head = 0u;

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
    if (is_alien != 0u) {
        push_burst((s16)(wx + dx), (s16)(wy - 14), CROM_ID_GORE_ALIEN_SP_0, 4u, -8, -8, hflip, 0u);
    } else {
        push_burst((s16)(wx + dx), (s16)(wy - 14), CROM_ID_GORE_SPRAY_0, 5u, -8, -8, hflip, 0u);
    }
}

void gore_fx_on_kill(s16 wx, s16 wy, u8 is_alien, u8 is_heavy_gore) {
    u8 r = rng_u8();
    if (is_alien != 0u) {
        u16 pl_spr = ((r & 1u) != 0u) ? CROM_ID_GORE_ALIEN_PL_1 : CROM_ID_GORE_ALIEN_PL_0;
        push_puddle(wx, wy, pl_spr, -16, -8, 0u);
        if (is_heavy_gore != 0u) {
            push_puddle((s16)(wx + 8), (s16)(wy + 3), CROM_ID_GORE_ALIEN_PL_1, -16, -8, 0u);
        }
        push_burst((s16)(wx + 4), (s16)(wy - 15), CROM_ID_GORE_ALIEN_SP_0, 4u, -8, -8, 0u, 0u);
        push_burst((s16)(wx - 5), (s16)(wy - 12), CROM_ID_GORE_ALIEN_SP_0, 4u, -8, -8, 1u, 6u);
        push_burst(wx,            (s16)(wy - 18), CROM_ID_GORE_ALIEN_SP_0, 4u, -8, -8, (u8)(r & 1u), 11u);
    } else {
        /* 1. Gros Geyser Vertical de Sang Rouge Cramoisi en 5 frames (32x32, Ligne 2) */
        push_burst(wx, (s16)(wy - 2), CROM_ID_GORE_GEYSER_0, 5u, -16, -30, (u8)(r & 1u), 0u);
        /* 2. Deux gerbes latérales décalées (frames 0 et 10) pendant la chute K.O. */
        push_burst((s16)(wx + 6), (s16)(wy - 12), CROM_ID_GORE_SPRAY_0, 5u, -8, -8, 0u, 0u);
        push_burst((s16)(wx - 6), (s16)(wy - 10), CROM_ID_GORE_SPRAY_0, 5u, -8, -8, 1u, 10u);

        /* 3. Mare de Sang Rouge Frais (doublée en grande mare bordeaux Ligne 3 sprite 3 sur C4/Machette/Mortier !) */
        if (is_heavy_gore != 0u) {
            push_puddle(wx, wy, CROM_ID_GORE_POOL_BIG, -24, -14, 0u);
            push_puddle((s16)(wx + ((r & 2u) != 0u ? 8 : -8)), (s16)(wy + 3), CROM_ID_GORE_POOL_0, -16, -8, 1u);
        } else {
            u8 v = (u8)(r & 3u);
            u16 pspr = (v == 0u) ? CROM_ID_GORE_POOL_0 : ((v <= 2u) ? CROM_ID_GORE_POOL_1 : CROM_ID_GORE_POOL_2);
            push_puddle(wx, wy, pspr, -16, -8, (u8)(v <= 2u));
        }
    }
}

void gore_fx_update(void) {
    u8 i;
    for (i = 0u; i < GORE_MAX_PUDDLES; i++) {
        blood_puddle_t *p = &blood_puddles[i];
        if (p->active == 0u) continue;
        if (p->ttl > 0u) {
            p->ttl--;
            /* Coagulation progressive au sol : rouge frais -> trace sombre avant disparition */
            if (p->ttl == 80u && p->is_fresh_crimson != 0u) {
                p->spr_id = CROM_ID_GORE_POOL_2;
            }
            if (p->ttl == 0u) p->active = 0u;
        } else {
            p->active = 0u;
        }
    }

    for (i = 0u; i < GORE_MAX_BURSTS; i++) {
        blood_burst_t *b = &blood_bursts[i];
        if (b->active == 0u) continue;
        if (b->delay > 0u) {
            b->delay--;
            continue;
        }
        b->tick++;
        if ((u8)(b->tick >> 1) >= b->n_frames) {
            b->active = 0u;
        }
    }
}

void gore_fx_render_puddles(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < GORE_MAX_PUDDLES; i++) {
        const blood_puddle_t *p = &blood_puddles[i];
        if (p->active == 0u) continue;
        if (p->ttl < 20u && ((p->ttl & 2u) != 0u)) continue;
        (void)video_draw_asset(p->spr_id,
                               (s16)(p->wx - cam_x + (s16)p->ox),
                               (s16)(p->wy - cam_y + (s16)p->oy), 0u);
    }
}

void gore_fx_render_bursts(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < GORE_MAX_BURSTS; i++) {
        const blood_burst_t *b = &blood_bursts[i];
        u8 frame;
        if (b->active == 0u || b->delay > 0u) continue;
        frame = (u8)(b->tick >> 1);
        if (frame < b->n_frames) {
            (void)video_draw_asset_ex((u16)(b->base_spr + frame),
                                      (s16)(b->wx - cam_x + (s16)b->ox),
                                      (s16)(b->wy - cam_y + (s16)b->oy),
                                      0u, b->hflip);
        }
    }
}
