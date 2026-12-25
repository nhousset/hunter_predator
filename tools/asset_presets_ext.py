#!/usr/bin/env python3
"""asset_presets_ext.py — Extended HD Sprite Presets with Uniform Scale (48x48) & Opaque Radar.

HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
"""

from __future__ import annotations
from typing import Dict, List

LOGO_ANIM_SRC = "hd_title_logo_anim"


def _e(
    name: str, src: str, crop: List[int], size: List[int], group: str,
    opaque: bool = False, dither_holes: bool = False, multi_pal: bool = False,
    sgroup: str = "", target_h: float = 0.0, is_ref: bool = False, foot_y: int = 46,
) -> Dict[str, object]:
    return {
        "name": name, "source": src, "crop": crop, "size": size,
        "group": group, "opaque": opaque, "dither_holes": dither_holes,
        "multi_pal": multi_pal, "scale_group": sgroup, "target_h": target_h,
        "is_ref": is_ref, "foot_y": foot_y,
    }


LOGO_ANIM_ENTRIES: List[Dict[str, object]] = [
    _e("logo_hunter",     LOGO_ANIM_SRC, [180,  27, 750, 138], [160, 32], "roul_gold", multi_pal=True),
    _e("logo_predator",   LOGO_ANIM_SRC, [ 41, 163, 1074, 232], [256, 64], "roul_gold", multi_pal=True),
    _e("logo_sheen_0",    LOGO_ANIM_SRC, [ 14, 395, 268, 140], [ 64, 64], "fx_weapons"),
    _e("logo_sheen_1",    LOGO_ANIM_SRC, [300, 395, 267, 140], [ 64, 64], "fx_weapons"),
    _e("logo_sheen_2",    LOGO_ANIM_SRC, [585, 398, 268, 140], [ 64, 64], "fx_weapons"),
    _e("logo_sheen_3",    LOGO_ANIM_SRC, [871, 398, 272, 140], [ 64, 64], "fx_weapons"),
    _e("logo_laser_lock", LOGO_ANIM_SRC, [ 42, 535, 210, 184], [ 64, 64], "fx_laser"),
    _e("logo_slash_0",    LOGO_ANIM_SRC, [315, 536, 233, 197], [ 64, 64], "fx_plasma"),
    _e("logo_slash_1",    LOGO_ANIM_SRC, [597, 535, 245, 205], [ 64, 64], "fx_plasma"),
    _e("logo_slash_2",    LOGO_ANIM_SRC, [892, 549, 209, 182], [ 64, 64], "fx_plasma"),
    _e("logo_start_off",  LOGO_ANIM_SRC, [ 21, 757, 543,  89], [160, 32], "roul_gold"),
    _e("logo_start_on",   LOGO_ANIM_SRC, [588, 757, 543,  89], [160, 32], "roul_gold"),
]

HOSTAGE_GATE_RADAR_ENTRIES: List[Dict[str, object]] = [
    # Standing freed pose is reference H_ref -> scale = 40.0 / H_ref for all hostage frames in 48x48
    _e("hostage_free_0",   "hd_hostages_gate_radar", [257, 128,  87, 150], [48, 48], "loot_green", sgroup="hostage", target_h=40.0, is_ref=True),
    _e("hostage_tied_0",   "hd_hostages_gate_radar", [ 30, 139,  83, 139], [48, 48], "loot_green", sgroup="hostage", target_h=40.0),
    _e("hostage_tied_1",   "hd_hostages_gate_radar", [125, 139, 106, 140], [48, 48], "loot_green", sgroup="hostage", target_h=40.0),
    _e("hostage_salute_0", "hd_hostages_gate_radar", [475, 135,  84, 144], [48, 48], "loot_green", sgroup="hostage", target_h=40.0),
    _e("hostage_salute_1", "hd_hostages_gate_radar", [568, 135, 118, 144], [48, 48], "loot_green", sgroup="hostage", target_h=40.0),
    _e("hostage_salute_2", "hd_hostages_gate_radar", [688, 135, 121, 144], [48, 48], "loot_green", sgroup="hostage", target_h=40.0),
    _e("hostage_climb_0",  "hd_hostages_gate_radar", [941,  55,  76, 223], [48, 48], "loot_green", sgroup="hostage", target_h=40.0),
    _e("hostage_climb_1",  "hd_hostages_gate_radar", [1026, 55, 105, 191], [48, 48], "loot_green", sgroup="hostage", target_h=40.0),
    _e("cage_intact",      "hd_hostages_gate_radar", [ 27, 327, 246, 279], [48, 48], "prop_wood"),
    _e("cage_broken",      "hd_hostages_gate_radar", [290, 325, 273, 285], [48, 48], "prop_wreck"),
    _e("barricade_locked", "hd_hostages_gate_radar", [582, 343, 265, 264], [64, 64], "prop_wood", multi_pal=True),
    _e("barricade_open",   "hd_hostages_gate_radar", [860, 339, 265, 265], [64, 64], "prop_wreck", multi_pal=True),
    _e("radar_hostage_on", "hd_hostages_gate_radar", [ 42, 699,  82,  81], [16, 16], "hud_arr_cool"),
    _e("radar_hostage_off","hd_hostages_gate_radar", [137, 701,  77,  78], [16, 16], "prop_wreck"),
    _e("radar_frame",      "hd_hostages_gate_radar", [864, 653, 253, 173], [64, 48], "radar_hud"),
]

DOGTAG_MEGASHOT_ENTRIES: List[Dict[str, object]] = [
    _e("dogtag_silver_0",  "hd_dogtags_megashots", [ 52,  54,  76, 184], [16, 16], "prop_metal"),
    _e("dogtag_silver_1",  "hd_dogtags_megashots", [158,  55,  93, 181], [16, 16], "prop_metal"),
    _e("dogtag_bronze",    "hd_dogtags_megashots", [523,  59, 136, 171], [16, 16], "roul_gold"),
    _e("dogtag_gold",      "hd_dogtags_megashots", [693,  48, 166, 195], [16, 16], "loot_gold"),
    _e("dogtag_magnet",    "hd_dogtags_megashots", [887,  58, 227, 178], [16, 16], "fx_plasma"),
    _e("mega_fan5",        "hd_dogtags_megashots", [ 48, 301, 241, 264], [32, 32], "fx_weapons"),
    _e("mega_flames2",     "hd_dogtags_megashots", [312, 336, 266, 195], [32, 32], "fx_explosion"),
    _e("mega_crescent",    "hd_dogtags_megashots", [619, 296, 204, 276], [32, 32], "fx_plasma"),
    _e("mega_rockets3",    "hd_dogtags_megashots", [876, 349, 244, 170], [32, 32], "fx_weapons"),
    _e("orb_knife_0",      "hd_dogtags_megashots", [ 39, 625, 102, 102], [16, 16], "prop_metal"),
    _e("orb_knife_1",      "hd_dogtags_megashots", [158, 619, 102, 102], [16, 16], "prop_metal"),
    _e("orb_drone",        "hd_dogtags_megashots", [299, 659, 145, 133], [16, 16], "fx_plasma"),
    _e("shockwave_0",      "hd_dogtags_megashots", [482, 677,  97,  96], [32, 32], "fx_explosion"),
    _e("shockwave_1",      "hd_dogtags_megashots", [593, 651, 147, 149], [48, 48], "fx_explosion"),
    _e("spark_0",          "hd_dogtags_megashots", [948, 651,  86,  82], [16, 16], "fx_weapons"),
]

ANIM_WAVES_ENTRIES: List[Dict[str, object]] = [
    # Vietnam Waves (hd_anim_vietnam_waves): Colonial Regulars, Grenadiers, RPG, Snipers, MG Nest & Villagers
    _e("viet_reg_0",       "hd_anim_vietnam_waves", [ 40, 286,  74, 111], [48, 48], "guerrilla", sgroup="colonial", target_h=40.0, is_ref=True),
    _e("viet_reg_1",       "hd_anim_vietnam_waves", [125, 286,  72, 111], [48, 48], "guerrilla", sgroup="colonial", target_h=40.0),
    _e("viet_gren",        "hd_anim_vietnam_waves", [566, 286, 104, 111], [48, 48], "guerrilla", sgroup="colonial", target_h=40.0),
    _e("viet_rpg",         "hd_anim_vietnam_waves", [684, 306, 137,  91], [48, 48], "guerrilla", sgroup="colonial", target_h=40.0),
    _e("viet_sniper_0",    "hd_anim_vietnam_waves", [ 21, 514, 117,  88], [48, 48], "palm_green", sgroup="colonial", target_h=40.0),
    _e("viet_sniper_1",    "hd_anim_vietnam_waves", [380, 511, 122,  89], [48, 48], "palm_green", sgroup="colonial", target_h=40.0),
    _e("viet_mg_nest",     "hd_anim_vietnam_waves", [520, 491, 125, 110], [48, 48], "guerrilla", sgroup="colonial", target_h=40.0),

    _e("villager_0",       "hd_anim_vietnam_waves", [442, 696,  60, 112], [48, 48], "loot_green", sgroup="villager", target_h=40.0, is_ref=True),
    _e("villager_1",       "hd_anim_vietnam_waves", [513, 700,  85, 107], [48, 48], "loot_green", sgroup="villager", target_h=40.0),
    _e("villager_2",       "hd_anim_vietnam_waves", [656, 704,  97, 104], [48, 48], "loot_green", sgroup="villager", target_h=40.0),
    _e("villager_3",       "hd_anim_vietnam_waves", [764, 699, 115, 109], [48, 48], "loot_green", sgroup="villager", target_h=40.0),

    # Predator Extra Anim Frames (hd_anim_predators) — shares 44.0 / H_ref uniform scale!
    _e("pred_run_2",       "hd_anim_predators", [358,  47, 104, 143], [48, 48], "predator", sgroup="predator", target_h=44.0),
    _e("pred_run_3",       "hd_anim_predators", [735,  45,  94, 145], [48, 48], "predator", sgroup="predator", target_h=44.0),
    _e("pred_slash",       "hd_anim_predators", [124, 221, 130, 125], [48, 48], "predator", sgroup="pred_act", target_h=44.0),
    _e("pred_leap",        "hd_anim_predators", [136, 522, 122, 132], [48, 48], "predator", sgroup="pred_act", target_h=44.0),
    _e("pred_nuke_kneel",  "hd_anim_predators", [735, 560,  92, 123], [48, 48], "predator", sgroup="pred_act", target_h=44.0),
]

EXT_SPRITE_PRESETS: List[Dict[str, object]] = (
    LOGO_ANIM_ENTRIES
    + HOSTAGE_GATE_RADAR_ENTRIES
    + DOGTAG_MEGASHOT_ENTRIES
    + ANIM_WAVES_ENTRIES
)
