/*
 * video.c — Shadow Sprite Buffer RAM 68000 -> Blit Atomique Ligne 0 du VBlank (Zéro Flicker)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 *
 * Règle matérielle absolue : ZÉRO accès $3C0000..$3C0004 / MMAP_PALBANK1 hors VBlank !
 * Slots 1..299   : Monde, décors, ombres, palmiers, personnages, ennemis et projectiles.
 * Slots 300..360 : Widgets sprites exclusifs du HUD (portrait, armes, radar, flèches).
 */

#include "video.h"
#include "fix_hud.h"
#include "crom_assets.h"

#define STAGED_MAX_TILES_TALL 14u
#define SHADOW_SLOT_ARRAY     364u
#define ATTR_MULTIPAL_BIT     0x8000u

/* Shadow Sprite Buffer compact en RAM 68000 + table SCB2 (0x0FFF) en ROM (indexé par slot 1..360) */
#define SCB2_16 0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu
#define SCB2_64 SCB2_16, SCB2_16, SCB2_16, SCB2_16
static const u16 g_shadow_scb2[384] = { SCB2_64, SCB2_64, SCB2_64, SCB2_64, SCB2_64, SCB2_64 };
static u16 g_shadow_scb3[SHADOW_SLOT_ARRAY];
static u16 g_shadow_scb4[SHADOW_SLOT_ARRAY];
static u16 g_shadow_tile0[SHADOW_SLOT_ARRAY];
static u16 g_shadow_attr[SHADOW_SLOT_ARRAY];
static u8  g_shadow_tall[SHADOW_SLOT_ARRAY];

/* Cache de signature SCB1 en VRAM pour éviter toute réécriture redondante de colonnes statiques */
static u16 g_prev_tile0[SHADOW_SLOT_ARRAY];
static u16 g_prev_attr[SHADOW_SLOT_ARRAY];
static u8  g_prev_tall[SHADOW_SLOT_ARRAY];

#define SCAN_BAND_COUNT       14u   /* 224 / 16 px = 14 bandes verticales LSPC2 */
static u8  __attribute__((aligned(4))) g_band16_counts[16];
static u16 g_world_used, g_world_prev_used, g_world_commit_count;
static u16 g_hud_used, g_hud_prev_used, g_hud_commit_count;

static u8  g_thermal_flash, g_prev_thermal_flash;
static u8  g_hi_slot, g_hi_active, g_prev_hi_slot, g_prev_hi_active;
static video_stats_t g_stats;

static volatile u8  g_vblank_flag = 0u;
static volatile u8  g_vblank_commit_ready = 0u;
static volatile u8  g_vblank_init_pending = 0u;
static volatile u32 g_vblank_counter = 0u;

/* 15 Palettes FIX Métalliques SNK (0..14) + Palette 15 = Carte Tactique du Donjon (HUD_PAL_MAP) */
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
    static const u16 k_invuln_pal[16] = {
        0x8000u, 0x8112u, 0x8234u, 0x0345u, 0x0457u, 0x0568u, 0x0689u, 0x079Bu,
        0x08ACu, 0x09BDu, 0x0ACDu, 0x0BCEu, 0x0CDEu, 0x0DEFu, 0x0EFFu, 0x7FFFu
    };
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
    /* Slot 14 = Hit-Flash blanc net (index 0 transparent 0x8000, index 1 contour sombre 0x8111) */
    MMAP_PALBANK1[(14u << 4)] = 0x8000u;
    MMAP_PALBANK1[(14u << 4) + 1u] = 0x8111u;
    for (c = 2u; c < 16u; c++) MMAP_PALBANK1[(14u << 4) + c] = 0x7FFFu;
    /* Slot 34 = Teinte semi-claire acier d'invincibilité (4f normal / 4f teinte, zéro stroboscope 30 Hz) */
    for (c = 0u; c < 16u; c++) MMAP_PALBANK1[(PAL_INVULN_TINT << 4) + c] = k_invuln_pal[c];
    MMAP_PALBANK1[0x0FFFu] = 0x6542u; /* Sol terre battue de jungle #564B2C */
}

/* Boucle déroulée en u16 avec REG_VRAMMOD = 1 (12 cycles / mot sur MC68000 @ 12 MHz) */
static void blit_words_vram_mod1(u16 vram_addr, const u16 *src, u16 count) {
    vu16 * const rw = REG_VRAMRW;
    if (count == 0u) return;
    *REG_VRAMADDR = vram_addr;
    while (count >= 8u) {
        *rw = src[0]; *rw = src[1]; *rw = src[2]; *rw = src[3];
        *rw = src[4]; *rw = src[5]; *rw = src[6]; *rw = src[7];
        src += 8;
        count = (u16)(count - 8u);
    }
    while (count > 0u) {
        *rw = *src++;
        count--;
    }
}

static void commit_scb1_range_vblank(u16 first_slot, u16 used_count) {
    vu16 * const rw = REG_VRAMRW;
    u16 s, end_slot = (u16)(first_slot + used_count);
    for (s = first_slot; s < end_slot; s++) {
        u16 tile = g_shadow_tile0[s];
        u16 attr = g_shadow_attr[s];
        u8  tall = g_shadow_tall[s];
        u8  t;
        if (g_prev_tile0[s] == tile && g_prev_attr[s] == attr && g_prev_tall[s] == tall) {
            continue;
        }
        g_prev_tile0[s] = tile;
        g_prev_attr[s]  = attr;
        g_prev_tall[s]  = tall;

        *REG_VRAMADDR = (u16)(ADDR_SCB1 + (s << 6));
        if ((attr & ATTR_MULTIPAL_BIT) == 0u) {
            t = tall;
            while (t >= 4u) {
                *rw = tile++; *rw = attr;
                *rw = tile++; *rw = attr;
                *rw = tile++; *rw = attr;
                *rw = tile++; *rw = attr;
                t = (u8)(t - 4u);
            }
            while (t > 0u) {
                *rw = tile++; *rw = attr;
                t--;
            }
        } else {
            const u8 *tp = &g_crom_tile_pals[(attr >> 1) & 0x3FFFu];
            u16 flip_bit = (u16)(attr & 1u);
            for (t = 0u; t < tall; t++) {
                *rw = tile++;
                *rw = (u16)(((u16)(*tp++) << 8) | flip_bit);
            }
        }
    }
}

static void update_palettes_vblank(void) {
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
            if (slot >= 96u || slot == 79u) {
                u16 base = (u16)(slot << 4);
                for (c = 1u; c < 16u; c++) {
                    u16 w = g_crom_palettes[p].colors[c];
                    if (g_thermal_flash == PAL_MODE_NIGHTFALL) {
                        w = (u16)(0x8000u | (((w & 0x0E00u) >> 1) & 0x0F00u) |
                                  (((w & 0x00E0u) >> 1) & 0x00F0u) | (w & 0x000Fu));
                    } else if (g_thermal_flash == PAL_MODE_WHITEOUT) {
                        w = 0x7FFFu;
                    } else if (g_thermal_flash == PAL_MODE_THERMAL) {
                        w = (u16)(((w & 0x000Fu) << 8) | 0x002Au);
                    }
                    MMAP_PALBANK1[base + c] = w;
                }
            }
        }
        MMAP_PALBANK1[0x0FFFu] = (g_thermal_flash == PAL_MODE_WHITEOUT) ? 0x7FFFu :
                                 ((g_thermal_flash == PAL_MODE_THERMAL) ? 0x0316u :
                                  ((g_thermal_flash == PAL_MODE_NIGHTFALL) ? 0x8221u : 0x6542u));
        g_prev_thermal_flash = g_thermal_flash;
    }
}

/* Exécuté dès la LIGNE 0 du VBlank dans neocd_irq_vblank (avant BIOSF_SYSTEM_IO $C0044A) */
void rom_callback_VBlank(void) {
    g_vblank_flag = 1u;
    g_vblank_counter++;

    if (g_vblank_init_pending != 0u) {
        u16 s;
        *REG_VRAMMOD = 1u;
        *REG_VRAMADDR = ADDR_SCB2;
        for (s = 0u; s <= 380u; s++) *REG_VRAMRW = 0x0FFFu;
        *REG_VRAMADDR = ADDR_SCB3;
        for (s = 0u; s <= 380u; s++) *REG_VRAMRW = 0x0000u;
        *REG_VRAMADDR = ADDR_SCB4;
        for (s = 0u; s <= 380u; s++) *REG_VRAMRW = 0x0000u;
        load_all_palettes_vblank();
        g_vblank_init_pending = 0u;
    }

    if (g_vblank_commit_ready != 0u) {
        u16 wc = g_world_commit_count;
        u16 hc = g_hud_commit_count;

        /* 1. Burst atomique SCB2 ($8000), SCB3 ($8200), SCB4 ($8400) avec REG_VRAMMOD = 1 */
        *REG_VRAMMOD = 1u;
        if (wc > 0u) {
            blit_words_vram_mod1((u16)(ADDR_SCB2 + NEO_WORLD_FIRST_SLOT), &g_shadow_scb2[NEO_WORLD_FIRST_SLOT], wc);
            blit_words_vram_mod1((u16)(ADDR_SCB3 + NEO_WORLD_FIRST_SLOT), &g_shadow_scb3[NEO_WORLD_FIRST_SLOT], wc);
            blit_words_vram_mod1((u16)(ADDR_SCB4 + NEO_WORLD_FIRST_SLOT), &g_shadow_scb4[NEO_WORLD_FIRST_SLOT], wc);
        }
        if (hc > 0u) {
            blit_words_vram_mod1((u16)(ADDR_SCB2 + NEO_HUD_FIRST_SLOT), &g_shadow_scb2[NEO_HUD_FIRST_SLOT], hc);
            blit_words_vram_mod1((u16)(ADDR_SCB3 + NEO_HUD_FIRST_SLOT), &g_shadow_scb3[NEO_HUD_FIRST_SLOT], hc);
            blit_words_vram_mod1((u16)(ADDR_SCB4 + NEO_HUD_FIRST_SLOT), &g_shadow_scb4[NEO_HUD_FIRST_SLOT], hc);
        }

        /* 2. Colonnes SCB1 modifiées (Monde 1..299 puis HUD 300..360) */
        commit_scb1_range_vblank(NEO_WORLD_FIRST_SLOT, g_world_used);
        commit_scb1_range_vblank(NEO_HUD_FIRST_SLOT, g_hud_used);

        /* 3. Mises à jour de palettes éventuelles & cellules FIX dirty du HUD */
        update_palettes_vblank();
        fix_hud_flush_vblank();

        g_vblank_commit_ready = 0u;
    }
}

void video_invalidate_bg_cache(void) {}
void video_set_bg_enabled(u8 enabled) { (void)enabled; }
void video_scroll_bg(s16 cam_x, s16 cam_y) { (void)cam_x; (void)cam_y; }
void video_set_pal_highlight(u8 slot, u8 active) { g_hi_slot = slot; g_hi_active = active; }
void video_set_thermal_flash(u8 mode) { g_thermal_flash = mode; }

void video_init(void) {
    u16 s;
    g_world_used = 0u; g_world_prev_used = 0u; g_world_commit_count = 0u;
    g_hud_used = 0u; g_hud_prev_used = 0u; g_hud_commit_count = 0u;
    g_thermal_flash = 0u; g_prev_thermal_flash = 0u;
    g_hi_slot = 0u; g_hi_active = 0u; g_prev_hi_slot = 0u; g_prev_hi_active = 0u;
    g_stats = (video_stats_t){ 0u, 0u, 0u, 0u, 0u, 0u, 0u };
    for (s = 0u; s < SHADOW_SLOT_ARRAY; s++) {
        g_shadow_scb3[s] = 0u; g_shadow_scb4[s] = 0u;
        g_shadow_tile0[s] = 0u; g_shadow_attr[s] = 0u; g_shadow_tall[s] = 0u;
        g_prev_tile0[s] = 0xFFFFu; g_prev_attr[s] = 0xFFFFu; g_prev_tall[s] = 0u;
    }
    __asm__ volatile ("" ::: "memory");
    g_vblank_init_pending = 1u;
    while (g_vblank_init_pending != 0u) {}
    *REG_WATCHDOGW = 0u;
}

void video_begin_frame(void) {
    u32 *b32 = (u32 *)g_band16_counts;
    g_world_used = 0u; g_hud_used = 0u; g_hi_active = 0u;
    g_stats.budget_clamped = 0u; g_stats.bg_dirty_strips = 0u;
    b32[0] = 0u; b32[1] = 0u; b32[2] = 0u; b32[3] = 0u;
}

static inline u8 stage_asset_to_partition(u16 asset_id, s16 sx, s16 sy, u8 pal_override, u8 hflip,
                                          u16 first_slot, u16 capacity, u16 *io_used) {
    const crom_asset_t *asset;
    s16 hy_start, hy_end;
    u8 strips, tall, s, b, b0, b1;
    u16 flip_bit, col_off;
    if (asset_id >= CROM_ASSET_COUNT) return 0u;
    asset = &g_crom_assets[asset_id];
    strips = asset->hw_strips; tall = asset->hw_tiles_tall;
    if (strips == 0u || tall == 0u || tall > STAGED_MAX_TILES_TALL) return 0u;
    if (sx + (s16)asset->logical_w <= 0 || sx >= SCREEN_W ||
        sy + (s16)asset->logical_h <= 0 || sy >= SCREEN_H) return 0u;
    if ((u16)(*io_used + strips) > capacity) { g_stats.budget_clamped = 1u; return 0u; }

    hy_start = (sy < 0) ? 0 : sy;
    hy_end = (s16)(sy + (s16)asset->logical_h);
    if (hy_end > SCREEN_H) hy_end = SCREEN_H;
    if (hy_end > hy_start) {
        b0 = (u8)((u16)hy_start >> 4);
        b1 = (u8)((u16)(hy_end - 1) >> 4);
        for (b = b0; b <= b1; b++) {
            if ((u16)(g_band16_counts[b] + strips) > NEO_MAX_SCANLINE_SPRITES) {
                g_stats.budget_clamped = 1u;
                return 0u;
            }
        }
        for (b = b0; b <= b1; b++) g_band16_counts[b] = (u8)(g_band16_counts[b] + strips);
    }

    flip_bit = (u16)((hflip != 0u) ? 1u : 0u);
    col_off = (hflip != 0u) ? (u16)((u16)(strips - 1u) * (u16)tall) : 0u;
    for (s = 0u; s < strips; s++) {
        u16 slot = (u16)(first_slot + (*io_used));
        (*io_used)++;
        g_shadow_tile0[slot] = (u16)(asset->base_tile + col_off);
        g_shadow_tall[slot]  = tall;
        if (pal_override != 0u || asset->has_tile_pals == 0u) {
            u8 pal = (pal_override != 0u) ? pal_override : asset->palette_slot;
            g_shadow_attr[slot] = (u16)(((u16)pal << 8) | flip_bit);
        } else {
            u16 tp_off = (u16)(asset->tile_pal_offset + col_off);
            g_shadow_attr[slot] = (u16)(ATTR_MULTIPAL_BIT | ((tp_off & 0x3FFFu) << 1) | flip_bit);
        }
        if (s == 0u) {
            g_shadow_scb3[slot] = LSPC_SCB3_VAL(sy, 0u, tall);
            g_shadow_scb4[slot] = LSPC_SCB4_VAL(sx);
        } else {
            g_shadow_scb3[slot] = (u16)(1u << 6);
            g_shadow_scb4[slot] = 0u;
        }
        col_off = (hflip != 0u) ? (u16)(col_off - tall) : (u16)(col_off + tall);
    }
    return strips;
}

u8 video_draw_asset_ex(u16 asset_id, s16 sx, s16 sy, u8 pal_override, u8 hflip) {
    return stage_asset_to_partition(asset_id, sx, sy, pal_override, hflip,
                                    NEO_WORLD_FIRST_SLOT, NEO_WORLD_CAPACITY, &g_world_used);
}

u8 video_draw_asset(u16 asset_id, s16 sx, s16 sy, u8 pal_override) {
    return stage_asset_to_partition(asset_id, sx, sy, pal_override, 0u,
                                    NEO_WORLD_FIRST_SLOT, NEO_WORLD_CAPACITY, &g_world_used);
}

u8 video_draw_hud_asset(u16 asset_id, s16 sx, s16 sy, u8 pal_override, u8 hflip) {
    return stage_asset_to_partition(asset_id, sx, sy, pal_override, hflip,
                                    NEO_HUD_FIRST_SLOT, NEO_HUD_CAPACITY, &g_hud_used);
}

void video_present(void) {
    u16 b, i;
    u8 peak = 0u;

    for (b = 0u; b < SCAN_BAND_COUNT; b++) {
        if (g_band16_counts[b] > peak) peak = g_band16_counts[b];
    }
    g_stats.bg_sprites = 0u;
    g_stats.entity_sprites = (u16)(g_world_used + g_hud_used);
    g_stats.active_sprites = g_stats.entity_sprites;
    g_stats.peak_scanline_sprites = peak;

    /* Masque en RAM les slots excédentaires de la frame précédente avant le commit atomique VBlank */
    for (i = g_world_used; i < g_world_prev_used; i++) {
        u16 slot = (u16)(NEO_WORLD_FIRST_SLOT + i);
        g_shadow_scb3[slot] = 0u;
        g_shadow_scb4[slot] = 0u;
    }
    for (i = g_hud_used; i < g_hud_prev_used; i++) {
        u16 slot = (u16)(NEO_HUD_FIRST_SLOT + i);
        g_shadow_scb3[slot] = 0u;
        g_shadow_scb4[slot] = 0u;
    }

    g_world_commit_count = (g_world_used >= g_world_prev_used) ? g_world_used : g_world_prev_used;
    g_hud_commit_count   = (g_hud_used >= g_hud_prev_used) ? g_hud_used : g_hud_prev_used;

    __asm__ volatile ("" ::: "memory");
    g_vblank_commit_ready = 1u;
    while (g_vblank_commit_ready != 0u) {}
    *REG_WATCHDOGW = 0u;

    g_world_prev_used = g_world_used;
    g_hud_prev_used   = g_hud_used;
    g_stats.vblank_frames = g_vblank_counter;
}

const video_stats_t *video_get_stats(void) { return &g_stats; }
