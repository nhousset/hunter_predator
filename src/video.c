/*
 * video.c — Pipeline LSPC2 @ 60 FPS : Fond Continu [1..21], Props Décor [22..75], Purge & Cache SCB1
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "video.h"
#include "bg_scroll.h"
#include "fix_hud.h"
#include "crom_assets.h"

#define STAGED_MAX_TILES_TALL 16u
#define SHADOW_SLOT_ARRAY     384u
#define ATTR_MULTIPAL_BIT     0x8000u
#define SCAN_BAND_COUNT       14u

typedef struct __attribute__((aligned(16))) {
    u16 scb3, scb4, tile0, attr, prev_tile, prev_attr, prev_scb3, prev_scb4;
} hw_slot_cache_t;

static hw_slot_cache_t g_slots[SHADOW_SLOT_ARRAY];
static u8  g_slot_tall[SHADOW_SLOT_ARRAY], g_prev_tall[SHADOW_SLOT_ARRAY];
static u8  __attribute__((aligned(4))) g_band16_counts[16], g_faded_slots[32];
static u16 g_puddle_high, g_prev_puddle_high, g_enemy_high, g_prev_enemy_high;
static u16 g_hud_used, g_hud_prev_used, g_bg_count, g_entity_count;
static u16 g_decor_cur, g_ground_cur, g_loot_cur, g_shadow_cur, g_prop_cur, g_fg_first, g_fg_cur;
static u16 g_prev_decor_cur, g_prev_ground_cur, g_prev_loot_cur, g_prev_shadow_cur, g_prev_prop_cur, g_prev_fg_first, g_prev_fg_cur;
static u16 g_biome_backdrop = PAL_BACKDROP_ZONE1_CANYON, g_prev_biome_backdrop = PAL_BACKDROP_ZONE1_CANYON;
static u8  g_thermal_flash, g_prev_thermal_flash, g_hi_slot, g_hi_active, g_prev_hi_slot, g_prev_hi_active;
static u8  g_bg_enabled = 1u, g_prev_bg_enabled = 1u, g_hud_vp = 0u;
static u8  g_master_fade = 16u, g_prev_master_fade = 16u, g_slot_fade_id, g_slot_fade_lv = 16u, g_prev_slot_fade_id, g_prev_slot_fade_lv = 16u;
static video_stats_t g_stats;
volatile u16        g_vbl_ticks = 0u;
static volatile u8  g_vblank_commit_ready = 0u, g_vblank_purge_pending = 0u, g_vbl_bg_dirty = 0u;
static volatile u32 g_vblank_counter = 0u;

static const u16 g_fix_palettes[16][16] = {
    { 0x8000u,0x8000u,0x8223u,0x0FFFu,0x0EEFu,0x0CCDu,0x09ABu,0x0678u,0x8121u,0x8232u,0x0453u,0x8453u,0x0675u,0x0897u,0x8111u,0x0332u },
    { 0x8000u,0x8000u,0x8131u,0x0DFFu,0x08FAu,0x04E6u,0x02B4u,0x0172u,0x8121u,0x8232u,0x0453u,0x8453u,0x0675u,0x0897u,0x8111u,0x0332u },
    { 0x8000u,0x8000u,0x8311u,0x0FFDu,0x0FA8u,0x0F53u,0x0C22u,0x0811u,0x8121u,0x8232u,0x0453u,0x8453u,0x0675u,0x0897u,0x8111u,0x0332u },
    { 0x8000u,0x8000u,0x8320u,0x0FFEu,0x0FE9u,0x0FC4u,0x0D92u,0x0951u,0x8121u,0x8232u,0x0453u,0x8453u,0x0675u,0x0897u,0x8111u,0x0332u },
    { 0x8000u,0x8000u,0x8123u,0x0EFFu,0x0BFDu,0x07CDu,0x049Bu,0x0268u,0x8121u,0x8232u,0x0453u,0x8453u,0x0675u,0x0897u,0x8111u,0x0332u },
    { 0x8000u,0x8000u,0x8111u,0x0BBBu,0x0999u,0x0777u,0x0555u,0x0333u,0x8121u,0x8232u,0x0453u,0x8453u,0x0675u,0x0897u,0x8111u,0x0332u },
    { 0x8000u,0x8000u,0x8023u,0x0EFFu,0x06FFu,0x02DFu,0x01AEu,0x007Au,0x8121u,0x8232u,0x0453u,0x8453u,0x0675u,0x0897u,0x8111u,0x0332u },
    { 0x8000u,0x8000u,0x8310u,0x0FFEu,0x0FB6u,0x0F82u,0x0C51u,0x0830u,0x0FB6u,0x0F82u,0x0C51u,0x0830u,0x0520u,0x0FFEu,0x0FB6u,0x0F82u },
    { 0x8000u,0x8000u,0x8213u,0x0FEFu,0x0E9Fu,0x0B5Eu,0x082Bu,0x0518u,0x0E9Fu,0x0B5Eu,0x082Bu,0x0518u,0x0305u,0x0FEFu,0x0E9Fu,0x0B5Eu },
    { 0x8000u,0x8000u,0x8121u,0x0DFDu,0x09FAu,0x05E6u,0x03B4u,0x0172u,0x09FAu,0x05E6u,0x03B4u,0x0172u,0x0041u,0x0DFDu,0x09FAu,0x05E6u },
    { 0x8000u,0x8000u,0x8222u,0x0FFFu,0x0DDDu,0x0BBBu,0x0888u,0x0555u,0x0DDDu,0x0BBBu,0x0888u,0x0555u,0x0333u,0x0FFFu,0x0DDDu,0x0BBBu },
    { 0x8000u,0x8000u,0x8311u,0x0FFEu,0x0FA8u,0x0F64u,0x0D32u,0x0911u,0x0FA8u,0x0F64u,0x0D32u,0x0911u,0x0600u,0x0FFEu,0x0FA8u,0x0F64u },
    { 0x8000u,0x8000u,0x8113u,0x0EFFu,0x09BFu,0x058Fu,0x035Cu,0x0138u,0x09BFu,0x058Fu,0x035Cu,0x0138u,0x0025u,0x0EFFu,0x09BFu,0x058Fu },
    { 0x8000u,0x8000u,0x8221u,0x0FFEu,0x0DF9u,0x0AD5u,0x07A2u,0x0471u,0x0DF9u,0x0AD5u,0x07A2u,0x0471u,0x0240u,0x0FFEu,0x0DF9u,0x0AD5u },
    { 0x8000u,0x8000u,0x8122u,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu,0x0FFFu },
    { 0x8000u,0x8000u,0x8010u,0xC131u,0x0252u,0x8332u,0x0554u,0x0776u,0x0F22u,0x0911u,0x04F5u,0x0FE3u,0x8321u,0x0279u,0x05FFu,0x0FFFu },
};

static u16 brighten_ng_color(u16 w) {
    u16 r = (u16)(((w >> 8) & 0x0Fu) + 4u), g = (u16)(((w >> 4) & 0x0Fu) + 4u), b = (u16)((w & 0x0Fu) + 2u);
    return (u16)(0x7000u | ((r > 15u ? 15u : r) << 8) | ((g > 15u ? 15u : g) << 4) | (b > 15u ? 15u : b));
}

static u16 scale_ng_color(u16 w, u8 lv) {
    u16 r5, g5, b5;
    if (lv == 0u) return 0x0000u;
    if (lv >= 16u) return w;
    r5 = (u16)(mulu16((u16)(((w >> 7) & 0x1Eu) | ((w >> 14) & 1u)), (u16)lv) >> 4);
    g5 = (u16)(mulu16((u16)(((w >> 3) & 0x1Eu) | ((w >> 13) & 1u)), (u16)lv) >> 4);
    b5 = (u16)(mulu16((u16)(((w << 1) & 0x1Eu) | ((w >> 12) & 1u)), (u16)lv) >> 4);
    return (u16)(((r5 & 1u) << 14) | ((g5 & 1u) << 13) | ((b5 & 1u) << 12) | ((r5 >> 1) << 8) | ((g5 >> 1) << 4) | (b5 >> 1));
}
static u16 compute_backdrop_word(void) {
    if (g_bg_enabled == 0u) return 0x0000u;
    if (g_thermal_flash == PAL_MODE_WHITEOUT) return 0x7FFFu;
    return (g_thermal_flash == PAL_MODE_NIGHTFALL) ? scale_ng_color(g_biome_backdrop, 12u) : g_biome_backdrop;
}
static void write_crom_slot_scaled_vblank(u8 slot, u8 highlight, u8 fade_lv) {
    u16 p, c; if (slot == 0u) return;
    for (p = 0u; p < CROM_PALETTE_COUNT; p++)
        if (g_crom_palettes[p].slot == (u16)slot) {
            u16 base = (u16)((u16)slot << 4); MMAP_PALBANK1[base] = 0x8000u;
            for (c = 1u; c < 16u; c++) {
                u16 w = g_crom_palettes[p].colors[c];
                if (highlight != 0u) w = brighten_ng_color(w);
                if (fade_lv < 16u)   w = scale_ng_color(w, fade_lv);
                MMAP_PALBANK1[base + c] = w;
            }
            return;
        }
}
static void load_all_palettes_vblank(void) {
    static const u16 k_invuln_pal[16] = { 0x8000u,0x8112u,0x8234u,0x0345u,0x0457u,0x0568u,0x0689u,0x079Bu,0x08ACu,0x09BDu,0x0ACDu,0x0BCEu,0x0CDEu,0x0DEFu,0x0EFFu,0x7FFFu };
    u16 p, c;
    *(vu8 *)0x3A001Bu = 0u; *(vu8 *)0x3A0001u = 0u; *(vu8 *)0x3A000Fu = 0u;
    *(vu8 *)0xFF0111u = 0u; *(vu8 *)0xFF0115u = 0u; *(vu8 *)0xFF0119u = 1u;
    for (p = 0u; p < 16u; p++) for (c = 0u; c < 16u; c++) MMAP_PALBANK1[(p << 4) + c] = g_fix_palettes[p][c];
    for (p = 0u; p < CROM_PALETTE_COUNT; p++) {
        u16 base = (u16)(g_crom_palettes[p].slot << 4); MMAP_PALBANK1[base] = 0x8000u;
        for (c = 1u; c < 16u; c++) MMAP_PALBANK1[base + c] = g_crom_palettes[p].colors[c];
    }
    MMAP_PALBANK1[(14u << 4)] = 0x8000u; MMAP_PALBANK1[(14u << 4) + 1u] = 0x8111u;
    for (c = 2u; c < 16u; c++) MMAP_PALBANK1[(14u << 4) + c] = 0x7FFFu;
    for (c = 0u; c < 16u; c++) MMAP_PALBANK1[(PAL_INVULN_TINT << 4) + c] = k_invuln_pal[c];
    MMAP_PALBANK1[0x0FFFu] = compute_backdrop_word();
}
static void commit_partition_vblank(u16 first_slot, u16 cur_max_slot, u16 prev_max_slot) {
    vu16 * const va = REG_VRAMADDR; vu16 * const rw = REG_VRAMRW;
    hw_slot_cache_t *sp = &g_slots[first_slot];
    const u8 *ct = &g_slot_tall[first_slot]; u8 *pt = &g_prev_tall[first_slot]; u16 s;
    for (s = first_slot; s <= cur_max_slot; s++, sp++, ct++, pt++) {
        u16 scb3 = sp->scb3, tile, attr, scb4; u8 tall;
        if (scb3 == 0u) {
            if (sp->prev_scb3 != 0u) { sp->prev_scb3 = 0u; *va = (u16)(ADDR_SCB3 + s); *rw = 0u; }
            continue;
        }
        tile = sp->tile0; attr = sp->attr; scb4 = sp->scb4; tall = *ct;
        if (__builtin_expect(sp->prev_tile != tile || sp->prev_attr != attr || *pt != tall, 0)) {
            u8 t;
            sp->prev_tile = tile; sp->prev_attr = attr; *pt = tall; *va = (u16)(ADDR_SCB1 + (s << 6));
            if ((attr & ATTR_MULTIPAL_BIT) == 0u) {
                for (t = tall; t >= 4u; t = (u8)(t - 4u)) {
                    *rw = tile++; *rw = attr; *rw = tile++; *rw = attr; *rw = tile++; *rw = attr; *rw = tile++; *rw = attr;
                }
                while (t > 0u) { *rw = tile++; *rw = attr; t--; }
            } else {
                const u8 *tp = &g_crom_tile_pals[(attr >> 1) & 0x3FFFu]; u16 fb = (u16)(attr & 1u);
                for (t = 0u; t < tall; t++) { *rw = tile++; *rw = (u16)(((u16)(*tp++) << 8) | fb); }
            }
            *va = (u16)(ADDR_SCB2 + s); *rw = 0x0FFFu;
        }
        if (sp->prev_scb3 != scb3) { sp->prev_scb3 = scb3; *va = (u16)(ADDR_SCB3 + s); *rw = scb3; }
        if (sp->prev_scb4 != scb4) { sp->prev_scb4 = scb4; *va = (u16)(ADDR_SCB4 + s); *rw = scb4; }
    }
    for (; s <= prev_max_slot; s++, sp++)
        if (sp->prev_scb3 != 0u) { sp->prev_scb3 = 0u; *va = (u16)(ADDR_SCB3 + s); *rw = 0u; }
}

static void apply_active_master_fade_vblank(void) {
    u8 cur_used[32]; u16 s, p, c;
    for (s = 0u; s < 32u; s++) cur_used[s] = 0u;
    if (g_master_fade < 16u) {
        for (s = g_fg_first; s < g_fg_cur; s++) {
            u16 attr = g_slots[s].attr;
            if (g_slots[s].scb3 == 0u) continue;
            if ((attr & ATTR_MULTIPAL_BIT) == 0u) { u8 sl = (u8)(attr >> 8); cur_used[sl >> 3] |= (u8)(1u << (sl & 7u)); }
            else {
                const u8 *tp = &g_crom_tile_pals[(attr >> 1) & 0x3FFFu]; u8 t, tall = g_slot_tall[s];
                for (t = 0u; t < tall; t++) { u8 sl = tp[t]; cur_used[sl >> 3] |= (u8)(1u << (sl & 7u)); }
            }
        }
    }
    for (p = 0u; p < CROM_PALETTE_COUNT; p++) {
        u8 sl = (u8)g_crom_palettes[p].slot, m = (u8)(1u << (sl & 7u)), bi = (u8)(sl >> 3), in_cur = (u8)((cur_used[bi] & m) != 0u);
        if (in_cur != 0u || (g_faded_slots[bi] & m) != 0u) {
            u8 lv = (in_cur != 0u) ? g_master_fade : 16u; u16 base = (u16)((u16)sl << 4);
            if (sl == g_slot_fade_id && g_slot_fade_lv < lv) lv = g_slot_fade_lv;
            MMAP_PALBANK1[base] = 0x8000u;
            for (c = 1u; c < 16u; c++) MMAP_PALBANK1[base + c] = scale_ng_color(g_crom_palettes[p].colors[c], lv);
        }
    }
    for (s = 0u; s < 32u; s++) g_faded_slots[s] = cur_used[s];
}

static void update_palettes_vblank(void) {
    if (g_master_fade != g_prev_master_fade || g_master_fade < 16u) { apply_active_master_fade_vblank(); g_prev_master_fade = g_master_fade; }
    if (g_slot_fade_id != g_prev_slot_fade_id || g_slot_fade_lv != g_prev_slot_fade_lv) {
        if (g_prev_slot_fade_id != 0u && g_prev_slot_fade_id != g_slot_fade_id) write_crom_slot_scaled_vblank(g_prev_slot_fade_id, 0u, g_master_fade);
        if (g_slot_fade_id != 0u) write_crom_slot_scaled_vblank(g_slot_fade_id, 0u, (g_master_fade < g_slot_fade_lv) ? g_master_fade : g_slot_fade_lv);
        g_prev_slot_fade_id = g_slot_fade_id; g_prev_slot_fade_lv = g_slot_fade_lv;
    }
    if (g_hi_slot != g_prev_hi_slot || g_hi_active != g_prev_hi_active) {
        if (g_prev_hi_slot != 0u) write_crom_slot_scaled_vblank(g_prev_hi_slot, 0u, g_master_fade);
        if (g_hi_active != 0u && g_hi_slot != 0u) write_crom_slot_scaled_vblank(g_hi_slot, 1u, g_master_fade);
        g_prev_hi_slot = g_hi_slot; g_prev_hi_active = g_hi_active;
    }
    if (g_thermal_flash != g_prev_thermal_flash || g_bg_enabled != g_prev_bg_enabled || g_biome_backdrop != g_prev_biome_backdrop) {
        if (g_thermal_flash != g_prev_thermal_flash) {
            u16 p, c;
            for (p = 0u; p < CROM_PALETTE_COUNT; p++) {
                u16 slot = g_crom_palettes[p].slot;
                if (slot >= CROM_MPAL_FIRST_SLOT || slot == 79u) {
                    u16 base = (u16)(slot << 4);
                    for (c = 1u; c < 16u; c++) {
                        u16 w = g_crom_palettes[p].colors[c];
                        if (g_thermal_flash == PAL_MODE_NIGHTFALL) w = scale_ng_color(w, 12u);
                        else if (g_thermal_flash == PAL_MODE_WHITEOUT) w = 0x7FFFu;
                        MMAP_PALBANK1[base + c] = w;
                    }
                }
            }
        }
        MMAP_PALBANK1[0x0FFFu] = compute_backdrop_word();
        g_prev_thermal_flash = g_thermal_flash; g_prev_bg_enabled = g_bg_enabled; g_prev_biome_backdrop = g_biome_backdrop;
    }
}

void rom_callback_VBlank(void) {
    g_vblank_counter++; g_vbl_ticks++;
    if (g_vblank_purge_pending != 0u) {
        u16 s; *REG_VRAMMOD = 1u;
        *REG_VRAMADDR = ADDR_SCB2; for (s = 0u; s < SHADOW_SLOT_ARRAY; s++) *REG_VRAMRW = 0x0FFFu;
        *REG_VRAMADDR = ADDR_SCB3; for (s = 0u; s < SHADOW_SLOT_ARRAY; s++) *REG_VRAMRW = 0x0000u;
        *REG_VRAMADDR = ADDR_SCB4; for (s = 0u; s < SHADOW_SLOT_ARRAY; s++) *REG_VRAMRW = 0x0000u;
        fix_hud_purge_vblank(); load_all_palettes_vblank(); g_vblank_purge_pending = 0u;
    }
    if (g_vblank_commit_ready != 0u) {
        *REG_VRAMMOD = 1u;
        g_vbl_bg_dirty = bg_scroll_commit_vblank(g_bg_enabled);
        commit_partition_vblank(NEO_DECOR_FIRST_SLOT,  (u16)(g_decor_cur - 1u),  (u16)(g_prev_decor_cur - 1u));
        if ((g_puddle_high | g_prev_puddle_high) != 0u) commit_partition_vblank(NEO_PUDDLE_FIRST_SLOT, g_puddle_high, g_prev_puddle_high);
        commit_partition_vblank(NEO_GROUND_FIRST_SLOT, (u16)(g_ground_cur - 1u), (u16)(g_prev_ground_cur - 1u));
        commit_partition_vblank(NEO_LOOT_FIRST_SLOT,   (u16)(g_loot_cur - 1u),   (u16)(g_prev_loot_cur - 1u));
        commit_partition_vblank(NEO_SHADOW_FIRST_SLOT, (u16)(g_shadow_cur - 1u), (u16)(g_prev_shadow_cur - 1u));
        commit_partition_vblank(NEO_PROP_FIRST_SLOT,   (u16)(g_prop_cur - 1u),   (u16)(g_prev_prop_cur - 1u));
        if ((g_enemy_high | g_prev_enemy_high) != 0u) commit_partition_vblank(NEO_ENEMY_FIRST_SLOT, g_enemy_high, g_prev_enemy_high);
        commit_partition_vblank(g_fg_first, (u16)(g_fg_cur - 1u), (g_fg_first == g_prev_fg_first) ? (u16)(g_prev_fg_cur - 1u) : (u16)(g_fg_first - 1u));
        if (g_fg_first != g_prev_fg_first) {
            u16 s;
            for (s = g_prev_fg_first; s < g_prev_fg_cur; s++)
                if (g_slots[s].scb3 == 0u && g_slots[s].prev_scb3 != 0u) { g_slots[s].prev_scb3 = 0u; *REG_VRAMADDR = (u16)(ADDR_SCB3 + s); *REG_VRAMRW = 0u; }
        }
        commit_partition_vblank(NEO_HUD_FIRST_SLOT, (u16)(NEO_HUD_FIRST_SLOT + g_hud_used - 1u), (u16)(NEO_HUD_FIRST_SLOT + g_hud_prev_used - 1u));
        update_palettes_vblank(); fix_hud_flush_vblank(); g_vblank_commit_ready = 0u;
    }
}

void video_invalidate_bg_cache(void) { bg_scroll_invalidate(); }
void video_set_biome_backdrop(u16 ng_color) { g_biome_backdrop = ng_color; }
u16  video_get_biome_backdrop(void)         { return g_biome_backdrop; }
void video_set_hud_viewport(u8 en) { g_hud_vp = en; bg_scroll_set_hud_crop(en); }
u8   video_is_hud_viewport(void)   { return g_hud_vp; }
void video_set_bg_enabled(u8 en) {
    g_hud_vp = 0u; bg_scroll_set_hud_crop(0u);
    if (g_bg_enabled != en) { g_bg_enabled = en; g_fg_first = (en != 0u) ? NEO_FG_FIRST_SLOT : NEO_WORLD_FIRST_SLOT; g_fg_cur = g_fg_first; }
}
void video_scroll_bg(s16 cam_x, s16 cam_y) { (void)cam_x; (void)cam_y; }
void video_set_pal_highlight(u8 slot, u8 active) { g_hi_slot = slot; g_hi_active = active; }
void video_set_master_fade(u8 lv) { g_master_fade = (lv > 16u) ? 16u : lv; }
void video_set_slot_fade(u8 slot, u8 lv) { g_slot_fade_id = slot; g_slot_fade_lv = (lv > 16u) ? 16u : lv; }
void video_set_thermal_flash(u8 mode) { g_thermal_flash = (mode == PAL_MODE_THERMAL) ? PAL_MODE_DAY : mode; }

void video_reserve_bg_columns_ex(u8 active_cols, s16 sy, u8 tiles_tall) {
    s16 y0 = (sy < 0) ? 0 : sy, y1 = (s16)(sy + ((s16)tiles_tall << 4)); u8 b, b0, b1;
    g_bg_count = (u16)active_cols;
    if (y1 > SCREEN_H) y1 = SCREEN_H;
    if (y1 <= y0) return;
    b0 = (u8)((u16)y0 >> 4); b1 = (u8)((u16)(y1 - 1) >> 4);
    for (b = b0; b <= b1; b++) g_band16_counts[b] = (u8)(g_band16_counts[b] + active_cols);
}
void video_reserve_bg_columns(u8 active_cols) { video_reserve_bg_columns_ex(active_cols, 0, 14u); }

void video_purge_all_sprites_and_cache(void) {
    u32 *b32 = (u32 *)g_band16_counts; u16 s;
    while (g_vblank_commit_ready != 0u) {}
    bg_scroll_invalidate();
    g_puddle_high = 0u; g_prev_puddle_high = 0u; g_enemy_high = 0u; g_prev_enemy_high = 0u;
    g_hud_used = 0u; g_hud_prev_used = 0u; g_bg_count = 0u; g_entity_count = 0u;
    g_decor_cur = NEO_DECOR_FIRST_SLOT; g_prev_decor_cur = NEO_DECOR_FIRST_SLOT;
    g_ground_cur = NEO_GROUND_FIRST_SLOT; g_prev_ground_cur = NEO_GROUND_FIRST_SLOT;
    g_loot_cur = NEO_LOOT_FIRST_SLOT; g_prev_loot_cur = NEO_LOOT_FIRST_SLOT;
    g_shadow_cur = NEO_SHADOW_FIRST_SLOT; g_prev_shadow_cur = NEO_SHADOW_FIRST_SLOT;
    g_prop_cur = NEO_PROP_FIRST_SLOT; g_prev_prop_cur = NEO_PROP_FIRST_SLOT;
    g_fg_first = (g_bg_enabled != 0u) ? NEO_FG_FIRST_SLOT : NEO_WORLD_FIRST_SLOT;
    g_fg_cur = g_fg_first; g_prev_fg_first = g_fg_first; g_prev_fg_cur = g_fg_first;
    g_master_fade = 16u; g_prev_master_fade = 16u; g_slot_fade_id = 0u; g_slot_fade_lv = 16u; g_prev_slot_fade_id = 0u; g_prev_slot_fade_lv = 16u;
    g_hi_slot = 0u; g_hi_active = 0u; g_prev_hi_slot = 0u; g_prev_hi_active = 0u;
    g_prev_thermal_flash = PAL_MODE_DAY; g_prev_bg_enabled = g_bg_enabled; g_prev_biome_backdrop = g_biome_backdrop;
    for (s = 0u; s < 32u; s++) g_faded_slots[s] = 0u;
    b32[0] = 0u; b32[1] = 0u; b32[2] = 0u; b32[3] = 0u;
    for (s = 0u; s < SHADOW_SLOT_ARRAY; s++) {
        g_slots[s] = (hw_slot_cache_t){ 0u, 0u, 0u, 0u, 0xFFFFu, 0xFFFFu, 0u, 0u };
        g_slot_tall[s] = 0u; g_prev_tall[s] = 0xFFu;
    }
    __asm__ volatile ("" ::: "memory");
    g_vblank_purge_pending = 1u; while (g_vblank_purge_pending != 0u) {}
    *REG_WATCHDOGW = 0u;
}

void video_init(void) {
    g_thermal_flash = PAL_MODE_DAY; g_bg_enabled = 1u; g_hud_vp = 0u; g_biome_backdrop = PAL_BACKDROP_ZONE1_CANYON; g_vbl_ticks = 0u;
    g_stats = (video_stats_t){ 0u, 0u, 0u, 0u, 0u, 0u, 0u };
    video_purge_all_sprites_and_cache();
}

void video_discard_hud_sprites(void) { g_hud_used = 0u; }

void video_discard_world_and_hud(void) {
    u32 *b32 = (u32 *)g_band16_counts; u16 s;
    bg_scroll_clear_frame();
    if (g_puddle_high != 0u) for (s = NEO_PUDDLE_FIRST_SLOT; s <= g_puddle_high; s++) g_slots[s].scb3 = 0u;
    if (g_enemy_high != 0u) for (s = NEO_ENEMY_FIRST_SLOT; s <= g_enemy_high; s++) g_slots[s].scb3 = 0u;
    g_fg_first = (g_bg_enabled != 0u) ? NEO_FG_FIRST_SLOT : NEO_WORLD_FIRST_SLOT;
    if (g_fg_first != g_prev_fg_first) for (s = g_prev_fg_first; s < g_prev_fg_cur; s++) g_slots[s].scb3 = 0u;
    g_puddle_high = 0u; g_enemy_high = 0u; g_bg_count = 0u; g_entity_count = 0u; g_hud_used = 0u;
    g_decor_cur = NEO_DECOR_FIRST_SLOT; g_ground_cur = NEO_GROUND_FIRST_SLOT; g_loot_cur = NEO_LOOT_FIRST_SLOT;
    g_shadow_cur = NEO_SHADOW_FIRST_SLOT; g_prop_cur = NEO_PROP_FIRST_SLOT; g_fg_cur = g_fg_first;
    b32[0] = 0u; b32[1] = 0u; b32[2] = 0u; b32[3] = 0u;
}

void video_begin_frame(void) { video_discard_world_and_hud(); g_hi_active = 0u; g_stats.budget_clamped = 0u; }

static inline u8 reserve_scanline_bands(s16 sy, u8 logical_h, u8 strips) {
    s16 hy_start = (sy < 0) ? 0 : sy, hy_end = (s16)(sy + (s16)logical_h); u8 b, b0, b1;
    if (hy_end > SCREEN_H) hy_end = SCREEN_H;
    if (hy_end <= hy_start) return 1u;
    b0 = (u8)((u16)hy_start >> 4); b1 = (u8)((u16)(hy_end - 1) >> 4);
    for (b = b0; b <= b1; b++) if ((u16)(g_band16_counts[b] + strips) > NEO_MAX_SCANLINE_SPRITES) { g_stats.budget_clamped = 1u; return 0u; }
    for (b = b0; b <= b1; b++) g_band16_counts[b] = (u8)(g_band16_counts[b] + strips);
    return 1u;
}

static u8 stage_1x1_fast(u16 slot, const crom_asset_t *asset, s16 sx, s16 sy, u8 pal_ov, u8 hflip, u8 is_hud) {
    u8 clip = (u8)(is_hud == 0u && g_hud_vp != 0u);
    s16 x0 = clip ? VP_PLAY_X0 : 0, x1 = clip ? VP_PLAY_X1 : SCREEN_W, y0 = clip ? VP_PLAY_Y0 : 0, y1 = clip ? VP_PLAY_Y1 : SCREEN_H;
    hw_slot_cache_t *sp; u8 b0, b1, pal;
    if (sx + (s16)asset->logical_w <= x0 || sx >= x1 || sy + (s16)asset->logical_h <= y0 || sy >= y1) return 0u;
    if (is_hud == 0u && (u16)(g_bg_count + g_entity_count + g_hud_used + 1u) > NEO_MAX_SPRITES) { g_stats.budget_clamped = 1u; return 0u; }
    b0 = (sy <= 0) ? 0u : (u8)((u16)sy >> 4);
    b1 = ((s16)(sy + (s16)asset->logical_h) >= SCREEN_H) ? 13u : (u8)((u16)(sy + (s16)asset->logical_h - 1) >> 4);
    if (g_band16_counts[b0] >= NEO_MAX_SCANLINE_SPRITES || (b1 != b0 && g_band16_counts[b1] >= NEO_MAX_SCANLINE_SPRITES)) { g_stats.budget_clamped = 1u; return 0u; }
    g_band16_counts[b0]++; if (b1 != b0) g_band16_counts[b1]++;
    sp = &g_slots[slot]; pal = (pal_ov != 0u) ? pal_ov : asset->palette_slot;
    sp->tile0 = asset->base_tile; sp->attr = (u16)(((u16)pal << 8) | (u16)(hflip != 0u));
    sp->scb3 = LSPC_SCB3_VAL(sy, 0u, 1u); sp->scb4 = LSPC_SCB4_VAL(sx); g_slot_tall[slot] = 1u;
    return 1u;
}

static u8 stage_at_exact_slot(u16 base_slot, u16 asset_id, s16 sx, s16 sy, u8 pal_ov, u8 hflip, u8 is_hud) {
    u8 clip = (u8)(is_hud == 0u && g_hud_vp != 0u);
    s16 x0 = clip ? VP_PLAY_X0 : 0, x1 = clip ? VP_PLAY_X1 : SCREEN_W, y0 = clip ? VP_PLAY_Y0 : 0, y1 = clip ? VP_PLAY_Y1 : SCREEN_H;
    const crom_asset_t *asset; u8 strips, tall, s; u16 flip_bit, col_off;
    if (asset_id >= CROM_ASSET_COUNT) return 0u;
    asset = &g_crom_assets[asset_id]; strips = asset->hw_strips; tall = asset->hw_tiles_tall;
    if (strips == 1u && tall == 1u && asset->has_tile_pals == 0u) return stage_1x1_fast(base_slot, asset, sx, sy, pal_ov, hflip, is_hud);
    if (strips == 0u || tall == 0u || tall > STAGED_MAX_TILES_TALL) return 0u;
    if (sx + (s16)asset->logical_w <= x0 || sx >= x1 || sy + (s16)asset->logical_h <= y0 || sy >= y1) return 0u;
    if (is_hud == 0u && (u16)(g_bg_count + g_entity_count + g_hud_used + strips) > NEO_MAX_SPRITES) { g_stats.budget_clamped = 1u; return 0u; }
    if (reserve_scanline_bands(sy, asset->logical_h, strips) == 0u) return 0u;
    flip_bit = (u16)((hflip != 0u) ? 1u : 0u);
    col_off = (hflip != 0u) ? (u16)mulu16((u16)(strips - 1u), (u16)tall) : 0u;
    for (s = 0u; s < strips; s++) {
        u16 slot = (u16)(base_slot + s); hw_slot_cache_t *sp = &g_slots[slot];
        sp->tile0 = (u16)(asset->base_tile + col_off); g_slot_tall[slot] = tall;
        if (pal_ov != 0u || asset->has_tile_pals == 0u) { u8 pal = (pal_ov != 0u) ? pal_ov : asset->palette_slot; sp->attr = (u16)(((u16)pal << 8) | flip_bit); }
        else { u16 tp_off = (u16)(asset->tile_pal_offset + col_off); sp->attr = (u16)(ATTR_MULTIPAL_BIT | ((tp_off & 0x3FFFu) << 1) | flip_bit); }
        sp->scb3 = (s == 0u) ? LSPC_SCB3_VAL(sy, 0u, tall) : (u16)(1u << 6);
        sp->scb4 = (s == 0u) ? LSPC_SCB4_VAL(sx) : 0u;
        col_off = (hflip != 0u) ? (u16)(col_off - tall) : (u16)(col_off + tall);
    }
    return strips;
}

static u8 stage_in_band(u16 asset_id, s16 sx, s16 sy, u8 pal_ov, u8 hflip, u16 *io_cur, u16 max_slot, u8 allow_fg_spill) {
    u8 strips = (asset_id < CROM_ASSET_COUNT) ? g_crom_assets[asset_id].hw_strips : 0u;
    if (strips == 0u) return 0u;
    if ((u16)(*io_cur + strips - 1u) > max_slot) {
        if (allow_fg_spill != 0u && io_cur != &g_fg_cur && (u16)(g_fg_cur + strips - 1u) <= NEO_WORLD_MAX_SLOT) io_cur = &g_fg_cur;
        else { g_stats.budget_clamped = 1u; return 0u; }
    }
    strips = stage_at_exact_slot(*io_cur, asset_id, sx, sy, pal_ov, hflip, 0u);
    if (strips > 0u) { *io_cur = (u16)(*io_cur + strips); g_entity_count = (u16)(g_entity_count + strips); }
    return strips;
}
u8 video_draw_decor(u16 id, s16 sx, s16 sy, u8 hf) { return stage_in_band(id, sx, sy, 0u, hf, &g_decor_cur, NEO_DECOR_MAX_SLOT, 0u); }
void video_stage_fixed_1x1(u16 slot, u16 id, s16 sx, s16 sy) {
    if (slot >= NEO_PUDDLE_FIRST_SLOT && slot <= NEO_PUDDLE_MAX_SLOT && stage_at_exact_slot(slot, id, sx, sy, 0u, 0u, 0u) > 0u) { g_entity_count++; if (slot > g_puddle_high) g_puddle_high = slot; }
}
u8 video_draw_ground(u16 id, s16 sx, s16 sy) { return stage_in_band(id, sx, sy, 0u, 0u, &g_ground_cur, NEO_GROUND_MAX_SLOT, 1u); }
u8 video_draw_loot(u16 id, s16 sx, s16 sy)   { return stage_in_band(id, sx, sy, 0u, 0u, &g_loot_cur, NEO_LOOT_MAX_SLOT, 1u); }
u8 video_draw_shadow(s16 sx, s16 sy)         { return stage_in_band(CROM_ID_FX_SHADOW_OVAL, sx, sy, 0u, 0u, &g_shadow_cur, NEO_SHADOW_MAX_SLOT, 1u); }
u8 video_draw_prop(u16 id, s16 sx, s16 sy, u8 pal, u8 hf) { return stage_in_band(id, sx, sy, pal, hf, &g_prop_cur, NEO_PROP_MAX_SLOT, 1u); }
u8 video_stage_enemy_slot(u8 idx, u16 id, s16 sx, s16 sy, u8 pal, u8 hf) {
    if (idx < NEO_ENEMY_DEDICATED && id < CROM_ASSET_COUNT && g_crom_assets[id].hw_strips <= 3u) {
        u16 bs = (u16)(NEO_ENEMY_FIRST_SLOT + ((u16)idx << 1) + (u16)idx); u8 st = stage_at_exact_slot(bs, id, sx, sy, pal, hf, 0u);
        if (st > 0u) { u16 e = (u16)(bs + st - 1u); g_entity_count = (u16)(g_entity_count + st); if (e > g_enemy_high) g_enemy_high = e; }
        return st;
    }
    return stage_in_band(id, sx, sy, pal, hf, &g_fg_cur, NEO_WORLD_MAX_SLOT, 0u);
}
u8 video_stage_enemy_2x2(u8 idx, u16 id, s16 sx, s16 sy, u8 pal, u8 hf) { return video_stage_enemy_slot(idx, id, sx, sy, pal, hf); }
u8 video_draw_asset_ex(u16 id, s16 sx, s16 sy, u8 pal, u8 hf) { return stage_in_band(id, sx, sy, pal, hf, &g_fg_cur, NEO_WORLD_MAX_SLOT, 0u); }
u8 video_draw_asset(u16 id, s16 sx, s16 sy, u8 pal)           { return stage_in_band(id, sx, sy, pal, 0u, &g_fg_cur, NEO_WORLD_MAX_SLOT, 0u); }
u8 video_draw_hud_asset(u16 id, s16 sx, s16 sy, u8 pal, u8 hf) {
    u8 strips = (id < CROM_ASSET_COUNT) ? g_crom_assets[id].hw_strips : 0u;
    if (strips == 0u || (u16)(g_hud_used + strips) > NEO_HUD_CAPACITY) { if (strips != 0u) g_stats.budget_clamped = 1u; return 0u; }
    strips = stage_at_exact_slot((u16)(NEO_HUD_FIRST_SLOT + g_hud_used), id, sx, sy, pal, hf, 1u); g_hud_used = (u16)(g_hud_used + strips); return strips;
}
void video_present(void) {
    u16 b; u8 peak = 0u;
    for (b = 0u; b < SCAN_BAND_COUNT; b++) if (g_band16_counts[b] > peak) peak = g_band16_counts[b];
    g_stats.bg_sprites = (u8)g_bg_count; g_stats.entity_sprites = (u16)(g_entity_count + g_hud_used);
    g_stats.active_sprites = (u16)(g_bg_count + g_stats.entity_sprites); g_stats.peak_scanline_sprites = peak;
    __asm__ volatile ("" ::: "memory"); g_vblank_commit_ready = 1u; while (g_vblank_commit_ready != 0u) {}
    *REG_WATCHDOGW = 0u; g_stats.bg_dirty_strips = g_vbl_bg_dirty;
    g_prev_decor_cur = g_decor_cur; g_prev_puddle_high = g_puddle_high; g_prev_enemy_high = g_enemy_high;
    g_prev_ground_cur = g_ground_cur; g_prev_loot_cur = g_loot_cur; g_prev_shadow_cur = g_shadow_cur; g_prev_prop_cur = g_prop_cur;
    g_prev_fg_first = g_fg_first; g_prev_fg_cur = g_fg_cur; g_hud_prev_used = g_hud_used; g_stats.vblank_frames = g_vblank_counter;
}
const video_stats_t *video_get_stats(void) { return &g_stats; }
