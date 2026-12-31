/*
 * video.h — Pipeline LSPC2 @ 60 FPS : Bandes Stables Sans Décalage & Cache Différentiel SCB1/SCB2
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_VIDEO_H
#define HUNTER_VIDEO_H

#include "neogeo_hw.h"

#define SCREEN_W                    320
#define SCREEN_H                    224

/*
 * Partitionnement matériel LSPC2 sans thrashing SCB1 ni balayage de trous :
 *   Slots 1..64    : Murs de Palmiers Fixes (16 buckets persistants de 4 colonnes = 0 overflow !)
 *   Slots 65..80   : 16 Mares de Sang 16x16 persistantes (1 colonne LSPC2 par mare)
 *   Slots 81..98   : Sol / Décors plats / Pont / Épaves
 *   Slots 99..122  : Plaques Militaires / Trophées / Sacoches C4 (1x1 stable)
 *   Slots 123..162 : Ombres ovales 16x16 (tuile constante = 0 réécriture SCB1 !)
 *   Slots 163..180 : Caisses, Pièges, Cages d'Otages & Villageois
 *   Slots 181..252 : 36 Paires 2x2 dédiées aux Ennemis idx 0..35 (0 décalage inter-slots !)
 *   Slots 253..299 : Boss, Joueur, Projectiles Joueur, Geysers & Explosions (81..299 en Menus UI)
 *   Slots 300..360 : Widgets exclusifs du HUD (portrait photo, rack 6 armes, radar, flèche 16x16)
 */
#define NEO_WALL_FIRST_SLOT         1u
#define NEO_WALL_MAX_SLOT           64u
#define NEO_WALL_BUCKETS            16u

#define NEO_PUDDLE_FIRST_SLOT       65u
#define NEO_PUDDLE_MAX_SLOT         80u

#define NEO_GROUND_FIRST_SLOT       81u
#define NEO_GROUND_MAX_SLOT         98u

#define NEO_LOOT_FIRST_SLOT         99u
#define NEO_LOOT_MAX_SLOT           122u

#define NEO_SHADOW_FIRST_SLOT       123u
#define NEO_SHADOW_MAX_SLOT         162u

#define NEO_PROP_FIRST_SLOT         163u
#define NEO_PROP_MAX_SLOT           180u

#define NEO_ENEMY_FIRST_SLOT        181u
#define NEO_ENEMY_DEDICATED         36u
#define NEO_ENEMY_MAX_SLOT          252u

#define NEO_FG_FIRST_SLOT           253u
#define NEO_WORLD_FIRST_SLOT        81u
#define NEO_WORLD_MAX_SLOT          299u
#define NEO_WORLD_CAPACITY          219u

#define NEO_HUD_FIRST_SLOT          300u
#define NEO_HUD_MAX_SLOT            360u
#define NEO_HUD_CAPACITY            61u

#define NEO_MAX_SPRITES             299u
#define NEO_MAX_SCANLINE_SPRITES    79u

#define PAL_INVULN_TINT             34u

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

void video_stage_fixed_wall(u16 base_slot_1_48, u16 asset_id, s16 sx, s16 sy);
void video_stage_fixed_1x1(u16 slot_49_64, u16 asset_id, s16 sx, s16 sy);
u8   video_draw_ground(u16 asset_id, s16 sx, s16 sy);
u8   video_draw_loot(u16 asset_id, s16 sx, s16 sy);
u8   video_draw_shadow(s16 sx, s16 sy);
u8   video_draw_prop(u16 asset_id, s16 sx, s16 sy, u8 pal_override, u8 hflip);
u8   video_stage_enemy_2x2(u8 enemy_idx, u16 asset_id, s16 sx, s16 sy, u8 pal_override, u8 hflip);

u8   video_draw_asset_ex(u16 asset_id, s16 sx, s16 sy, u8 pal_override, u8 hflip);
u8   video_draw_asset(u16 asset_id, s16 sx, s16 sy, u8 pal_override);
u8   video_draw_hud_asset(u16 asset_id, s16 sx, s16 sy, u8 pal_override, u8 hflip);
void video_discard_hud_sprites(void);
void video_discard_world_and_hud(void);
void video_purge_all_sprites_and_cache(void);

#define PAL_BELLEVUE_URL    80u
#define PAL_LOGO_HUNTER     81u
#define PAL_SEL_CURSOR      82u
#define PAL_BUNKER_URL      91u

#define PAL_MODE_DAY        0u
#define PAL_MODE_THERMAL    1u
#define PAL_MODE_NIGHTFALL  2u
#define PAL_MODE_WHITEOUT   3u

extern volatile u16 g_vbl_ticks;

void video_set_pal_highlight(u8 slot, u8 active);
void video_set_master_fade(u8 level_0_16);
void video_set_slot_fade(u8 slot, u8 level_0_16);
void video_set_thermal_flash(u8 mode);
void video_present(void);
const video_stats_t *video_get_stats(void);

#endif /* HUNTER_VIDEO_H */
