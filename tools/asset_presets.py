#!/usr/bin/env python3
"""
asset_presets.py — Preset catalogs & crisp pixel-art FX/prop builders (Jalons 1..4)
HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
"""

from typing import Dict, List, Tuple
import numpy as np
from PIL import Image


JALON1_PRESET: List[Dict[str, object]] = [
    {"name": "dutch_normal", "source": "squad_sprites.jpeg",   "crop": [140, 110, 58, 114], "size": [32, 32], "opaque": False, "tint": None,              "group": "dutch_normal"},
    {"name": "dutch_mud",    "source": "squad_sprites.jpeg",   "crop": [830, 110, 74, 114], "size": [32, 32], "opaque": False, "tint": None,              "group": "dutch_mud"},
    {"name": "guerrilla",    "source": "squad_sprites.jpeg",   "crop": [368, 610, 60, 114], "size": [32, 32], "opaque": False, "tint": "guerrilla_khaki", "group": "guerrilla"},
    {"name": "predator",     "source": "predators_sheet.jpeg", "crop": [112, 110, 62, 110], "size": [32, 32], "opaque": False, "tint": None,              "group": "predator"},
    {"name": "tile_jungle",  "source": "jungle_tileset.jpeg",  "crop": [44, 130, 48, 48],   "size": [16, 16], "opaque": True,  "tint": None,              "group": "biome_jungle"},
    {"name": "tile_mud",     "source": "jungle_tileset.jpeg",  "crop": [215, 490, 48, 48],  "size": [16, 16], "opaque": True,  "tint": "mud_rich",        "group": "biome_mud"},
    {"name": "tile_water",   "source": "jungle_tileset.jpeg",  "crop": [202, 160, 48, 48],  "size": [16, 16], "opaque": True,  "tint": None,              "group": "biome_water"},
]

JALON2_EXTRA: List[Dict[str, object]] = [
    {"name": "tile_dirt",    "source": "jungle_tileset.jpeg",  "crop": [74, 210, 48, 48],   "size": [16, 16], "opaque": True,  "tint": None,        "group": "biome_dirt"},
    {"name": "tile_bridge",  "source": "jungle_tileset.jpeg",  "crop": [72, 348, 48, 48],   "size": [16, 16], "opaque": True,  "tint": None,        "group": "biome_dirt"},
    {"name": "tile_tree",    "source": "jungle_tileset.jpeg",  "crop": [320, 320, 48, 48],  "size": [16, 16], "opaque": True,  "tint": "tree_deep", "group": "biome_jungle"},
    {"name": "tile_rock",    "source": "jungle_tileset.jpeg",  "crop": [890, 135, 48, 48],  "size": [16, 16], "opaque": True,  "tint": "rock_cool", "group": "biome_rock"},
    {"name": "fx_bullet",    "source": "__procedural__",       "crop": [0, 0, 16, 16],      "size": [16, 16], "opaque": False, "tint": "bullet",    "group": "fx_weapons"},
    {"name": "fx_reticle",   "source": "__procedural__",       "crop": [0, 0, 16, 16],      "size": [16, 16], "opaque": False, "tint": "reticle",   "group": "fx_weapons"},
    {"name": "fx_dogtag",    "source": "__procedural__",       "crop": [0, 0, 16, 16],      "size": [16, 16], "opaque": False, "tint": "dogtag",    "group": "fx_loot"},
]

JALON3_EXTRA: List[Dict[str, object]] = [
    {"name": "blain_normal",   "source": "squad_sprites.jpeg",   "crop": [141, 278, 60, 112], "size": [32, 32], "opaque": False, "tint": None,         "group": "blain_normal"},
    {"name": "blain_mud",      "source": "squad_sprites.jpeg",   "crop": [831, 278, 76, 112], "size": [32, 32], "opaque": False, "tint": None,         "group": "blain_mud"},
    {"name": "billy_normal",   "source": "squad_sprites.jpeg",   "crop": [142, 446, 62, 112], "size": [32, 32], "opaque": False, "tint": None,         "group": "billy_normal"},
    {"name": "billy_mud",      "source": "squad_sprites.jpeg",   "crop": [831, 446, 68, 112], "size": [32, 32], "opaque": False, "tint": None,         "group": "billy_mud"},
    {"name": "dillon_normal",  "source": "squad_sprites.jpeg",   "crop": [370, 446, 56, 112], "size": [32, 32], "opaque": False, "tint": "dillon_cia", "group": "dillon_normal"},
    {"name": "dillon_mud",     "source": "squad_sprites.jpeg",   "crop": [831, 446, 68, 112], "size": [32, 32], "opaque": False, "tint": "mud_rich",   "group": "dillon_mud"},
    {"name": "anna_normal",    "source": "squad_sprites.jpeg",   "crop": [143, 612, 54, 112], "size": [32, 32], "opaque": False, "tint": None,         "group": "anna_normal"},
    {"name": "anna_mud",       "source": "squad_sprites.jpeg",   "crop": [831, 612, 70, 112], "size": [32, 32], "opaque": False, "tint": None,         "group": "anna_mud"},
    {"name": "hound",          "source": "predators_sheet.jpeg", "crop": [44, 434, 52, 98],   "size": [32, 32], "opaque": False, "tint": None,         "group": "hound"},
    {"name": "predator_cloak", "source": "predators_sheet.jpeg", "crop": [976, 110, 66, 110], "size": [32, 32], "opaque": False, "tint": None,         "group": "predator_cloak"},
    {"name": "fx_grenade",     "source": "__procedural__",       "crop": [0, 0, 16, 16],      "size": [16, 16], "opaque": False, "tint": "grenade",    "group": "fx_weapons"},
    {"name": "fx_laser_dot",   "source": "__procedural__",       "crop": [0, 0, 16, 16],      "size": [16, 16], "opaque": False, "tint": "laser_dot",  "group": "fx_laser"},
    {"name": "fx_plasma",      "source": "__procedural__",       "crop": [0, 0, 16, 16],      "size": [16, 16], "opaque": False, "tint": "plasma",     "group": "fx_plasma"},
]

JALON4_EXTRA: List[Dict[str, object]] = [
    {"name": "elder_p1",     "source": "predators_sheet.jpeg", "crop": [44, 704, 90, 128],   "size": [48, 48], "opaque": False, "tint": None,         "group": "elder_p1"},
    {"name": "elder_p2",     "source": "predators_sheet.jpeg", "crop": [150, 704, 95, 128],  "size": [48, 48], "opaque": False, "tint": "elder_rage", "group": "elder_p2"},
    {"name": "trap_barrel",  "source": "jungle_tileset.jpeg",  "crop": [686, 753, 29, 43],   "size": [16, 16], "opaque": False, "tint": None,         "group": "props_warm"},
    {"name": "trap_punji",   "source": "traps_boss.jpeg",      "crop": [50, 522, 226, 92],   "size": [32, 32], "opaque": False, "tint": None,         "group": "trap_punji"},
    {"name": "trap_log",     "source": "traps_boss.jpeg",      "crop": [88, 164, 142, 34],   "size": [64, 32], "opaque": False, "tint": "masked_log", "group": "trap_log"},
    {"name": "trap_lever",   "source": "__procedural__",       "crop": [0, 0, 16, 16],       "size": [16, 16], "opaque": False, "tint": "lever",      "group": "props_warm"},
    {"name": "poi_hostage",  "source": "jungle_tileset.jpeg",  "crop": [998, 640, 58, 68],   "size": [32, 32], "opaque": False, "tint": None,         "group": "poi_props"},
    {"name": "poi_crate",    "source": "jungle_tileset.jpeg",  "crop": [1060, 783, 55, 55],  "size": [16, 16], "opaque": False, "tint": None,         "group": "poi_props"},
    {"name": "poi_blood",    "source": "__procedural__",       "crop": [0, 0, 16, 16],       "size": [16, 16], "opaque": False, "tint": "green_blood","group": "fx_blood"},
    {"name": "poi_chopper",  "source": "scenes_cultes.jpeg",   "crop": [934, 522, 178, 138], "size": [48, 48], "opaque": False, "tint": "chopper",    "group": "poi_chopper"},
]


def build_procedural_fx_16x16(kind: str) -> Image.Image:
    """Build crisp pixel-art 16x16 RGBA FX & trigger sprites."""
    rgba = np.zeros((16, 16, 4), dtype=np.uint8)
    rgba[:, :, 0] = 255; rgba[:, :, 2] = 255
    pal_map: Dict[str, Tuple[int, int, int, int]] = {
        ".": (255, 0, 255, 0),   "k": (24, 16, 16, 255),   "r": (248, 36, 36, 255),
        "d": (140, 12, 20, 255), "o": (255, 160, 28, 255), "y": (255, 244, 130, 255),
        "w": (255, 255, 255, 255), "s": (130, 145, 160, 255), "c": (210, 228, 242, 255),
        "b": (40, 160, 255, 255), "e": (140, 235, 255, 255),
        "g": (36, 250, 72, 255), "l": (170, 255, 110, 255), "m": (148, 98, 48, 255),
    }
    arts: Dict[str, List[str]] = {
        "bullet": [
            "................", "................", "................", "................", "......kkkk......", ".....koooook....", "....koyyyyyok...", "....koywwwwok...",
            "....koywwwwok...", "....koyyyyyok...", ".....koooook....", "......kkkk......", "................", "................", "................", "................",
        ],
        "grenade": [
            ".......oo.......", "....oooooooo....", "...oorrrrrroo...", "..oorryyyyrroo..", ".ooryyyyyyyyroo.", ".oryyywwwwyyyro.", "ooryywwwwwwyyroo", "oryyywwwwwwyyyro",
            "oryyywwwwwwyyyro", "ooryywwwwwwyyroo", ".oryyywwwwyyyro.", ".ooryyyyyyyyroo.", "..oorryyyyrroo..", "...oorrrrrroo...", "....oooooooo....", ".......oo.......",
        ],
        "laser_dot": [
            "................", "................", "................", "................", "......dddd......", ".....drrrrd.....", "....drrwwrrd....", "....drwwwwrd....",
            "....drwwwwrd....", "....drrwwrrd....", ".....drrrrd.....", "......dddd......", "................", "................", "................", "................",
        ],
        "plasma": [
            "................", "................", ".....bbbbbb.....", "...bbbeeeebbb...", "..bbeeeeeeeebb..", "..beeewwwwweeb..", "..beewwwwwwweb..", "..beewwwwwwweb..",
            "..beewwwwwwweb..", "..beeewwwwweeb..", "..bbeeeeeeeebb..", "...bbbeeeebbb...", ".....bbbbbb.....", "................", "................", "................",
        ],
        "reticle": [
            "rrrr........rrrr", "rwwr........rwwr", "rw............wr", "rr............rr", "................", ".......rr.......", "......ryyr......", ".....ry..yr.....",
            ".....ry..yr.....", "......ryyr......", ".......rr.......", "................", "rr............rr", "rw............wr", "rwwr........rwwr", "rrrr........rrrr",
        ],
        "dogtag": [
            "......kkkk......", ".....kssssk.....", "....ks....sk....", "....ks.kkkkk....", "...kkkkcccckk...", "..kssskcwccsk...", "..kscskccccsk...", "..kssskcscsck...",
            "..kscskccccsk...", "..ksssskccssk...", "...kkkkksssk....", ".......kkkk.....", "................", "................", "................", "................",
        ],
        "lever": [
            "yyy..........yyy", "y..............y", "y.....kkkk.....y", ".....koyyok.....", ".....koyyok.....", "......kmmk......", "......kmmk......", "......kmmk......",
            ".....kkmmkk.....", "....kmmmmmmk....", "...kmmoyyommk...", "...kmmmmmmmmk...", "...kkkkkkkkkk...", "y..............y", "y..............y", "yyy..........yyy",
        ],
        "green_blood": [
            "................", "....kk..........", "...kggk....kk...", "...kgllk..kggk..", "....kggk..kglk..", "......kk...kk...", "..kk....kkk.....", ".kggk..kgggk....",
            ".kgllk.kgllgk...", "..kggk..kgggk...", "...kk....kkk....", "..........kggk..", ".....kk...kglk..", "....kggk...kk...", ".....kk.........", "................",
        ],
    }
    for y, row in enumerate(arts.get(kind, arts["bullet"])):
        for x, ch in enumerate(row):
            rgba[y, x] = pal_map[ch]
    return Image.fromarray(rgba, mode="RGBA")


def build_masked_deadfall_log(src_img: Image.Image, crop_xywh: Tuple[int, int, int, int]) -> Image.Image:
    """Extract real wood texture from traps_boss.jpeg masked into a crisp 64x32 rope-bound deadfall log."""
    x, y, w, h = crop_xywh
    tex = np.array(src_img.convert("RGB").crop((x, y, x + w, y + h)).resize((60, 18), Image.Resampling.BOX), dtype=np.uint8)
    rgba = np.zeros((32, 64, 4), dtype=np.uint8)
    rgba[:, :, 0] = 255; rgba[:, :, 2] = 255

    # Draw vertical suspension ropes at x=12..14 and x=49..51 (y=0..8)
    for rx in (12, 13, 14, 49, 50, 51):
        for ry in range(0, 9):
            col = (40, 28, 18, 255) if rx in (12, 14, 49, 51) else (196, 164, 96, 255)
            rgba[ry, rx] = col

    # Cylindrical log body y=8..25, x=2..61 with rounded endcaps and dark bark outline
    for ly in range(18):
        trim = 2 if ly in (0, 17) else (1 if ly in (1, 16) else 0)
        for lx in range(trim, 60 - trim):
            px = tex[ly, lx]
            is_border = (ly in (0, 17)) or (lx in (trim, 59 - trim))
            if is_border:
                rgba[8 + ly, 2 + lx] = (32, 22, 14, 255)
            elif lx in (10, 11, 12, 47, 48, 49):
                rgba[8 + ly, 2 + lx] = (198, 166, 96, 255)  # Rope bindings around trunk
            else:
                rgba[8 + ly, 2 + lx] = (int(px[0]), int(px[1]), int(px[2]), 255)
    return Image.fromarray(rgba, mode="RGBA")


def build_masked_chopper(src_img: Image.Image, crop_xywh: Tuple[int, int, int, int]) -> Image.Image:
    """Extract Huey chopper from scenes_cultes.jpeg while stripping lush green grass background."""
    x, y, w, h = crop_xywh
    sub = np.array(src_img.convert("RGB").crop((x, y, x + w, y + h)).resize((48, 48), Image.Resampling.BOX), dtype=np.uint8)
    r, g, b = sub[:, :, 0].astype(np.int16), sub[:, :, 1].astype(np.int16), sub[:, :, 2].astype(np.int16)
    # Grass background has strong green dominance; Huey olive metal/glass/skids & rotor have lower G-R or dark/grey tones
    yy, xx = np.mgrid[0:48, 0:48]
    # Elliptical fuselage + tailboom + main rotor X-cross mask to guarantee clean transparent silhouette
    fuselage = (((xx - 20) * (xx - 20)) / 150.0 + ((yy - 26) * (yy - 26)) / 95.0) <= 1.0
    tailboom = (xx >= 24) & (xx <= 45) & (np.abs((yy - 24) - (20 - (xx - 24)) * 0.55) <= 4.2)
    rotor_a = np.abs((yy - 23) - (xx - 22) * 0.65) <= 1.6
    rotor_b = np.abs((yy - 23) + (xx - 22) * 0.65) <= 1.6
    rotor_in = ((xx - 22) ** 2 + (yy - 23) ** 2) <= 22 * 22
    grass_bg = (g > r + 16) & (g > b + 24) & (~fuselage)
    fg = ((fuselage | tailboom) & (~grass_bg)) | ((rotor_a | rotor_b) & rotor_in)

    rgba = np.zeros((48, 48, 4), dtype=np.uint8)
    rgba[:, :, 0] = 255; rgba[:, :, 2] = 255
    rgba[fg, :3] = sub[fg]
    rgba[fg, 3] = 255
    # Highlight rotor blades crisply
    blades = (rotor_a | rotor_b) & rotor_in & (~fuselage)
    rgba[blades] = (210, 220, 225, 255)
    return Image.fromarray(rgba, mode="RGBA")
