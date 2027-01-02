/*
 * bg_scroll.c — Moteur Matériel de Scrolling Continu LSPC2 en 21 x 16 Tuiles (Style Shock Troopers)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 *
 * Slots 1..21 réservés exclusivement à la fenêtre glissante toroïdale (21 colonnes x 16 tuiles = 336x256 px) :
 *   - 21 sprites/scanline max sur les 96 du LSPC2 (75 disponibles pour cabanes, ennemis, tirs et HUD).
 *   - Cache différentiel SCB1 strict : tant que (cam_x >> 4) et (cam_y >> 4) n'ont pas changé, 0 mot écrit
 *     dans SCB1 au VBlank (seuls SCB3 et SCB4 sont mis à jour). Lors d'un pas X de 16 px, seule la colonne
 *     entrante (1 slot = 32 mots) est réécrite dans SCB1. Zéro division / modulo CPU (LUT k_mod21).
 */

#include "bg_scroll.h"
#include "tilemap_bg.h"
#include "video.h"
#include "continuous_maps.h"

static const u8 k_mod21[64] = {
     0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u,10u,11u,12u,13u,14u,15u,16u,17u,18u,19u,20u,
     0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u,10u,11u,12u,13u,14u,15u,16u,17u,18u,19u,20u,
     0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u,10u,11u,12u,13u,14u,15u,16u,17u,18u,19u,20u, 0u
};

static const u16 *g_cur_tilemap = &g_biome1_tilemap[0][0];
static const u8  *g_cur_palmap  = &g_biome1_palmap[0][0];
static u8  g_map_w = BIOME1_MAP_W;
static u8  g_map_h = BIOME1_MAP_H;

static u16 __attribute__((aligned(4))) g_col_scb1[BG_SCROLL_COLS][32];
static u16 g_col_scb3[BG_SCROLL_COLS], g_col_scb4[BG_SCROLL_COLS];
static u16 g_col_prev_scb3[BG_SCROLL_COLS], g_col_prev_scb4[BG_SCROLL_COLS];
static s16 g_col_cached_tx[BG_SCROLL_COLS], g_col_cached_ty0[BG_SCROLL_COLS];
static u8  g_col_dirty[BG_SCROLL_COLS], g_col_scb2_ready[BG_SCROLL_COLS], g_col_cached_tall[BG_SCROLL_COLS];
static u8  g_staged_active, g_hud_crop;

void bg_scroll_set_hud_crop(u8 crop_active) {
    g_hud_crop = crop_active;
}

void bg_scroll_invalidate(void) {
    u8 c;
    for (c = 0u; c < BG_SCROLL_COLS; c++) {
        g_col_scb3[c]       = 0u;
        g_col_scb4[c]       = 0u;
        g_col_prev_scb3[c]  = 0u;
        g_col_prev_scb4[c]  = 0u;
        g_col_cached_tx[c]  = -1;
        g_col_cached_ty0[c] = -1;
        g_col_dirty[c]      = 0u;
        g_col_scb2_ready[c] = 0u;
        g_col_cached_tall[c]= 0u;
    }
    g_staged_active = 0u;
}

void bg_scroll_clear_frame(void) {
    g_staged_active = 0u;
}

void bg_scroll_load_biome(u8 biome_0_2) {
    const u8 *src_col;
    u16 backdrop;
    u8 r, c;

    if (biome_0_2 == 1u) {
        g_cur_tilemap = &g_biome2_tilemap[0][0];
        g_cur_palmap  = &g_biome2_palmap[0][0];
        src_col       = &g_biome2_colmap[0][0];
        g_map_w       = BIOME2_MAP_W;
        g_map_h       = BIOME2_MAP_H;
        backdrop      = PAL_BACKDROP_ZONE2_VILLAGE;
    } else if (biome_0_2 == 2u) {
        g_cur_tilemap = &g_biome3_tilemap[0][0];
        g_cur_palmap  = &g_biome3_palmap[0][0];
        src_col       = &g_biome3_colmap[0][0];
        g_map_w       = BIOME3_MAP_W;
        g_map_h       = BIOME3_MAP_H;
        backdrop      = PAL_BACKDROP_ZONE3_TEMPLE;
    } else {
        g_cur_tilemap = &g_biome1_tilemap[0][0];
        g_cur_palmap  = &g_biome1_palmap[0][0];
        src_col       = &g_biome1_colmap[0][0];
        g_map_w       = BIOME1_MAP_W;
        g_map_h       = BIOME1_MAP_H;
        backdrop      = PAL_BACKDROP_ZONE1_CANYON;
    }

    tilemap_bg_init_dims(g_map_w, g_map_h, backdrop);
    for (r = 0u; r < g_map_h; r++) {
        const u8 *row_p = src_col + mulu16((u16)r, (u16)g_map_w);
        for (c = 0u; c < g_map_w; c++) {
            tile_collision_map[r][c] = row_p[c];
        }
    }
    bg_scroll_invalidate();
}

u8 bg_scroll_stage(s16 cam_x, s16 cam_y) {
    u8 seen[BG_SCROLL_COLS];
    s16 tx0, ty0, sy, sx_max, cam_y_hi;
    u16 scb3_val, stride = (u16)g_map_w;
    u8 i, c, active_cols = 0u, tall;

    cam_y_hi = (g_hud_crop != 0u) ? g_zone_cam_max_y
             : ((g_zone_height_px > SCREEN_H) ? (s16)(g_zone_height_px - SCREEN_H) : 0);
    if (cam_x < 0) cam_x = 0; else if (cam_x > g_zone_cam_max_x) cam_x = g_zone_cam_max_x;
    if (cam_y < 0) cam_y = 0; else if (cam_y > cam_y_hi) cam_y = cam_y_hi;

    for (c = 0u; c < BG_SCROLL_COLS; c++) seen[c] = 0u;

    if (g_hud_crop != 0u) {
        s16 wy0 = (s16)(cam_y + VP_PLAY_Y0);
        tx0    = (s16)((cam_x + VP_PLAY_X0) >> 4);
        ty0    = (s16)(wy0 >> 4);
        sy     = (s16)(VP_PLAY_Y0 - (wy0 & 15));
        tall   = BG_SCROLL_CROP_TALL;
        sx_max = VP_PLAY_X1;
    } else {
        tx0    = (s16)(cam_x >> 4);
        ty0    = (s16)(cam_y >> 4);
        sy     = (s16)(-(cam_y & 15));
        tall   = BG_SCROLL_TILES_TALL;
        sx_max = SCREEN_W;
    }
    scb3_val = LSPC_SCB3_VAL(sy, 0u, tall);

    for (i = 0u; i < BG_SCROLL_COLS; i++) {
        s16 tx = (s16)(tx0 + (s16)i);
        s16 sx;
        if (tx >= (s16)g_map_w) break;
        sx = (s16)(((s16)tx << 4) - cam_x);
        if (sx >= sx_max) break;

        c = k_mod21[(u16)tx & 63u];
        seen[c] = 1u;
        active_cols++;
        g_col_scb3[c] = scb3_val;
        g_col_scb4[c] = LSPC_SCB4_VAL(sx);

        /* Cache différentiel SCB1 : ZÉRO reconstruction tant que tx, ty0 et tall n'ont pas changé ! */
        if (g_col_cached_tx[c] != tx || g_col_cached_ty0[c] != ty0 || g_col_cached_tall[c] != tall) {
            u16 *dst = g_col_scb1[c];
            u32 row_off = mulu16((u16)ty0, stride) + (u16)tx;
            u8 t;
            for (t = 0u; t < tall; t++) {
                s16 ty = (s16)(ty0 + (s16)t);
                u16 raw = g_cur_tilemap[row_off];
                u8  pal = g_cur_palmap[row_off];
                *dst++ = (u16)(raw & CMAP_TILE_MASK);
                *dst++ = (u16)(((u16)pal << 8) | (raw >> 15));
                if ((s16)(ty + 1) < (s16)g_map_h) row_off += stride;
            }
            g_col_cached_tx[c]   = tx;
            g_col_cached_ty0[c]  = ty0;
            g_col_cached_tall[c] = tall;
            g_col_dirty[c]       = 1u;
        }
    }

    for (c = 0u; c < BG_SCROLL_COLS; c++) {
        if (seen[c] == 0u) g_col_scb3[c] = 0u;
    }
    g_staged_active = 1u;
    video_reserve_bg_columns_ex(active_cols, sy, tall);
    return active_cols;
}

u8 bg_scroll_commit_vblank(u8 bg_enabled) {
    vu16 * const va = REG_VRAMADDR;
    vu16 * const rw = REG_VRAMRW;
    u8 c, dirty_written = 0u;

    if (bg_enabled == 0u || g_staged_active == 0u) {
        for (c = 0u; c < BG_SCROLL_COLS; c++) {
            if (g_col_prev_scb3[c] != 0u) {
                g_col_prev_scb3[c] = 0u;
                *va = (u16)(ADDR_SCB3 + BG_SCROLL_FIRST_SLOT + c);
                *rw = 0u;
            }
        }
        return 0u;
    }

    for (c = 0u; c < BG_SCROLL_COLS; c++) {
        u16 slot = (u16)(BG_SCROLL_FIRST_SLOT + c);
        u16 scb3 = g_col_scb3[c], scb4;
        if (scb3 == 0u) {
            if (g_col_prev_scb3[c] != 0u) {
                g_col_prev_scb3[c] = 0u;
                *va = (u16)(ADDR_SCB3 + slot);
                *rw = 0u;
            }
            continue;
        }
        if (__builtin_expect(g_col_dirty[c] != 0u, 0)) {
            const u16 *p = g_col_scb1[c];
            u8 k, pairs = g_col_cached_tall[c];
            *va = (u16)(ADDR_SCB1 + (slot << 6));
            for (k = pairs; k >= 2u; k = (u8)(k - 2u)) {
                *rw = *p++; *rw = *p++; *rw = *p++; *rw = *p++;
            }
            if (k != 0u) { *rw = *p++; *rw = *p++; }
            if (g_col_scb2_ready[c] == 0u) {
                *va = (u16)(ADDR_SCB2 + slot);
                *rw = 0x0FFFu;
                g_col_scb2_ready[c] = 1u;
            }
            g_col_dirty[c] = 0u;
            dirty_written++;
        }
        if (g_col_prev_scb3[c] != scb3) {
            g_col_prev_scb3[c] = scb3;
            *va = (u16)(ADDR_SCB3 + slot);
            *rw = scb3;
        }
        scb4 = g_col_scb4[c];
        if (g_col_prev_scb4[c] != scb4) {
            g_col_prev_scb4[c] = scb4;
            *va = (u16)(ADDR_SCB4 + slot);
            *rw = scb4;
        }
    }
    return dirty_written;
}
