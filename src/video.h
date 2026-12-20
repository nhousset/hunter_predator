/*
 * video.h — Native 4:3 Horizontal (320x224) LSPC2 Video, 21-Column Ring-Buffer BG & Sprite Engine
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#ifndef HUNTER_VIDEO_H
#define HUNTER_VIDEO_H

#include "neogeo_hw.h"

/* Native 4:3 horizontal Neo Geo LSPC2 playfield & framebuffer dimensions */
#define SCREEN_W                    320
#define SCREEN_H                    224

/*
 * Native LSPC2 Background Ring-Buffer Partitioning (.antigravityrules section 1):
 *   - 21 vertical LSPC2 sprite columns (21 * 16 = 336 px width -> covers 320 px + fine X scroll)
 *   - Each sprite column is 15 tiles tall (15 * 16 = 240 px height -> covers 224 px + fine Y scroll)
 *   - Background uses strictly 21 hardware sprites (IDs 1..21) and 21 sprites/scanline
 *   - Guard sprites 22..23 remain cleared (height = 0)
 *   - Entities & UI panels use sprites 24..380 (357 hardware sprites)
 */
#define NEO_BG_FIRST_SPRITE         1u
#define NEO_BG_STRIP_COUNT          21u
#define NEO_BG_TILES_PER_STRIP      15u
#define NEO_FIRST_ENTITY_SPRITE     24u
#define NEO_MAX_SPRITES             379u
#define NEO_MAX_ENTITY_STRIPS       (NEO_MAX_SPRITES - NEO_FIRST_ENTITY_SPRITE + 1u)
#define NEO_MAX_SCANLINE_SPRITES    95u

/* Neo Geo LSPC2 SCB3 Y-position encoding (496 - hy in 9-bit space, shifted << 7) */
#define LSPC_SCB3_VAL(hy, sticky, height_tiles) \
    ((u16)(((((u16)(496 - (s16)(hy))) & 0x01FFu) << 7) | (((u16)(sticky) & 1u) << 6) | ((u16)(height_tiles) & 0x3Fu)))

/* Neo Geo LSPC2 SCB4 X-position encoding (9-bit hx shifted << 7) */
#define LSPC_SCB4_VAL(hx) \
    ((u16)((((u16)(s16)(hx)) & 0x01FFu) << 7))

/* Native horizontal FIX layer (40x28 tiles of 8x8 -> 320x224 inside 40x32 FIXMAP) */
#define FIX_COLS                    40u
#define FIX_ROWS                    28u
#define FIX_VRAM_ADDR(tx, ty)       ((u16)(ADDR_FIXMAP + (((u16)(tx)) << 5) + (u16)(2u + (u16)(ty))))

/* Per-frame LSPC2 hardware telemetry */
typedef struct {
    u32 vblank_frames;
    u16 active_sprites;         /* Total BG (21) + active entity strips (< 380) */
    u16 entity_sprites;         /* Active entity strips (in slots 24..380) */
    u8  bg_sprites;             /* Background hardware sprites (constant 21) */
    u8  bg_dirty_strips;        /* Number of BG columns streamed into SCB1 this frame */
    u8  peak_scanline_sprites;  /* Max sprites on any hardware scanline (< 96) */
    u8  budget_clamped;
} video_stats_t;

void video_init(void);
void video_begin_frame(void);
void video_set_bg_enabled(u8 enabled);

/* Stream 64x64 world_map into the 21-column x 15-tile native LSPC2 circular ring buffer */
void video_scroll_bg(s16 cam_x, s16 cam_y);

/* Stage an upright horizontal CROM sprite at screen coordinates (sx, sy) with optional H-flip */
u8   video_draw_asset_ex(u16 asset_id, s16 sx, s16 sy, u8 pal_override, u8 hflip);
u8   video_draw_asset(u16 asset_id, s16 sx, s16 sy, u8 pal_override);

/* Highlight / restore a palette slot dynamically in VBlank (used for How-To-Play & Thermal FX) */
void video_set_pal_highlight(u8 slot, u8 active);

#define PAL_MODE_DAY        0u
#define PAL_MODE_THERMAL    1u
#define PAL_MODE_NIGHTFALL  2u
#define PAL_MODE_WHITEOUT   3u

void video_set_thermal_flash(u8 mode);
void video_present(void);
const video_stats_t *video_get_stats(void);

#endif /* HUNTER_VIDEO_H */
