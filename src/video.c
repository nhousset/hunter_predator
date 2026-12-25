/*
 * video.c — Native 4:3 (320x224) Per-Tile Multi-Palette LSPC2 Engine & 256x128 Sticky BG
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "video.h"
#include "fix_hud.h"
#include "proc_map.h"
#include "crom_assets.h"

#define STAGED_MAX_TILES_TALL 14u

/* Compact 10-byte strip descriptor: streams per-tile multi-palette attributes directly in VBlank */
typedef struct {
    u16 asset_id;
    u16 scb3;
    u16 scb4;
    u8  src_col;
    u8  pal_override;
    u8  hflip;
    u8  tiles_tall;
} staged_strip_t;

static u16 g_bg_scb1[NEO_BG_STRIP_COUNT][NEO_BG_TILES_PER_STRIP * 2u];
static u16 g_bg_scb3[NEO_BG_STRIP_COUNT], g_bg_scb4[NEO_BG_STRIP_COUNT];
static s16 g_bg_cached_col[NEO_BG_STRIP_COUNT], g_bg_cached_row[NEO_BG_STRIP_COUNT];
static u8  g_bg_strip_dirty[NEO_BG_STRIP_COUNT];
static u8  g_bg_pos_dirty, g_bg_enabled, g_bg_hide_pending;

#define HUD_MAX_STRIPS        44u

static staged_strip_t g_staged_strips[NEO_MAX_ENTITY_STRIPS];
static staged_strip_t g_hud_strips[HUD_MAX_STRIPS];
static u8             g_hud_count;
static u8             g_scanline_counts[SCREEN_H];
static u16            g_staged_count, g_prev_flushed_count;
static u8             g_thermal_flash, g_prev_thermal_flash;
static u8             g_hi_slot, g_hi_active, g_prev_hi_slot, g_prev_hi_active;
static video_stats_t  g_stats;

static volatile u8  g_vblank_flag = 0u;
static volatile u32 g_vblank_counter = 0u;

/* 15 SNK Shaded Metallic FIX Palettes (0..14) + Palette 15 = Tactical Dungeon Map (HUD_PAL_MAP) */
static const u16 g_fix_palettes[16][16] = {
    { 0x8000u, 0x8000u, 0x8223u, 0x0FFFu, 0x0EEFu, 0x0CCDu, 0x09ABu, 0x0678u, 0x0FFFu,0x0CCDu,0x09ABu,0x0678u,0x0456u,0x0234u,0x0EEFu,0x0FFFu },
    { 0x8000u, 0x8000u, 0x8131u, 0x0DFFu, 0x08FAu, 0x04E6u, 0x02B4u, 0x0172u, 0x08FAu,0x04E6u,0x02B4u,0x0172u,0x0051u,0x0DFFu,0x08FAu,0x04E6u },
    { 0x8000u, 0x8000u, 0x8311u, 0x0FFDu, 0x0FA8u, 0x0F53u, 0x0C22u, 0x0811u, 0x0FA8u,0x0F53u,0x0C22u,0x0811u,0x0500u,0x0FFDu,0x0FA8u,0x0F53u },
    { 0x8000u, 0x8000u, 0x8320u, 0x0FFEu, 0x0FE9u, 0x0FC4u, 0x0D92u, 0x0951u, 0x0FE9u,0x0FC4u,0x0D92u,0x0951u,0x0630u,0x0FFEu,0x0FE9u,0x0FC4u },
    { 0x8000u, 0x8000u, 0x8123u, 0x0EFFu, 0x0BFDu, 0x07CDu, 0x049Bu, 0x0268u, 0x0BFDu,0x07CDu,0x049Bu,0x0268u,0x0146u,0x0EFFu,0x0BFDu,0x07CDu },
    { 0x8000u, 0x8000u, 0x8111u, 0x0BBBu, 0x0999u, 0x0777u, 0x0555u, 0x0333u, 0x0999u,0x0777u,0x0555u,0x0333u,0x0222u,0x0BBBu,0x0999u,0x0777u },
    { 0x8000u, 0x8000u, 0x8023u, 0x0EFFu, 0x06FFu, 0x02DFu, 0x01AEu, 0x007Au, 0x06FFu,0x02DFu,0x01AEu,0x007Au,0x0046u,0x0EFFu,0x06FFu,0x02DFu },
    { 0x8000u, 0x8000u, 0x8310u, 0x0FFEu, 0x0FB6u, 0x0F82u, 0x0C51u, 0x0830u, 0x0FB6u,0x0F82u,0x0C51u,0x0830u,0x0520u,0x0FFEu,0x0FB6u,0x0F82u },
    { 0x8000u, 0x8000u, 0x8213u, 0x0FEFu, 0x0E9Fu, 0x0B5Eu, 0x082Bu, 0x0518u, 0x0E9Fu,0x0B5Eu,0x082Bu,0x0518u,0x0305u,0x0FEFu,0x0E9Fu,0x0B5Eu },
    { 0x8000u, 0x8000u, 0x8121u, 0x0DFDu, 0x09FAu, 0x05E6u, 0x03B4u, 0x0172u, 0x09FAu,0x05E6u,0x03B4u,0x0172u,0x0041u,0x0DFDu,0x09FAu,0x05E6u },
    { 0x8000u, 0x8000u, 0x8222u, 0x0FFFu, 0x0DDDu, 0x0BBBu, 0x0888u, 0x0555u, 0x0DDDu,0x0BBBu,0x0888u,0x0555u,0x0333u,0x0FFFu,0x0DDDu,0x0BBBu },
    { 0x8000u, 0x8000u, 0x8311u, 0x0FFEu, 0x0FA8u, 0x0F64u, 0x0D32u, 0x0911u, 0x0FA8u,0x0F64u,0x0D32u,0x0911u,0x0600u,0x0FFEu,0x0FA8u,0x0F64u },
    { 0x8000u, 0x8000u, 0x8113u, 0x0EFFu, 0x09BFu, 0x058Fu, 0x035Cu, 0x0138u, 0x09BFu,0x058Fu,0x035Cu,0x0138u,0x0025u,0x0EFFu,0x09BFu,0x058Fu },
    { 0x8000u, 0x8000u, 0x8221u, 0x0FFEu, 0x0DF9u, 0x0AD5u, 0x07A2u, 0x0471u, 0x0DF9u,0x0AD5u,0x07A2u,0x0471u,0x0240u,0x0FFEu,0x0DF9u,0x0AD5u },
    { 0x8000u, 0x8000u, 0x8122u, 0x0FFFu, 0x0FFFu, 0x0FFFu, 0x0FFFu, 0x0FFFu, 0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu },
    { 0x8000u, 0x8000u, 0x8010u, 0xC131u, 0x0252u, 0x8332u, 0x0554u, 0x0776u, 0x0F22u,0x0911u,0x04F5u,0x0FE3u,0x8321u,0x0279u,0x05FFu,0x0FFFu },
};

void rom_callback_VBlank(void) { g_vblank_flag = 1u; g_vblank_counter++; }

static void wait_vblank_irq(void) {
    while (g_vblank_flag == 0u) {}
    g_vblank_flag = 0u;
    *REG_WATCHDOGW = 0u;
}

static u16 brighten_ng_color(u16 w) {
    u16 r = (u16)(((w >> 8) & 0x0Fu) + 4u);
    u16 g = (u16)(((w >> 4) & 0x0Fu) + 4u);
    u16 b = (u16)((w & 0x0Fu) + 2u);
    if (r > 15u) r = 15u;
    if (g > 15u) g = 15u;
    if (b > 15u) b = 15u;
    return (u16)(0x7000u | (r << 8) | (g << 4) | b);
}

static void restore_crom_slot_vblank(u8 slot, u8 highlight) {
    u16 p, c;
    if (slot == 0u) return;
    for (p = 0u; p < CROM_PALETTE_COUNT; p++) {
        if (g_crom_palettes[p].slot == (u16)slot) {
            u16 base = (u16)((u16)slot << 4);
            MMAP_PALBANK1[base] = 0x8000u;
            for (c = 1u; c < 16u; c++) {
                u16 w = g_crom_palettes[p].colors[c];
                MMAP_PALBANK1[base + c] = (highlight != 0u) ? brighten_ng_color(w) : w;
            }
            return;
        }
    }
}

static void load_all_palettes_vblank(void) {
    u16 p, c;
    *(vu8 *)0x3A001Bu = 0u; /* Force REG_BRDFIX = HUNTER.FIX */
    *(vu8 *)0x3A0001u = 0u; *(vu8 *)0x3A000Fu = 0u;
    *(vu8 *)0xFF0111u = 0u; *(vu8 *)0xFF0115u = 0u; *(vu8 *)0xFF0119u = 1u;
    for (p = 0u; p < 16u; p++) {
        u16 base = (u16)(p << 4);
        for (c = 0u; c < 16u; c++) MMAP_PALBANK1[base + c] = g_fix_palettes[p][c];
    }
    for (p = 0u; p < CROM_PALETTE_COUNT; p++) {
        u16 base = (u16)(g_crom_palettes[p].slot << 4);
        MMAP_PALBANK1[base] = 0x8000u;
        for (c = 1u; c < 16u; c++) MMAP_PALBANK1[base + c] = g_crom_palettes[p].colors[c];
    }
    /* Slot 14 = Silhouette-clean Hit-Flash (index 0 strictly transparent 0x8000, index 1 dark outline!) */
    MMAP_PALBANK1[(14u << 4)] = 0x8000u;
    MMAP_PALBANK1[(14u << 4) + 1u] = 0x8111u;
    MMAP_PALBANK1[(34u << 4)] = 0x8000u;
    for (c = 2u; c < 16u; c++) MMAP_PALBANK1[(14u << 4) + c] = 0x7FFFu;
    for (c = 1u; c < 16u; c++) MMAP_PALBANK1[(34u << 4) + c] = (c < 4u) ? 0x0FA5u : 0x7FFFu;
    MMAP_PALBANK1[0x0FFFu] = 0xE121u; /* Solid #1A2615 deep jungle underbrush backdrop */
}

void video_invalidate_bg_cache(void) {
    u8 s;
    for (s = 0u; s < NEO_BG_STRIP_COUNT; s++) {
        g_bg_cached_col[s] = -1; g_bg_cached_row[s] = -1; g_bg_strip_dirty[s] = 0u;
    }
}

static void reset_bg_ring_cache(void) {
    u8 s;
    video_invalidate_bg_cache();
    for (s = 0u; s < NEO_BG_STRIP_COUNT; s++) { g_bg_scb3[s] = 0u; g_bg_scb4[s] = 0u; }
    g_bg_pos_dirty = 0u;
    g_bg_enabled = 0u;
}

void video_init(void) {
    u16 s;
    g_staged_count = 0u; g_hud_count = 0u; g_prev_flushed_count = 0u;
    g_thermal_flash = 0u; g_prev_thermal_flash = 0u;
    g_hi_slot = 0u; g_hi_active = 0u; g_prev_hi_slot = 0u; g_prev_hi_active = 0u;
    g_bg_hide_pending = 0u;
    g_stats.vblank_frames = 0u; g_stats.active_sprites = 0u;
    g_stats.entity_sprites = 0u; g_stats.bg_sprites = 0u;
    g_stats.bg_dirty_strips = 0u; g_stats.peak_scanline_sprites = 0u; g_stats.budget_clamped = 0u;
    reset_bg_ring_cache();
    wait_vblank_irq();
    *REG_VRAMMOD = 0x200u;
    for (s = 0u; s <= 380u; s++) {
        *REG_VRAMADDR = (u16)(ADDR_SCB2 + s);
        *REG_VRAMRW = 0x0FFFu; *REG_VRAMRW = 0x0000u; *REG_VRAMRW = 0x0000u;
    }
    load_all_palettes_vblank();
}

void video_begin_frame(void) {
    u16 y;
    g_staged_count = 0u; g_hud_count = 0u; g_hi_active = 0u;
    g_stats.budget_clamped = 0u; g_stats.bg_dirty_strips = 0u;
    for (y = 0u; y < (u16)SCREEN_H; y++) g_scanline_counts[y] = 0u;
}

void video_scroll_bg(s16 cam_x, s16 cam_y) {
    (void)cam_x; (void)cam_y;
    if (g_bg_enabled != 0u) {
        reset_bg_ring_cache();
        g_bg_hide_pending = 1u;
    }
}

u8 video_draw_asset_ex(u16 asset_id, s16 sx, s16 sy, u8 pal_override, u8 hflip) {
    const crom_asset_t *asset;
    s16 hy_start, hy_end, y;
    u8 strips, tall, s;

    if (asset_id >= CROM_ASSET_COUNT) return 0u;
    asset = &g_crom_assets[asset_id];
    strips = asset->hw_strips;
    tall = asset->hw_tiles_tall;
    if (strips == 0u || tall == 0u || tall > STAGED_MAX_TILES_TALL) return 0u;
    if (sx + (s16)asset->logical_w <= 0 || sx >= SCREEN_W ||
        sy + (s16)asset->logical_h <= 0 || sy >= SCREEN_H) {
        return 0u;
    }
    if ((u16)(g_staged_count + strips) > (NEO_MAX_ENTITY_STRIPS - HUD_MAX_STRIPS)) {
        g_stats.budget_clamped = 1u;
        return 0u;
    }

    hy_start = (sy < 0) ? 0 : sy;
    hy_end = (s16)(sy + (s16)asset->logical_h);
    if (hy_end > SCREEN_H) hy_end = SCREEN_H;

    for (y = hy_start; y < hy_end; y++) {
        if ((u16)(g_scanline_counts[y] + strips) > NEO_MAX_SCANLINE_SPRITES) {
            g_stats.budget_clamped = 1u;
            return 0u;
        }
    }
    for (y = hy_start; y < hy_end; y++) g_scanline_counts[y] = (u8)(g_scanline_counts[y] + strips);

    for (s = 0u; s < strips; s++) {
        staged_strip_t *dst = &g_staged_strips[g_staged_count++];
        dst->asset_id = asset_id;
        dst->src_col = (hflip != 0u) ? (u8)(strips - 1u - s) : s;
        dst->pal_override = pal_override;
        dst->hflip = (u8)((hflip != 0u) ? 1u : 0u);
        dst->tiles_tall = tall;
        if (s == 0u) { dst->scb3 = LSPC_SCB3_VAL(sy, 0u, tall); dst->scb4 = LSPC_SCB4_VAL(sx); }
        else         { dst->scb3 = (u16)(1u << 6); dst->scb4 = 0u; }
    }
    return strips;
}

u8 video_draw_asset(u16 asset_id, s16 sx, s16 sy, u8 pal_override) {
    return video_draw_asset_ex(asset_id, sx, sy, pal_override, 0u);
}

u8 video_draw_hud_asset(u16 asset_id, s16 sx, s16 sy, u8 pal_override, u8 hflip) {
    const crom_asset_t *asset;
    u8 strips, tall, s;
    if (asset_id >= CROM_ASSET_COUNT) return 0u;
    asset = &g_crom_assets[asset_id];
    strips = asset->hw_strips;
    tall = asset->hw_tiles_tall;
    if (strips == 0u || tall == 0u || (u8)(g_hud_count + strips) > HUD_MAX_STRIPS) return 0u;
    for (s = 0u; s < strips; s++) {
        staged_strip_t *dst = &g_hud_strips[g_hud_count++];
        dst->asset_id = asset_id;
        dst->src_col = (hflip != 0u) ? (u8)(strips - 1u - s) : s;
        dst->pal_override = pal_override;
        dst->hflip = (u8)((hflip != 0u) ? 1u : 0u);
        dst->tiles_tall = tall;
        if (s == 0u) { dst->scb3 = LSPC_SCB3_VAL(sy, 0u, tall); dst->scb4 = LSPC_SCB4_VAL(sx); }
        else         { dst->scb3 = (u16)(1u << 6); dst->scb4 = 0u; }
    }
    return strips;
}

void video_set_bg_enabled(u8 enabled) {
    if (enabled == 0u && g_bg_enabled != 0u) { reset_bg_ring_cache(); g_bg_hide_pending = 1u; }
}

void video_set_pal_highlight(u8 slot, u8 active) { g_hi_slot = slot; g_hi_active = active; }
void video_set_thermal_flash(u8 mode) { g_thermal_flash = mode; }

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

    *REG_VRAMMOD = 1u;
    for (s = 0u; s < NEO_BG_STRIP_COUNT; s++) {
        if (g_bg_strip_dirty[s] != 0u) {
            const u16 *src = g_bg_scb1[s];
            u16 hw_spr = (u16)(NEO_BG_FIRST_SPRITE + s);
            *REG_VRAMADDR = (u16)(ADDR_SCB1 + (hw_spr << 6));
            for (w = 0u; w < (u8)(NEO_BG_TILES_PER_STRIP * 2u); w++) *REG_VRAMRW = *src++;
            g_bg_strip_dirty[s] = 0u;
        }
    }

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
    u8 t, h;
    for (h = 0u; h < g_hud_count && g_staged_count < NEO_MAX_ENTITY_STRIPS; h++) {
        g_staged_strips[g_staged_count++] = g_hud_strips[h];
    }
    g_stats.entity_sprites = g_staged_count;
    g_stats.active_sprites = (u16)(g_stats.bg_sprites + g_staged_count);
    *REG_VRAMMOD = 1u;
    for (i = 0u; i < g_staged_count; i++) {
        const staged_strip_t *st = &g_staged_strips[i];
        const crom_asset_t *asset = &g_crom_assets[st->asset_id];
        u16 hw_spr = (u16)(NEO_FIRST_ENTITY_SPRITE + i);
        u16 col_off = (u16)st->src_col * (u16)st->tiles_tall;
        u16 tile = (u16)(asset->base_tile + col_off);
        u16 flip_bit = (u16)st->hflip;

        *REG_VRAMADDR = (u16)(ADDR_SCB1 + (hw_spr << 6));
        if (st->pal_override != 0u || asset->has_tile_pals == 0u) {
            u8 pal = (st->pal_override != 0u) ? st->pal_override : asset->palette_slot;
            u16 attr = (u16)(((u16)pal << 8) | flip_bit);
            for (t = 0u; t < st->tiles_tall; t++) {
                *REG_VRAMRW = tile++;
                *REG_VRAMRW = attr;
            }
        } else {
            const u8 *tp = &g_crom_tile_pals[asset->tile_pal_offset + col_off];
            for (t = 0u; t < st->tiles_tall; t++) {
                *REG_VRAMRW = tile++;
                *REG_VRAMRW = (u16)(((u16)(*tp++) << 8) | flip_bit);
            }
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

void video_present(void) {
    u16 y;
    u8 peak = 0u;
    for (y = 0u; y < (u16)SCREEN_H; y++) {
        if (g_scanline_counts[y] > peak) peak = g_scanline_counts[y];
    }
    g_stats.bg_sprites = (g_bg_enabled != 0u) ? NEO_BG_STRIP_COUNT : 0u;
    g_stats.entity_sprites = g_staged_count;
    g_stats.active_sprites = (u16)(g_stats.bg_sprites + g_staged_count);
    g_stats.peak_scanline_sprites = peak;

    wait_vblank_irq();
    g_stats.vblank_frames = g_vblank_counter;

    if (g_hi_slot != g_prev_hi_slot || g_hi_active != g_prev_hi_active) {
        if (g_prev_hi_slot != 0u) restore_crom_slot_vblank(g_prev_hi_slot, 0u);
        if (g_hi_active != 0u && g_hi_slot != 0u) restore_crom_slot_vblank(g_hi_slot, 1u);
        g_prev_hi_slot = g_hi_slot;
        g_prev_hi_active = g_hi_active;
    }

    if (g_thermal_flash != g_prev_thermal_flash) {
        u16 p, c;
        for (p = 0u; p < CROM_PALETTE_COUNT; p++) {
            u16 slot = g_crom_palettes[p].slot;
            if (slot >= 96u) {
                u16 base = (u16)(slot << 4);
                for (c = 1u; c < 16u; c++) {
                    u16 w = g_crom_palettes[p].colors[c];
                    if (g_thermal_flash == PAL_MODE_NIGHTFALL) {
                        w = (u16)(0x8000u | (((w & 0x0E00u) >> 1) & 0x0F00u) |
                                  (((w & 0x00E0u) >> 1) & 0x00F0u) | (w & 0x000Fu));
                    } else if (g_thermal_flash == PAL_MODE_WHITEOUT) {
                        w = 0x7FFFu;
                    } else if (g_thermal_flash == PAL_MODE_THERMAL) {
                        w = (u16)(0x0000u | ((w & 0x000Fu) << 8) | 0x002Au);
                    }
                    MMAP_PALBANK1[base + c] = w;
                }
            }
        }
        MMAP_PALBANK1[0x0FFFu] = (g_thermal_flash == PAL_MODE_WHITEOUT) ? 0x7FFFu :
                                 ((g_thermal_flash == PAL_MODE_THERMAL) ? 0x0316u :
                                  ((g_thermal_flash == PAL_MODE_NIGHTFALL) ? 0x8112u : 0xE121u));
        g_prev_thermal_flash = g_thermal_flash;
    }

    flush_bg_vblank();
    flush_entities_vblank();
    fix_hud_flush_vblank();
}

const video_stats_t *video_get_stats(void) { return &g_stats; }
