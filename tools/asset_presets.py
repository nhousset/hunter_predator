#!/usr/bin/env python3
"""asset_presets.py — 100% HD Magenta-Keyed Sprite Catalog (hd_* sheets in assets_raw/).

HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, Masterpiece Edition)
Zero procedural sprites: every 32x48 commando, 32x48 enemy/Predator, 64x64 Boss, explosion,
portrait, destructible palm, cliff/ravine/bridge, destructible prop, capsule, composite tracer,
48x48 clean medallion, trophy, 4-frame roulette, HUD widget, and 96x64 Huey is extracted here.
"""

from __future__ import annotations
from typing import Dict, List


def _e(name: str, src: str, crop: List[int], size: List[int], group: str,
       opaque: bool = False, dither_holes: bool = False, multi_pal: bool = False) -> Dict[str, object]:
    return {
        "name": name, "source": src, "crop": crop, "size": size,
        "group": group, "opaque": opaque, "dither_holes": dither_holes,
        "multi_pal": multi_pal,
    }


# 1. Playable Squad 32x48 Multi-Frame Sprites (hd_squad_sprites) & 32x32 Portraits (hd_portraits_cutscenes)
SQUAD_ENTRIES: List[Dict[str, object]] = [
    # DUTCH (M16 + M203)
    _e("dutch_down_0",   "hd_squad_sprites", [  8,  18,  98, 154], [32, 48], "dutch_normal"),
    _e("dutch_down_1",   "hd_squad_sprites", [200,  18,  96, 154], [32, 48], "dutch_normal"),
    _e("dutch_up_0",     "hd_squad_sprites", [398,  18,  80, 154], [32, 48], "dutch_normal"),
    _e("dutch_up_1",     "hd_squad_sprites", [480,  18,  92, 154], [32, 48], "dutch_normal"),
    _e("dutch_side",     "hd_squad_sprites", [587,  18, 112, 154], [32, 48], "dutch_normal"),
    _e("dutch_shoot_0",  "hd_squad_sprites", [296,  18,  98, 154], [32, 48], "dutch_normal"),
    _e("dutch_shoot_1",  "hd_squad_sprites", [699,  18, 168, 154], [32, 48], "dutch_normal"),
    _e("dutch_mud",      "hd_squad_sprites", [1019, 18, 104, 154], [32, 48], "dutch_mud"),
    _e("commando_roll",  "hd_squad_sprites", [860,  66, 150, 106], [32, 48], "dutch_normal"),
    _e("dutch_port",     "hd_portraits_cutscenes", [  8,  40, 185, 185], [32, 32], "port_dutch", opaque=True),
    _e("dutch_port_mud", "hd_portraits_cutscenes", [  8, 248, 185, 185], [32, 32], "port_mud",   opaque=True),

    # BLAIN (M134 Minigun)
    _e("blain_down_0",   "hd_squad_sprites", [  4, 194, 102, 152], [32, 48], "blain_normal"),
    _e("blain_down_1",   "hd_squad_sprites", [198, 194,  99, 152], [32, 48], "blain_normal"),
    _e("blain_up_0",     "hd_squad_sprites", [402, 194,  78, 152], [32, 48], "blain_normal"),
    _e("blain_up_1",     "hd_squad_sprites", [486, 194,  87, 152], [32, 48], "blain_normal"),
    _e("blain_side",     "hd_squad_sprites", [585, 194, 124, 152], [32, 48], "blain_normal"),
    _e("blain_shoot_0",  "hd_squad_sprites", [295, 194, 103, 152], [32, 48], "blain_normal"),
    _e("blain_shoot_1",  "hd_squad_sprites", [709, 194, 192, 152], [32, 48], "blain_normal"),
    _e("blain_mud",      "hd_squad_sprites", [1029, 194, 112, 152], [32, 48], "blain_mud"),
    _e("blain_port",     "hd_portraits_cutscenes", [199,  42, 183, 183], [32, 32], "port_blain", opaque=True),
    _e("blain_port_mud", "hd_portraits_cutscenes", [199, 251, 183, 182], [32, 32], "port_mud",   opaque=True),

    # BILLY (Shotgun + Machete)
    _e("billy_down_0",   "hd_squad_sprites", [  8, 366,  97, 152], [32, 48], "billy_normal"),
    _e("billy_down_1",   "hd_squad_sprites", [196, 366,  92, 152], [32, 48], "billy_normal"),
    _e("billy_up_0",     "hd_squad_sprites", [398, 366,  80, 152], [32, 48], "billy_normal"),
    _e("billy_up_1",     "hd_squad_sprites", [480, 366,  90, 152], [32, 48], "billy_normal"),
    _e("billy_side",     "hd_squad_sprites", [579, 366, 126, 152], [32, 48], "billy_normal"),
    _e("billy_shoot_0",  "hd_squad_sprites", [865, 366, 134, 152], [32, 48], "billy_normal"),
    _e("billy_shoot_1",  "hd_squad_sprites", [714, 366, 146, 152], [32, 48], "billy_normal"),
    _e("billy_mud",      "hd_squad_sprites", [1019, 366, 104, 152], [32, 48], "billy_mud"),
    _e("billy_port",     "hd_portraits_cutscenes", [388,  42, 185, 183], [32, 32], "port_billy", opaque=True),
    _e("billy_port_mud", "hd_portraits_cutscenes", [388, 250, 185, 183], [32, 32], "port_mud",   opaque=True),

    # DILLON (Dual MP5)
    _e("dillon_down_0",   "hd_squad_sprites", [  6, 538,  98, 154], [32, 48], "dillon_normal"),
    _e("dillon_down_1",   "hd_squad_sprites", [199, 538, 100, 154], [32, 48], "dillon_normal"),
    _e("dillon_up_0",     "hd_squad_sprites", [401, 538,  86, 154], [32, 48], "dillon_normal"),
    _e("dillon_up_1",     "hd_squad_sprites", [494, 538,  76, 154], [32, 48], "dillon_normal"),
    _e("dillon_side",     "hd_squad_sprites", [587, 538, 100, 154], [32, 48], "dillon_normal"),
    _e("dillon_shoot_0",  "hd_squad_sprites", [701, 538, 170, 154], [32, 48], "dillon_normal"),
    _e("dillon_shoot_1",  "hd_squad_sprites", [879, 558, 116, 134], [32, 48], "dillon_normal"),
    _e("dillon_mud",      "hd_squad_sprites", [1019, 538, 107, 154], [32, 48], "dillon_mud"),
    _e("dillon_port",     "hd_portraits_cutscenes", [580,  42, 184, 183], [32, 32], "port_dillon", opaque=True),
    _e("dillon_port_mud", "hd_portraits_cutscenes", [580, 250, 184, 183], [32, 32], "port_mud",    opaque=True),

    # ANNA (Carbine + Flare)
    _e("anna_down_0",   "hd_squad_sprites", [ 13, 710,  83, 152], [32, 48], "anna_normal"),
    _e("anna_down_1",   "hd_squad_sprites", [210, 710,  82, 152], [32, 48], "anna_normal"),
    _e("anna_up_0",     "hd_squad_sprites", [404, 710,  68, 152], [32, 48], "anna_normal"),
    _e("anna_up_1",     "hd_squad_sprites", [486, 710,  78, 152], [32, 48], "anna_normal"),
    _e("anna_side",     "hd_squad_sprites", [587, 710, 102, 152], [32, 48], "anna_normal"),
    _e("anna_shoot_0",  "hd_squad_sprites", [700, 710, 152, 152], [32, 48], "anna_normal"),
    _e("anna_shoot_1",  "hd_squad_sprites", [858, 708, 150, 154], [32, 48], "anna_normal"),
    _e("anna_mud",      "hd_squad_sprites", [1021, 710, 92, 152], [32, 48], "anna_mud"),
    _e("anna_port",     "hd_portraits_cutscenes", [770,  41, 184, 184], [32, 32], "port_anna", opaque=True),
    _e("anna_port_mud", "hd_portraits_cutscenes", [770, 250, 184, 183], [32, 32], "port_mud",  opaque=True),
    _e("pred_port",     "hd_portraits_cutscenes", [960,  41, 184, 184], [32, 32], "predator",  opaque=True),
]

# 2. Enemies (32x48), Hounds (48x32), Predators (32x48), Elder Boss (64x64) & 6-Frame Explosions (hd_enemies_boss)
ENEMY_ENTRIES: List[Dict[str, object]] = [
    _e("guerrilla_0",     "hd_enemies_boss", [  6,  22,  72, 110], [32, 48], "guerrilla"),
    _e("guerrilla_1",     "hd_enemies_boss", [144,  22,  74, 110], [32, 48], "guerrilla"),
    _e("guerrilla_2",     "hd_enemies_boss", [275,  22,  85, 110], [32, 48], "guerrilla"),
    _e("guerrilla_shoot", "hd_enemies_boss", [424,  22, 102, 110], [32, 48], "guerrilla"),
    _e("guerrilla_hit",   "hd_enemies_boss", [499,  26,  74, 106], [32, 48], "guerrilla"),

    _e("hound_0",         "hd_enemies_boss", [582,  34, 138,  98], [48, 32], "hound"),
    _e("hound_1",         "hd_enemies_boss", [723,  33, 137,  99], [48, 32], "hound"),
    _e("hound_2",         "hd_enemies_boss", [862,  33, 145,  92], [48, 32], "hound"),
    _e("hound_3",         "hd_enemies_boss", [1010, 33, 136, 100], [48, 32], "hound"),

    _e("predator_0",      "hd_enemies_boss", [  6, 160,  98, 182], [32, 48], "predator"),
    _e("predator_1",      "hd_enemies_boss", [112, 160,  95, 182], [32, 48], "predator"),
    _e("predator_side",   "hd_enemies_boss", [216, 160,  97, 182], [32, 48], "predator"),
    _e("predator_shoot0", "hd_enemies_boss", [321, 160,  98, 182], [32, 48], "predator"),
    _e("predator_shoot1", "hd_enemies_boss", [424, 160, 185, 182], [32, 48], "predator"),
    _e("predator_disc",   "hd_enemies_boss", [611, 166, 142, 176], [32, 48], "predator"),
    _e("predator_cloak0", "hd_enemies_boss", [814, 160,  99, 182], [32, 48], "predator_cloak"),
    _e("predator_cloak1", "hd_enemies_boss", [919, 160, 102, 182], [32, 48], "predator_cloak"),
    _e("predator_hit",    "hd_enemies_boss", [1015, 171, 129, 172], [32, 48], "predator"),

    _e("elder_p1_0",      "hd_enemies_boss", [ 21, 357, 234, 358], [64, 64], "elder_p1"),
    _e("elder_p1_1",      "hd_enemies_boss", [304, 359, 272, 356], [64, 64], "elder_p1"),
    _e("elder_p2_0",      "hd_enemies_boss", [575, 366, 280, 348], [64, 64], "elder_p2"),
    _e("elder_p2_1",      "hd_enemies_boss", [885, 354, 255, 190], [64, 64], "elder_p2"),
    _e("elder_crushed",   "hd_enemies_boss", [871, 549, 277, 172], [64, 48], "elder_p2"),

    _e("fx_expl_0",       "hd_enemies_boss", [ 31, 754,  85,  83], [32, 32], "fx_explosion"),
    _e("fx_expl_1",       "hd_enemies_boss", [167, 744,  99, 100], [32, 32], "fx_explosion"),
    _e("fx_expl_2",       "hd_enemies_boss", [298, 737, 123, 113], [32, 32], "fx_explosion"),
    _e("fx_expl_3",       "hd_enemies_boss", [434, 734, 136, 121], [32, 32], "fx_explosion"),
    _e("fx_expl_4",       "hd_enemies_boss", [585, 732, 130, 124], [32, 32], "fx_explosion"),
    _e("fx_expl_5",       "hd_enemies_boss", [732, 734, 120, 120], [32, 32], "fx_explosion"),

    _e("fx_laser_dot",    "hd_enemies_boss", [878, 740,  44,  40], [16, 16], "fx_laser"),
    _e("fx_reticle",      "hd_enemies_boss", [1015, 732, 54,  56], [16, 16], "fx_laser"),
    _e("fx_smart_disc",   "hd_enemies_boss", [736, 198,  71,  46], [16, 16], "fx_plasma"),
]

# 3. Destructible Palms, Dithered Canopy, 4-Frame Fall, Stumps, Ruins & Bridges
WORLD_PALM_BRIDGE_ENTRIES: List[Dict[str, object]] = [
    _e("palm_intact_0",   "hd_palms_jungle_props", [ 12,  18, 202, 270], [48, 64], "palm_green"),
    _e("palm_intact_1",   "hd_palms_jungle_props", [222,  38, 192, 254], [48, 64], "palm_green"),
    _e("palm_intact_2",   "hd_palms_jungle_props", [424,  24, 246, 266], [48, 64], "palm_green"),
    _e("palm_intact_3",   "hd_palms_jungle_props", [680,  49, 244, 244], [48, 64], "palm_green"),
    _e("palm_dither",     "hd_palms_jungle_props", [936,  65, 200, 223], [48, 64], "palm_green", dither_holes=True),
    _e("palm_dmg_0",      "hd_palms_jungle_props", [ 16, 354, 142, 239], [32, 64], "palm_dmg"),
    _e("palm_dmg_1",      "hd_palms_jungle_props", [180, 353, 133, 243], [32, 64], "palm_dmg"),
    _e("palm_fall_0",     "hd_palms_jungle_props", [332, 312, 179, 281], [48, 64], "palm_dmg"),
    _e("palm_fall_1",     "hd_palms_jungle_props", [465, 349, 232, 244], [64, 48], "palm_dmg"),
    _e("palm_fall_2",     "hd_palms_jungle_props", [644, 450, 237, 148], [64, 48], "palm_green"),
    _e("palm_fall_3",     "hd_palms_jungle_props", [892, 474, 249, 122], [64, 48], "palm_dmg"),
    _e("palm_stump_0",    "hd_palms_jungle_props", [ 10, 611, 115, 123], [32, 32], "palm_dmg"),
    _e("palm_stump_1",    "hd_palms_jungle_props", [136, 623, 113, 107], [32, 32], "palm_dmg"),
    _e("palm_stump_2",    "hd_palms_jungle_props", [258, 646, 120,  86], [32, 32], "palm_dmg"),
    _e("palm_stump_3",    "hd_palms_jungle_props", [386, 628, 124, 104], [32, 32], "palm_dmg"),
    _e("palm_splinter",   "hd_palms_jungle_props", [872, 632, 116,  92], [16, 16], "palm_dmg"),
    _e("ruin_mayan_0",    "hd_palms_jungle_props", [ 19, 742, 263, 110], [64, 32], "ruin_stone"),
    _e("ruin_mayan_1",    "hd_palms_jungle_props", [392, 747, 235, 107], [64, 32], "ruin_stone"),
    _e("prop_hollow_log", "hd_palms_jungle_props", [642, 741, 230, 110], [64, 32], "palm_dmg"),

    # Mandatory Bridges & Abyssal Spire (hd_cliffs_ravine_bridges)
    _e("bridge_susp_ov",  "hd_cliffs_ravine_bridges", [ 28, 605, 347, 231], [96, 64], "cliff_bridge", multi_pal=True),
    _e("bridge_trunk_ov", "hd_cliffs_ravine_bridges", [402, 605, 261, 231], [96, 64], "cliff_bridge", multi_pal=True),
    _e("ravine_spire",    "hd_cliffs_ravine_bridges", [1008, 347, 116, 172], [32, 48], "cliff_rock", dither_holes=True),
]

# 4. Destructible Structures, Rare Capsules & Composite Weapons (hd_destructible_props_loot)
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
    _e("fx_dogtag",       "hd_destructible_props_loot", [286, 682,  76,  86], [16, 16], "loot_gold"),

    _e("fx_tracer_1",     "hd_destructible_props_loot", [492, 668, 105, 104], [16, 16], "fx_weapons"),
    _e("fx_tracer_2",     "hd_destructible_props_loot", [580, 679, 109, 102], [16, 16], "fx_weapons"),
    _e("fx_tracer_3",     "hd_destructible_props_loot", [704, 668,  98, 114], [16, 16], "fx_weapons"),
    _e("fx_grenade",      "hd_destructible_props_loot", [814, 680,  90,  96], [16, 16], "prop_metal"),
    _e("fx_fireball",     "hd_destructible_props_loot", [918, 666, 105, 113], [16, 16], "fx_explosion"),
    _e("fx_cyan_bolt",    "hd_destructible_props_loot", [1014, 662, 115, 119], [16, 16], "fx_plasma"),
    _e("fx_plasma",       "hd_predator_trophies_roulette", [281, 110, 178, 160], [16, 16], "loot_green"),
    _e("fx_plasma_1",     "hd_destructible_props_loot", [385, 723,  88,  74], [16, 16], "fx_plasma"),
]

# 5. 12 Clean Medallions (48x48), Trophies, 4-Frame Roulette (64x64), HUD Widgets & Huey Extraction (96x64)
BONUS_HUD_HELI_ENTRIES: List[Dict[str, object]] = [
    *[
        _e(f"upg_icon_{r * 4 + c}", "hd_bonus_icons_clean",
           [12 + c * 288, 13 + r * 287, 264, 263], [48, 48], f"medallion_{r * 4 + c}")
        for r in range(3) for c in range(4)
    ],
    _e("prop_auto_mine",  "hd_bonus_icons_clean", [355, 665, 156, 136], [16, 16], "medallion_9"),

    # Predator Hunt Trophies & 4-Frame Hollow Roulette Frame
    _e("trophy_shard",    "hd_predator_trophies_roulette", [ 97, 108, 148, 163], [16, 16], "loot_green"),
    _e("trophy_core",     "hd_predator_trophies_roulette", [281, 110, 178, 160], [16, 16], "loot_green"),
    _e("trophy_mask",     "hd_predator_trophies_roulette", [486,  96, 181, 188], [32, 32], "predator"),
    _e("trophy_skull",    "hd_predator_trophies_roulette", [718,  92, 124, 190], [32, 32], "loot_gold"),
    _e("trophy_blades",   "hd_predator_trophies_roulette", [886,  98, 193, 184], [32, 32], "prop_metal"),

    _e("roul_frame_0",    "hd_predator_trophies_roulette", [ 49, 339, 236, 234], [64, 64], "roul_gold"),
    _e("roul_frame_1",    "hd_predator_trophies_roulette", [314, 331, 252, 251], [64, 64], "roul_gold"),
    _e("roul_frame_2",    "hd_predator_trophies_roulette", [582, 325, 262, 262], [64, 64], "roul_gold"),
    _e("roul_frame_3",    "hd_predator_trophies_roulette", [856, 329, 258, 255], [64, 64], "roul_gold"),

    # Tactical HUD Squad Badges & 8-Direction Colored Radar Arrows (hd_tactical_hud)
    _e("hud_badge_star",  "hd_tactical_hud", [690, 124, 78, 78], [16, 16], "roul_gold"),
    _e("hud_badge_ok",    "hd_tactical_hud", [772, 124, 78, 78], [16, 16], "prop_veh"),
    _e("hud_badge_mud",   "hd_tactical_hud", [854, 124, 78, 78], [16, 16], "dutch_mud"),
    _e("hud_badge_hurt",  "hd_tactical_hud", [935, 121, 80, 84], [16, 16], "fx_laser"),
    _e("hud_badge_ko",    "hd_tactical_hud", [1019, 124, 78, 78], [16, 16], "prop_wreck"),

    _e("hud_arr_n_gold",  "hd_tactical_hud", [925, 558,  72, 99], [16, 16], "hud_arr_warm"),
    _e("hud_arr_ne_gold", "hd_tactical_hud", [1000, 586, 65, 66], [16, 16], "hud_arr_warm"),
    _e("hud_arr_e_cyan",  "hd_tactical_hud", [994, 654, 108, 70], [16, 16], "hud_arr_cool"),
    _e("hud_arr_se_cyan", "hd_tactical_hud", [1000, 726, 64, 65], [16, 16], "hud_arr_cool"),
    _e("hud_arr_s_green", "hd_tactical_hud", [926, 721,  71, 98], [16, 16], "hud_arr_cool"),
    _e("hud_arr_sw_green","hd_tactical_hud", [859, 727,  64, 64], [16, 16], "hud_arr_cool"),
    _e("hud_arr_w_red",   "hd_tactical_hud", [821, 653, 105, 72], [16, 16], "hud_arr_warm"),
    _e("hud_arr_nw_red",  "hd_tactical_hud", [859, 587,  63, 65], [16, 16], "hud_arr_warm"),

    # Animated Huey Extraction Sequence (hd_helicopter_extraction)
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
