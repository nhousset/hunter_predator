#!/usr/bin/env python3
"""asset_presets_ext.py — Extended HD Sprite Presets (8-Way Squad, 6-Frame Rolls, Vietnam & Predators).

HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
"""

from __future__ import annotations
from typing import Dict, List

LOGO_V2_SRC = "hd_title_logo_v2"
LOGO_ANIM_SRC = "hd_title_logo_anim"
S8_SQUAD = "hd_anim_8way_squad"
S8_ROLLS = "hd_anim_8way_rolls_enemies"


def _e(
    name: str, src: str, crop: List[int], size: List[int], group: str,
    opaque: bool = False, dither_holes: bool = False, multi_pal: bool = False,
    sgroup: str = "", target_h: float = 0.0, is_ref: bool = False, foot_y: int = 30,
) -> Dict[str, object]:
    return {
        "name": name, "source": src, "crop": crop, "size": size,
        "group": group, "opaque": opaque, "dither_holes": dither_holes,
        "multi_pal": multi_pal, "scale_group": sgroup, "target_h": target_h,
        "is_ref": is_ref, "foot_y": foot_y,
    }


LOGO_ANIM_ENTRIES: List[Dict[str, object]] = [
    _e("logo_predator",     LOGO_V2_SRC,   [  54,  112, 2203, 548], [256, 64], "roul_gold", multi_pal=True),
    _e("logo_hunter",       LOGO_V2_SRC,   [ 506,  736, 1298, 253], [160, 32], "logo_hunter"),
    _e("logo_bellevue_url", LOGO_V2_SRC,   [ 100, 1173,  948,  58], [144, 16], "bellevue_url"),
    _e("sel_corner_tl",     LOGO_V2_SRC,   [1209, 1043,  113, 114], [ 16, 16], "sel_cursor"),
    _e("sel_corner_tr",     LOGO_V2_SRC,   [2134, 1043,  113, 114], [ 16, 16], "sel_cursor"),
    _e("sel_corner_bl",     LOGO_V2_SRC,   [1209, 1211,  113, 114], [ 16, 16], "sel_cursor"),
    _e("sel_corner_br",     LOGO_V2_SRC,   [2134, 1211,  113, 114], [ 16, 16], "sel_cursor"),
    _e("logo_start_off",    LOGO_V2_SRC,          [1208, 1359, 1040, 140], [144, 32], "start_off"),
    _e("logo_start_on",     LOGO_V2_SRC,          [1208, 1532, 1040, 140], [144, 32], "start_on"),
    _e("logo_bunker_url",   "hd_bunker_url_sprite",[ 100,  804, 2104, 128], [256, 16], "bunker_url"),
]

HOSTAGE_GATE_RADAR_ENTRIES: List[Dict[str, object]] = [
    _e("hostage_free_0",   "hd_hostages_gate_radar", [257, 128,  87, 150], [32, 32], "loot_green", sgroup="hostage", target_h=26.0, is_ref=True),
    _e("hostage_tied_0",   "hd_hostages_gate_radar", [ 30, 139,  83, 139], [32, 32], "loot_green", sgroup="hostage", target_h=26.0),
    _e("hostage_tied_1",   "hd_hostages_gate_radar", [125, 139, 106, 140], [32, 32], "loot_green", sgroup="hostage", target_h=26.0),
    _e("hostage_salute_0", "hd_hostages_gate_radar", [475, 135,  84, 144], [32, 32], "loot_green", sgroup="hostage", target_h=26.0),
    _e("hostage_salute_1", "hd_hostages_gate_radar", [568, 135, 118, 144], [32, 32], "loot_green", sgroup="hostage", target_h=26.0),
    _e("hostage_salute_2", "hd_hostages_gate_radar", [688, 135, 121, 144], [32, 32], "loot_green", sgroup="hostage", target_h=26.0),
    _e("hostage_climb_0",  "hd_hostages_gate_radar", [941,  55,  76, 223], [32, 32], "loot_green", sgroup="hostage", target_h=26.0),
    _e("hostage_climb_1",  "hd_hostages_gate_radar", [1026, 55, 105, 191], [32, 32], "loot_green", sgroup="hostage", target_h=26.0),
    _e("cage_intact",      "hd_hostages_gate_radar", [ 27, 327, 246, 279], [32, 32], "prop_wood"),
    _e("cage_broken",      "hd_hostages_gate_radar", [290, 325, 273, 285], [32, 32], "prop_wreck"),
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
    _e("viet_reg_0",       "hd_anim_vietnam_waves", [ 40, 286,  74, 111], [32, 32], "guerrilla", sgroup="colonial", target_h=26.0, is_ref=True),
    _e("viet_reg_1",       "hd_anim_vietnam_waves", [125, 286,  72, 111], [32, 32], "guerrilla", sgroup="colonial", target_h=26.0),
    _e("viet_gren",        "hd_anim_vietnam_waves", [566, 286, 104, 111], [32, 32], "guerrilla", sgroup="colonial", target_h=26.0),
    _e("viet_rpg",         "hd_anim_vietnam_waves", [684, 306, 137,  91], [32, 32], "guerrilla", sgroup="colonial", target_h=26.0),
    _e("viet_sniper_0",    "hd_anim_vietnam_waves", [ 21, 514, 117,  88], [32, 32], "palm_green", sgroup="colonial", target_h=26.0),
    _e("viet_sniper_1",    "hd_anim_vietnam_waves", [380, 511, 122,  89], [32, 32], "palm_green", sgroup="colonial", target_h=26.0),
    _e("viet_mg_nest",     "hd_anim_vietnam_waves", [520, 491, 125, 110], [32, 32], "guerrilla", sgroup="colonial", target_h=26.0),
    _e("villager_0",       "hd_anim_vietnam_waves", [442, 696,  60, 112], [32, 32], "loot_green", sgroup="villager", target_h=26.0, is_ref=True),
    _e("villager_1",       "hd_anim_vietnam_waves", [513, 700,  85, 107], [32, 32], "loot_green", sgroup="villager", target_h=26.0),
    _e("villager_2",       "hd_anim_vietnam_waves", [656, 704,  97, 104], [32, 32], "loot_green", sgroup="villager", target_h=26.0),
    _e("villager_3",       "hd_anim_vietnam_waves", [764, 699, 115, 109], [32, 32], "loot_green", sgroup="villager", target_h=26.0),
    _e("pred_run_2",       "hd_anim_predators", [358,  47, 104, 143], [32, 32], "predator", sgroup="predator", target_h=28.0),
    _e("pred_run_3",       "hd_anim_predators", [735,  45,  94, 145], [32, 32], "predator", sgroup="predator", target_h=28.0),
    _e("pred_slash",       "hd_anim_predators", [124, 221, 130, 125], [32, 32], "predator", sgroup="pred_act", target_h=28.0),
    _e("pred_leap",        "hd_anim_predators", [136, 522, 122, 132], [32, 32], "predator", sgroup="pred_act", target_h=28.0),
    _e("pred_nuke_kneel",  "hd_anim_predators", [735, 560,  92, 123], [32, 32], "predator", sgroup="pred_act", target_h=28.0),
]

# True 8-Direction Compact 32x32 Run-and-Gun Cycles (H_body=26, feet Y=30, torso X=16)
ANIM_8WAY_SQUAD_ENTRIES: List[Dict[str, object]] = [
    _e("d8_dutch_s_0",     S8_SQUAD, [  49,   37, 169, 244], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0, is_ref=True),
    _e("d8_dutch_s_1",     S8_SQUAD, [ 279,   37, 148, 243], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_s_2",     S8_SQUAD, [ 511,   37, 138, 244], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_s_3",     S8_SQUAD, [ 737,   37, 169, 242], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_se_0",    S8_SQUAD, [ 955,   46, 198, 234], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_se_1",    S8_SQUAD, [1181,   49, 196, 230], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_se_2",    S8_SQUAD, [1437,   45, 175, 232], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_se_3",    S8_SQUAD, [1661,   37, 188, 242], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_e_0",     S8_SQUAD, [  24,  326, 205, 246], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_e_1",     S8_SQUAD, [ 271,  331, 197, 235], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_e_2",     S8_SQUAD, [ 515,  333, 170, 234], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_e_3",     S8_SQUAD, [ 703,  325, 222, 238], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_e_4",     S8_SQUAD, [ 926,  325, 234, 238], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_e_5",     S8_SQUAD, [1161,  325, 231, 238], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_ne_0",    S8_SQUAD, [1413,  326, 146, 241], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_ne_1",    S8_SQUAD, [1628,  326, 165, 242], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_ne_2",    S8_SQUAD, [1857,  326, 165, 242], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_ne_3",    S8_SQUAD, [2077,  325, 177, 240], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_n_0",     S8_SQUAD, [  12,  611, 170, 240], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_n_1",     S8_SQUAD, [ 241,  611, 170, 240], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_n_2",     S8_SQUAD, [ 464,  611, 176, 240], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_n_3",     S8_SQUAD, [ 717,  610, 153, 243], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_rg_s",    S8_SQUAD, [ 971,  613, 142, 244], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_rg_se",   S8_SQUAD, [1179,  613, 208, 247], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_rg_e",    S8_SQUAD, [1397,  613, 254, 247], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_rg_ne",   S8_SQUAD, [1652,  613, 175, 247], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_roll_0",  S8_ROLLS, [  55,   97, 193, 180], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_roll_1",  S8_ROLLS, [ 304,  115, 247, 166], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_roll_2",  S8_ROLLS, [ 619,   57, 202, 219], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_roll_3",  S8_ROLLS, [ 917,   82, 222, 197], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_roll_4",  S8_ROLLS, [1195,   65, 205, 217], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_roll_5",  S8_ROLLS, [1484,   35, 205, 246], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_hit_0",   S8_ROLLS, [1755,   25, 205, 257], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),
    _e("d8_dutch_hit_1",   S8_ROLLS, [2051,   61, 210, 218], [32, 32], "dutch_normal", sgroup="dutch8", target_h=26.0),

    _e("d8_blain_s_0",     S8_SQUAD, [  44,  901, 187, 246], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0, is_ref=True),
    _e("d8_blain_s_1",     S8_SQUAD, [ 274,  897, 187, 250], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_s_2",     S8_SQUAD, [ 505,  897, 186, 250], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_se_0",    S8_SQUAD, [ 718,  911, 207, 234], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_se_1",    S8_SQUAD, [ 945,  908, 212, 239], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_e_0",     S8_SQUAD, [1179,  894, 208, 253], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_e_1",     S8_SQUAD, [1409,  893, 205, 254], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_n_0",     S8_SQUAD, [1615,  893, 180, 254], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_n_1",     S8_SQUAD, [1845,  899, 182, 247], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_n_2",     S8_SQUAD, [2075,  898, 182, 248], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_roll_0",  S8_ROLLS, [  51,  381, 208, 186], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_roll_1",  S8_ROLLS, [ 304,  381, 238, 207], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_roll_2",  S8_ROLLS, [ 610,  336, 213, 229], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_roll_3",  S8_ROLLS, [ 895,  359, 236, 204], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_roll_4",  S8_ROLLS, [1205,  383, 216, 189], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_roll_5",  S8_ROLLS, [1487,  313, 206, 254], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_hit_0",   S8_ROLLS, [1751,  313, 238, 255], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),
    _e("d8_blain_hit_1",   S8_ROLLS, [2031,  335, 236, 233], [32, 32], "blain_normal", sgroup="blain8", target_h=26.0),

    _e("d8_dillon_s_0",    S8_SQUAD, [  21, 1191, 188, 239], [32, 32], "dillon_normal", sgroup="dillon8", target_h=26.0, is_ref=True),
    _e("d8_dillon_s_1",    S8_SQUAD, [ 251, 1191, 188, 239], [32, 32], "dillon_normal", sgroup="dillon8", target_h=26.0),
    _e("d8_dillon_s_2",    S8_SQUAD, [ 484, 1190, 187, 240], [32, 32], "dillon_normal", sgroup="dillon8", target_h=26.0),
    _e("d8_dillon_e_0",    S8_SQUAD, [ 710, 1195, 205, 235], [32, 32], "dillon_normal", sgroup="dillon8", target_h=26.0),
    _e("d8_dillon_e_1",    S8_SQUAD, [ 935, 1199, 216, 232], [32, 32], "dillon_normal", sgroup="dillon8", target_h=26.0),
    _e("d8_dillon_e_2",    S8_SQUAD, [1221, 1199, 154, 229], [32, 32], "dillon_normal", sgroup="dillon8", target_h=26.0),
    _e("d8_dillon_e_3",    S8_SQUAD, [1389, 1194, 224, 229], [32, 32], "dillon_normal", sgroup="dillon8", target_h=26.0),
    _e("d8_dillon_se_0",   S8_SQUAD, [1651, 1203, 176, 226], [32, 32], "dillon_normal", sgroup="dillon8", target_h=26.0),
    _e("d8_dillon_se_1",   S8_SQUAD, [1905, 1203, 154, 226], [32, 32], "dillon_normal", sgroup="dillon8", target_h=26.0),
    _e("d8_dillon_se_2",   S8_SQUAD, [2117, 1197, 174, 232], [32, 32], "dillon_normal", sgroup="dillon8", target_h=26.0),

    _e("d8_billy_s_0",     S8_SQUAD, [  51, 1481, 128, 238], [32, 32], "billy_normal", sgroup="billy8", target_h=26.0, is_ref=True),
    _e("d8_billy_s_1",     S8_SQUAD, [ 281, 1479, 129, 240], [32, 32], "billy_normal", sgroup="billy8", target_h=26.0),
    _e("d8_billy_s_2",     S8_SQUAD, [ 513, 1481, 151, 238], [32, 32], "billy_normal", sgroup="billy8", target_h=26.0),
    _e("d8_billy_e_0",     S8_SQUAD, [ 719, 1484, 198, 236], [32, 32], "billy_normal", sgroup="billy8", target_h=26.0),
    _e("d8_billy_e_1",     S8_SQUAD, [ 935, 1486, 216, 234], [32, 32], "billy_normal", sgroup="billy8", target_h=26.0),
    _e("d8_billy_e_2",     S8_SQUAD, [1161, 1488, 220, 228], [32, 32], "billy_normal", sgroup="billy8", target_h=26.0),
    _e("d8_billy_ne_0",    S8_SQUAD, [1395, 1483, 208, 230], [32, 32], "billy_normal", sgroup="billy8", target_h=26.0),
    _e("d8_billy_n_0",     S8_SQUAD, [1639, 1475, 156, 244], [32, 32], "billy_normal", sgroup="billy8", target_h=26.0),
    _e("d8_billy_n_1",     S8_SQUAD, [1875, 1476, 149, 241], [32, 32], "billy_normal", sgroup="billy8", target_h=26.0),
    _e("d8_billy_n_2",     S8_SQUAD, [2128, 1475, 131, 243], [32, 32], "billy_normal", sgroup="billy8", target_h=26.0),
]

ANIM_8WAY_ENEMY_ENTRIES: List[Dict[str, object]] = [
    _e("d8_nonla_s_0",     S8_ROLLS, [  53,  607, 134, 247], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0, is_ref=True),
    _e("d8_nonla_s_1",     S8_ROLLS, [ 282,  601, 132, 253], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_s_2",     S8_ROLLS, [ 515,  607, 136, 247], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_s_3",     S8_ROLLS, [ 747,  595, 134, 258], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_se_0",    S8_ROLLS, [ 965,  621, 155, 232], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_se_1",    S8_ROLLS, [1199,  621, 167, 234], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_se_2",    S8_ROLLS, [1445,  621, 160, 232], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_se_3",    S8_ROLLS, [1674,  619, 157, 233], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_e_0",     S8_ROLLS, [   9,  919, 218, 226], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_e_1",     S8_ROLLS, [ 248,  909, 206, 236], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_e_2",     S8_ROLLS, [ 475,  908, 218, 236], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_e_3",     S8_ROLLS, [ 754,  914, 164, 230], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_e_4",     S8_ROLLS, [ 933,  917, 214, 226], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_e_5",     S8_ROLLS, [1163,  906, 208, 237], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_n_0",     S8_ROLLS, [1426,  896, 135, 247], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_n_1",     S8_ROLLS, [1645,  896, 142, 247], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_n_2",     S8_ROLLS, [1873,  898, 145, 245], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),
    _e("d8_nonla_n_3",     S8_ROLLS, [2101,  890, 146, 247], [32, 32], "guerrilla", sgroup="nonla8", target_h=26.0),

    _e("d8_pred_s_0",      S8_ROLLS, [  24, 1187, 180, 243], [32, 32], "predator", sgroup="pred8", target_h=28.0, is_ref=True),
    _e("d8_pred_s_1",      S8_ROLLS, [ 247, 1185, 180, 244], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_s_2",      S8_ROLLS, [ 480, 1189, 181, 241], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_s_3",      S8_ROLLS, [ 704, 1176, 207, 253], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_se_0",     S8_ROLLS, [ 953, 1195, 170, 232], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_se_1",     S8_ROLLS, [1181, 1189, 178, 237], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_se_2",     S8_ROLLS, [1406, 1183, 183, 240], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_se_3",     S8_ROLLS, [1636, 1188, 180, 236], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_e_0",      S8_ROLLS, [  21, 1509, 187, 209], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_e_1",      S8_ROLLS, [ 233, 1463, 198, 241], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_e_2",      S8_ROLLS, [ 519, 1483, 141, 236], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_e_3",      S8_ROLLS, [ 703, 1478, 192, 239], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_e_4",      S8_ROLLS, [ 939, 1493, 204, 225], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_e_5",      S8_ROLLS, [1167, 1487, 212, 232], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_n_0",      S8_ROLLS, [1419, 1458, 160, 261], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_n_1",      S8_ROLLS, [1647, 1457, 154, 262], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_n_2",      S8_ROLLS, [1877, 1465, 164, 254], [32, 32], "predator", sgroup="pred8", target_h=28.0),
    _e("d8_pred_n_3",      S8_ROLLS, [2110, 1459, 158, 260], [32, 32], "predator", sgroup="pred8", target_h=28.0),
]

AUTO_BOMBS_ARSENAL_ENTRIES: List[Dict[str, object]] = [
    _e("c4_loot_pack",     "hd_auto_bombs_arsenal", [ 102,   94, 274, 278], [16, 16], "c4_bomb"),
    _e("c4_loot_gren",     "hd_auto_bombs_arsenal", [ 412,  130, 222, 212], [16, 16], "c4_bomb"),
    _e("c4_armed_0",       "hd_auto_bombs_arsenal", [ 708,  150, 196, 196], [16, 16], "c4_bomb"),
    _e("c4_armed_1",       "hd_auto_bombs_arsenal", [ 952,  150, 196, 196], [16, 16], "c4_bomb"),
    _e("c4_armed_2",       "hd_auto_bombs_arsenal", [1196,  108, 196, 238], [16, 16], "c4_bomb"),
    _e("c4_armed_3",       "hd_auto_bombs_arsenal", [1428,  130, 220, 220], [16, 16], "fx_explosion"),
    _e("c4_armed_4",       "hd_auto_bombs_arsenal", [1678,  120, 266, 240], [16, 16], "fx_explosion"),
    _e("c4_expl_0",        "hd_auto_bombs_arsenal", [  74,  475, 429, 327], [64, 48], "fx_explosion", multi_pal=True),
    _e("c4_expl_1",        "hd_auto_bombs_arsenal", [ 546,  465, 522, 347], [64, 48], "fx_explosion", multi_pal=True),
    _e("c4_expl_2",        "hd_auto_bombs_arsenal", [1100,  430, 578, 414], [64, 48], "fx_explosion", multi_pal=True),
    _e("c4_expl_3",        "hd_auto_bombs_arsenal", [1704,  448, 529, 375], [64, 48], "fx_explosion", multi_pal=True),
    _e("wpn_slash_l",      "hd_auto_bombs_arsenal", [  72,  930, 316, 330], [48, 32], "fx_plasma"),
    _e("wpn_slash_r",      "hd_auto_bombs_arsenal", [ 382,  948, 316, 330], [48, 32], "fx_plasma"),
    _e("wpn_fireball_orb", "hd_auto_bombs_arsenal", [ 784, 1036, 284, 132], [16, 16], "fx_explosion"),
    _e("wpn_fireball_fan", "hd_auto_bombs_arsenal", [ 756,  901, 313, 405], [32, 32], "fx_explosion"),
    _e("wpn_plasma_bolt",  "hd_auto_bombs_arsenal", [1122, 1040, 194, 173], [16, 16], "fx_plasma"),
    _e("wpn_plasma_spark", "hd_auto_bombs_arsenal", [1338, 1126, 136, 146], [16, 16], "fx_plasma"),
    _e("wpn_mortar_shell", "hd_auto_bombs_arsenal", [1694,  930, 202, 146], [16, 16], "c4_bomb"),
    _e("wpn_mortar_blast", "hd_auto_bombs_arsenal", [1995,  996, 249, 297], [32, 32], "fx_explosion"),
    _e("hud_rack_machete", "hd_auto_bombs_arsenal", [ 166, 1426, 196, 194], [16, 16], "roul_gold", opaque=True, multi_pal=True),
    _e("hud_rack_rifle",   "hd_auto_bombs_arsenal", [ 522, 1426, 196, 194], [16, 16], "roul_gold", opaque=True, multi_pal=True),
    _e("hud_rack_fire",    "hd_auto_bombs_arsenal", [ 878, 1426, 194, 194], [16, 16], "roul_gold", opaque=True, multi_pal=True),
    _e("hud_rack_plasma",  "hd_auto_bombs_arsenal", [1234, 1426, 194, 194], [16, 16], "roul_gold", opaque=True, multi_pal=True),
    _e("hud_rack_knives",  "hd_auto_bombs_arsenal", [1588, 1426, 196, 194], [16, 16], "roul_gold", opaque=True, multi_pal=True),
    _e("hud_rack_mortar",  "hd_auto_bombs_arsenal", [1942, 1426, 196, 194], [16, 16], "roul_gold", opaque=True, multi_pal=True),
]

# Metal Slug 3 Crimson & Alien Neon-Green Gore System (hd_blood_gore_fx)
BLOOD_GORE_ENTRIES: List[Dict[str, object]] = [
    _e("gore_spray_0",     "hd_blood_gore_fx", [  55,  140, 275, 220], [16, 16], "gore_crimson"),
    _e("gore_spray_1",     "hd_blood_gore_fx", [ 384,   90, 370, 324], [16, 16], "gore_crimson"),
    _e("gore_spray_2",     "hd_blood_gore_fx", [ 814,   62, 408, 372], [16, 16], "gore_crimson"),
    _e("gore_spray_3",     "hd_blood_gore_fx", [1305,   60, 420, 372], [16, 16], "gore_crimson"),
    _e("gore_spray_4",     "hd_blood_gore_fx", [1895,   64, 300, 364], [16, 16], "gore_crimson"),
    _e("gore_geyser_0",    "hd_blood_gore_fx", [  50,  560, 290, 452], [32, 32], "gore_crimson"),
    _e("gore_geyser_1",    "hd_blood_gore_fx", [ 400,  472, 332, 536], [32, 32], "gore_crimson"),
    _e("gore_geyser_2",    "hd_blood_gore_fx", [ 794,  498, 422, 510], [32, 32], "gore_crimson"),
    _e("gore_geyser_3",    "hd_blood_gore_fx", [1262,  578, 480, 436], [32, 32], "gore_crimson"),
    _e("gore_geyser_4",    "hd_blood_gore_fx", [1780,  636, 472, 382], [32, 32], "gore_crimson"),
    _e("gore_pool_0",      "hd_blood_gore_fx", [  46, 1086, 452, 228], [16, 16], "gore_puddle"),
    _e("gore_pool_1",      "hd_blood_gore_fx", [ 560, 1106, 464, 204], [16, 16], "gore_puddle"),
    _e("gore_pool_2",      "hd_blood_gore_fx", [1700, 1110, 512, 200], [16, 16], "gore_puddle"),
    _e("gore_pool_big",    "hd_blood_gore_fx", [1090, 1086, 540, 234], [16, 16], "gore_puddle"),
    _e("gore_alien_sp_0",  "hd_blood_gore_fx", [  52, 1442, 245, 184], [16, 16], "gore_alien"),
    _e("gore_alien_sp_1",  "hd_blood_gore_fx", [ 332, 1400, 306, 274], [16, 16], "gore_alien"),
    _e("gore_alien_sp_2",  "hd_blood_gore_fx", [ 688, 1380, 324, 310], [16, 16], "gore_alien"),
    _e("gore_alien_sp_3",  "hd_blood_gore_fx", [1052, 1374, 322, 320], [16, 16], "gore_alien"),
    _e("gore_alien_pl_0",  "hd_blood_gore_fx", [1426, 1458, 384, 196], [16, 16], "gore_alien"),
    _e("gore_alien_pl_1",  "hd_blood_gore_fx", [1856, 1464, 408, 184], [16, 16], "gore_alien"),
]

# Animated Hostage Rescue Tutorial Sprites (hd_hostage_howto_anim, strict blood-safe red cross protection)
HOSTAGE_HOWTO_ANIM_ENTRIES: List[Dict[str, object]] = [
    _e("hth_cage_closed",  "hd_hostage_howto_anim", [  84,  128, 404, 430], [48, 48], "hth_cage"),
    _e("hth_cage_sparks",  "hd_hostage_howto_anim", [ 553,  128, 469, 430], [48, 48], "hth_cage"),
    _e("hth_cage_burst",   "hd_hostage_howto_anim", [1030,  101, 542, 480], [48, 48], "hth_cage"),
    _e("hth_beacon_wave",  "hd_hostage_howto_anim", [1608,  235, 210, 213], [16, 16], "hud_arr_cool"),
    _e("hth_lock_open",    "hd_hostage_howto_anim", [1866,  259, 142, 174], [16, 16], "hth_cage"),
    _e("hth_wreck_kneel",  "hd_hostage_howto_anim", [  68,  774, 474, 377], [48, 32], "hth_pow"),
    _e("hth_wreck_stand",  "hd_hostage_howto_anim", [ 586,  775, 473, 376], [48, 32], "hth_pow"),
    _e("hth_pow_cheer",    "hd_hostage_howto_anim", [1196,  774, 199, 300], [32, 32], "hth_pow", sgroup="hth_pow", target_h=26.0, is_ref=True),
    _e("hth_pow_salute",   "hd_hostage_howto_anim", [1531,  770, 243, 306], [32, 32], "hth_pow", sgroup="hth_pow", target_h=26.0),
    _e("hth_pow_run",      "hd_hostage_howto_anim", [1895,  768, 248, 299], [32, 32], "hth_pow", sgroup="hth_pow", target_h=26.0),
    _e("hth_dogtag",       "hd_hostage_howto_anim", [ 608, 1345, 166, 211], [16, 16], "hth_medkit"),
    _e("hth_medkit",       "hd_hostage_howto_anim", [ 884, 1364, 188, 167], [32, 16], "hth_medkit"),
    _e("hth_gold_key",     "hd_hostage_howto_anim", [1175, 1345, 185, 198], [32, 32], "hth_bridge"),
    _e("hth_bridge_open",  "hd_hostage_howto_anim", [1465, 1345, 227, 217], [32, 32], "hth_bridge"),
    _e("hth_gold_star",    "hd_hostage_howto_anim", [1788, 1350, 198, 208], [16, 16], "hth_bridge"),
]

EXT_SPRITE_PRESETS: List[Dict[str, object]] = (
    LOGO_ANIM_ENTRIES
    + HOSTAGE_GATE_RADAR_ENTRIES
    + DOGTAG_MEGASHOT_ENTRIES
    + ANIM_WAVES_ENTRIES
    + ANIM_8WAY_SQUAD_ENTRIES
    + ANIM_8WAY_ENEMY_ENTRIES
    + AUTO_BOMBS_ARSENAL_ENTRIES
    + BLOOD_GORE_ENTRIES
    + HOSTAGE_HOWTO_ANIM_ENTRIES
)
