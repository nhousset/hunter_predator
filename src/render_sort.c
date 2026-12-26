/*
 * render_sort.c — Bucket-Sort O(N) sur y_feet pour Attribution LSPC2 Sans Clip de Superposition
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "render_sort.h"
#include "video.h"

#define YSORT_NIL   0xFFu

typedef struct {
    u16 asset_flip;
    s16 sx;
    s16 sy;
    u8  pal_override;
    u8  next;
} ysort_item_t;

static ysort_item_t g_items[YSORT_MAX_ITEMS];
static u32          g_bucket_head_u32[YSORT_BUCKET_COUNT >> 2];
static u8           g_bucket_tail[YSORT_BUCKET_COUNT];
static u16          g_min_b, g_max_b;
static u8           g_item_count;

void render_sort_begin(void) {
    u16 i;
    for (i = 0u; i < (u16)(YSORT_BUCKET_COUNT >> 2); i++) {
        g_bucket_head_u32[i] = 0xFFFFFFFFu;
    }
    g_item_count = 0u;
    g_min_b = YSORT_BUCKET_COUNT;
    g_max_b = 0u;
}

void render_sort_add(u16 asset_id, s16 sx, s16 sy, s16 y_feet_screen, u8 pal_override, u8 hflip) {
    u8 *heads = (u8 *)g_bucket_head_u32;
    ysort_item_t *it;
    s16 b;
    u8 idx;

    if (g_item_count >= YSORT_MAX_ITEMS) return;
    if (sx <= -96 || sx >= SCREEN_W || sy <= -96 || sy >= SCREEN_H) return;

    b = y_feet_screen;
    if (b < 0) b = 0;
    else if (b >= YSORT_BUCKET_COUNT) b = (s16)(YSORT_BUCKET_COUNT - 1);
    if ((u16)b < g_min_b) g_min_b = (u16)b;
    if ((u16)b > g_max_b) g_max_b = (u16)b;

    idx = g_item_count++;
    it = &g_items[idx];
    it->asset_flip = (u16)((asset_id & 0x7FFFu) | ((hflip != 0u) ? 0x8000u : 0u));
    it->sx = sx;
    it->sy = sy;
    it->pal_override = pal_override;
    it->next = YSORT_NIL;

    if (heads[b] == YSORT_NIL) {
        heads[b] = idx;
        g_bucket_tail[b] = idx;
    } else {
        g_items[g_bucket_tail[b]].next = idx;
        g_bucket_tail[b] = idx;
    }
}

void render_sort_flush(void) {
    const u8 *heads = (const u8 *)g_bucket_head_u32;
    u16 b;
    if (g_item_count == 0u) return;
    for (b = g_min_b; b <= g_max_b; b++) {
        u8 idx = heads[b];
        while (idx != YSORT_NIL) {
            const ysort_item_t *it = &g_items[idx];
            (void)video_draw_asset_ex((u16)(it->asset_flip & 0x7FFFu), it->sx, it->sy,
                                      it->pal_override, (u8)((it->asset_flip >> 15) & 1u));
            idx = it->next;
        }
    }
}
