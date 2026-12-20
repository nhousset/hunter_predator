/*
 * tate_video.c — 21-Sprite Sticky Circular BG Engine, Entity Staging & VBlank Flush
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 *
 * LSPC2 TATE Ring-Buffer: HX spans ly (21 strips x 16 = 336 px), HY spans lx (15 tiles = 240 px).
 * Sprites 1..21 form a 2-segment sticky ring via 65-byte ROM LUT (zero 68000 division).
 * Guard sprites 22..23 stay cleared; entities occupy sprites 24..380.
 */

#include "tate_video.h"
#include "fix_hud.h"
#include "map_poi.h"
#include "crom_assets.h"

#define STAGED_MAX_TILES_TALL 4u

typedef struct {
    u16 scb1_tiles[STAGED_MAX_TILES_TALL];
    u16 scb1_attrs[STAGED_MAX_TILES_TALL];
    u16 scb3, scb4;
    u8  tiles_tall;
} staged_strip_t;

/* ROM LUT for mr = 0..64: slot(mr) = (83 - mr) % 21 so mr-- (HX + 16) => (slot + 1) % 21 */
static const u8 g_row_to_ring_slot[WORLD_MAP_ROWS + 1u] = {
    20u, 19u, 18u, 17u, 16u, 15u, 14u, 13u, 12u, 11u, 10u, 9u,  8u,  7u,  6u,  5u,
    4u,  3u,  2u,  1u,  0u,  20u, 19u, 18u, 17u, 16u, 15u, 14u, 13u, 12u, 11u, 10u,
    9u,  8u,  7u,  6u,  5u,  4u,  3u,  2u,  1u,  0u,  20u, 19u, 18u, 17u, 16u, 15u,
    14u, 13u, 12u, 11u, 10u, 9u,  8u,  7u,  6u,  5u,  4u,  3u,  2u,  1u,  0u,  20u, 19u
};

static u16 g_bg_scb1[NEO_BG_STRIP_COUNT][NEO_BG_TILES_PER_STRIP * 2u];
static u16 g_bg_scb3[NEO_BG_STRIP_COUNT];
static u16 g_bg_scb4[NEO_BG_STRIP_COUNT];
static s8  g_bg_cached_row[NEO_BG_STRIP_COUNT];
static s8  g_bg_cached_col[NEO_BG_STRIP_COUNT];
static u8  g_bg_strip_dirty[NEO_BG_STRIP_COUNT];
static u8  g_bg_pos_dirty, g_bg_enabled;

static staged_strip_t     g_staged_strips[NEO_MAX_ENTITY_STRIPS];
static u8                 g_scanline_counts[HW_HEIGHT];
static u16                g_staged_count, g_prev_flushed_count;
static u8                 g_thermal_flash, g_prev_thermal_flash;
static tate_video_stats_t g_stats;

static volatile u8  g_vblank_flag = 0u;
static volatile u32 g_vblank_counter = 0u;

/* Palette bank 0..15 reserved for FIX HUD (.antigravityrules section 1) */
static const u16 g_fix_palettes[5][16] = {
    { 0x8000u, 0x0FFFu, 0x8121u, 0x0FD6u, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x8000u, 0x07F8u, 0x8131u, 0x0DFCu, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x8000u, 0x0F43u, 0x8311u, 0x0FA6u, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x8000u, 0x0FC3u, 0x8320u, 0x0FFAu, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x8000u, 0x09CDu, 0x8123u, 0x0CFEu, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

void rom_callback_VBlank(void) { g_vblank_flag = 1u; g_vblank_counter++; }

static void wait_vblank_irq(void) {
    while (g_vblank_flag == 0u) {}
    g_vblank_flag = 0u;
    *REG_WATCHDOGW = 0u;
}

static void load_all_palettes_vblank(void) {
    u16 p, c;
    *(volatile u8 *)0x3A0001u = 0u;    /* REG_NOSHADOW = normal brightness  */
    *(volatile u8 *)0x3A000Fu = 0u;    /* Palette Bank 0 active at 0x400000 */
    *(volatile u8 *)0xFF0111u = 0u;    /* REG_DISBLSPR = 0 (enable sprites) */
    *(volatile u8 *)0xFF0115u = 0u;    /* REG_DISBLFIX = 0 (enable FIX)     */
    *(volatile u8 *)0xFF0119u = 1u;    /* REG_ENVIDEO  = 1 (enable video)   */
    *(volatile u8 *)0xFF000Fu = 0x38u; /* Acknowledge pending CD interrupts */
    for (p = 0u; p < 5u; p++) {
        u16 base = (u16)(p << 4);
        for (c = 0u; c < 16u; c++) MMAP_PALBANK1[base + c] = g_fix_palettes[p][c];
    }
    for (p = 0u; p < CROM_PALETTE_COUNT; p++) {
        u16 base = (u16)(g_crom_palettes[p].slot << 4);
        for (c = 0u; c < 16u; c++) MMAP_PALBANK1[base + c] = g_crom_palettes[p].colors[c];
    }
    MMAP_PALBANK1[(34u << 4) + 0u] = 0x8000u;
    for (c = 1u; c < 16u; c++) MMAP_PALBANK1[(34u << 4) + c] = (c < 5u) ? 0x0F53u : 0x0FFFu;
    MMAP_PALBANK1[0x0FFFu] = 0x8121u;
}

static void reset_bg_ring_cache(void) {
    u8 s;
    for (s = 0u; s < NEO_BG_STRIP_COUNT; s++) {
        g_bg_cached_row[s] = -1; g_bg_cached_col[s] = -1;
        g_bg_strip_dirty[s] = 0u; g_bg_scb3[s] = 0u; g_bg_scb4[s] = 0u;
    }
    g_bg_pos_dirty = 0u; g_bg_enabled = 0u;
}

void tate_video_init(void) {
    u16 s;
    g_staged_count = 0u; g_prev_flushed_count = 0u;
    g_thermal_flash = 0u; g_prev_thermal_flash = 0u;
    g_stats.vblank_frames = 0u; g_stats.active_sprites = 0u;
    g_stats.entity_sprites = 0u; g_stats.bg_sprites = 0u;
    g_stats.bg_dirty_strips = 0u; g_stats.peak_scanline_sprites = 0u;
    g_stats.budget_clamped = 0u;
    reset_bg_ring_cache();

    wait_vblank_irq();
    *REG_VRAMMOD = 0x200u;
    for (s = 0u; s <= NEO_MAX_SPRITES; s++) {
        *REG_VRAMADDR = (u16)(ADDR_SCB2 + s);
        *REG_VRAMRW = 0x0FFFu; *REG_VRAMRW = 0x0000u; *REG_VRAMRW = 0x0000u;
    }
    load_all_palettes_vblank();
}

void tate_video_begin_frame(void) {
    u16 y;
    u8 base_load = (g_bg_enabled != 0u) ? NEO_BG_STRIP_COUNT : 0u;
    g_staged_count = 0u;
    g_stats.budget_clamped = 0u;
    g_stats.bg_dirty_strips = 0u;
    for (y = 0u; y < (u16)HW_HEIGHT; y++) {
        g_scanline_counts[y] = base_load;
    }
}

void tate_video_scroll_bg(s16 cam_x, s16 cam_y) {
    u8 col_left, row_top, sub_x, sub_y, k, s, head_slot;
    s16 hx_left, hy_top;

    if (cam_x < 0) cam_x = 0;
    else if (cam_x > CAM_MAX_X) cam_x = CAM_MAX_X;
    if (cam_y < 0) cam_y = 0;
    else if (cam_y > CAM_MAX_Y) cam_y = CAM_MAX_Y;

    if (g_bg_enabled == 0u) {
        u16 y;
        g_bg_enabled = 1u;
        for (y = 0u; y < (u16)HW_HEIGHT; y++) {
            g_scanline_counts[y] = (u8)(g_scanline_counts[y] + NEO_BG_STRIP_COUNT);
        }
    }

    col_left = (u8)((u16)cam_x >> METATILE_SHIFT);
    row_top  = (u8)((u16)cam_y >> METATILE_SHIFT);
    sub_x    = (u8)((u16)cam_x & 15u);
    sub_y    = (u8)((u16)cam_y & 15u);

    /* Stream only dirty strips into RAM staging buffer */
    for (k = 0u; k < NEO_BG_STRIP_COUNT; k++) {
        u8 mr = (u8)(row_top + k);
        u8 map_r = (mr < WORLD_MAP_ROWS) ? mr : (u8)(WORLD_MAP_ROWS - 1u);
        s = g_row_to_ring_slot[mr];
        if (g_bg_cached_row[s] != (s8)mr || g_bg_cached_col[s] != (s8)col_left) {
            u16 *dst = g_bg_scb1[s];
            const u16 *map_row = world_map[map_r];
            u8 t;
            for (t = 0u; t < NEO_BG_TILES_PER_STRIP; t++) {
                u8 mc = (u8)(col_left + t);
                u16 mt = (mc < WORLD_MAP_COLS) ? map_row[mc] : MT_TREE;
                *dst++ = g_metatile_crom_tile[mt];
                *dst++ = g_metatile_scb1_pal[mt];
            }
            g_bg_cached_row[s] = (s8)mr;
            g_bg_cached_col[s] = (s8)col_left;
            g_bg_strip_dirty[s] = 1u;
            g_stats.bg_dirty_strips++;
        }
    }

    /*
     * Configure 2-segment sticky chain across sprites 1..21:
     *   Bottommost visible row `row_top + 20` sits at leftmost HX = sub_y - 16.
     *   Each row above adds +16 to HX and advances ring slot +1 (wrapping 20 -> 0).
     */
    head_slot = g_row_to_ring_slot[(u8)(row_top + (NEO_BG_STRIP_COUNT - 1u))];
    hx_left = (s16)((s16)sub_y - METATILE_PX);
    hy_top  = (s16)(-(s16)sub_x);

    /* Anchor A at head_slot, sticky-chained through slot 20 */
    g_bg_scb3[head_slot] = LSPC_SCB3_VAL(hy_top, 0u, NEO_BG_TILES_PER_STRIP);
    g_bg_scb4[head_slot] = LSPC_SCB4_VAL(hx_left);
    for (s = (u8)(head_slot + 1u); s < NEO_BG_STRIP_COUNT; s++) {
        g_bg_scb3[s] = (u16)(1u << 6);
        g_bg_scb4[s] = 0u;
    }

    /* If ring wraps around slot 20 -> slot 0, Anchor B starts at slot 0 */
    if (head_slot > 0u) {
        s16 hx_wrap = (s16)(hx_left + (s16)((u16)(NEO_BG_STRIP_COUNT - head_slot) << METATILE_SHIFT));
        g_bg_scb3[0] = LSPC_SCB3_VAL(hy_top, 0u, NEO_BG_TILES_PER_STRIP);
        g_bg_scb4[0] = LSPC_SCB4_VAL(hx_wrap);
        for (s = 1u; s < head_slot; s++) {
            g_bg_scb3[s] = (u16)(1u << 6);
            g_bg_scb4[s] = 0u;
        }
    }
    g_bg_pos_dirty = 1u;
}

u8 tate_video_draw_asset(u8 asset_id, s16 lx, s16 ly, u8 pal_override) {
    const crom_asset_t *asset;
    s16 hx, hy, hy_start, hy_end, y;
    u8 strips, tall, pal, s, t;
    u16 tile;

    if (asset_id >= CROM_ASSET_COUNT) return 0u;
    asset = &g_crom_assets[asset_id];
    strips = asset->hw_strips;
    tall = asset->hw_tiles_tall;
    if (strips == 0u || tall == 0u || tall > STAGED_MAX_TILES_TALL) return 0u;
    if (lx + (s16)asset->logical_w <= 0 || lx >= TATE_WIDTH ||
        ly + (s16)asset->logical_h <= 0 || ly >= TATE_HEIGHT) {
        return 0u;
    }
    if ((u16)(g_staged_count + strips) > NEO_MAX_ENTITY_STRIPS) {
        g_stats.budget_clamped = 1u;
        return 0u;
    }

    hx = TATE_TO_HW_X(ly, asset->logical_h);
    hy = TATE_TO_HW_Y(lx);

    hy_start = (hy < 0) ? 0 : hy;
    hy_end = hy + (s16)asset->logical_w;
    if (hy_end > HW_HEIGHT) {
        hy_end = HW_HEIGHT;
    }
    for (y = hy_start; y < hy_end; y++) {
        if ((u16)(g_scanline_counts[y] + strips) > NEO_MAX_SCANLINE_SPRITES) {
            g_stats.budget_clamped = 1u;
            return 0u;
        }
    }
    for (y = hy_start; y < hy_end; y++) {
        g_scanline_counts[y] = (u8)(g_scanline_counts[y] + strips);
    }

    pal = (pal_override != 0u) ? pal_override : asset->palette_slot;
    tile = asset->base_tile;

    for (s = 0u; s < strips; s++) {
        staged_strip_t *dst = &g_staged_strips[g_staged_count++];
        u16 attr = (u16)((u16)pal << 8);
        dst->tiles_tall = tall;
        for (t = 0u; t < tall; t++) {
            dst->scb1_tiles[t] = tile++;
            dst->scb1_attrs[t] = attr;
        }
        if (s == 0u) {
            dst->scb3 = LSPC_SCB3_VAL(hy, 0u, tall);
            dst->scb4 = LSPC_SCB4_VAL(hx);
        } else {
            dst->scb3 = (u16)(1u << 6);
            dst->scb4 = 0u;
        }
    }
    return strips;
}

static u8 g_bg_hide_pending;

void tate_video_set_bg_enabled(u8 enabled) {
    if (enabled == 0u && g_bg_enabled != 0u) {
        reset_bg_ring_cache();
        g_bg_hide_pending = 1u;
    }
}

void tate_video_set_thermal_flash(u8 active) {
    g_thermal_flash = active;
}

static void flush_bg_vblank(void) {
    u8 s, w;
    if (g_bg_hide_pending != 0u) {
        *REG_VRAMMOD = 0x200u;
        for (s = 0u; s < NEO_BG_STRIP_COUNT; s++) {
            *REG_VRAMADDR = (u16)(ADDR_SCB3 + NEO_BG_FIRST_SPRITE + s);
            *REG_VRAMRW = 0x0000u;
        }
        g_bg_hide_pending = 0u;
    }
    if (g_bg_enabled == 0u) return;

    /* 1. Stream ONLY newly uncovered ring-buffer strips into SCB1 */
    *REG_VRAMMOD = 1u;
    for (s = 0u; s < NEO_BG_STRIP_COUNT; s++) {
        if (g_bg_strip_dirty[s] != 0u) {
            const u16 *src = g_bg_scb1[s];
            u16 hw_spr = (u16)(NEO_BG_FIRST_SPRITE + s);
            *REG_VRAMADDR = (u16)(ADDR_SCB1 + (hw_spr << 6));
            for (w = 0u; w < (u8)(NEO_BG_TILES_PER_STRIP * 2u); w++) {
                *REG_VRAMRW = *src++;
            }
            g_bg_strip_dirty[s] = 0u;
        }
    }

    /* 2. Update SCB3/SCB4 anchor & sticky chain positions for sprites 1..21 */
    if (g_bg_pos_dirty != 0u) {
        *REG_VRAMMOD = 0x200u;
        for (s = 0u; s < NEO_BG_STRIP_COUNT; s++) {
            u16 hw_spr = (u16)(NEO_BG_FIRST_SPRITE + s);
            *REG_VRAMADDR = (u16)(ADDR_SCB3 + hw_spr);
            *REG_VRAMRW = g_bg_scb3[s];
            *REG_VRAMRW = g_bg_scb4[s];
        }
        g_bg_pos_dirty = 0u;
    }
}

static void flush_entities_vblank(void) {
    u16 i;
    u8 t;

    *REG_VRAMMOD = 1u;
    for (i = 0u; i < g_staged_count; i++) {
        const staged_strip_t *st = &g_staged_strips[i];
        u16 hw_spr = (u16)(NEO_FIRST_ENTITY_SPRITE + i);
        *REG_VRAMADDR = (u16)(ADDR_SCB1 + (hw_spr << 6));
        for (t = 0u; t < st->tiles_tall; t++) {
            *REG_VRAMRW = st->scb1_tiles[t];
            *REG_VRAMRW = st->scb1_attrs[t];
        }
    }

    *REG_VRAMMOD = 0x200u;
    for (i = 0u; i < g_staged_count; i++) {
        const staged_strip_t *st = &g_staged_strips[i];
        u16 hw_spr = (u16)(NEO_FIRST_ENTITY_SPRITE + i);
        *REG_VRAMADDR = (u16)(ADDR_SCB2 + hw_spr);
        *REG_VRAMRW = 0x0FFFu;
        *REG_VRAMRW = st->scb3;
        *REG_VRAMRW = st->scb4;
    }

    for (i = g_staged_count; i < g_prev_flushed_count; i++) {
        u16 hw_spr = (u16)(NEO_FIRST_ENTITY_SPRITE + i);
        *REG_VRAMADDR = (u16)(ADDR_SCB3 + hw_spr);
        *REG_VRAMRW = 0x0000u;
    }
    g_prev_flushed_count = g_staged_count;
}

void tate_video_present(void) {
    u16 y;
    u8 peak = 0u;

    for (y = 0u; y < (u16)HW_HEIGHT; y++) {
        if (g_scanline_counts[y] > peak) {
            peak = g_scanline_counts[y];
        }
    }
    g_stats.bg_sprites = (g_bg_enabled != 0u) ? NEO_BG_STRIP_COUNT : 0u;
    g_stats.entity_sprites = g_staged_count;
    g_stats.active_sprites = (u16)(g_stats.bg_sprites + g_staged_count);
    g_stats.peak_scanline_sprites = peak;

    wait_vblank_irq();
    g_stats.vblank_frames = g_vblank_counter;

    if (g_thermal_flash != g_prev_thermal_flash) {
        u16 p, c;
        for (p = 0u; p < CROM_PALETTE_COUNT; p++) {
            u16 slot = g_crom_palettes[p].slot;
            if (slot >= 64u && slot <= 68u) {
                u16 base = (u16)(slot << 4);
                for (c = 1u; c < 16u; c++) {
                    u16 w = g_crom_palettes[p].colors[c];
                    if (g_thermal_flash == PAL_MODE_NIGHTFALL) {
                        w = (u16)(0x8000u | (((w & 0x0E00u) >> 1) & 0x0F00u) | (((w & 0x00E0u) >> 1) & 0x00F0u) | (w & 0x000Fu));
                    } else if (g_thermal_flash == PAL_MODE_WHITEOUT) {
                        w = 0x0FFFu;
                    }
                    MMAP_PALBANK1[base + c] = w;
                }
            }
        }
        MMAP_PALBANK1[0x0FFFu] = (g_thermal_flash == PAL_MODE_THERMAL) ? 0x0315u :
                                 ((g_thermal_flash == PAL_MODE_WHITEOUT) ? 0x0FFFu :
                                  ((g_thermal_flash == PAL_MODE_NIGHTFALL) ? 0x8012u : 0x8121u));
        g_prev_thermal_flash = g_thermal_flash;
    }

    flush_bg_vblank();
    flush_entities_vblank();
    fix_hud_flush_vblank();
}

const tate_video_stats_t *tate_video_get_stats(void) {
    return &g_stats;
}
