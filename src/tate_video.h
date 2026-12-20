/*
 * tate_video.h — TATE (224x320 vertical -> 320x224 LSPC2) Video, Ring-Buffer BG & Sprite Engine
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#ifndef HUNTER_TATE_VIDEO_H
#define HUNTER_TATE_VIDEO_H

#include <ngdevkit/neogeo.h>

/* Logical vertical TATE playfield dimensions (origin top-left) */
#define TATE_WIDTH                  224
#define TATE_HEIGHT                 320

/* Physical Neo Geo LSPC2 horizontal framebuffer dimensions */
#define HW_WIDTH                    320
#define HW_HEIGHT                   224

/*
 * LSPC2 Hardware Sprite Partitioning (Jalon 2 specification):
 *   - HX maps to logical Y (`ly`, 320 px -> 21 strips * 16 px = 336 px ring buffer)
 *   - HY maps to logical X (`lx`, 224 px -> 15 tiles  * 16 px = 240 px strip height)
 *   - Background uses strictly 21 hardware sprites (IDs 1..21, <= 22 max budget)
 *   - Guard sprites 22..23 remain cleared (height=0)
 *   - Entities exclusively use sprites 24..380 (357 hardware sprites)
 */
#define NEO_BG_FIRST_SPRITE         1u
#define NEO_BG_STRIP_COUNT          21u
#define NEO_BG_TILES_PER_STRIP      15u
#define NEO_BG_MAX_BUDGET           22u
#define NEO_FIRST_ENTITY_SPRITE     24u
#define NEO_MAX_SPRITES             380u
#define NEO_MAX_ENTITY_STRIPS       (NEO_MAX_SPRITES - NEO_FIRST_ENTITY_SPRITE + 1u)
#define NEO_MAX_SCANLINE_SPRITES    96u

/* TATE (224x320) -> LSPC2 Hardware (320x224) projection macros */
#define TATE_TO_HW_X(ly, log_h)     ((s16)(HW_WIDTH - (s16)(ly) - (s16)(log_h)))
#define TATE_TO_HW_Y(lx)            ((s16)(lx))

/* Neo Geo LSPC2 SCB3 Y-position encoding (496 - hy in 9-bit space, shifted << 7) */
#define LSPC_SCB3_VAL(hy, sticky, height_tiles) \
    ((u16)(((((u16)(496 - (s16)(hy))) & 0x01FFu) << 7) | (((u16)(sticky) & 1u) << 6) | ((u16)(height_tiles) & 0x3Fu)))

/* Neo Geo LSPC2 SCB4 X-position encoding (9-bit hx shifted << 7) */
#define LSPC_SCB4_VAL(hx) \
    ((u16)((((u16)(s16)(hx)) & 0x01FFu) << 7))

/* TATE FIX layer (28x40 logical tiles) -> VRAM address (40x28 visible inside 40x32 map) */
#define TATE_FIX_COLS               28u
#define TATE_FIX_ROWS               40u
#define TATE_FIX_TO_HW_COL(ty)      ((u16)(39u - (u16)(ty)))
#define TATE_FIX_TO_HW_ROW(tx)      ((u16)(2u + (u16)(tx)))
#define TATE_FIX_VRAM_ADDR(tx, ty)  ((u16)(ADDR_FIXMAP + (TATE_FIX_TO_HW_COL(ty) << 5) + TATE_FIX_TO_HW_ROW(tx)))

/* Per-frame LSPC2 hardware telemetry */
typedef struct {
    u32 vblank_frames;
    u16 active_sprites;         /* Total BG (21) + active entity strips */
    u16 entity_sprites;         /* Active entity strips (in slots 24..380) */
    u8  bg_sprites;             /* Background hardware sprites (constant 21 <= 22) */
    u8  bg_dirty_strips;        /* Number of BG strips streamed into SCB1 this frame */
    u8  peak_scanline_sprites;  /* Max sprites on any hardware scanline (< 96) */
    u8  budget_clamped;
} tate_video_stats_t;

void tate_video_init(void);
void tate_video_begin_frame(void);
void tate_video_set_bg_enabled(u8 enabled);

/*
 * Stream newly uncovered rows/columns of the 64x64 world_map into the 21-sprite
 * sticky circular buffer (RAM staging only; flushed to SCB1..SCB4 inside VBlank).
 */
void tate_video_scroll_bg(s16 cam_x, s16 cam_y);

/*
 * Stage a pre-rotated CROM entity sprite at logical screen coordinates (lx, ly).
 * Pass pal_override = 0 to use the asset's default quantized palette slot.
 */
u8 tate_video_draw_asset(u8 asset_id, s16 lx, s16 ly, u8 pal_override);

#define PAL_MODE_DAY        0u
#define PAL_MODE_THERMAL    1u
#define PAL_MODE_NIGHTFALL  2u
#define PAL_MODE_WHITEOUT   3u

void tate_video_set_thermal_flash(u8 mode);
void tate_video_present(void);
const tate_video_stats_t *tate_video_get_stats(void);

#endif /* HUNTER_TATE_VIDEO_H */
