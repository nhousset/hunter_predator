/*
 * map_poi.c — 4-Biome 1024x1024 World Map, pois[8] Exploration & Off-Screen HUD Arrows
 * HUNTER PREDATOR v1.0.0 — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 *
 * 4 Distinct Tactical Biomes (GDD section 5.A):
 *   - North (rows 2..15, cols 19..37): Dark Swamp & Ancient Crater Boss Arena
 *   - West  (rows 20..36, cols 3..20): Deforested Clearing (Minigun Crate & Chopper LZ)
 *   - East  (cols 40..46, rows 27..33): Traversing River & Giant Log Ravine Choke
 *   - South (rows 45..58, cols 11..35): Guerrilla Camp & Ruins (Hostage Cages & Barrels)
 */

#include "map_poi.h"
#include "player.h"
#include "squad.h"
#include "weapons.h"
#include "enemies.h"
#include "fix_hud.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "video.h"
#include "crom_assets.h"

const u8 g_metatile_attr[MT_COUNT] = {
    TILE_GROUND, TILE_GROUND, TILE_GROUND, TILE_SOLID, TILE_SOLID, TILE_MUD, TILE_WATER
};

const u16 g_metatile_crom_tile[MT_COUNT] = {
    ASSET_TILE_JUNGLE_TILE, ASSET_TILE_DIRT_TILE, ASSET_TILE_BRIDGE_TILE,
    ASSET_TILE_TREE_TILE,   ASSET_TILE_ROCK_TILE, ASSET_TILE_MUD_TILE, ASSET_TILE_WATER_TILE
};

const u16 g_metatile_scb1_pal[MT_COUNT] = {
    (u16)(ASSET_TILE_JUNGLE_PAL << 8), (u16)(ASSET_TILE_DIRT_PAL   << 8),
    (u16)(ASSET_TILE_BRIDGE_PAL << 8), (u16)(ASSET_TILE_TREE_PAL   << 8),
    (u16)(ASSET_TILE_ROCK_PAL   << 8), (u16)(ASSET_TILE_MUD_PAL    << 8),
    (u16)(ASSET_TILE_WATER_PAL  << 8)
};

#define J MT_JUNGLE
#define D MT_DIRT
#define B MT_BRIDGE
#define T MT_TREE
#define R MT_ROCK
#define M MT_MUD
#define W MT_WATER

const u16 world_map[WORLD_MAP_ROWS][WORLD_MAP_COLS] = {
    /*00*/ {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,T,T,T,W,W,W,W,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    /*01*/ {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,R,R,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,R,R,T,T,W,W,W,W,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    /*02*/ {T,T,J,J,J,J,T,T,J,J,M,M,M,J,J,J,J,J,R,D,D,M,M,M,D,D,D,D,D,D,D,D,D,M,M,M,D,D,R,J,J,W,W,W,W,J,J,J,J,T,T,J,J,J,J,J,J,T,T,J,J,J,T,T},
    /*03*/ {T,T,J,J,J,J,J,J,J,M,M,M,M,M,J,J,J,J,R,D,M,M,M,D,D,D,D,D,D,D,D,D,D,D,M,M,M,D,R,J,J,W,W,W,W,J,J,J,J,J,J,J,D,D,D,D,J,J,J,J,J,J,T,T},
    /*04*/ {T,J,J,T,T,J,J,J,J,M,M,M,M,M,J,J,J,J,R,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,R,T,J,W,W,W,W,J,J,R,R,J,J,D,D,D,D,D,D,J,J,T,T,J,J,T},
    /*05*/ {T,J,J,T,T,J,J,J,J,J,M,M,M,J,J,J,J,J,R,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,R,J,J,W,W,W,W,J,J,R,R,J,J,D,D,M,M,D,D,J,J,T,T,J,J,T},
    /*06*/ {T,J,J,J,J,J,D,D,D,D,J,J,J,J,D,D,D,J,R,D,D,D,R,D,D,D,D,D,D,D,D,D,D,D,R,D,D,D,R,J,W,W,W,W,J,J,J,J,J,J,J,D,D,M,M,D,D,J,J,J,J,J,J,T},
    /*07*/ {T,J,J,J,J,D,D,D,D,D,D,D,D,D,D,D,D,J,R,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,R,J,W,W,W,W,J,J,J,J,J,J,J,D,D,D,D,D,D,J,J,J,J,J,J,T},
    /*08*/ {T,J,J,J,J,D,D,J,J,J,J,J,J,J,J,J,D,D,R,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,R,D,B,B,B,B,D,D,D,D,D,D,D,D,J,J,J,J,J,J,T,T,J,J,J,T},
    /*09*/ {T,J,T,J,J,D,D,J,J,T,T,J,J,M,M,J,D,D,R,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,R,D,B,B,B,B,D,D,D,D,D,D,D,J,J,J,J,J,J,J,T,T,J,J,J,T},
    /*10*/ {T,J,T,J,J,D,D,J,J,T,T,J,M,M,M,M,J,J,R,D,D,M,M,D,D,D,D,D,D,D,D,D,D,D,M,M,D,D,R,J,W,W,W,W,J,J,J,J,J,D,D,J,J,R,R,R,J,J,J,J,J,J,J,T},
    /*11*/ {T,J,J,J,J,D,D,J,J,J,J,J,M,M,M,M,J,J,R,D,D,M,M,M,D,D,D,D,D,D,D,D,D,M,M,M,D,D,R,J,W,W,W,W,J,J,M,M,J,D,D,J,J,R,J,R,J,J,J,M,M,J,J,T},
    /*12*/ {T,J,J,J,J,D,D,J,J,J,J,J,J,M,M,J,J,J,R,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,R,J,W,W,W,W,J,M,M,M,J,D,D,J,J,J,J,J,J,J,M,M,M,J,J,T},
    /*13*/ {T,T,J,J,J,D,D,J,R,R,J,J,J,J,J,J,J,J,R,R,R,R,R,R,R,D,D,D,D,D,D,D,R,R,R,R,R,R,R,J,J,W,W,W,W,M,M,J,J,D,D,J,J,J,J,J,J,J,M,M,J,J,T,T},
    /*14*/ {T,T,J,J,J,D,D,J,R,R,J,J,J,J,M,M,M,J,J,J,J,J,M,M,M,D,D,D,D,D,D,D,M,M,M,J,J,J,J,J,J,W,W,W,W,J,J,J,J,D,D,J,J,T,T,J,J,J,J,J,J,J,T,T},
    /*15*/ {T,J,J,J,J,D,D,J,J,J,J,J,J,M,M,M,M,M,J,J,J,J,M,M,M,J,J,D,D,D,J,J,M,M,M,M,J,J,R,J,J,W,W,W,W,J,J,J,J,D,D,J,J,T,T,J,J,J,J,J,J,J,J,T},
    /*16*/ {T,J,J,T,J,D,D,J,J,J,J,J,J,M,M,M,M,J,J,J,R,J,J,M,M,J,J,D,D,D,J,J,J,M,M,J,J,J,R,J,J,W,W,W,W,J,J,T,T,D,D,J,J,J,J,J,R,R,J,J,J,J,J,T},
    /*17*/ {T,J,J,T,J,D,D,D,D,J,J,J,J,J,M,M,J,J,J,J,J,J,J,J,J,J,J,D,D,D,J,J,J,J,J,J,J,J,J,J,J,J,W,W,W,W,J,T,T,D,D,J,J,J,J,J,R,R,J,J,M,M,J,T},
    /*18*/ {T,J,J,J,J,J,D,D,D,D,D,J,J,J,J,J,J,T,T,J,J,J,J,J,J,J,J,D,D,D,J,J,J,J,T,T,J,J,J,J,J,J,W,W,W,W,J,J,J,D,D,J,J,J,J,J,J,J,J,M,M,M,J,T},
    /*19*/ {T,J,J,J,J,J,D,D,D,D,D,D,D,D,J,J,J,T,T,J,J,J,D,D,D,D,D,D,D,D,D,D,J,J,T,T,J,J,J,J,J,J,W,W,W,W,J,J,J,D,D,J,J,J,J,J,J,J,J,M,M,J,J,T},
    /*20*/ {T,J,J,D,D,D,D,D,D,D,D,D,D,D,D,D,J,J,J,J,J,D,D,D,D,J,J,J,D,D,J,D,D,J,J,J,J,J,J,J,J,J,W,W,W,W,J,J,D,D,D,J,J,T,T,J,J,J,J,J,J,J,J,T},
    /*21*/ {T,J,J,D,D,D,D,D,R,D,D,D,D,D,D,D,D,J,J,J,J,D,D,J,J,J,J,J,D,D,J,J,D,D,J,J,J,R,R,J,J,J,W,W,W,W,J,J,D,D,J,J,J,T,T,J,J,J,J,J,J,J,J,T},
    /*22*/ {T,J,J,D,D,D,D,D,D,D,D,D,D,T,D,D,D,J,J,J,J,D,D,J,J,M,M,J,D,D,J,J,D,D,J,J,J,R,R,J,J,W,W,W,W,J,J,J,D,D,J,J,J,J,J,J,M,M,J,J,T,J,J,T},
    /*23*/ {T,J,J,D,D,D,M,M,D,D,D,D,D,D,D,D,D,J,J,T,J,D,D,J,M,M,M,J,D,D,J,J,J,D,D,J,J,J,J,J,J,W,W,W,W,J,J,J,D,D,J,J,J,J,J,M,M,M,J,J,T,J,J,T},
    /*24*/ {T,J,J,D,D,D,M,M,D,D,R,R,D,D,D,D,D,J,J,T,J,D,D,J,M,M,J,J,D,D,J,J,J,D,D,J,J,J,J,J,J,W,W,W,W,J,J,J,D,D,J,J,R,J,J,M,M,J,J,J,J,J,J,T},
    /*25*/ {T,J,J,D,D,D,D,D,D,D,R,R,D,D,D,D,D,J,J,J,J,D,D,J,J,J,J,J,D,D,D,D,D,D,D,J,J,J,J,R,R,W,W,W,W,R,R,J,D,D,J,J,R,J,J,J,J,J,J,J,J,J,J,T},
    /*26*/ {T,J,J,D,D,D,D,D,D,D,D,D,D,D,M,M,D,J,J,J,J,D,D,J,J,J,J,D,D,D,D,D,D,D,J,J,J,T,J,R,W,W,W,W,W,W,R,J,D,D,J,J,J,J,J,J,J,J,T,T,J,J,J,T},
    /*27*/ {T,J,J,D,D,T,D,D,D,D,D,D,D,D,M,M,D,D,D,D,D,D,D,J,J,J,D,D,D,D,D,D,D,D,D,J,J,T,J,R,W,W,W,W,W,W,R,D,D,D,J,J,J,J,J,J,J,J,T,T,J,J,J,T},
    /*28*/ {T,J,J,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,J,J,J,M,M,M,D,D,D,D,D,D,D,D,J,J,J,R,W,W,W,W,W,W,R,D,D,J,J,J,M,M,M,J,J,J,J,J,J,J,J,T},
    /*29*/ {T,J,J,D,D,D,D,D,D,D,D,D,D,D,D,D,J,J,J,J,J,J,J,J,M,M,M,M,D,D,D,D,D,D,D,D,D,D,D,D,B,B,B,B,B,B,D,D,D,J,J,J,M,M,M,J,J,J,J,J,J,J,J,T},
    /*30*/ {T,J,J,D,D,D,D,D,D,D,D,D,D,D,D,J,J,J,R,R,J,J,J,J,M,M,M,M,D,D,D,D,D,D,D,D,D,D,D,D,B,B,B,B,B,B,D,D,D,J,J,J,J,M,M,J,J,R,R,J,J,J,J,T},
    /*31*/ {T,J,J,D,D,D,D,D,D,D,D,D,D,D,J,J,J,J,R,R,J,J,J,J,J,M,M,D,D,D,D,D,D,D,D,D,D,D,D,D,B,B,B,B,B,B,D,D,J,J,J,J,J,J,J,J,J,R,R,J,J,J,J,T},
    /*32*/ {T,J,J,D,D,D,D,D,D,D,D,D,D,D,J,J,J,J,J,J,J,J,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,J,J,R,W,W,W,W,W,W,R,J,J,J,T,T,J,J,J,J,J,J,J,J,J,J,J,T},
    /*33*/ {T,J,J,D,D,D,D,D,D,D,D,D,D,J,T,T,J,J,J,J,D,D,D,D,J,J,J,D,D,D,D,D,D,D,D,M,M,M,J,R,W,W,W,W,W,W,R,J,J,J,T,T,J,J,D,D,D,J,J,J,T,J,J,T},
    /*34*/ {T,J,T,D,D,D,D,D,D,D,D,D,J,J,T,T,J,J,D,D,D,J,J,J,J,J,J,J,D,D,D,D,D,D,J,M,M,M,J,R,R,W,W,W,W,R,R,M,M,J,J,J,J,D,D,D,D,D,J,J,T,J,J,T},
    /*35*/ {T,J,J,J,J,J,J,D,D,J,J,M,M,J,J,J,J,D,D,D,J,J,R,J,J,J,J,J,J,J,D,D,D,J,J,M,M,J,J,J,J,W,W,W,W,J,J,M,M,J,J,J,J,D,D,J,J,D,D,J,J,J,J,T},
    /*36*/ {T,J,J,J,J,J,J,D,D,J,M,M,M,M,J,J,D,D,J,J,J,J,R,J,J,T,J,J,J,J,D,D,D,J,J,J,J,J,J,J,W,W,W,W,J,J,J,J,J,J,J,J,J,D,D,J,J,D,D,J,J,J,J,T},
    /*37*/ {T,J,J,R,J,J,J,D,D,J,M,M,M,J,J,J,D,D,J,J,J,J,J,J,J,T,J,J,J,J,D,D,D,J,J,J,J,J,W,W,W,W,W,W,J,J,J,J,R,R,J,J,J,D,D,J,J,D,D,J,J,J,J,T},
    /*38*/ {T,W,W,W,W,W,W,B,B,W,W,W,W,W,W,W,B,B,W,W,W,W,W,W,W,W,W,W,W,W,B,B,B,W,W,W,W,W,W,W,W,W,W,J,J,J,J,J,R,R,J,J,J,D,D,J,J,D,D,J,J,J,J,T},
    /*39*/ {T,W,W,W,W,W,W,B,B,W,W,W,W,W,W,W,B,B,W,W,W,W,W,W,W,W,W,W,W,W,B,B,B,W,W,W,W,W,W,W,W,W,W,W,J,J,J,J,J,J,J,J,J,D,D,J,J,D,D,J,J,J,J,T},
    /*40*/ {T,J,J,W,W,W,W,B,B,W,W,W,W,J,J,J,B,B,J,J,W,W,W,W,W,W,J,J,J,J,B,B,B,J,J,W,W,W,W,W,W,W,W,W,J,J,T,T,J,J,J,J,D,D,D,J,J,D,D,J,J,T,J,T},
    /*41*/ {T,J,J,J,J,J,J,D,D,J,J,J,J,J,J,J,D,D,J,J,J,J,J,J,J,J,J,J,J,J,D,D,D,J,J,J,J,J,J,J,J,W,W,W,W,J,T,T,J,J,J,J,D,D,J,J,J,D,D,J,J,T,J,T},
    /*42*/ {T,J,J,J,M,M,J,D,D,J,J,T,T,J,J,J,D,D,J,J,M,M,M,J,J,J,J,J,J,J,D,D,D,J,J,M,M,J,J,J,J,W,W,W,W,J,J,J,J,M,M,J,D,D,J,J,J,D,D,J,J,J,J,T},
    /*43*/ {T,J,J,M,M,M,J,D,D,J,J,T,T,J,J,J,D,D,J,J,M,M,M,J,J,J,J,J,J,D,D,D,J,J,J,M,M,M,J,J,J,W,W,W,W,J,J,J,M,M,M,J,D,D,J,J,D,D,J,J,J,J,J,T},
    /*44*/ {T,J,J,J,M,M,J,D,D,J,J,J,J,J,J,D,D,D,J,J,J,J,J,J,J,J,J,J,D,D,D,J,J,J,J,J,M,M,J,J,J,W,W,W,W,J,J,J,M,M,J,J,D,D,D,D,D,D,J,J,R,J,J,T},
    /*45*/ {T,J,J,J,J,J,J,D,D,J,J,R,R,R,R,D,D,R,R,R,R,R,R,J,J,R,R,R,D,D,R,R,R,R,R,J,J,J,J,J,J,W,W,W,W,J,J,J,J,J,J,J,D,D,J,J,J,J,J,J,R,J,J,T},
    /*46*/ {T,J,T,J,J,J,J,D,D,J,J,R,D,D,D,D,D,D,D,D,D,D,R,J,J,R,D,D,D,D,D,D,D,D,R,J,J,T,J,J,J,W,W,W,W,J,J,R,R,J,J,J,D,D,J,J,T,T,J,J,J,J,J,T},
    /*47*/ {T,J,T,J,J,J,J,D,D,D,D,D,D,D,D,D,D,D,D,M,M,D,R,J,J,R,D,D,D,D,D,D,D,D,R,J,J,T,J,J,J,W,W,W,W,J,J,R,R,J,J,J,D,D,J,J,T,T,J,J,J,J,J,T},
    /*48*/ {T,J,J,J,J,J,J,J,J,J,J,R,D,D,R,R,D,D,D,M,M,D,D,D,D,D,D,D,R,R,D,D,D,D,R,J,J,J,J,J,J,W,W,W,W,J,J,J,J,J,J,J,D,D,J,J,J,J,J,M,M,J,J,T},
    /*49*/ {T,J,J,J,M,M,J,J,J,J,J,R,D,D,R,R,D,D,D,D,D,D,D,D,D,D,D,D,R,R,D,D,D,D,R,J,J,J,J,J,W,W,W,W,J,J,J,J,J,J,J,D,D,D,J,J,J,J,M,M,M,J,J,T},
    /*50*/ {T,J,J,M,M,M,M,J,J,J,J,R,D,D,D,D,D,D,D,D,D,D,R,J,J,R,D,D,D,D,D,M,M,D,D,D,D,D,D,D,B,B,B,B,D,D,D,D,D,D,D,D,J,J,J,J,J,J,M,M,J,J,J,T},
    /*51*/ {T,J,J,M,M,M,J,J,T,J,J,R,D,D,D,D,D,D,D,D,D,D,R,J,J,R,D,D,D,D,D,M,M,D,D,D,D,D,D,D,B,B,B,B,D,D,D,J,J,J,J,J,J,J,R,R,J,J,J,J,J,J,J,T},
    /*52*/ {T,J,J,J,J,J,J,J,T,J,J,R,R,R,R,D,D,R,R,R,R,R,R,J,J,R,R,R,D,D,R,R,R,R,R,J,J,J,J,J,W,W,W,W,J,J,D,D,J,J,J,J,J,J,R,R,J,J,J,J,T,J,J,T},
    /*53*/ {T,J,J,J,J,J,J,J,J,J,J,J,J,J,J,D,D,J,J,J,J,J,J,J,J,J,J,J,D,D,J,J,J,J,J,J,J,J,J,J,W,W,W,W,J,J,D,D,J,J,M,M,J,J,J,J,J,J,J,J,T,J,J,T},
    /*54*/ {T,J,J,R,R,J,J,D,D,D,D,D,D,D,D,D,D,J,J,M,M,M,J,J,J,J,J,J,D,D,J,J,T,T,J,J,J,J,J,J,W,W,W,W,J,J,D,D,J,M,M,M,M,J,J,J,J,J,J,J,J,J,J,T},
    /*55*/ {T,J,J,R,R,J,D,D,D,J,J,J,J,J,J,D,D,J,J,M,M,M,M,J,J,J,J,J,D,D,J,J,T,T,J,J,R,J,J,J,W,W,W,W,J,J,D,D,J,M,M,M,J,J,J,T,T,J,J,J,J,J,J,T},
    /*56*/ {T,J,J,J,J,J,D,D,J,J,T,T,J,J,J,D,D,D,J,J,M,M,J,J,J,D,D,D,D,D,J,J,J,J,J,J,R,J,J,J,W,W,W,W,J,J,D,D,J,J,J,J,J,J,J,T,T,J,J,R,J,J,J,T},
    /*57*/ {T,J,J,J,J,J,D,D,J,J,T,T,J,J,J,J,D,D,D,D,D,D,D,D,D,D,J,J,J,J,J,J,J,M,M,J,J,J,J,J,W,W,W,W,J,J,D,D,D,D,D,D,J,J,J,J,J,J,J,R,J,J,J,T},
    /*58*/ {T,J,T,T,J,J,D,D,D,J,J,J,J,M,M,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,M,M,M,J,J,J,J,J,W,W,W,W,J,J,J,J,J,J,D,D,D,D,J,J,M,M,J,J,J,J,J,T},
    /*59*/ {T,J,T,T,J,J,J,D,D,D,D,D,M,M,M,J,J,R,R,J,J,T,T,J,J,J,R,R,J,J,J,J,M,M,J,J,J,T,J,J,W,W,W,W,J,J,J,M,M,J,J,J,D,D,J,J,M,M,J,J,T,J,J,T},
    /*60*/ {T,J,J,J,J,J,J,J,J,J,J,J,J,M,M,J,J,R,R,J,J,T,T,J,J,J,R,R,J,J,J,J,J,J,J,J,J,T,J,J,W,W,W,W,J,J,J,M,M,J,J,J,D,D,J,J,J,J,J,J,T,J,J,T},
    /*61*/ {T,T,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,W,W,W,W,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,T,T},
    /*62*/ {T,T,T,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,W,W,W,W,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,J,T,T,T},
    /*63*/ {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,T,T,T,W,W,W,W,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

#undef J
#undef D
#undef B
#undef T
#undef R
#undef M
#undef W

static PointOfInterest pois[MAX_POIS];
static u16 g_weapon_buff_timer;

u8 map_get_attr_tile(s16 tx, s16 ty) {
    u16 mt;
    if (tx < 0 || tx >= (s16)WORLD_MAP_COLS || ty < 0 || ty >= (s16)WORLD_MAP_ROWS) return TILE_SOLID;
    mt = world_map[(u16)ty][(u16)tx];
    return (mt < MT_COUNT) ? g_metatile_attr[mt] : TILE_GROUND;
}

u8 map_get_attr_px(s16 wx, s16 wy) {
    if (wx < 0 || wx >= WORLD_WIDTH_PX || wy < 0 || wy >= WORLD_HEIGHT_PX) return TILE_SOLID;
    return map_get_attr_tile((s16)(wx >> METATILE_SHIFT), (s16)(wy >> METATILE_SHIFT));
}

u8 map_aabb_hits_solid(s16 left, s16 top, s16 right, s16 bottom) {
    s16 tx0, ty0, tx1, ty1, ty, tx;
    if (left < 0 || top < 0 || right >= WORLD_WIDTH_PX || bottom >= WORLD_HEIGHT_PX) return 1u;
    tx0 = (s16)(left >> METATILE_SHIFT);  ty0 = (s16)(top >> METATILE_SHIFT);
    tx1 = (s16)(right >> METATILE_SHIFT); ty1 = (s16)(bottom >> METATILE_SHIFT);
    for (ty = ty0; ty <= ty1; ty++) {
        for (tx = tx0; tx <= tx1; tx++) {
            if (map_get_attr_tile(tx, ty) == TILE_SOLID) return 1u;
        }
    }
    return 0u;
}

u8 map_sample_foot_terrain(s16 center_x, s16 foot_y) {
    u8 c = map_get_attr_px(center_x, foot_y);
    u8 l = map_get_attr_px((s16)(center_x - 4), foot_y);
    u8 r = map_get_attr_px((s16)(center_x + 4), foot_y);
    if (c == TILE_WATER || l == TILE_WATER || r == TILE_WATER) return TILE_WATER;
    if (c == TILE_MUD || l == TILE_MUD || r == TILE_MUD)       return TILE_MUD;
    return TILE_GROUND;
}

void map_poi_spawn(u8 kind, s16 wx, s16 wy, u16 ttl) {
    u8 i;
    for (i = 0u; i < MAX_POIS; i++) {
        if (pois[i].active == 0u) {
            pois[i].kind = kind;
            pois[i].wx = wx;
            pois[i].wy = wy;
            pois[i].ttl = ttl;
            pois[i].hold_progress = 0u;
            pois[i].active = 1u;
            return;
        }
    }
}

void map_poi_activate_chopper(s16 wx, s16 wy) {
    u8 i;
    for (i = 0u; i < MAX_POIS; i++) {
        if (pois[i].active != 0u && pois[i].kind == POI_CHOPPER_LZ) return;
    }
    /* Reserve slot 0 if needed so Extraction Chopper NEVER fails to spawn */
    for (i = 0u; i < MAX_POIS; i++) {
        if (pois[i].active == 0u) {
            map_poi_spawn(POI_CHOPPER_LZ, wx, wy, 0xFFFFu);
            return;
        }
    }
    pois[0].kind = POI_CHOPPER_LZ;
    pois[0].wx = wx; pois[0].wy = wy;
    pois[0].ttl = 0xFFFFu; pois[0].hold_progress = 0u; pois[0].active = 1u;
}

void map_poi_init(void) {
    u8 i;
    for (i = 0u; i < MAX_POIS; i++) pois[i].active = 0u;
    g_weapon_buff_timer = 0u;

    /* Initial exploration POIs across South Camp & East Ravine */
    map_poi_spawn(POI_HOSTAGE,     288, 768, 0xFFFFu); /* South-West Guerrilla Cage */
    map_poi_spawn(POI_HOSTAGE,     496, 768, 0xFFFFu); /* South-East Guerrilla Cage */
    map_poi_spawn(POI_GREEN_BLOOD, 600, 368, 0xFFFFu); /* East Ravine Green Blood Trail */
}

u8 map_poi_update(s16 px, s16 py, u8 *out_chopper_extracted) {
    u8 i, k;
    *out_chopper_extracted = 0u;
    if (g_weapon_buff_timer > 0u) g_weapon_buff_timer--;

    for (i = 0u; i < MAX_POIS; i++) {
        PointOfInterest *p = &pois[i];
        s16 dist_m;
        if (p->active == 0u) continue;
        if (p->ttl != 0xFFFFu) {
            if (p->ttl == 0u) { p->active = 0u; continue; }
            p->ttl--;
        }

        dist_m = manhattan16((s16)(px - p->wx), (s16)(py - p->wy));
        if (p->kind == POI_HOSTAGE && dist_m <= 28) {
            p->active = 0u;
            player_add_score32(rpg_calc_score(5000u, 1u, 0u));
            squad_add_overdrive(50u);
            sound_play_sfx(SND_SFX_UI_BLIP);
            squad_set_banner(5u, 70u);
        } else if (p->kind == POI_SUPPLY_DROP) {
            if (dist_m <= 36) {
                p->hold_progress++;
                if (p->hold_progress >= 300u) {
                    p->active = 0u;
                    g_weapon_buff_timer = 600u;
                    squad_heal_all_living(3u);
                    player_add_score32(rpg_calc_score(2500u, 1u, 0u));
                    for (k = 0u; k < 6u; k++) {
                        weapons_drop_dog_tag(p->wx, p->wy, (s8)((s8)(k << 2) - 10));
                    }
                    sound_play_sfx(SND_SFX_UI_BLIP);
                    squad_set_banner(6u, 70u);
                }
            } else if (p->hold_progress > 0u) {
                p->hold_progress--;
            }
        } else if (p->kind == POI_GREEN_BLOOD && dist_m <= 24) {
            p->active = 0u;
            enemies_spawn_elite_predator((s16)(p->wx + 24), (s16)(p->wy - 64));
            sound_play_sfx(SND_SFX_PREDATOR_CLICK);
            squad_set_banner(7u, 70u);
        } else if (p->kind == POI_CHOPPER_LZ && dist_m <= 34) {
            p->active = 0u;
            *out_chopper_extracted = 1u;
            return 1u;
        }
    }
    return 0u;
}

void map_poi_render(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < MAX_POIS; i++) {
        const PointOfInterest *p = &pois[i];
        if (p->active == 0u) continue;
        if (p->kind == POI_CHOPPER_LZ) {
            (void)video_draw_asset(CROM_ID_POI_CHOPPER, (s16)(p->wx - cam_x - 24), (s16)(p->wy - cam_y - 24), 0u);
        } else if (p->kind == POI_HOSTAGE) {
            (void)video_draw_asset(CROM_ID_POI_HOSTAGE, (s16)(p->wx - cam_x - 16), (s16)(p->wy - cam_y - 16), 0u);
        } else if (p->kind == POI_SUPPLY_DROP) {
            (void)video_draw_asset(CROM_ID_POI_CRATE, (s16)(p->wx - cam_x - 8), (s16)(p->wy - cam_y - 8), 0u);
            if (p->hold_progress > 0u && ((p->hold_progress & 4u) == 0u)) {
                (void)video_draw_asset(CROM_ID_FX_RETICLE, (s16)(p->wx - cam_x - 8), (s16)(p->wy - cam_y - 8), 0u);
            }
        } else {
            (void)video_draw_asset(CROM_ID_POI_BLOOD, (s16)(p->wx - cam_x - 8), (s16)(p->wy - cam_y - 8), 0u);
        }
    }
}

void map_poi_draw_hud_arrows(s16 cam_x, s16 cam_y, u8 blink_tick) {
    static const char *const k_poi_tags[4] = { "OTAGE", "CAISSE", "PISTE", "HÉLICO" };
    u8 i;
    if ((blink_tick & 8u) != 0u) return;

    for (i = 0u; i < MAX_POIS; i++) {
        const PointOfInterest *p = &pois[i];
        const char *tag;
        s16 sx, sy;
        u8 tx, ty, pal, glyph;

        if (p->active == 0u) continue;
        sx = (s16)(p->wx - cam_x);
        sy = (s16)(p->wy - cam_y);
        if (sx >= 8 && sx < (SCREEN_W - 8) && sy >= 40 && sy < (SCREEN_H - 16)) continue;

        tag = k_poi_tags[p->kind & 3u];
        pal = (p->kind == POI_CHOPPER_LZ) ? HUD_PAL_RED :
              ((p->kind == POI_SUPPLY_DROP) ? HUD_PAL_GOLD : HUD_PAL_GREEN);

        tx = (sx < 8) ? 0u : ((sx >= SCREEN_W - 8) ? 33u : (u8)((u16)sx >> 3));
        if (tx > 33u) tx = 33u;
        ty = (sy < 44) ? 5u : ((sy >= SCREEN_H - 20) ? 25u : (u8)((u16)sy >> 3));
        if (ty < 5u) ty = 5u; else if (ty > 25u) ty = 25u;

        if (sy < 44) {
            glyph = HUD_GLYPH_ARR_UP;
            fix_hud_put_tile(tx, 5u, pal, glyph);
            fix_hud_puts((u8)(tx + 1u), 5u, pal, tag);
        } else if (sy >= SCREEN_H - 20) {
            glyph = HUD_GLYPH_ARR_DOWN;
            fix_hud_put_tile(tx, 25u, pal, glyph);
            fix_hud_puts((u8)(tx + 1u), 25u, pal, tag);
        } else if (sx < 8) {
            fix_hud_put_tile(0u, ty, pal, HUD_GLYPH_ARR_LEFT);
            fix_hud_puts(1u, ty, pal, tag);
        } else {
            fix_hud_puts(33u, ty, pal, tag);
            fix_hud_put_tile(39u, ty, pal, HUD_GLYPH_ARR_RIGHT);
        }
    }
}

u16 map_poi_get_weapon_buff_timer(void) {
    return g_weapon_buff_timer;
}
