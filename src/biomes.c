/*
 * biomes.c — Construction des 3 Zones Fixes Style Shock Troopers (Canyon, Village, Sanctuaire)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "biomes.h"
#include "tilemap_bg.h"
#include "hostages.h"
#include "video.h"
#include "crom_assets.h"

static u8 g_cur_zone   = BIOME_ZONE1_CANYON;
static u8 g_cur_preset = 0u;

u8 biomes_get_current_zone(void)      { return g_cur_zone; }
u8 biomes_get_preset(void)            { return g_cur_preset; }
u8 biomes_is_pure_predator_zone(void) { return (u8)(g_cur_zone == BIOME_ZONE3_SANCTUARY); }
u8 biomes_zone_has_hostages(void)     { return (u8)(g_cur_zone == BIOME_ZONE2_VILLAGE); }

u8 biomes_get_enemy_cap(void) {
    if (g_cur_zone == BIOME_ZONE1_CANYON)    return 10u; /* 8..12 éclaireurs max (~60 FPS)     */
    if (g_cur_zone == BIOME_ZONE2_VILLAGE)   return 13u; /* 10..15 soldats/officiers max       */
    return 10u;                                          /* 8..12 Predators d'élite (PV x2.5)  */
}

/* ZONE 1 — LE CANYON ROCHEUX (1024x1792 = 16x28 blocs 64x64, Sud -> Nord) */
static void build_zone1_canyon(dungeon_info_t *di) {
    static const u8 k_palms[14][3] = {
        { 3u,25u,0u }, { 12u,25u,1u }, { 4u,22u,1u }, { 11u,21u,0u },
        { 3u,17u,0u }, { 12u,16u,1u }, { 4u,14u,1u }, { 11u,13u,0u },
        { 3u, 8u,0u }, { 12u, 8u,1u }, { 4u, 5u,1u }, { 11u, 5u,0u },
        { 5u,24u,2u }, { 10u,15u,2u }
    };
    u8 r, c, i;
    tilemap_bg_reset(16u, 28u, PAL_BACKDROP_ZONE1_CANYON);

    /* Parois de falaises sculptées Gauche (c=0..1) et Droite (c=14..15) + rétrécissements */
    for (r = 0u; r < 28u; r++) {
        tilemap_bg_set_cell(0u,  r, CROM_ID_Z1_TALUS,   0u, COLL_WALL);
        tilemap_bg_set_cell(1u,  r, CROM_ID_Z1_CLIFF_L, 0u, COLL_WALL);
        tilemap_bg_set_cell(14u, r, CROM_ID_Z1_CLIFF_R, 0u, COLL_WALL);
        tilemap_bg_set_cell(15u, r, CROM_ID_Z1_TALUS,   1u, COLL_WALL);
        if ((r >= 8u && r <= 12u) || (r >= 18u && r <= 20u)) {
            tilemap_bg_set_cell(2u,  r, CROM_ID_Z1_CLIFF_OUT, 1u, COLL_WALL);
            tilemap_bg_set_cell(13u, r, CROM_ID_Z1_CLIFF_OUT, 0u, COLL_WALL);
        }
    }

    /* Paroi rocheuse Nord + Grande Arche / Tunnel taillé dans la falaise (c=7..8, r=1..2) */
    for (c = 2u; c < 14u; c++) {
        tilemap_bg_set_cell(c, 0u, CROM_ID_Z1_TALUS,   0u, COLL_WALL);
        tilemap_bg_set_cell(c, 1u, CROM_ID_Z1_CLIFF_N, 0u, COLL_WALL);
    }
    tilemap_bg_set_cell(7u, 1u, CROM_ID_Z1_ARCH_TL, 0u, COLL_WALL);
    tilemap_bg_set_cell(8u, 1u, CROM_ID_Z1_ARCH_TR, 0u, COLL_WALL);
    tilemap_bg_set_cell(7u, 2u, CROM_ID_Z1_ARCH_BL, 0u, COLL_GROUND);
    tilemap_bg_set_cell(8u, 2u, CROM_ID_Z1_ARCH_BR, 0u, COLL_GROUND);

    /* Sentier rocailleux & dalles ocre craquelées (1 seule couche sur le Backdrop #C48E54 !) */
    for (r = 3u; r < 27u; r++) {
        u8 trail_c = (r > 15u) ? 7u : 8u;
        tilemap_bg_set_visual_only(trail_c, r, ((r & 3u) == 1u) ? CROM_ID_Z1_TRAIL_D : CROM_ID_Z1_TRAIL_V, 0u);
        if ((r & 1u) == 0u) {
            u8 cc = (u8)(4u + ((r * 3u) & 7u));
            if (cc != trail_c && g_bg_visual_map[r][cc] == BG_CELL_EMPTY) {
                tilemap_bg_set_visual_only(cc, r, ((r & 2u) != 0u) ? CROM_ID_Z1_CRACKED_1 : CROM_ID_Z1_CRACKED_0, 0u);
            }
        }
    }

    /* Crevasse Sud (r=19) + Pont suspendu (c=7..8) ; Crevasse Nord rétrécie (r=10) + Pont stratégique (c=8) */
    for (c = 2u; c < 14u; c++) {
        u16 s19 = (c < 6u) ? CROM_ID_Z1_CLIFF_L : ((c == 6u) ? CROM_ID_Z1_ABYSS_L
                : ((c <= 8u) ? CROM_ID_Z1_BRIDGE_V : ((c == 9u) ? CROM_ID_Z1_ABYSS_R : CROM_ID_Z1_CLIFF_R)));
        u16 s10 = (c < 7u) ? CROM_ID_Z1_CLIFF_L : ((c == 7u) ? CROM_ID_Z1_ABYSS_L
                : ((c == 8u) ? CROM_ID_Z1_BRIDGE_V : ((c == 9u) ? CROM_ID_Z1_ABYSS_R : CROM_ID_Z1_CLIFF_R)));
        tilemap_bg_set_cell(c, 19u, s19, 0u, (c == 7u || c == 8u) ? COLL_GROUND : ((c == 6u || c == 9u) ? COLL_VOID : COLL_WALL));
        tilemap_bg_set_cell(c, 10u, s10, 0u, (c == 8u) ? COLL_GROUND : ((c == 7u || c == 9u) ? COLL_VOID : COLL_WALL));
    }

    /* 14 Palmiers épars & rochers du canyon */
    for (i = 0u; i < 14u; i++) {
        u8 pc = k_palms[i][0], pr = k_palms[i][1], pk = k_palms[i][2];
        u16 aid = (pk == 0u) ? CROM_ID_Z1_PALM_0 : ((pk == 1u) ? CROM_ID_Z1_PALM_1 : CROM_ID_Z1_BOULDER);
        if (g_bg_visual_map[pr][pc] == BG_CELL_EMPTY) {
            tilemap_bg_set_visual_only(pc, pr, aid, 0u);
            tilemap_bg_fill_coll_rect_16((u8)((pc << 2) + 1u), (u8)((pr << 2) + 2u), 2u, 2u, COLL_WALL);
        }
    }

    di->spawn_x   = 512;  di->spawn_y   = 1664;
    di->bridge_x  = 512;  di->bridge_y  = 160;   /* Entrée de la Grande Arche Tunnel Nord */
    di->boss_x    = 512;  di->boss_y    = 160;
    di->heli_lz_x = 512;  di->heli_lz_y = 160;
    di->arena_cx[0] = 512; di->arena_cy[0] = 1520;
    di->arena_cx[1] = 448; di->arena_cy[1] = 1280;
    di->arena_cx[2] = 576; di->arena_cy[2] = 1024;
    di->arena_cx[3] = 480; di->arena_cy[3] = 800;
    di->arena_cx[4] = 544; di->arena_cy[4] = 480;
    di->arena_cx[5] = 512; di->arena_cy[5] = 288;
}

/* ZONE 2 — LE VILLAGE DE LA JUNGLE (1792x1792 = 28x28 blocs 64x64, Routes Pavées, Rivière & 11 Cabanes) */
static void build_zone2_village(dungeon_info_t *di) {
    static const u8 k_huts[11][3] = {
        {  4u,22u,0u }, {  9u,22u,1u }, { 18u,22u,2u }, { 23u,22u,0u },
        {  4u,17u,2u }, { 23u,17u,1u },
        {  4u,11u,1u }, { 10u,11u,0u }, { 17u,11u,2u }, { 23u,11u,0u },
        { 10u, 5u,2u }
    };
    static const u8 k_forts[10][3] = {
        {  6u,18u,0u }, { 21u,18u,1u }, {  8u,16u,2u }, { 19u,16u,3u },
        {  6u, 7u,0u }, {  7u, 7u,1u }, { 20u, 7u,0u }, { 21u, 7u,1u },
        { 12u, 4u,4u }, { 15u, 4u,4u }
    };
    u8 r, c, i;
    tilemap_bg_reset(28u, 28u, PAL_BACKDROP_ZONE2_VILLAGE);

    /* Bordures denses de palmiers (Ouest, Est, Sud, Nord avec ouverture Barricade Nord en c=13..14) */
    for (r = 0u; r < 28u; r++) {
        tilemap_bg_set_cell(0u,  r, CROM_ID_Z2_PALM_L, 0u, COLL_WALL);
        tilemap_bg_set_cell(27u, r, CROM_ID_Z2_PALM_R, 0u, COLL_WALL);
    }
    for (c = 1u; c < 27u; c++) {
        if (c != 13u && c != 14u) tilemap_bg_set_cell(c, 0u, CROM_ID_Z2_PALM_N, 0u, COLL_WALL);
        if (c < 12u || c > 15u)   tilemap_bg_set_cell(c, 27u, CROM_ID_Z2_PALM_N, 0u, COLL_WALL);
    }

    /* Réseau de routes en vieux pavés brisés (avenue centrale c=13, transversales r=20 et r=9, boucles c=7 & c=20) */
    for (r = 1u; r < 27u; r++) tilemap_bg_set_visual_only(13u, r, CROM_ID_Z2_ROAD_V, 0u);
    for (c = 3u; c < 25u; c++) {
        tilemap_bg_set_visual_only(c, 20u, (c == 13u) ? CROM_ID_Z2_ROAD_X : CROM_ID_Z2_ROAD_H, 0u);
        tilemap_bg_set_visual_only(c,  9u, (c == 13u) ? CROM_ID_Z2_ROAD_X : CROM_ID_Z2_ROAD_H, 0u);
    }
    for (r = 9u; r <= 20u; r++) {
        tilemap_bg_set_visual_only(7u,  r, (r == 9u || r == 20u) ? CROM_ID_Z2_ROAD_T : CROM_ID_Z2_ROAD_V, 0u);
        tilemap_bg_set_visual_only(20u, r, (r == 9u || r == 20u) ? CROM_ID_Z2_ROAD_T : CROM_ID_Z2_ROAD_V, 0u);
    }
    tilemap_bg_set_visual_only(13u, 25u, CROM_ID_Z2_ARCH, 0u);

    /* Rivière turquoise horizontale continue (r=14, infranchissable COLL_VOID) + 2 Ponts en bois */
    for (c = 1u; c < 27u; c++) {
        tilemap_bg_set_cell(c, 14u, CROM_ID_Z2_RIVER_H, 0u, COLL_VOID);
    }
    tilemap_bg_set_cell(7u,  14u, CROM_ID_Z2_BRIDGE_V,   0u, COLL_GROUND);
    tilemap_bg_set_cell(8u,  14u, CROM_ID_Z2_BRIDGE_V,   0u, COLL_GROUND);
    tilemap_bg_set_cell(19u, 14u, CROM_ID_Z2_BRIDGE_ROP, 0u, COLL_GROUND);
    tilemap_bg_set_cell(20u, 14u, CROM_ID_Z2_BRIDGE_ROP, 0u, COLL_GROUND);

    /* 11 Grandes Cabanes 64x64 + Puits central en pierre + Ruines de briques + Sacs de sable + Palissades */
    for (i = 0u; i < 11u; i++) {
        u16 hid = (k_huts[i][2] == 0u) ? CROM_ID_Z2_HUT_STILT
                : ((k_huts[i][2] == 1u) ? CROM_ID_Z2_HUT_TIN : CROM_ID_Z2_HUT_PORCH);
        tilemap_bg_set_hut_footprint(k_huts[i][0], k_huts[i][1], hid);
    }
    tilemap_bg_set_hut_footprint(14u, 18u, CROM_ID_Z2_WELL);

    for (i = 0u; i < 10u; i++) {
        static const u16 k_f_aid[5] = {
            CROM_ID_Z2_SBAG_UL, CROM_ID_Z2_SBAG_UR, CROM_ID_Z2_BRICK_0, CROM_ID_Z2_BRICK_1, CROM_ID_Z2_PALISADE_H
        };
        u8 fc = k_forts[i][0], fr = k_forts[i][1];
        tilemap_bg_set_visual_only(fc, fr, k_f_aid[k_forts[i][2]], 0u);
        tilemap_bg_fill_coll_rect_16((u8)(fc << 2), (u8)((fr << 2) + 1u), 4u, 2u, COLL_WALL);
    }

    /* Touffes de mousse éparses sur la terre brune #4B4326 + zones de boue tactique près des berges */
    for (r = 3u; r < 25u; r = (u8)(r + 3u)) {
        u8 mc = (u8)(2u + ((r * 5u) & 15u));
        if (mc < 26u && g_bg_visual_map[r][mc] == BG_CELL_EMPTY) {
            tilemap_bg_set_visual_only(mc, r, ((r & 1u) != 0u) ? CROM_ID_Z2_MOSS_0 : CROM_ID_Z2_MOSS_1, 0u);
            if (r == 13u || r == 15u) tilemap_bg_fill_coll_rect_16((u8)(mc << 2), (u8)(r << 2), 4u, 4u, COLL_SURF_MUD);
        }
    }

    di->spawn_x   = 864;  di->spawn_y   = 1680;
    di->bridge_x  = 896;  di->bridge_y  = 128;   /* Barricade Nord du Village -> ouvre Zone 3 ! */
    di->boss_x    = 896;  di->boss_y    = 96;
    di->heli_lz_x = 896;  di->heli_lz_y = 96;
    di->arena_cx[0] = 384;  di->arena_cy[0] = 1344;
    di->arena_cx[1] = 1408; di->arena_cy[1] = 1344;
    di->arena_cx[2] = 384;  di->arena_cy[2] = 640;
    di->arena_cx[3] = 1408; di->arena_cy[3] = 640;
    di->arena_cx[4] = 896;  di->arena_cy[4] = 448;
    di->arena_cx[5] = 896;  di->arena_cy[5] = 1152;
}

/* ZONE 3 — LE SANCTUAIRE PREDATOR (1280x1536 = 20x24 blocs 64x64, Tête Monumentale & Arène 100% Predators) */
static void build_zone3_sanctuary(dungeon_info_t *di) {
    static const u8 k_totems[8][3] = {
        {  4u,18u,0u }, { 15u,18u,1u }, {  5u,13u,1u }, { 14u,13u,0u },
        {  4u, 6u,0u }, { 15u, 6u,1u }, {  6u, 3u,2u }, { 13u, 3u,3u }
    };
    u8 r, c, i;
    tilemap_bg_reset(20u, 24u, PAL_BACKDROP_ZONE3_TEMPLE);

    /* Muraille infranchissable de troncs géants & canopée dense + Tête Monumentale au Nord (c=9..10, r=1) */
    for (r = 0u; r < 24u; r++) {
        tilemap_bg_set_cell(0u,  r, CROM_ID_Z3_TREE_0,    0u, COLL_WALL);
        tilemap_bg_set_cell(1u,  r, ((r & 1u) != 0u) ? CROM_ID_Z3_TREE_L : CROM_ID_Z3_TREE_VINE, 0u, COLL_WALL);
        tilemap_bg_set_cell(18u, r, ((r & 1u) != 0u) ? CROM_ID_Z3_TREE_R : CROM_ID_Z3_TREE_BUTT, 0u, COLL_WALL);
        tilemap_bg_set_cell(19u, r, CROM_ID_Z3_TREE_0,    1u, COLL_WALL);
    }
    for (c = 2u; c < 18u; c++) {
        tilemap_bg_set_cell(c, 0u, CROM_ID_Z3_TREE_0,    0u, COLL_WALL);
        tilemap_bg_set_cell(c, 1u, CROM_ID_Z3_TREE_VINE, 0u, COLL_WALL);
    }
    tilemap_bg_set_cell(9u,  1u, CROM_ID_Z3_HEAD_L, 0u, COLL_WALL);
    tilemap_bg_set_cell(10u, 1u, CROM_ID_Z3_HEAD_R, 0u, COLL_WALL);

    /* Marches anciennes (r=10) menant au Grand Parvis Nord dallé + Médaillons circulaires d'arène de Boss */
    for (c = 5u; c <= 14u; c++) tilemap_bg_set_visual_only(c, 10u, CROM_ID_Z3_STAIRS, 0u);
    for (r = 2u; r <= 8u; r++) {
        for (c = 6u; c <= 13u; c = (u8)(c + 2u)) {
            tilemap_bg_set_visual_only((u8)(c + (r & 1u)), r, CROM_ID_Z3_PAVING, 0u);
        }
    }
    tilemap_bg_set_visual_only(9u,  4u, CROM_ID_Z3_MEDAL_0, 0u);
    tilemap_bg_set_visual_only(10u, 4u, CROM_ID_Z3_MEDAL_1, 0u);
    tilemap_bg_set_visual_only(7u,  6u, CROM_ID_Z3_MEDAL_1, 0u);
    tilemap_bg_set_visual_only(12u, 6u, CROM_ID_Z3_MEDAL_0, 0u);
    tilemap_bg_set_hut_footprint(9u, 15u, CROM_ID_Z3_ALTAR);

    /* Racines entrelacées, dalles moussues & Totems de crânes */
    for (r = 12u; r < 23u; r++) {
        u8 rc = (u8)(8u + (r & 3u));
        if (g_bg_visual_map[r][rc] == BG_CELL_EMPTY) {
            tilemap_bg_set_visual_only(rc, r, ((r & 1u) != 0u) ? CROM_ID_Z3_SLABS_0 : CROM_ID_Z3_ROOTS_0, 0u);
        }
    }
    for (i = 0u; i < 8u; i++) {
        static const u16 k_t_aid[4] = { CROM_ID_Z3_TOTEM_0, CROM_ID_Z3_TOTEM_1, CROM_ID_Z3_OBELISK, CROM_ID_Z3_SKULLS };
        u8 tc = k_totems[i][0], tr = k_totems[i][1];
        tilemap_bg_set_visual_only(tc, tr, k_t_aid[k_totems[i][2]], 0u);
        tilemap_bg_fill_coll_rect_16((u8)((tc << 2) + 1u), (u8)((tr << 2) + 2u), 2u, 2u, COLL_WALL);
    }

    di->spawn_x   = 640;  di->spawn_y   = 1424;
    di->bridge_x  = 640;  di->bridge_y  = 256;
    di->boss_x    = 640;  di->boss_y    = 264;   /* Au pied de la Tête Monumentale sculptée ! */
    di->heli_lz_x = 640;  di->heli_lz_y = 368;   /* Extraction Huey UH-1 sur le Grand Parvis  */
    di->arena_cx[0] = 640; di->arena_cy[0] = 1280;
    di->arena_cx[1] = 448; di->arena_cy[1] = 1024;
    di->arena_cx[2] = 832; di->arena_cy[2] = 1024;
    di->arena_cx[3] = 640; di->arena_cy[3] = 768;
    di->arena_cx[4] = 640; di->arena_cy[4] = 280;
    di->arena_cx[5] = 640; di->arena_cy[5] = 416;
}

void biomes_build_zone(u8 zone_0_2, u8 preset_seed, dungeon_info_t *out_info) {
    g_cur_zone   = (zone_0_2 < BIOME_COUNT) ? zone_0_2 : BIOME_ZONE1_CANYON;
    g_cur_preset = (u8)(preset_seed & 1u);
    out_info->bridge_is_trunk = 0u;
    out_info->bfs_verified    = 1u;

    if (g_cur_zone == BIOME_ZONE1_CANYON)       build_zone1_canyon(out_info);
    else if (g_cur_zone == BIOME_ZONE2_VILLAGE) build_zone2_village(out_info);
    else                                        build_zone3_sanctuary(out_info);
}

u8 biomes_check_zone_exit(s16 pl_x, s16 pl_y) {
    if (g_cur_zone == BIOME_ZONE1_CANYON) {
        if (pl_y <= 204 && pl_x >= 432 && pl_x <= 592) return 1u;
    } else if (g_cur_zone == BIOME_ZONE2_VILLAGE) {
        if (hostages_is_bridge_locked() == 0u && pl_y <= 156 && pl_x >= 800 && pl_x <= 992) return 2u;
    }
    return 0u;
}

void biomes_get_hostage_pos(u8 idx, u8 total_req, s16 *out_wx, s16 *out_wy) {
    /* 9 emplacements de cours & ruelles vérifiés dans le Village Fortifié (Zone 2, 100% hors eau/murs) */
    static const s16 k_vill_cages[9][2] = {
        {  352, 1248 }, { 1440, 1248 }, {  608, 1088 },
        { 1184, 1088 }, {  352,  544 }, { 1440,  544 },
        {  736,  416 }, { 1088,  416 }, { 1440,  288 }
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
    if (g_cur_zone == BIOME_ZONE1_CANYON) {
        dx = (s16)(muls16(wx, 12) >> 8);
        dy = (s16)(muls16(wy, 34) >> 11);
    } else if (g_cur_zone == BIOME_ZONE2_VILLAGE) {
        dx = (s16)(muls16(wx, 55) >> 11);
        dy = (s16)(muls16(wy, 34) >> 11);
    } else {
        dx = (s16)(muls16(wx, 77) >> 11);
        dy = (s16)(muls16(wy, 40) >> 11);
    }
    if (dx < 0) dx = 0; else if (dx > 48) dx = 48;
    if (dy < 0) dy = 0; else if (dy > 30) dy = 30;
    *out_dx_0_48 = dx;
    *out_dy_0_30 = dy;
}
