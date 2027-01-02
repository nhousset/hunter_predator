/*
 * video.h — Pipeline LSPC2 @ 60 FPS : Fond Continu [1..21], Props Décor [22..75] & Cache SCB1/SCB2
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_VIDEO_H
#define HUNTER_VIDEO_H

#include "neogeo_hw.h"

#define SCREEN_W                    320
#define SCREEN_H                    224

/* Fenêtre active de Gameplay masquée par le cadre FIX opaque Haut(40px)/Bas(32px)/Bords(8px) : -35.5% surface */
#define VP_PLAY_X0                  8
#define VP_PLAY_Y0                  40
#define VP_PLAY_X1                  312
#define VP_PLAY_Y1                  192
#define VP_PLAY_W                   304
#define VP_PLAY_H                   152

/*
 * Partitionnement matériel LSPC2 style Shock Troopers (< 80 / 96 sprites/scanline, < 300 actifs) :
 *   Slots 1..21    : Fond Continu LSPC2 (20x11 tuiles en jeu / 21x16 en cut-scene, 0 écriture SCB1 intra-tuile)
 *   Slots 22..75   : Props de Décor en Sprites (cabanes 64x64, palissades bambou, sacs de sable, palmiers, totems)
 *   Slots 76..91   : 16 Mares de Sang 16x16 persistantes (1 colonne LSPC2 fixe par mare)
 *   Slots 92..110  : Décors plats secondaires / Épaves / Pièges au sol
 *   Slots 111..134 : Plaques Militaires / Médailles / Trophées / Sacoches C4 (1x1 stable)
 *   Slots 135..166 : Ombres ovales 16x16 (tuile constante = 0 réécriture SCB1 !)
 *   Slots 167..186 : Caisses destructibles, Barricade Nord, Cages d'Otages SOS & Villageois
 *   Slots 187..246 : 20 Triplets 3x3 dédiés aux Ennemis 32x48 / 48x48 idx 0..19 (0 décalage inter-slots !)
 *   Slots 247..299 : Boss Elder 48x48, Joueur 32x48, Projectiles, Geysers & Explosions (76..299 en UI)
 *   Slots 300..360 : Widgets exclusifs du HUD (portrait photo, 4 mini-icônes 16x16, jauge plaques, otage, radar)
 */
#define NEO_BG_FIRST_SLOT           1u
#define NEO_BG_MAX_SLOT             21u

#define NEO_DECOR_FIRST_SLOT        22u
#define NEO_DECOR_MAX_SLOT          75u

#define NEO_PUDDLE_FIRST_SLOT       76u
#define NEO_PUDDLE_MAX_SLOT         91u

#define NEO_GROUND_FIRST_SLOT       92u
#define NEO_GROUND_MAX_SLOT         110u

#define NEO_LOOT_FIRST_SLOT         111u
#define NEO_LOOT_MAX_SLOT           134u

#define NEO_SHADOW_FIRST_SLOT       135u
#define NEO_SHADOW_MAX_SLOT         166u

#define NEO_PROP_FIRST_SLOT         167u
#define NEO_PROP_MAX_SLOT           186u

#define NEO_ENEMY_FIRST_SLOT        187u
#define NEO_ENEMY_DEDICATED         20u
#define NEO_ENEMY_MAX_SLOT          246u

#define NEO_FG_FIRST_SLOT           247u
#define NEO_WORLD_FIRST_SLOT        76u
#define NEO_WORLD_MAX_SLOT          299u
#define NEO_WORLD_CAPACITY          224u

#define NEO_HUD_FIRST_SLOT          300u
#define NEO_HUD_MAX_SLOT            360u
#define NEO_HUD_CAPACITY            61u

#define NEO_MAX_SPRITES             299u
#define NEO_MAX_SCANLINE_SPRITES    79u

/* Couleurs Backdrop RGB555 de secours (100 % couvertes par la carte continue en jeu) */
#define PAL_BACKDROP_ZONE1_CANYON   0x2C85u
#define PAL_BACKDROP_ZONE2_VILLAGE  0x4442u
#define PAL_BACKDROP_ZONE3_TEMPLE   0x4232u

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
void video_set_hud_viewport(u8 active);
u8   video_is_hud_viewport(void);
void video_set_biome_backdrop(u16 ng_color);
u16  video_get_biome_backdrop(void);
void video_invalidate_bg_cache(void);
void video_scroll_bg(s16 cam_x, s16 cam_y);
void video_reserve_bg_columns(u8 active_cols);
void video_reserve_bg_columns_ex(u8 active_cols, s16 sy, u8 tiles_tall);

u8   video_draw_decor(u16 asset_id, s16 sx, s16 sy, u8 hflip);
void video_stage_fixed_1x1(u16 slot_76_91, u16 asset_id, s16 sx, s16 sy);
u8   video_draw_ground(u16 asset_id, s16 sx, s16 sy);
u8   video_draw_loot(u16 asset_id, s16 sx, s16 sy);
u8   video_draw_shadow(s16 sx, s16 sy);
u8   video_draw_prop(u16 asset_id, s16 sx, s16 sy, u8 pal_override, u8 hflip);
u8   video_stage_enemy_slot(u8 enemy_idx, u16 asset_id, s16 sx, s16 sy, u8 pal_override, u8 hflip);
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
