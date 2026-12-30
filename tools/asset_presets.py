#!/usr/bin/env python3
"""asset_presets.py — 100% HD Magenta-Keyed Sprite Catalog with Strict Uniform Scale Groups.

HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, Masterpiece Edition)
Every character uses a single fixed scale = target_h / H_ref measured on its standing reference
pose (frame 0) and placed in a fixed 48x48 (3x3 tiles) canvas with feet locked at Y=46, X=24.
"""

from __future__ import annotations
from typing import Dict, List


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


# 1. Playable Commandos Compact 32x32 (2x2 tiles) Uniform-Scale Sprites (H_body=26, feet Y=30, torso X=16)
SQUAD_ENTRIES: List[Dict[str, object]] = [
    _e("dutch_down_0",   "hd_anim_squad_1", [ 18,  18,  84, 124], [32, 32], "dutch_normal", sgroup="dutch", target_h=26.0, is_ref=True),
    _e("dutch_down_1",   "hd_anim_squad_1", [132,  18,  84, 124], [32, 32], "dutch_normal", sgroup="dutch", target_h=26.0),
    _e("dutch_side",     "hd_anim_squad_1", [245,  18,  92, 124], [32, 32], "dutch_normal", sgroup="dutch", target_h=26.0),
    _e("dutch_side_1",   "hd_anim_squad_1", [353,  18, 106, 124], [32, 32], "dutch_normal", sgroup="dutch", target_h=26.0),
    _e("dutch_up_0",     "hd_anim_squad_1", [484,  18,  70, 124], [32, 32], "dutch_normal", sgroup="dutch", target_h=26.0),
    _e("dutch_up_1",     "hd_anim_squad_1", [593,  18,  74, 124], [32, 32], "dutch_normal", sgroup="dutch", target_h=26.0),
    _e("dutch_shoot_0",  "hd_anim_squad_1", [ 10, 162, 106, 122], [32, 32], "dutch_normal", sgroup="dutch", target_h=26.0),
    _e("dutch_shoot_1",  "hd_anim_squad_1", [121, 162, 111, 122], [32, 32], "dutch_normal", sgroup="dutch", target_h=26.0),
    _e("commando_roll",  "hd_anim_squad_1", [705, 180, 100, 104], [32, 32], "dutch_normal", sgroup="dutch", target_h=26.0),
    _e("commando_roll_1","hd_anim_squad_1", [822, 180, 101, 104], [32, 32], "dutch_normal", sgroup="dutch", target_h=26.0),
    _e("dutch_port",     "hd_select_photo_portraits", [1764, 179, 504, 504], [32, 32], "port_dutch", opaque=True),
    _e("dutch_port_mud", "hd_portraits_cutscenes",    [   8, 248, 185, 185], [32, 32], "port_mud",   opaque=True),

    _e("blain_down_0",   "hd_anim_squad_1", [ 18, 448,  88, 126], [32, 32], "blain_normal", sgroup="blain", target_h=26.0, is_ref=True),
    _e("blain_down_1",   "hd_anim_squad_1", [127, 448,  92, 126], [32, 32], "blain_normal", sgroup="blain", target_h=26.0),
    _e("blain_side",     "hd_anim_squad_1", [238, 448, 100, 126], [32, 32], "blain_normal", sgroup="blain", target_h=26.0),
    _e("blain_side_1",   "hd_anim_squad_1", [351, 448, 108, 126], [32, 32], "blain_normal", sgroup="blain", target_h=26.0),
    _e("blain_up_0",     "hd_anim_squad_1", [475, 448,  93, 126], [32, 32], "blain_normal", sgroup="blain", target_h=26.0),
    _e("blain_up_1",     "hd_anim_squad_1", [595, 448,  90, 126], [32, 32], "blain_normal", sgroup="blain", target_h=26.0),
    _e("blain_shoot_0",  "hd_anim_squad_1", [ 10, 592, 151, 128], [32, 32], "blain_normal", sgroup="blain", target_h=26.0),
    _e("blain_shoot_1",  "hd_anim_squad_1", [161, 592, 148, 128], [32, 32], "blain_normal", sgroup="blain", target_h=26.0),
    _e("blain_port",     "hd_select_photo_portraits", [  36, 179, 504, 504], [32, 32], "port_blain", opaque=True),
    _e("blain_port_mud", "hd_portraits_cutscenes",    [ 199, 251, 183, 182], [32, 32], "port_mud",   opaque=True),

    _e("billy_down_0",   "hd_anim_squad_2", [ 14,  18,  87, 124], [32, 32], "billy_normal", sgroup="billy", target_h=26.0, is_ref=True),
    _e("billy_down_1",   "hd_anim_squad_2", [102,  18,  94, 124], [32, 32], "billy_normal", sgroup="billy", target_h=26.0),
    _e("billy_side",     "hd_anim_squad_2", [200,  18,  90, 124], [32, 32], "billy_normal", sgroup="billy", target_h=26.0),
    _e("billy_side_1",   "hd_anim_squad_2", [296,  18,  87, 124], [32, 32], "billy_normal", sgroup="billy", target_h=26.0),
    _e("billy_up_0",     "hd_anim_squad_2", [396,  18,  82, 124], [32, 32], "billy_normal", sgroup="billy", target_h=26.0),
    _e("billy_up_1",     "hd_anim_squad_2", [478,  18,  97, 124], [32, 32], "billy_normal", sgroup="billy", target_h=26.0),
    _e("billy_shoot_0",  "hd_anim_squad_2", [603,  20,  99, 122], [32, 32], "billy_normal", sgroup="billy", target_h=26.0),
    _e("billy_shoot_1",  "hd_anim_squad_2", [716,  20, 128, 122], [32, 32], "billy_normal", sgroup="billy", target_h=26.0),
    _e("billy_mach_0",   "hd_anim_squad_2", [124, 162, 109, 120], [32, 32], "billy_normal", sgroup="billy", target_h=26.0),
    _e("billy_port",     "hd_select_photo_portraits", [ 612, 179, 504, 504], [32, 32], "port_billy", opaque=True),
    _e("billy_port_mud", "hd_portraits_cutscenes",    [ 388, 250, 185, 183], [32, 32], "port_mud",   opaque=True),

    _e("dillon_down_0",  "hd_anim_squad_2", [ 14, 307,  82, 124], [32, 32], "dillon_normal", sgroup="dillon", target_h=26.0, is_ref=True),
    _e("dillon_down_1",  "hd_anim_squad_2", [105, 307,  88, 124], [32, 32], "dillon_normal", sgroup="dillon", target_h=26.0),
    _e("dillon_up_0",    "hd_anim_squad_2", [209, 307,  74, 124], [32, 32], "dillon_normal", sgroup="dillon", target_h=26.0),
    _e("dillon_up_1",    "hd_anim_squad_2", [303, 307,  72, 124], [32, 32], "dillon_normal", sgroup="dillon", target_h=26.0),
    _e("dillon_side",    "hd_anim_squad_2", [380, 307,  91, 124], [32, 32], "dillon_normal", sgroup="dillon", target_h=26.0),
    _e("dillon_side_1",  "hd_anim_squad_2", [491, 307,  90, 124], [32, 32], "dillon_normal", sgroup="dillon", target_h=26.0),
    _e("dillon_shoot_0", "hd_anim_squad_2", [604, 306, 122, 125], [32, 32], "dillon_normal", sgroup="dillon", target_h=26.0),
    _e("dillon_shoot_1", "hd_anim_squad_2", [735, 306, 121, 125], [32, 32], "dillon_normal", sgroup="dillon", target_h=26.0),
    _e("dillon_port",    "hd_select_photo_portraits", [1188, 179, 504, 504], [32, 32], "port_dillon", opaque=True),
    _e("dillon_port_mud","hd_portraits_cutscenes",    [ 580, 250, 184, 183], [32, 32], "port_mud",    opaque=True),

    _e("anna_down_0",    "hd_anim_squad_2", [ 13, 595,  81, 123], [32, 32], "anna_normal", sgroup="anna", target_h=26.0, is_ref=True),
    _e("anna_down_1",    "hd_anim_squad_2", [103, 595,  88, 123], [32, 32], "anna_normal", sgroup="anna", target_h=26.0),
    _e("anna_up_0",      "hd_anim_squad_2", [211, 595,  71, 123], [32, 32], "anna_normal", sgroup="anna", target_h=26.0),
    _e("anna_up_1",      "hd_anim_squad_2", [292, 595,  88, 123], [32, 32], "anna_normal", sgroup="anna", target_h=26.0),
    _e("anna_side",      "hd_anim_squad_2", [391, 595,  80, 123], [32, 32], "anna_normal", sgroup="anna", target_h=26.0),
    _e("anna_side_1",    "hd_anim_squad_2", [478, 595,  91, 123], [32, 32], "anna_normal", sgroup="anna", target_h=26.0),
    _e("anna_shoot_0",   "hd_anim_squad_2", [609, 600,  86, 118], [32, 32], "anna_normal", sgroup="anna", target_h=26.0),
    _e("anna_shoot_1",   "hd_anim_squad_2", [719, 600, 117, 118], [32, 32], "anna_normal", sgroup="anna", target_h=26.0),
    _e("anna_port",      "hd_portraits_cutscenes", [770,  41, 184, 184], [32, 32], "port_anna", opaque=True),
    _e("anna_port_mud",  "hd_portraits_cutscenes", [770, 250, 184, 183], [32, 32], "port_mud",  opaque=True),
    _e("pred_port",      "hd_portraits_cutscenes", [960,  41, 184, 184], [32, 32], "predator",  opaque=True),

    # 48x48 (3x3 tiles) Photo Portraits for Commando Selection (0=Blain, 1=Billy, 2=Dillon, 3=Dutch)
    _e("sel_photo_lit_0", "hd_select_photo_portraits", [   0,  143, 576, 577], [48, 48], "port_blain",  opaque=True),
    _e("sel_photo_lit_1", "hd_select_photo_portraits", [ 576,  143, 576, 577], [48, 48], "port_billy",  opaque=True),
    _e("sel_photo_lit_2", "hd_select_photo_portraits", [1152,  143, 576, 577], [48, 48], "port_dillon", opaque=True),
    _e("sel_photo_lit_3", "hd_select_photo_portraits", [1728,  143, 576, 577], [48, 48], "port_dutch",  opaque=True),
    _e("sel_photo_dim_0", "hd_select_photo_portraits", [   0, 1007, 576, 577], [48, 48], "port_dim_0",  opaque=True),
    _e("sel_photo_dim_1", "hd_select_photo_portraits", [ 576, 1007, 576, 577], [48, 48], "port_dim_1",  opaque=True),
    _e("sel_photo_dim_2", "hd_select_photo_portraits", [1152, 1007, 576, 577], [48, 48], "port_dim_2",  opaque=True),
    _e("sel_photo_dim_3", "hd_select_photo_portraits", [1728, 1007, 576, 577], [48, 48], "port_dim_3",  opaque=True),
]

# 2. Compact 32x32 Vietnam Guerrillas (H=26), Hounds (32x32), Predators (H=28), Elder Boss (48x48)
ENEMY_ENTRIES: List[Dict[str, object]] = [
    _e("guerrilla_0",     "hd_anim_vietnam_waves", [ 27,  82,  80, 109], [32, 32], "guerrilla", sgroup="nonla", target_h=26.0, is_ref=True),
    _e("guerrilla_1",     "hd_anim_vietnam_waves", [118,  82,  62, 109], [32, 32], "guerrilla", sgroup="nonla", target_h=26.0),
    _e("guerrilla_2",     "hd_anim_vietnam_waves", [183,  82,  78, 109], [32, 32], "guerrilla", sgroup="nonla", target_h=26.0),
    _e("guerrilla_shoot", "hd_anim_vietnam_waves", [687,  80,  97, 111], [32, 32], "guerrilla", sgroup="nonla", target_h=26.0),
    _e("guerrilla_hit",   "hd_anim_vietnam_waves", [1009, 77, 110, 112], [32, 32], "guerrilla", sgroup="nonla", target_h=26.0),

    _e("hound_0",         "hd_enemies_boss", [582,  34, 138,  98], [32, 32], "hound", sgroup="hound", target_h=18.0, is_ref=True, foot_y=30),
    _e("hound_1",         "hd_enemies_boss", [723,  33, 137,  99], [32, 32], "hound", sgroup="hound", target_h=18.0, foot_y=30),
    _e("hound_2",         "hd_enemies_boss", [862,  33, 145,  92], [32, 32], "hound", sgroup="hound", target_h=18.0, foot_y=30),
    _e("hound_3",         "hd_enemies_boss", [1010, 33, 136, 100], [32, 32], "hound", sgroup="hound", target_h=18.0, foot_y=30),

    _e("predator_0",      "hd_anim_predators", [ 17,  39, 101, 154], [32, 32], "predator", sgroup="predator", target_h=28.0, is_ref=True),
    _e("predator_1",      "hd_anim_predators", [133,  39,  92, 154], [32, 32], "predator", sgroup="predator", target_h=28.0),
    _e("predator_side",   "hd_anim_predators", [239,  45, 105, 148], [32, 32], "predator", sgroup="predator", target_h=28.0),
    _e("predator_stand1", "hd_anim_predators", [ 19, 221, 100, 125], [32, 32], "predator", sgroup="pred_act", target_h=28.0, is_ref=True),
    _e("predator_shoot0", "hd_anim_predators", [523, 221, 100, 125], [32, 32], "predator", sgroup="pred_act", target_h=28.0),
    _e("predator_shoot1", "hd_anim_predators", [733, 221, 148, 125], [32, 32], "predator", sgroup="pred_act", target_h=28.0),
    _e("predator_disc",   "hd_anim_predators", [283, 370, 176, 124], [32, 32], "predator", sgroup="pred_act", target_h=28.0),
    _e("predator_cloak0", "hd_enemies_boss",   [814, 160,  99, 182], [32, 32], "predator_cloak", sgroup="pred_clk", target_h=28.0, is_ref=True),
    _e("predator_cloak1", "hd_enemies_boss",   [919, 160, 102, 182], [32, 32], "predator_cloak", sgroup="pred_clk", target_h=28.0),
    _e("predator_hit",    "hd_anim_predators", [410, 526, 102, 137], [32, 32], "predator", sgroup="pred_act", target_h=28.0),

    # Elder Boss Compact 48x48 (3x3 tiles), feet Y=46, torso X=24
    _e("elder_p1_0",      "hd_enemies_boss", [ 21, 357, 234, 358], [48, 48], "elder_p1", sgroup="elder", target_h=42.0, is_ref=True, foot_y=46),
    _e("elder_p1_1",      "hd_enemies_boss", [304, 359, 272, 356], [48, 48], "elder_p1", sgroup="elder", target_h=42.0, foot_y=46),
    _e("elder_p2_0",      "hd_enemies_boss", [575, 366, 280, 348], [48, 48], "elder_p2", sgroup="elder", target_h=42.0, foot_y=46),
    _e("elder_p2_1",      "hd_enemies_boss", [885, 354, 255, 190], [48, 48], "elder_p2", sgroup="elder", target_h=42.0, foot_y=46),
    _e("elder_crushed",   "hd_enemies_boss", [871, 549, 277, 172], [48, 32], "elder_p2", sgroup="elder", target_h=42.0, foot_y=30),

    _e("fx_expl_0",       "hd_enemies_boss", [ 31, 754,  85,  83], [32, 32], "fx_explosion"),
    _e("fx_expl_1",       "hd_enemies_boss", [167, 744,  99, 100], [32, 32], "fx_explosion"),
    _e("fx_expl_2",       "hd_enemies_boss", [298, 737, 123, 113], [32, 32], "fx_explosion"),
    _e("fx_expl_3",       "hd_enemies_boss", [434, 734, 136, 121], [32, 32], "fx_explosion"),
    _e("fx_expl_4",       "hd_enemies_boss", [585, 732, 130, 124], [32, 32], "fx_explosion"),
    _e("fx_expl_5",       "hd_enemies_boss", [732, 734, 120, 120], [32, 32], "fx_explosion"),

    _e("fx_laser_dot",    "hd_enemies_boss", [878, 740,  44,  40], [16, 16], "fx_laser"),
    _e("fx_smart_disc",   "hd_enemies_boss", [736, 198,  71,  46], [16, 16], "fx_plasma"),
]

# 3. Indestructible Fixed Palm Hedge Walls, Arch Pillars, Floor Details (hd_palm_walls_arena) & Bridges
WORLD_PALM_BRIDGE_ENTRIES: List[Dict[str, object]] = [
    _e("pwall_h_0",       "hd_palm_walls_arena", [  25,   31, 717, 516], [64, 48], "palm_wall"),
    _e("pwall_h_1",       "hd_palm_walls_arena", [ 797,   24, 711, 523], [64, 48], "palm_wall"),
    _e("pwall_h_2",       "hd_palm_walls_arena", [1562,   30, 715, 517], [64, 48], "palm_wall"),
    _e("pwall_v_0",       "hd_palm_walls_arena", [  26,  580, 438, 572], [48, 64], "palm_wall"),
    _e("pwall_v_1",       "hd_palm_walls_arena", [ 689,  576, 437, 576], [48, 64], "palm_wall"),
    _e("pwall_c_tl",      "hd_palm_walls_arena", [1207,  584, 463, 394], [48, 48], "palm_wall"),
    _e("pwall_c_tr",      "hd_palm_walls_arena", [1729,  600, 457, 377], [48, 48], "palm_wall"),
    _e("pwall_c_bl",      "hd_palm_walls_arena", [1211, 1037, 456, 402], [48, 48], "palm_wall"),
    _e("pwall_c_br",      "hd_palm_walls_arena", [1728, 1038, 453, 401], [48, 48], "palm_wall"),
    _e("pwall_arch_l",    "hd_palm_walls_arena", [  30, 1188, 350, 513], [48, 64], "palm_arch"),
    _e("pwall_arch_r",    "hd_palm_walls_arena", [ 545, 1188, 350, 513], [48, 64], "palm_arch"),
    _e("decal_dirt",      "hd_palm_walls_arena", [ 934, 1496, 433, 203], [32, 16], "floor_decal"),
    _e("decal_fern",      "hd_palm_walls_arena", [1403, 1508, 303, 189], [16, 16], "palm_wall"),
    _e("decal_rock",      "hd_palm_walls_arena", [1740, 1557, 266, 137], [16, 16], "floor_decal"),
    _e("decal_leaf",      "hd_palm_walls_arena", [2044, 1580, 217, 111], [16, 16], "palm_wall"),

    _e("ruin_mayan_0",    "hd_palms_jungle_props", [ 19, 742, 263, 110], [64, 32], "ruin_stone"),
    _e("ruin_mayan_1",    "hd_palms_jungle_props", [392, 747, 235, 107], [64, 32], "ruin_stone"),
    _e("prop_hollow_log", "hd_palms_jungle_props", [642, 741, 230, 110], [64, 32], "palm_dmg"),
    _e("bridge_susp_ov",  "hd_cliffs_ravine_bridges", [ 28, 605, 347, 231], [96, 64], "cliff_bridge", multi_pal=True),
    _e("bridge_trunk_ov", "hd_cliffs_ravine_bridges", [402, 605, 261, 231], [96, 64], "cliff_bridge", multi_pal=True),
]

# 4. Destructible Structures, Rare Capsules & Clean Matted Dog-Tags / Projectiles
DESTRUCT_AND_WEAPON_ENTRIES: List[Dict[str, object]] = [
    _e("prop_crate_0",    "hd_destructible_props_loot", [ 35, 113, 160, 171], [32, 32], "prop_wood"),
    _e("prop_chest_0",    "hd_destructible_props_loot", [225, 115, 174, 168], [32, 32], "prop_metal"),
    _e("prop_jeep_0",     "hd_destructible_props_loot", [418,  91, 223, 194], [48, 48], "prop_veh"),
    _e("prop_heli_0",     "hd_destructible_props_loot", [646,  51, 252, 235], [64, 48], "prop_veh"),
    _e("prop_hut_0",      "hd_destructible_props_loot", [899,  51, 237, 238], [64, 48], "prop_wood"),

    _e("prop_crate_1",    "hd_destructible_props_loot", [ 18, 376, 192, 189], [32, 32], "prop_wreck"),
    _e("prop_chest_1",    "hd_destructible_props_loot", [227, 365, 172, 193], [32, 32], "prop_wreck"),
    _e("prop_jeep_1",     "hd_destructible_props_loot", [421, 338, 220, 226], [48, 48], "prop_wreck"),
    _e("prop_heli_1",     "hd_destructible_props_loot", [652, 336, 248, 231], [64, 48], "prop_wreck"),
    _e("prop_hut_1",      "hd_destructible_props_loot", [896, 369, 237, 197], [64, 48], "prop_wreck"),

    _e("loot_cap_gold",   "hd_destructible_props_loot", [ 32, 641, 106, 160], [16, 32], "loot_gold"),
    _e("loot_cap_med",    "hd_destructible_props_loot", [148, 646, 112, 151], [16, 32], "loot_green"),
    _e("loot_cap_tag",    "hd_destructible_props_loot", [269, 647, 109, 150], [16, 32], "loot_gold"),
    # Clean #FF00FF-keyed Dog-Tag from hd_dogtags_megashots (eliminates unmatted beige square!)
    _e("fx_dogtag",       "hd_dogtags_megashots",       [ 52,  54,  76, 184], [16, 16], "prop_metal"),

    _e("fx_tracer_1",     "hd_destructible_props_loot", [492, 668, 105, 104], [16, 16], "fx_weapons"),
    _e("fx_tracer_2",     "hd_destructible_props_loot", [580, 679, 109, 102], [16, 16], "fx_weapons"),
    _e("fx_tracer_3",     "hd_destructible_props_loot", [704, 668,  98, 114], [16, 16], "fx_weapons"),
    _e("fx_grenade",      "hd_destructible_props_loot", [814, 680,  90,  96], [16, 16], "prop_metal"),
    _e("fx_fireball",     "hd_destructible_props_loot", [918, 666, 105, 113], [16, 16], "fx_explosion"),
    _e("fx_cyan_bolt",    "hd_destructible_props_loot", [1014, 662, 115, 119], [16, 16], "fx_plasma"),
    _e("fx_plasma",       "hd_predator_trophies_roulette", [281, 110, 178, 160], [16, 16], "loot_green"),
    _e("fx_plasma_1",     "hd_destructible_props_loot", [385, 723,  88,  74], [16, 16], "fx_plasma"),
]

# 5. 12 Medallions (48x48 + 32x32), Trophies, Roulette (64x64), HUD Weapon Icons & Huey (96x64)
BONUS_HUD_HELI_ENTRIES: List[Dict[str, object]] = [
    *[
        _e(f"upg_icon_{r * 4 + c}", "hd_bonus_icons_clean",
           [12 + c * 288, 13 + r * 287, 264, 263], [48, 48], f"medallion_{r * 4 + c}")
        for r in range(3) for c in range(4)
    ],
    *[
        _e(f"upg_sm_{r * 4 + c}", "hd_bonus_icons_clean",
           [12 + c * 288, 13 + r * 287, 264, 263], [32, 32], f"medallion_{r * 4 + c}")
        for r in range(3) for c in range(4)
    ],
    _e("prop_auto_mine",  "hd_bonus_icons_clean", [362, 704, 144,  92], [16, 16], "medallion_9"),

    _e("trophy_shard",    "hd_predator_trophies_roulette", [ 97, 108, 148, 163], [16, 16], "loot_green"),
    _e("trophy_core",     "hd_predator_trophies_roulette", [281, 110, 178, 160], [16, 16], "loot_green"),
    _e("trophy_mask",     "hd_predator_trophies_roulette", [486,  96, 181, 188], [32, 32], "predator"),
    _e("trophy_skull",    "hd_predator_trophies_roulette", [718,  92, 124, 190], [32, 32], "loot_gold"),
    _e("trophy_blades",   "hd_predator_trophies_roulette", [886,  98, 193, 184], [32, 32], "prop_metal"),

    _e("roul_frame_0",    "hd_predator_trophies_roulette", [ 49, 339, 236, 234], [64, 64], "roul_gold"),
    _e("roul_frame_1",    "hd_predator_trophies_roulette", [314, 331, 252, 251], [64, 64], "roul_gold"),
    _e("roul_frame_2",    "hd_predator_trophies_roulette", [582, 325, 262, 262], [64, 64], "roul_gold"),
    _e("roul_frame_3",    "hd_predator_trophies_roulette", [856, 329, 258, 255], [64, 64], "roul_gold"),

    # Clean 16x16 Visual HUD Active Weapon Icons (replaces debug string S1P0G0F0M0!)
    _e("hud_wpn_salvo",   "hd_tactical_hud", [624, 620, 62, 68], [16, 16], "roul_gold"),
    _e("hud_wpn_fire",    "hd_tactical_hud", [715, 614, 56, 74], [16, 16], "fx_explosion"),
    _e("hud_wpn_pierce",  "hd_tactical_hud", [612, 712, 80, 48], [16, 16], "fx_weapons"),
    _e("hud_wpn_gren",    "hd_tactical_hud", [715, 698, 56, 70], [16, 16], "prop_veh"),

    _e("hud_arr_n_gold",  "hd_tactical_hud", [925, 558,  72, 99], [16, 16], "hud_arr_warm"),
    _e("hud_arr_ne_gold", "hd_tactical_hud", [1000, 586, 65, 66], [16, 16], "hud_arr_warm"),
    _e("hud_arr_e_cyan",  "hd_tactical_hud", [994, 654, 108, 70], [16, 16], "hud_arr_cool"),
    _e("hud_arr_se_cyan", "hd_tactical_hud", [1000, 726, 64, 65], [16, 16], "hud_arr_cool"),
    _e("hud_arr_s_green", "hd_tactical_hud", [926, 721,  71, 98], [16, 16], "hud_arr_cool"),
    _e("hud_arr_sw_green","hd_tactical_hud", [859, 727,  64, 64], [16, 16], "hud_arr_cool"),
    _e("hud_arr_w_red",   "hd_tactical_hud", [821, 653, 105, 72], [16, 16], "hud_arr_warm"),
    _e("hud_arr_nw_red",  "hd_tactical_hud", [859, 587,  63, 65], [16, 16], "hud_arr_warm"),

    _e("huey_fly",        "hd_helicopter_extraction", [  6,  12, 366, 293], [96, 64], "huey_body"),
    _e("huey_hover",      "hd_helicopter_extraction", [387,  48, 375, 294], [96, 64], "huey_body"),
    _e("huey_climb",      "hd_helicopter_extraction", [785,  41, 357, 287], [96, 64], "huey_body"),
    _e("huey_rotor_0",    "hd_helicopter_extraction", [  8, 368, 236, 130], [80, 32], "huey_fx", dither_holes=True),
    _e("huey_rotor_1",    "hd_helicopter_extraction", [255, 368, 235, 130], [80, 32], "huey_fx", dither_holes=True),
    _e("huey_rotor_2",    "hd_helicopter_extraction", [502, 368, 235, 130], [80, 32], "huey_fx", dither_holes=True),
    _e("huey_rotor_3",    "hd_helicopter_extraction", [748, 368, 236, 130], [80, 32], "huey_fx", dither_holes=True),
    _e("huey_dust_0",     "hd_helicopter_extraction", [ 24, 570, 200, 104], [64, 32], "huey_dust"),
    _e("huey_dust_1",     "hd_helicopter_extraction", [258, 548, 250, 135], [80, 32], "huey_dust"),
    _e("huey_dust_2",     "hd_helicopter_extraction", [534, 543, 317, 154], [96, 48], "huey_dust"),
    _e("lz_smoke_0",      "hd_helicopter_extraction", [ 43, 774,  92,  70], [32, 32], "loot_green", dither_holes=True),
    _e("lz_smoke_1",      "hd_helicopter_extraction", [169, 728, 128, 116], [32, 32], "loot_green", dither_holes=True),
    _e("lz_smoke_2",      "hd_helicopter_extraction", [309, 714, 212, 129], [48, 32], "loot_green", dither_holes=True),
    _e("huey_shadow_0",   "hd_helicopter_extraction", [574, 759, 109,  58], [48, 32], "huey_shadow", dither_holes=True),
    _e("huey_shadow_1",   "hd_helicopter_extraction", [714, 726, 180, 111], [64, 32], "huey_shadow", dither_holes=True),
    _e("huey_shadow_2",   "hd_helicopter_extraction", [906, 701, 228, 152], [80, 48], "huey_shadow", dither_holes=True),
]

from asset_presets_ext import EXT_SPRITE_PRESETS

ALL_SPRITE_PRESETS: List[Dict[str, object]] = (
    SQUAD_ENTRIES
    + ENEMY_ENTRIES
    + WORLD_PALM_BRIDGE_ENTRIES
    + DESTRUCT_AND_WEAPON_ENTRIES
    + BONUS_HUD_HELI_ENTRIES
    + EXT_SPRITE_PRESETS
)
