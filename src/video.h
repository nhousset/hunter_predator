/*
 * video.h — Native 4:3 Horizontal (320x224) Multi-Palette LSPC2 Video & 21-Column BG Engine
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_VIDEO_H
#define HUNTER_VIDEO_H

#include "neogeo_hw.h"

#define SCREEN_W                    320
#define SCREEN_H                    224

#define NEO_BG_FIRST_SPRITE         1u
#define NEO_BG_STRIP_COUNT          21u
#define NEO_BG_TILES_PER_STRIP      15u
#define NEO_FIRST_ENTITY_SPRITE     24u
#define NEO_MAX_SPRITES             379u
#define NEO_MAX_ENTITY_STRIPS       (NEO_MAX_SPRITES - NEO_FIRST_ENTITY_SPRITE + 1u)
#define NEO_MAX_SCANLINE_SPRITES    95u

#define LSPC_SCB3_VAL(hy, sticky, height_tiles) \
    ((u16)(((((u16)(496 - (s16)(hy))) & 0x01FFu) << 7) | (((u16)(sticky) & 1u) << 6) | ((u16)(height_tiles) & 0x3Fu)))

#define LSPC_SCB4_VAL(hx) \
    ((u16)((((u16)(s16)(hx)) & 0x01FFu) << 7))

#define FIX_COLS                    40u
#define FIX_ROWS                    28u
#define FIX_VRAM_ADDR(tx, ty)       ((u16)(ADDR_FIXMAP + (((u16)(tx)) << 5) + (u16)(2u + (u16)(ty))))

typedef struct {
    u32 vblank_frames;
    u16 active_sprites;
    u16 entity_sprites;
    u8  bg_sprites;
    u8  bg_dirty_strips;
    u8  peak_scanline_sprites;
    u8  budget_clamped;
} video_stats_t;

void video_init(void);
void video_begin_frame(void);
void video_set_bg_enabled(u8 enabled);
void video_invalidate_bg_cache(void);
void video_scroll_bg(s16 cam_x, s16 cam_y);

u8   video_draw_asset_ex(u16 asset_id, s16 sx, s16 sy, u8 pal_override, u8 hflip);
u8   video_draw_asset(u16 asset_id, s16 sx, s16 sy, u8 pal_override);
u8   video_draw_hud_asset(u16 asset_id, s16 sx, s16 sy, u8 pal_override, u8 hflip);

void video_set_pal_highlight(u8 slot, u8 active);

#define PAL_MODE_DAY        0u
#define PAL_MODE_THERMAL    1u
#define PAL_MODE_NIGHTFALL  2u
#define PAL_MODE_WHITEOUT   3u

void video_set_thermal_flash(u8 mode);
void video_present(void);
const video_stats_t *video_get_stats(void);

#endif /* HUNTER_VIDEO_H */
