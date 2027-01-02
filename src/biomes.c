/*
 * biomes.c — Composition des Props Sprites [slots 22..75] par-dessus les 3 Grandes Cartes Continues
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 *
 * Par-dessus les 3 cartes peintes continues (slots 1..21 via bg_scroll.c) :
 *   - Biome 1 (640x960)  : 10 palmiers isolés sur les replats, rochers/caisses aux abords des 2 ponts
 *                          suspendus obliques, barricades de sacs de sable devant l'escalier & Tunnel Nord.
 *   - Biome 2 (768x1024) : 9 Cabanes 64x64 sur les 3 grandes esplanades dégagées (0 blocage des 2 ponts
 *                          ni de la route pavée), cours semi-labyrinthiques en palissades bambou/clôtures/
 *                          sacs de sable/bidons/caisses abritant les 3/5/7/9 cages SOS + Porte Nord.
 *   - Biome 3 (640x960)  : Totems tribaux, obélisques/braseros & rochers autour de l'arène circulaire
 *                          gravée devant la Tête Monumentale (100% Predators PV x2.5 + Boss Elder).
 */

#include "biomes.h"
#include "bg_scroll.h"
#include "tilemap_bg.h"
#include "hostages.h"
#include "video.h"
#include "crom_assets.h"

enum {
    DK_HUT_STILT = 0u,
    DK_HUT_TIN,
    DK_HUT_PORCH,
    DK_PALISADE_H,
    DK_PALISADE_C,
    DK_PALISADE_GAP,
    DK_FENCE_H,
    DK_SBAG_H,
    DK_SBAG_L,
    DK_CRATES_WOOD,
    DK_CRATES_AMMO,
    DK_DRUMS,
    DK_PALM_0,
    DK_PALM_1,
    DK_PALM_TWIN,
    DK_BOULDER,
    DK_BOULDER_SM,
    DK_TOTEM_0,
    DK_TOTEM_1,
    DK_OBELISK,
    DK_SKULLS,
    DK_COUNT
};

typedef struct {
    s16 wx, wy;       /* Point d'ancrage au sol (pied centré du sprite) */
    u8  kind, hflip;
    u8  col_tw, col_th; /* Empreinte solide en tuiles 16x16 au pied (0 = purement visuel sur falaise) */
} biome_decor_t;

static u8 g_cur_zone   = BIOME_ZONE1_CANYON;
static u8 g_cur_preset = 0u;

/* Table triée par wy croissant (ordre du peintre Y haut -> bas, cache SCB1 stable en slots 22..75) */
static const biome_decor_t k_z1_decor[] = {
    { 304, 168, DK_PALM_0,      0u, 0u, 0u },
    { 488, 176, DK_PALM_1,      1u, 0u, 0u },
    { 320, 212, DK_SBAG_H,      0u, 2u, 1u },
    { 448, 212, DK_SBAG_H,      1u, 2u, 1u },
    { 192, 288, DK_PALM_TWIN,   0u, 0u, 0u },
    { 264, 304, DK_SBAG_L,      0u, 2u, 1u },
    { 480, 312, DK_PALM_0,      1u, 0u, 0u },
    { 208, 368, DK_PALM_1,      0u, 1u, 1u },
    { 352, 412, DK_CRATES_AMMO, 0u, 2u, 1u },
    { 504, 424, DK_PALM_0,      1u, 0u, 0u },
    { 120, 560, DK_PALM_TWIN,   0u, 0u, 0u },
    { 224, 576, DK_CRATES_WOOD, 0u, 2u, 1u },
    { 272, 592, DK_BOULDER_SM,  0u, 1u, 1u },
    { 392, 624, DK_CRATES_AMMO, 0u, 2u, 1u },
    { 432, 656, DK_PALM_1,      1u, 1u, 1u },
    { 184, 768, DK_PALM_0,      0u, 0u, 0u },
    { 416, 784, DK_BOULDER,     0u, 2u, 1u },
    { 456, 832, DK_PALM_TWIN,   1u, 0u, 0u }
};

/* Biome 2 (768x1024) : 9 Cabanes 64x64 + Labyrinthe de Palissades/Clôtures/Sacs sur les 3 Esplanades ! */
static const biome_decor_t k_z2_decor[] = {
    /* Esplanade Centre-Haut (devant la Porte Fortifiée Nord wx=384, wy=128) */
    { 312, 208, DK_SBAG_H,       0u, 3u, 1u },
    { 456, 208, DK_SBAG_H,       1u, 3u, 1u },
    { 240, 240, DK_HUT_STILT,    0u, 3u, 3u }, /* Cabane 1 */
    { 528, 240, DK_HUT_PORCH,    1u, 3u, 3u }, /* Cabane 2 */
    { 480, 304, DK_PALISADE_H,   0u, 3u, 1u },
    { 576, 304, DK_DRUMS,        0u, 2u, 1u },
    { 256, 328, DK_HUT_TIN,      0u, 3u, 3u }, /* Cabane 3 */
    /* Esplanade Gauche (wx=80..304, wy=352..584) & Esplanade Droite (wx=448..688, wy=352..608) */
    { 184, 384, DK_PALISADE_H,   0u, 3u, 1u },
    { 580, 384, DK_PALISADE_C,   0u, 3u, 1u },
    { 512, 392, DK_HUT_STILT,    0u, 3u, 3u }, /* Cabane 4 */
    { 112, 400, DK_HUT_PORCH,    0u, 3u, 3u }, /* Cabane 5 */
    { 648, 416, DK_HUT_TIN,      1u, 3u, 3u }, /* Cabane 6 */
    { 256, 424, DK_HUT_TIN,      0u, 3u, 3u }, /* Cabane 7 */
    { 456, 432, DK_DRUMS,        0u, 2u, 1u },
    { 184, 472, DK_FENCE_H,      0u, 3u, 1u },
    { 568, 488, DK_PALISADE_GAP, 0u, 3u, 1u },
    { 112, 512, DK_HUT_STILT,    0u, 3u, 3u }, /* Cabane 8 */
    { 272, 528, DK_SBAG_L,       0u, 2u, 1u },
    { 480, 544, DK_SBAG_H,       0u, 3u, 1u },
    { 648, 544, DK_HUT_PORCH,    1u, 3u, 3u }, /* Cabane 9 */
    { 144, 560, DK_CRATES_WOOD,  0u, 2u, 1u },
    { 608, 584, DK_CRATES_AMMO,  0u, 2u, 1u }
};

/* Biome 3 (640x960) : Totems tribaux, stèles gravées, caisses abandonnées & rochers autour de l'Arène */
static const biome_decor_t k_z3_decor[] = {
    { 184, 200, DK_TOTEM_0,     0u, 1u, 1u },
    { 456, 200, DK_TOTEM_1,     0u, 1u, 1u },
    { 192, 264, DK_OBELISK,     0u, 2u, 1u },
    { 448, 264, DK_SKULLS,      0u, 2u, 1u },
    { 176, 384, DK_SKULLS,      0u, 1u, 1u },
    { 464, 384, DK_OBELISK,     1u, 1u, 1u },
    { 144, 544, DK_TOTEM_1,     0u, 1u, 1u },
    { 496, 544, DK_TOTEM_0,     0u, 1u, 1u },
    { 168, 592, DK_CRATES_AMMO, 0u, 2u, 1u },
    { 472, 592, DK_BOULDER_SM,  1u, 1u, 1u },
    { 232, 736, DK_SKULLS,      0u, 1u, 1u },
    { 408, 784, DK_CRATES_WOOD, 0u, 2u, 1u }
};

static u16 decor_kind_to_asset(u8 kind) {
    static const u16 k_lut[DK_COUNT] = {
        CROM_ID_Z2_HUT_STILT, CROM_ID_Z2_HUT_TIN, CROM_ID_Z2_HUT_PORCH,
        CROM_ID_Z2_PALISADE_H, CROM_ID_Z2_PALISADE_C, CROM_ID_Z2_PALISADE_GAP,
        CROM_ID_Z2_FENCE_H, CROM_ID_Z2_SBAG_H, CROM_ID_Z2_SBAG_L,
        CROM_ID_Z2_CRATES_WOOD, CROM_ID_Z2_CRATES_AMMO, CROM_ID_Z2_DRUMS,
        CROM_ID_Z1_PALM_0, CROM_ID_Z1_PALM_1, CROM_ID_Z1_PALM_TWIN,
        CROM_ID_Z1_BOULDER, CROM_ID_Z1_BOULDER_SM,
        CROM_ID_Z3_TOTEM_0, CROM_ID_Z3_TOTEM_1, CROM_ID_Z3_OBELISK, CROM_ID_Z3_SKULLS
    };
    return (kind < DK_COUNT) ? k_lut[kind] : CROM_ID_Z1_BOULDER_SM;
}

static const biome_decor_t *get_zone_decor_table(u8 zone, u8 *out_count) {
    if (zone == BIOME_ZONE1_CANYON) {
        *out_count = (u8)(sizeof(k_z1_decor) / sizeof(k_z1_decor[0]));
        return k_z1_decor;
    }
    if (zone == BIOME_ZONE2_VILLAGE) {
        *out_count = (u8)(sizeof(k_z2_decor) / sizeof(k_z2_decor[0]));
        return k_z2_decor;
    }
    *out_count = (u8)(sizeof(k_z3_decor) / sizeof(k_z3_decor[0]));
    return k_z3_decor;
}

static void stamp_decor_collisions(u8 zone) {
    u8 count = 0u, i;
    const biome_decor_t *tbl = get_zone_decor_table(zone, &count);
    for (i = 0u; i < count; i++) {
        const biome_decor_t *d = &tbl[i];
        if (d->col_tw > 0u && d->col_th > 0u) {
            s16 tx0 = (s16)(((s16)(d->wx >> 4)) - (s16)(d->col_tw >> 1));
            s16 ty0 = (s16)(((s16)(d->wy >> 4)) - (s16)d->col_th);
            if (tx0 < 0) tx0 = 0;
            if (ty0 < 0) ty0 = 0;
            tilemap_bg_fill_coll_rect_16((u8)tx0, (u8)ty0, d->col_tw, d->col_th, COLL_WALL);
        }
    }
}

void biomes_render_decor_props(s16 cam_x, s16 cam_y) {
    u8 count = 0u, i;
    const biome_decor_t *tbl = get_zone_decor_table(g_cur_zone, &count);
    for (i = 0u; i < count; i++) {
        const biome_decor_t *d = &tbl[i];
        u16 aid = decor_kind_to_asset(d->kind);
        const crom_asset_t *a = &g_crom_assets[aid];
        s16 sx = (s16)(d->wx - cam_x - ((s16)a->logical_w >> 1));
        s16 sy = (s16)(d->wy - cam_y - (s16)a->logical_h);
        if (video_is_hud_viewport() != 0u) {
            if (sx + (s16)a->logical_w <= VP_PLAY_X0 || sx >= VP_PLAY_X1 ||
                sy + (s16)a->logical_h <= VP_PLAY_Y0 || sy >= VP_PLAY_Y1) continue;
        } else if (sx + (s16)a->logical_w <= 0 || sx >= SCREEN_W ||
                   sy + (s16)a->logical_h <= 0 || sy >= SCREEN_H) continue;
        (void)video_draw_decor(aid, sx, sy, d->hflip);
    }
}

u8 biomes_get_current_zone(void)      { return g_cur_zone; }
u8 biomes_get_preset(void)            { return g_cur_preset; }
u8 biomes_is_pure_predator_zone(void) { return (u8)(g_cur_zone == BIOME_ZONE3_SANCTUARY); }
u8 biomes_zone_has_hostages(void)     { return (u8)(g_cur_zone == BIOME_ZONE2_VILLAGE); }

u8 biomes_get_enemy_cap(void) {
    if (g_cur_zone == BIOME_ZONE1_CANYON)  return 10u; /* 8..12 éclaireurs max (~60 FPS)     */
    if (g_cur_zone == BIOME_ZONE2_VILLAGE) return 12u; /* 10..15 soldats/officiers max       */
    return 10u;                                        /* 8..12 Predators d'élite (PV x2.5)  */
}

void biomes_build_zone(u8 zone_0_2, u8 preset_seed, dungeon_info_t *out_info) {
    g_cur_zone   = (zone_0_2 < BIOME_COUNT) ? zone_0_2 : BIOME_ZONE1_CANYON;
    g_cur_preset = (u8)(preset_seed & 1u);
    out_info->bridge_is_trunk = 0u;
    out_info->bfs_verified    = 1u;

    bg_scroll_load_biome(g_cur_zone);
    stamp_decor_collisions(g_cur_zone);

    if (g_cur_zone == BIOME_ZONE1_CANYON) {
        out_info->spawn_x   = 304; out_info->spawn_y   = 896;
        out_info->bridge_x  = 416; out_info->bridge_y  = 128; /* Ouverture noire du Tunnel Arqué Nord */
        out_info->boss_x    = 416; out_info->boss_y    = 128;
        out_info->heli_lz_x = 416; out_info->heli_lz_y = 128;
        out_info->arena_cx[0] = 320; out_info->arena_cy[0] = 768;
        out_info->arena_cx[1] = 192; out_info->arena_cy[1] = 640;
        out_info->arena_cx[2] = 336; out_info->arena_cy[2] = 624;
        out_info->arena_cx[3] = 288; out_info->arena_cy[3] = 384;
        out_info->arena_cx[4] = 368; out_info->arena_cy[4] = 336;
        out_info->arena_cx[5] = 384; out_info->arena_cy[5] = 192;
    } else if (g_cur_zone == BIOME_ZONE2_VILLAGE) {
        out_info->spawn_x   = 376; out_info->spawn_y   = 952;
        out_info->bridge_x  = 384; out_info->bridge_y  = 128; /* Porte Fortifiée Nord + Barricade Rouge */
        out_info->boss_x    = 384; out_info->boss_y    = 112;
        out_info->heli_lz_x = 384; out_info->heli_lz_y = 112;
        out_info->arena_cx[0] = 224; out_info->arena_cy[0] = 816;
        out_info->arena_cx[1] = 544; out_info->arena_cy[1] = 816;
        out_info->arena_cx[2] = 200; out_info->arena_cy[2] = 456;
        out_info->arena_cx[3] = 568; out_info->arena_cy[3] = 464;
        out_info->arena_cx[4] = 384; out_info->arena_cy[4] = 272;
        out_info->arena_cx[5] = 384; out_info->arena_cy[5] = 528;
    } else {
        out_info->spawn_x   = 320; out_info->spawn_y   = 888;
        out_info->bridge_x  = 320; out_info->bridge_y  = 264;
        out_info->boss_x    = 320; out_info->boss_y    = 264; /* Centre du Médaillon devant la Tête Monumentale */
        out_info->heli_lz_x = 320; out_info->heli_lz_y = 304; /* Extraction Huey UH-1 sur le Parvis du Temple   */
        out_info->arena_cx[0] = 320; out_info->arena_cy[0] = 768;
        out_info->arena_cx[1] = 240; out_info->arena_cy[1] = 560;
        out_info->arena_cx[2] = 400; out_info->arena_cy[2] = 560;
        out_info->arena_cx[3] = 320; out_info->arena_cy[3] = 432;
        out_info->arena_cx[4] = 320; out_info->arena_cy[4] = 272;
        out_info->arena_cx[5] = 320; out_info->arena_cy[5] = 336;
    }
}

u8 biomes_check_zone_exit(s16 pl_x, s16 pl_y) {
    if (g_cur_zone == BIOME_ZONE1_CANYON) {
        /* Zone trigger de fin dans l'ouverture noire du Tunnel Arqué Nord (X ≈ 52%..73%, Y <= 21%) */
        if (pl_y <= 198 && pl_x >= 332 && pl_x <= 468) return 1u;
    } else if (g_cur_zone == BIOME_ZONE2_VILLAGE) {
        /* Porte Fortifiée Nord déverrouillée après sauvetage de 100 % des otages (X ≈ 42%..58%, Y <= 14%) */
        if (hostages_is_bridge_locked() == 0u && pl_y <= 140 && pl_x >= 320 && pl_x <= 448) return 2u;
    }
    return 0u;
}

void biomes_get_hostage_pos(u8 idx, u8 total_req, s16 *out_wx, s16 *out_wy) {
    /* 9 cours semi-labyrinthiques vérifiées sur les 3 esplanades de hd_map_base_biome2 (100% hors eau/murs) */
    static const s16 k_vill_cages[9][2] = {
        { 176, 432 }, { 584, 448 }, { 184, 528 },
        { 536, 536 }, { 240, 280 }, { 528, 272 },
        { 384, 240 }, { 336, 576 }, { 448, 352 }
    };
    u8 slot = (u8)(idx + (g_cur_preset << 1));
    (void)total_req;
    while (slot >= 9u) slot = (u8)(slot - 9u);
    if (idx < 9u && g_cur_preset == 0u) slot = idx;
    *out_wx = k_vill_cages[slot][0];
    *out_wy = k_vill_cages[slot][1];
}

void biomes_project_radar_xy(s16 wx, s16 wy, s16 *out_dx_0_48, s16 *out_dy_0_30) {
    s16 dx, dy;
    if (wx < 0) wx = 0; else if (wx > g_zone_width_px)  wx = g_zone_width_px;
    if (wy < 0) wy = 0; else if (wy > g_zone_height_px) wy = g_zone_height_px;
    if (g_cur_zone == BIOME_ZONE2_VILLAGE) {
        /* 768 x 1024 -> 48 x 30 (0 division CPU !) */
        dx = (s16)(wx >> 4);
        dy = (s16)(muls16(wy, 60) >> 11);
    } else {
        /* 640 x 960 -> 48 x 30 (0 division CPU !) */
        dx = (s16)(muls16(wx, 154) >> 11);
        dy = (s16)(wy >> 5);
    }
    if (dx < 0) dx = 0; else if (dx > 48) dx = 48;
    if (dy < 0) dy = 0; else if (dy > 30) dy = 30;
    *out_dx_0_48 = dx;
    *out_dy_0_30 = dy;
}
