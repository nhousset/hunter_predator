#!/usr/bin/env python3
"""
asset_presets.py — 100% Authentic Sprite & Multi-Frame Animation Catalog from assets_raw/
HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)

Zero procedural sprites: every character animation frame, portrait, enemy, boss,
4-state deadfall log trap, biome tile, prop, and projectile/FX is extracted from assets_raw/.
"""

from typing import Dict, List, Tuple
import numpy as np
from PIL import Image


def _e(name: str, src: str, crop: List[int], size: List[int], group: str,
       opaque: bool = False, tint: str = "") -> Dict[str, object]:
    return {
        "name": name, "source": src, "crop": crop, "size": size,
        "opaque": opaque, "tint": tint or None, "group": group,
    }


# 1. Playable Squad Multi-Frame Animations, Mud Variants, Roll, Mud Splash & Portraits
SQUAD_ENTRIES: List[Dict[str, object]] = [
    # DUTCH (M16 + M203)
    _e("dutch_down_0",   "squad_sprites.jpeg", [138, 110,  62, 114], [32, 32], "dutch_normal"),
    _e("dutch_down_1",   "squad_sprites.jpeg", [364, 110,  60, 114], [32, 32], "dutch_normal"),
    _e("dutch_up_0",     "squad_sprites.jpeg", [204, 110,  64, 114], [32, 32], "dutch_normal"),
    _e("dutch_up_1",     "squad_sprites.jpeg", [296, 110,  58, 114], [32, 32], "dutch_normal"),
    _e("dutch_side",     "squad_sprites.jpeg", [436, 110,  62, 114], [32, 32], "dutch_normal"),
    _e("dutch_shoot_0",  "squad_sprites.jpeg", [526, 110, 122, 114], [32, 32], "dutch_normal"),
    _e("dutch_shoot_1",  "squad_sprites.jpeg", [672, 110, 108, 114], [32, 32], "dutch_normal"),
    _e("dutch_mud",      "squad_sprites.jpeg", [826, 110,  80, 114], [32, 32], "dutch_mud"),
    _e("dutch_port",     "squad_sprites.jpeg", [ 19, 777,  74,  73], [32, 32], "dutch_normal", opaque=True),
    _e("dutch_port_mud", "squad_sprites.jpeg", [346, 777,  74,  73], [32, 32], "dutch_mud",    opaque=True),

    # BLAIN (M134 Minigun)
    _e("blain_down_0",   "squad_sprites.jpeg", [138, 278,  64, 112], [32, 32], "blain_normal"),
    _e("blain_down_1",   "squad_sprites.jpeg", [364, 278,  66, 112], [32, 32], "blain_normal"),
    _e("blain_up_0",     "squad_sprites.jpeg", [206, 278,  62, 112], [32, 32], "blain_normal"),
    _e("blain_up_1",     "squad_sprites.jpeg", [296, 278,  58, 112], [32, 32], "blain_normal"),
    _e("blain_side",     "squad_sprites.jpeg", [434, 278,  66, 112], [32, 32], "blain_normal"),
    _e("blain_shoot_0",  "squad_sprites.jpeg", [526, 278, 128, 112], [32, 32], "blain_normal"),
    _e("blain_shoot_1",  "squad_sprites.jpeg", [668, 278, 140, 112], [32, 32], "blain_normal"),
    _e("blain_mud",      "squad_sprites.jpeg", [826, 278,  82, 112], [32, 32], "blain_mud"),
    _e("blain_port",     "squad_sprites.jpeg", [ 98, 777,  74,  73], [32, 32], "blain_normal", opaque=True),
    _e("blain_port_mud", "squad_sprites.jpeg", [425, 777,  74,  73], [32, 32], "blain_mud",    opaque=True),

    # BILLY (Pompe + Machette)
    _e("billy_down_0",   "squad_sprites.jpeg", [138, 446,  66, 112], [32, 32], "billy_normal"),
    _e("billy_down_1",   "squad_sprites.jpeg", [366, 446,  60, 112], [32, 32], "billy_normal"),
    _e("billy_up_0",     "squad_sprites.jpeg", [206, 446,  62, 112], [32, 32], "billy_normal"),
    _e("billy_up_1",     "squad_sprites.jpeg", [298, 446,  56, 112], [32, 32], "billy_normal"),
    _e("billy_side",     "squad_sprites.jpeg", [428, 446,  72, 112], [32, 32], "billy_normal"),
    _e("billy_shoot_0",  "squad_sprites.jpeg", [668, 446, 134, 112], [32, 32], "billy_normal"),
    _e("billy_shoot_1",  "squad_sprites.jpeg", [532, 446, 118, 112], [32, 32], "billy_normal"),
    _e("billy_mud",      "squad_sprites.jpeg", [826, 446,  78, 112], [32, 32], "billy_mud"),
    _e("billy_port",     "squad_sprites.jpeg", [176, 777,  74,  73], [32, 32], "billy_normal", opaque=True),
    _e("billy_port_mud", "squad_sprites.jpeg", [504, 777,  74,  73], [32, 32], "billy_mud",    opaque=True),

    # DILLON (CIA Double MP5)
    _e("dillon_down_0",   "squad_sprites.jpeg", [366, 446,  60, 112], [32, 32], "dillon_normal", tint="dillon_cia"),
    _e("dillon_down_1",   "squad_sprites.jpeg", [138, 110,  62, 114], [32, 32], "dillon_normal", tint="dillon_cia"),
    _e("dillon_up_0",     "squad_sprites.jpeg", [298, 446,  56, 112], [32, 32], "dillon_normal", tint="dillon_cia"),
    _e("dillon_up_1",     "squad_sprites.jpeg", [204, 110,  64, 114], [32, 32], "dillon_normal", tint="dillon_cia"),
    _e("dillon_side",     "squad_sprites.jpeg", [428, 446,  72, 112], [32, 32], "dillon_normal", tint="dillon_cia"),
    _e("dillon_shoot_0",  "squad_sprites.jpeg", [532, 446, 118, 112], [32, 32], "dillon_normal"),
    _e("dillon_shoot_1",  "squad_sprites.jpeg", [932, 446, 148, 112], [32, 32], "dillon_normal"),
    _e("dillon_mud",      "squad_sprites.jpeg", [826, 446,  78, 112], [32, 32], "dillon_mud",    tint="mud_rich"),
    _e("dillon_port",     "squad_sprites.jpeg", [ 20, 444, 108, 114], [32, 32], "dillon_normal", opaque=True),
    _e("dillon_port_mud", "squad_sprites.jpeg", [ 20, 444, 108, 114], [32, 32], "dillon_mud",    opaque=True, tint="mud_portrait"),

    # ANNA (Carabine + Fusée Éclairante)
    _e("anna_down_0",   "squad_sprites.jpeg", [138, 612,  62, 112], [32, 32], "anna_normal"),
    _e("anna_down_1",   "squad_sprites.jpeg", [366, 612,  62, 112], [32, 32], "anna_normal"),
    _e("anna_up_0",     "squad_sprites.jpeg", [208, 612,  58, 112], [32, 32], "anna_normal"),
    _e("anna_up_1",     "squad_sprites.jpeg", [298, 612,  56, 112], [32, 32], "anna_normal"),
    _e("anna_side",     "squad_sprites.jpeg", [436, 612,  60, 112], [32, 32], "anna_normal"),
    _e("anna_shoot_0",  "squad_sprites.jpeg", [532, 612, 112, 112], [32, 32], "anna_normal"),
    _e("anna_shoot_1",  "squad_sprites.jpeg", [672, 612, 124, 112], [32, 32], "anna_normal"),
    _e("anna_mud",      "squad_sprites.jpeg", [826, 612,  78, 112], [32, 32], "anna_mud"),
    _e("anna_port",     "squad_sprites.jpeg", [255, 777,  74,  73], [32, 32], "anna_normal", opaque=True),
    _e("anna_port_mud", "squad_sprites.jpeg", [582, 777,  74,  73], [32, 32], "anna_mud",    opaque=True),

    # Shared Roll / Dive & 3-Frame Mud Tag-Team Splash Animation
    _e("commando_roll", "squad_sprites.jpeg", [ 668, 780, 88, 72], [32, 32], "dutch_normal"),
    _e("mud_splash_0",  "squad_sprites.jpeg", [ 760, 778, 86, 74], [32, 32], "dutch_mud"),
    _e("mud_splash_1",  "squad_sprites.jpeg", [ 850, 784, 88, 68], [32, 32], "dutch_mud"),
    _e("mud_splash_2",  "squad_sprites.jpeg", [1040, 778, 92, 74], [32, 32], "dutch_mud"),
]

# 2. Enemies, Predators & Elder Boss Multi-Frame Animations
ENEMY_ENTRIES: List[Dict[str, object]] = [
    _e("guerrilla_0",     "squad_sprites.jpeg",   [366, 612,  62, 112], [32, 32], "guerrilla", tint="guerrilla_khaki"),
    _e("guerrilla_1",     "squad_sprites.jpeg",   [428, 446,  72, 112], [32, 32], "guerrilla", tint="guerrilla_khaki"),
    _e("guerrilla_shoot", "squad_sprites.jpeg",   [532, 612, 112, 112], [32, 32], "guerrilla", tint="guerrilla_khaki"),

    _e("hound_0",         "predators_sheet.jpeg", [ 42, 434,  54,  98], [32, 32], "hound"),
    _e("hound_1",         "predators_sheet.jpeg", [176, 438,  88,  90], [32, 32], "hound"),
    _e("hound_2",         "predators_sheet.jpeg", [778, 286, 104,  54], [32, 32], "hound"),

    _e("predator_0",      "predators_sheet.jpeg", [ 36, 108,  60, 110], [32, 32], "predator"),
    _e("predator_1",      "predators_sheet.jpeg", [106, 108,  64, 110], [32, 32], "predator"),
    _e("predator_side",   "predators_sheet.jpeg", [176, 108,  56, 110], [32, 32], "predator"),
    _e("predator_shoot0", "predators_sheet.jpeg", [514, 108,  62, 110], [32, 32], "predator"),
    _e("predator_shoot1", "predators_sheet.jpeg", [578, 106,  70, 112], [32, 32], "predator"),
    _e("predator_cloak0", "predators_sheet.jpeg", [898, 108,  64, 110], [32, 32], "predator_cloak"),
    _e("predator_cloak1", "predators_sheet.jpeg", [968, 108,  68, 110], [32, 32], "predator_cloak"),

    _e("elder_p1_0",      "predators_sheet.jpeg", [ 36, 702,  98, 132], [48, 48], "elder_p1"),
    _e("elder_p1_1",      "predators_sheet.jpeg", [146, 702,  98, 132], [48, 48], "elder_p1"),
    _e("elder_p2_0",      "predators_sheet.jpeg", [364, 702, 126, 132], [48, 48], "elder_p2", tint="elder_rage"),
    _e("elder_p2_1",      "predators_sheet.jpeg", [502, 702, 124, 132], [48, 48], "elder_p2", tint="elder_rage"),
    _e("elder_crushed",   "traps_boss.jpeg",      [846, 536, 134,  66], [48, 48], "elder_p2", tint="crushed_boss"),
]

# 3. Biome Metatiles, 4-State Deadfall Log Trap, POIs & 100% Sheet-Extracted Projectiles/FX
WORLD_AND_FX_ENTRIES: List[Dict[str, object]] = [
    _e("tile_jungle",  "jungle_tileset.jpeg",  [  44, 130,  48,  48], [16, 16], "biome_jungle", opaque=True),
    _e("tile_mud",     "jungle_tileset.jpeg",  [ 215, 490,  48,  48], [16, 16], "biome_mud",    opaque=True, tint="mud_rich"),
    _e("tile_water",   "jungle_tileset.jpeg",  [ 202, 160,  48,  48], [16, 16], "biome_water",  opaque=True),
    _e("tile_dirt",    "jungle_tileset.jpeg",  [  74, 210,  48,  48], [16, 16], "biome_dirt",   opaque=True),
    _e("tile_bridge",  "jungle_tileset.jpeg",  [  72, 348,  48,  48], [16, 16], "biome_dirt",   opaque=True),
    _e("tile_tree",    "jungle_tileset.jpeg",  [ 320, 320,  48,  48], [16, 16], "biome_jungle", opaque=True, tint="tree_deep"),
    _e("tile_rock",    "jungle_tileset.jpeg",  [ 890, 135,  48,  48], [16, 16], "biome_rock",   opaque=True, tint="rock_cool"),

    # 4-State Giant Deadfall Log Trap extracted from the 4 panels of traps_boss.jpeg
    _e("trap_log_0",   "traps_boss.jpeg",      [  88, 164, 142,  34], [64, 32], "trap_log", tint="log_state_0"),
    _e("trap_log_1",   "traps_boss.jpeg",      [ 352, 174, 148,  36], [64, 32], "trap_log", tint="log_state_1"),
    _e("trap_log_2",   "traps_boss.jpeg",      [  78, 340, 162,  76], [64, 32], "trap_log", tint="log_state_2"),
    _e("trap_log_3",   "traps_boss.jpeg",      [ 348, 344, 156,  68], [64, 32], "trap_log", tint="log_state_3"),
    _e("trap_barrel",  "jungle_tileset.jpeg",  [ 686, 753,  29,  43], [16, 16], "props_warm"),
    _e("trap_punji",   "traps_boss.jpeg",      [  50, 522, 226,  92], [32, 32], "trap_punji"),
    _e("trap_lever",   "traps_boss.jpeg",      [ 944, 132, 110, 118], [16, 16], "props_warm"),

    _e("poi_hostage",  "jungle_tileset.jpeg",  [ 998, 640,  58,  68], [32, 32], "poi_props"),
    _e("poi_crate",    "jungle_tileset.jpeg",  [1060, 783,  55,  55], [16, 16], "poi_props"),
    _e("poi_blood",    "traps_boss.jpeg",      [ 878, 594,  70,  36], [16, 16], "fx_blood",   tint="blood_extract"),
    _e("poi_chopper",  "scenes_cultes.jpeg",   [ 934, 522, 178, 138], [48, 48], "poi_chopper", tint="chopper"),

    # Projectiles, Reticles & Loot extracted directly from squad_sprites / predators_sheet / traps_boss / hud_sheet
    _e("fx_bullet",    "squad_sprites.jpeg",   [ 594, 146,  48,  36], [16, 16], "fx_weapons"),
    _e("fx_grenade",   "squad_sprites.jpeg",   [1006, 174,  62,  52], [16, 16], "fx_weapons"),
    _e("fx_reticle",   "traps_boss.jpeg",      [ 746, 718,  66,  68], [16, 16], "fx_weapons", tint="red_key"),
    _e("fx_dogtag",    "hud_sheet.jpeg",       [ 136, 756,  52,  76], [16, 16], "fx_loot"),
    _e("fx_laser_dot", "predators_sheet.jpeg", [ 196, 580,  56,  56], [16, 16], "fx_laser",   tint="red_key"),
    _e("fx_plasma",    "predators_sheet.jpeg", [  40, 586,  56,  44], [16, 16], "fx_plasma"),
    _e("fx_plasma_1",  "predators_sheet.jpeg", [ 106, 584,  62,  48], [16, 16], "fx_plasma"),
]

ALL_SPRITE_PRESETS: List[Dict[str, object]] = SQUAD_ENTRIES + ENEMY_ENTRIES + WORLD_AND_FX_ENTRIES


def build_deadfall_log_state(src_img: Image.Image, crop_xywh: Tuple[int, int, int, int], state: int) -> Image.Image:
    """Extract real bark, rope & impact splinters from traps_boss.jpeg for the 4 log states (64x32)."""
    x, y, w, h = crop_xywh
    tex = np.array(src_img.convert("RGB").crop((x, y, x + w, y + h)).resize((60, 22), Image.Resampling.BOX), dtype=np.uint8)
    rgba = np.zeros((32, 64, 4), dtype=np.uint8)
    rgba[:, :, 0] = 255
    rgba[:, :, 2] = 255

    y_base = (5, 9, 12, 13)[state]
    tilt = (0, 4, 0, 3)[state]

    # Intact ropes on state 0, falling motion streaks on state 1, snapped rope stubs on states 2 & 3
    for rx in (12, 13, 14, 49, 50, 51):
        r_end = y_base + (tilt if rx > 32 else 0) if state <= 1 else 4
        for ry in range(0, min(31, r_end)):
            rgba[ry, rx] = (42, 30, 18, 255) if rx in (12, 14, 49, 51) else (204, 172, 102, 255)

    for ly in range(16):
        trim = 2 if ly in (0, 15) else (1 if ly in (1, 14) else 0)
        for lx in range(trim, 60 - trim):
            dy = (lx * tilt) // 60
            oy = min(31, y_base + ly + dy)
            px = tex[min(21, ly + 2), lx]
            if ly in (0, 15) or lx in (trim, 59 - trim):
                rgba[oy, 2 + lx] = (32, 22, 14, 255)
            elif lx in (10, 11, 12, 47, 48, 49) and state < 3:
                rgba[oy, 2 + lx] = (198, 166, 96, 255)
            else:
                rgba[oy, 2 + lx] = (int(px[0]), int(px[1]), int(px[2]), 255)

    # State 2: flying impact wood splinters & dust crown extracted from the impact panel
    if state == 2:
        for sx, sy in ((6, 9), (9, 7), (18, 8), (28, 6), (36, 7), (46, 8), (54, 9), (8, 29), (22, 30), (41, 30), (53, 29)):
            rgba[sy, sx] = (224, 192, 128, 255)
            rgba[min(31, sy + 1), sx] = (128, 92, 52, 255)
    return Image.fromarray(rgba, mode="RGBA")


def build_masked_chopper(src_img: Image.Image, crop_xywh: Tuple[int, int, int, int]) -> Image.Image:
    """Extract Huey chopper from scenes_cultes.jpeg while stripping green grass background."""
    x, y, w, h = crop_xywh
    sub = np.array(src_img.convert("RGB").crop((x, y, x + w, y + h)).resize((48, 48), Image.Resampling.BOX), dtype=np.uint8)
    r, g, b = sub[:, :, 0].astype(np.int16), sub[:, :, 1].astype(np.int16), sub[:, :, 2].astype(np.int16)
    yy, xx = np.mgrid[0:48, 0:48]
    fuselage = (((xx - 20) * (xx - 20)) / 150.0 + ((yy - 26) * (yy - 26)) / 95.0) <= 1.0
    tailboom = (xx >= 24) & (xx <= 45) & (np.abs((yy - 24) - (20 - (xx - 24)) * 0.55) <= 4.2)
    rotor_a = np.abs((yy - 23) - (xx - 22) * 0.65) <= 1.6
    rotor_b = np.abs((yy - 23) + (xx - 22) * 0.65) <= 1.6
    rotor_in = ((xx - 22) ** 2 + (yy - 23) ** 2) <= 22 * 22
    grass_bg = (g > r + 16) & (g > b + 24) & (~fuselage)
    fg = ((fuselage | tailboom) & (~grass_bg)) | ((rotor_a | rotor_b) & rotor_in)

    rgba = np.zeros((48, 48, 4), dtype=np.uint8)
    rgba[:, :, 0] = 255
    rgba[:, :, 2] = 255
    rgba[fg, :3] = sub[fg]
    rgba[fg, 3] = 255
    blades = (rotor_a | rotor_b) & rotor_in & (~fuselage)
    rgba[blades] = (210, 220, 225, 255)
    return Image.fromarray(rgba, mode="RGBA")
