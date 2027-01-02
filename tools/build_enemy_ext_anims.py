#!/usr/bin/env python3
"""build_enemy_ext_anims.py — Extended HD Enemy Types, 8-Way Directional Runs & Combat Poses.

Slices:
  - Unused tactical poses from hd_enemy_animations (crouch-brace, bayonet/rifle thrust, officer strafe, heavy ram)
  - 32x48 (foot_y=46) multi-directional (S, SE, N) runs for Guerrillas & Predators from hd_anim_8way_rolls_enemies
  - 5 new elite/specialist rows from hd_enemy_elites_v2:
      1. Ghillie Commando Stalker (crouch, sprint 4f, dive-roll 3f, dual-dagger silver slash 3f, hit 2f)
      2. Armored Pyro Sapper (march 4f, kneel-brace 2f, fiery torch sweep 4f, hit 2f)
      3. Spined Xeno War-Hound (prowl 2f, gallop 4f, airborne jaw-pounce 3f, rearing hit 2f)
      4. Royal Spear Predator (stance 2f, spear run 5f, Combi-Spear lunge & cyan sweep 3f, hit 2f)
      5. Shadow Assassin Predator (stance 1f, ninja sprint 4f, cyan phase-step 2f, cross-slash 3f, hit 2f)
"""

from __future__ import annotations

from typing import Callable, Dict, List, Tuple
from PIL import Image

from asset_utils import resolve_raw_asset

SliceFn = Callable[..., Dict[str, object]]
ScaleFn = Callable[[Image.Image, Tuple[int, int, int, int], float], float]


def build_extended_enemy_animations(
    assets_dir: str,
    norm_dir: str,
    slice_fn: SliceFn,
    ref_scale_fn: ScaleFn,
) -> List[Dict[str, object]]:
    en = Image.open(resolve_raw_asset(assets_dir, "hd_enemy_animations")).convert("RGB")
    s8 = Image.open(resolve_raw_asset(assets_dir, "hd_anim_8way_rolls_enemies")).convert("RGB")
    ev = Image.open(resolve_raw_asset(assets_dir, "hd_enemy_elites_v2")).convert("RGB")
    out: List[Dict[str, object]] = []

    # 1. Additional tactical combat/brace/attack poses from hd_enemy_animations
    sc_en = ref_scale_fn(en, (61, 67, 147, 271), 39.0)
    extra_en_sets = (
        ("en_guer_brc", "guerrilla",     (32, 48), ((1500, 145, 171, 193), (1682, 145, 189, 193))),
        ("en_guer_atk", "guerrilla",     (48, 48), ((1872,  94, 193, 244), (2068,  94, 177, 244))),
        ("en_sold_atk", "enemy_soldier", (32, 48), ((1494, 766, 181, 242), (1684, 766, 190, 242), (1874, 766, 196, 242))),
        ("en_off_atk",  "enemy_officer", (32, 48), ((605, 1080, 181, 267), (801, 1080, 144, 267),
                                                    (954, 1080, 146, 267), (1109, 1080, 192, 267))),
        ("en_hvy_atk",  "enemy_heavy",   (48, 48), ((1300, 1479, 190, 204), (1488, 1445, 304, 239))),
        ("en_hvy_hit",  "enemy_heavy",   (32, 48), ((1795, 1453, 198, 230), (2005, 1483, 254, 203))),
    )
    for pref, grp, wh, boxes in extra_en_sets:
        for i, cr in enumerate(boxes):
            out.append(slice_fn(en, cr, wh, sc_en, norm_dir, f"{pref}_{i}", grp))

    # 2. True Multi-Directional 32x48 (foot_y=46) Runs for Guerrillas & Hunter Predators
    sc_g8 = ref_scale_fn(s8, (53, 607, 134, 247), 39.0)
    sc_p8 = ref_scale_fn(s8, (24, 1187, 180, 243), 41.0)
    dir8_sets = (
        ("en_guer_s",  "guerrilla",   sc_g8, ((53, 607, 134, 247), (282, 601, 132, 253), (515, 607, 136, 247), (747, 595, 134, 258))),
        ("en_guer_se", "guerrilla",   sc_g8, ((965, 621, 155, 232), (1199, 621, 167, 234), (1445, 621, 160, 232), (1674, 619, 157, 233))),
        ("en_guer_n",  "guerrilla",   sc_g8, ((1426, 896, 135, 247), (1645, 896, 142, 247), (1873, 898, 145, 245), (2101, 890, 146, 247))),
        ("pr_hunt_s",  "pred_hunter", sc_p8, ((24, 1187, 180, 243), (247, 1185, 180, 244), (480, 1189, 181, 241), (704, 1176, 207, 253))),
        ("pr_hunt_se", "pred_hunter", sc_p8, ((953, 1195, 170, 232), (1181, 1189, 178, 237), (1406, 1183, 183, 240), (1636, 1188, 180, 236))),
        ("pr_hunt_n",  "pred_hunter", sc_p8, ((1419, 1458, 160, 261), (1647, 1457, 154, 262), (1877, 1465, 164, 254), (2110, 1459, 158, 260))),
    )
    for pref, grp, sc, boxes in dir8_sets:
        for i, cr in enumerate(boxes):
            out.append(slice_fn(s8, cr, (32, 48), sc, norm_dir, f"{pref}_{i}", grp))

    # 3. Five New Specialist & Elite Enemy Archetypes (hd_enemy_elites_v2)
    sc_cmd = ref_scale_fn(ev, (16, 65, 81, 108), 39.0)
    sc_flm = ref_scale_fn(ev, (21, 210, 85, 115), 40.0)
    sc_hnd = ref_scale_fn(ev, (18, 404, 102, 77), 27.0)
    sc_spr = ref_scale_fn(ev, (4, 527, 98, 143), 43.0)
    sc_shd = ref_scale_fn(ev, (19, 713, 89, 136), 41.0)

    elite_v2_sets = (
        # Row 0: Jungle Ghillie Commando Stalker (dual daggers + dive-roll)
        ("en_cmd_idl", "enemy_commando", sc_cmd, (32, 48), ((16, 65, 81, 108), (99, 75, 82, 97))),
        ("en_cmd_run", "enemy_commando", sc_cmd, (32, 48), ((181, 67, 80, 105), (260, 68, 81, 104),
                                                            (341, 68, 75, 104), (415, 70, 88, 102))),
        ("en_cmd_rol", "enemy_commando", sc_cmd, (32, 48), ((508, 101, 61, 70), (577, 78, 67, 74), (645, 90, 63, 82))),
        ("en_cmd_atk", "enemy_commando", sc_cmd, (48, 48), ((707, 71, 91, 101), (798, 65, 100, 107), (897, 62, 102, 110))),
        ("en_cmd_hit", "enemy_commando", sc_cmd, (32, 48), ((994, 67, 72, 107), (1062, 67, 78, 107))),

        # Row 1: Armored Pyro Sapper (pressurized fuel tank + melee flame-torch arc)
        ("en_flm_wlk", "enemy_flamer",   sc_flm, (32, 48), ((21, 210, 85, 115), (116, 209, 85, 116),
                                                            (210, 210, 84, 116), (301, 210, 88, 114))),
        ("en_flm_brc", "enemy_flamer",   sc_flm, (32, 48), ((395, 234, 86, 91), (486, 234, 85, 91))),
        ("en_flm_atk", "enemy_flamer",   sc_flm, (48, 48), ((579, 217, 87, 108), (673, 218, 89, 107),
                                                            (769, 218, 99, 107), (870, 218, 103, 107))),
        ("en_flm_hit", "enemy_flamer",   sc_flm, (32, 48), ((972, 218, 83, 108), (1054, 216, 87, 110))),

        # Row 2: Spined Alien Xeno War-Hound (48x48 prowl, gallop, airborne jaw-pounce, hit)
        ("xhound_idl", "hound",          sc_hnd, (48, 48), ((18, 404, 102, 77), (126, 406, 101, 74))),
        ("xhound_run", "hound",          sc_hnd, (48, 48), ((237, 404, 102, 77), (344, 401, 107, 78),
                                                            (455, 400, 100, 79), (553, 404, 114, 73))),
        ("xhound_pnc", "hound",          sc_hnd, (48, 48), ((672, 384, 96, 86), (766, 384, 104, 87), (862, 392, 115, 85))),
        ("xhound_hit", "hound",          sc_hnd, (32, 48), ((980, 378, 80, 104), (1064, 379, 70, 104))),

        # Row 3: Royal Spear Predator (crimson-gold armor + glowing cyan Combi-Spear)
        ("pr_spr_idl", "pred_spear",     sc_spr, (48, 48), ((4, 527, 116, 143), (102, 528, 120, 141))),
        ("pr_spr_run", "pred_spear",     sc_spr, (48, 48), ((204, 534, 82, 135), (285, 534, 89, 135),
                                                            (375, 536, 86, 132), (446, 537, 94, 131), (534, 536, 96, 132))),
        ("pr_spr_atk", "pred_spear",     sc_spr, (48, 48), ((626, 546, 132, 122), (748, 542, 115, 126), (866, 543, 114, 125))),
        ("pr_spr_hit", "pred_spear",     sc_spr, (32, 48), ((980, 548, 86, 121), (1066, 550, 78, 119))),

        # Row 4: Shadow Assassin Predator (obsidian stealth armor + cyan phase-step + dual scimitars)
        ("pr_shd_idl", "pred_shadow",    sc_shd, (32, 48), ((19, 713, 89, 136), (19, 713, 89, 136))),
        ("pr_shd_run", "pred_shadow",    sc_shd, (32, 48), ((114, 738, 102, 108), (218, 740, 96, 108),
                                                            (312, 739, 101, 107), (418, 734, 84, 114))),
        ("pr_shd_dsh", "pred_shadow",    sc_shd, (48, 48), ((502, 736, 86, 114), (588, 738, 98, 112))),
        ("pr_shd_atk", "pred_shadow",    sc_shd, (48, 48), ((687, 714, 94, 135), (791, 730, 95, 119), (881, 712, 99, 137))),
        ("pr_shd_hit", "pred_shadow",    sc_shd, (32, 48), ((983, 729, 86, 120), (1059, 730, 84, 119))),
    )
    for pref, grp, sc, wh, boxes in elite_v2_sets:
        for i, cr in enumerate(boxes):
            out.append(slice_fn(ev, cr, wh, sc, norm_dir, f"{pref}_{i}", grp))

    return out
