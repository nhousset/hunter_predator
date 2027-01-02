#!/usr/bin/env python3
"""render_biomes_vram.py — Real LSPC2 Hardware VRAM Proof Captures for the 3 Continuous Shock-Troopers Biomes."""

from __future__ import annotations
from pathlib import Path
from typing import Any, Dict, List, Tuple
from sim_vram_transitions import StatefulLspc2Simulator, stage_modern_hud

PAL_Z1_CANYON, PAL_Z2_VILLAGE, PAL_Z3_TEMPLE = 0x2C85, 0x4442, 0x4232

Z1_DECOR: Tuple[Tuple[str, int, int, bool], ...] = (
    ("z1_palm_0", 304, 168, False), ("z1_palm_1", 488, 176, True),
    ("z2_sbag_h", 320, 212, False), ("z2_sbag_h", 448, 212, True),
    ("z1_palm_twin", 192, 288, False), ("z2_sbag_l", 264, 304, False),
    ("z1_palm_0", 480, 312, True), ("z1_palm_1", 208, 368, False),
    ("z2_crates_ammo", 352, 412, False), ("z1_palm_0", 504, 424, True),
    ("z1_palm_twin", 120, 560, False), ("z2_crates_wood", 224, 576, False),
    ("z1_boulder_sm", 272, 592, False), ("z2_crates_ammo", 392, 624, False),
    ("z1_palm_1", 432, 656, True), ("z1_palm_0", 184, 768, False),
    ("z1_boulder", 416, 784, False), ("z1_palm_twin", 456, 832, True),
)

Z2_DECOR: Tuple[Tuple[str, int, int, bool], ...] = (
    ("z2_sbag_h", 312, 208, False), ("z2_sbag_h", 456, 208, True),
    ("z2_hut_stilt", 240, 240, False), ("z2_hut_porch", 528, 240, True),
    ("z2_palisade_h", 480, 304, False), ("z2_drums", 576, 304, False),
    ("z2_hut_tin", 256, 328, False),
    ("z2_palisade_h", 184, 384, False), ("z2_palisade_c", 580, 384, False),
    ("z2_hut_stilt", 512, 392, False), ("z2_hut_porch", 112, 400, False),
    ("z2_hut_tin", 648, 416, True), ("z2_hut_tin", 256, 424, False),
    ("z2_drums", 456, 432, False), ("z2_fence_h", 184, 472, False),
    ("z2_palisade_gap", 568, 488, False), ("z2_hut_stilt", 112, 512, False),
    ("z2_sbag_l", 272, 528, False), ("z2_sbag_h", 480, 544, False),
    ("z2_hut_porch", 648, 544, True), ("z2_crates_wood", 144, 560, False),
    ("z2_crates_ammo", 608, 584, False),
)

Z3_DECOR: Tuple[Tuple[str, int, int, bool], ...] = (
    ("z3_totem_0", 184, 200, False), ("z3_totem_1", 456, 200, False),
    ("z3_obelisk", 192, 264, False), ("z3_skulls", 448, 264, False),
    ("z3_skulls", 176, 384, False), ("z3_obelisk", 464, 384, True),
    ("z3_totem_1", 144, 544, False), ("z3_totem_0", 496, 544, False),
)


def _foot_xy(hw: Any, name: str, fx: int, fy: int) -> Tuple[int, int]:
    _, _, lw, lh, _, _, _, _ = hw.assets[name]
    return fx - (lw >> 1), fy - (46 if lh >= 48 else 30)


def _stage_zone_decor(sim: StatefulLspc2Simulator, hw: Any, table: Tuple[Tuple[str, int, int, bool], ...], cam_x: int, cam_y: int) -> None:
    for dname, wx, wy, hf in table:
        _, _, lw, lh, _, _, _, _ = hw.assets[dname]
        sx, sy = wx - cam_x - (lw >> 1), wy - cam_y - lh
        sim.stage_decor(dname, sx, sy, hf)


def _stage_hud_vram(
    sim: StatefulLspc2Simulator, port: str, hero_name: str, _diff_tag: str, _diff_pal: int,
    timer_str: str, hp_pct: int, hp_str: str, med_pct: int, _zone_row2: str, _zone_pal: int,
    resc_req: Tuple[int, int] | None, wpns: List[Tuple[int, int, bool]], _pas_cnt: int,
    score_str: str, _plq_str: str, _phead_str: str, fps_val: int,
    radar_pips: List[Tuple[str, int, int]], arr_info: Tuple[str, int, int, bool] | None,
) -> None:
    rr = resc_req if resc_req is not None else (0, 0)
    stage_modern_hud(sim, port, hero_name, timer_str, hp_pct, hp_str, med_pct, rr[0], rr[1],
                     [w[0] for w in wpns[:4]], score_str, fps_val)
    for rname, rdx, rdy in radar_pips:
        sim.stage_hud(rname, 252 + rdx, 183 + rdy)
    if arr_info is not None:
        sim.stage_hud(arr_info[0], arr_info[1], max(44, arr_info[2]), arr_info[3])


def render_biome_campaign_vram_previews(hw: Any, fix_pals: List[List[int]], out_dir: Path) -> Dict[str, Dict[str, int]]:
    out: Dict[str, Dict[str, int]] = {}
    sim = StatefulLspc2Simulator(hw, fix_pals)

    # 1. MANDATORY PROOF 1: build/preview_continuous_biome1_bridges.png (20x11 cropped 304x152 viewport)
    sim.set_biome_backdrop(PAL_Z1_CANYON); sim.set_bg_enabled(1); sim.purge_all_sprites_and_cache()

    sim.begin_frame()
    sim.stage_continuous_bg(1, 128, 384, hud_crop=True)
    sim.present_vblank()
    assert sim.bg_scb1_rewrites == 20

    sim.begin_frame()
    sim.stage_continuous_bg(1, 144, 384, hud_crop=True)
    sim.present_vblank()
    assert sim.bg_scb1_rewrites == 1, f"Expected 1 dirty column on +16px scroll, got {sim.bg_scb1_rewrites}"

    sim.begin_frame()
    sim.stage_continuous_bg(1, 128, 384, hud_crop=True)
    sim.present_vblank()
    sim.begin_frame()
    cx1, cy1 = 132, 388  # ((132+8)>>4 == 8, (388+40)>>4 == 26) -> 0 SCB1 writes!
    sim.stage_continuous_bg(1, cx1, cy1, hud_crop=True)
    _stage_zone_decor(sim, hw, Z1_DECOR, cx1, cy1)
    sim.stage_decor("z2_sbag_h", 114, 28, False)

    for idx, (pn, px, py) in enumerate((("gore_pool_0", 146, 72), ("gore_pool_big", 62, 174), ("gore_pool_1", 232, 138))):
        sim.stage_puddle(idx, pn, px, py)
    for ln, lx, ly in (("dogtag_silver_0", 150, 70), ("dogtag_gold", 66, 172), ("c4_loot_pack", 184, 174)):
        sim.stage_band("loot", ln, lx, ly)
    sim.stage_band("prop", "prop_crate_0", 26, 158)
    sim.stage_band("prop", "trap_barrel", 268, 56)

    z1_enemies = [
        ("en_guer_s_1",   162,  72, False),
        ("en_mach_chg_2", 116, 108, True),
        ("en_guer_hit_0", 136,  88, True),
        ("en_cmd_rol_1",  264, 114, True),
        ("xhound_pnc_2",  236, 152, True),
        ("en_cmd_atk_1",  206,  72, True),
    ]
    for _, fx, fy, _ in z1_enemies:
        sim.stage_band("shadow", "fx_shadow_oval", fx - 8, fy - 8)
    sim.stage_band("shadow", "fx_shadow_oval", 84 - 8, 152 - 8)

    for idx, (en, fx, fy, hf) in enumerate(z1_enemies):
        sx, sy = _foot_xy(hw, en, fx, fy)
        sim.stage_enemy(idx, en, sx, sy, hf)

    hsx, hsy = _foot_xy(hw, "st_billy_fire_1", 84, 152)
    sim.stage_band("fg", "st_billy_fire_1", hsx, hsy, False)
    for fn, fx, fy in (
        ("fx_tracer_2", 104, 126), ("fx_tracer_1", 120, 108), ("gore_geyser_2", 124, 62),
        ("gore_spray_1", 138, 72), ("c4_armed_4", 204, 168), ("orb_knife_0", 66, 134),
    ):
        sim.stage_band("fg", fn, fx, fy)

    _stage_hud_vram(
        sim, "billy_port", "BILLY ", "NOR", 6, "09:59", 90, "090", 58,
        "Z1:CANYON ", 3, (1, 3), [(1, 2, False), (0, 2, False), (2, 1, False), (3, 1, False)], 1,
        "0002270", "0028", "0/2", 60,
        [("radar_pip_br_grn", 31, 4), ("radar_ping_0", 17, 17)],
        ("hud_arr_s_green", 156, 44, False),
    )
    sim.puts(10, 5, 3, "FRANCHIR LE CANYON !")
    sim.present_vblank()
    assert sim.bg_scb1_rewrites == 0, f"Expected 0 SCB1 writes on intra-tile scroll, got {sim.bg_scb1_rewrites}"
    out["preview_continuous_biome1_bridges.png"] = sim.rasterize_hardware_vram(
        out_dir / "preview_continuous_biome1_bridges.png"
    )

    # Cut-Scene VRAM transition audit (Biome 1 -> Cut-Scene Biome 2: 0 leaked Biome 1 tiles!)
    z1_tiles = sim.biome_tile_set(1)
    sim.set_biome_backdrop(PAL_Z2_VILLAGE)
    sim.set_bg_enabled(1)
    sim.purge_all_sprites_and_cache()
    sim.begin_frame()
    sim.stage_continuous_bg(2, 88, 496)
    _stage_zone_decor(sim, hw, Z2_DECOR, 88, 496)
    sim.stage_band("shadow", "fx_shadow_oval", 140 - 8, 176 - 8)
    csx, csy = _foot_xy(hw, "st_billy_run_2", 140, 176)
    sim.stage_band("fg", "st_billy_run_2", csx, csy, False)
    psx, psy = _foot_xy(hw, "pr_hunt_cloak_1", 216, 122)
    sim.stage_band("fg", "pr_hunt_cloak_1", psx, psy, True)
    for ty in (0, 1, 2, 24, 25, 26, 27):
        for tx in range(40):
            sim.put_fix(tx, ty, 0, 0x17)
    sim.puts(4, 1, 3, "ZONE 2 : VILLAGE FORTIFIE", True)
    sim.puts(31, 1, 5, "[START]", True)
    sim.puts(4, 25, 6, "OBJECTIF : LIBEREZ TOUS LES OTAGES !", True)
    sim.puts(4, 26, 1, "ALERTE : SILHOUETTE CAMOUFLEE !", True)
    sim.present_vblank()
    assert not (sim.active_vram_tiles() & z1_tiles), "Biome 1 continuous tiles leaked into Cut-Scene VRAM!"
    out["preview_cutscene_village_entry.png"] = sim.rasterize_hardware_vram(
        out_dir / "preview_cutscene_village_entry.png"
    )

    sim.set_biome_backdrop(PAL_Z2_VILLAGE)
    sim.set_bg_enabled(1)
    sim.purge_all_sprites_and_cache()
    sim.begin_frame()
    cx2r, cy2r = 112, 552
    sim.stage_continuous_bg(2, cx2r, cy2r, hud_crop=True)
    _stage_zone_decor(sim, hw, Z2_DECOR, cx2r, cy2r)
    sim.stage_decor("z2_sbag_h", 148, 36, False)

    for idx, (pn, px, py) in enumerate((("gore_pool_0", 104, 82), ("gore_pool_2", 122, 174))):
        sim.stage_puddle(idx, pn, px, py)
    for ln, lx, ly in (("dogtag_silver_0", 108, 80), ("dogtag_magnet", 126, 172)):
        sim.stage_band("loot", ln, lx, ly)
    sim.stage_band("prop", "prop_crate_0", 214, 48)

    river_enemies = [
        ("en_off_cmd_0",  102,  74, False),
        ("en_flm_atk_2",  134,  94, True),
        ("en_sold_hit_0",  98, 118, True),
        ("en_cmd_atk_1",  224,  78, True),
        ("xhound_run_1",  252, 176, True),
    ]
    for _, fx, fy, _ in river_enemies:
        sim.stage_band("shadow", "fx_shadow_oval", fx - 8, fy - 8)
    sim.stage_band("shadow", "fx_shadow_oval", 96 - 8, 162 - 8)

    for idx, (en, fx, fy, hf) in enumerate(river_enemies):
        sx, sy = _foot_xy(hw, en, fx, fy)
        sim.stage_enemy(idx, en, sx, sy, hf)

    bsx, bsy = _foot_xy(hw, "st_blain_fire_1", 96, 162)
    sim.stage_band("fg", "st_blain_fire_1", bsx, bsy, False)
    for fn, fx, fy in (
        ("fx_tracer_2", 96, 128), ("fx_tracer_1", 100, 108),
        ("gore_geyser_1", 88, 92), ("wpn_fireball_orb", 156, 114),
    ):
        sim.stage_band("fg", fn, fx, fy)

    _stage_hud_vram(
        sim, "blain_port", "BLAIN ", "FAC", 6, "07:45", 100, "150", 62,
        "OTAGES ", 6, (1, 3),
        [(0, 3, False), (2, 2, False), (1, 1, False)], 1,
        "0214800", "0086", "0/2", 60,
        [("radar_pip_br_red", 24, 3), ("radar_ping_0", 13, 21), ("radar_ping_1", 11, 13), ("radar_ping_1", 36, 13)],
        ("hud_arr_e_cyan", 96, 44, False),
    )
    sim.present_vblank()
    out["preview_continuous_biome2_river.png"] = sim.rasterize_hardware_vram(
        out_dir / "preview_continuous_biome2_river.png"
    )

    sim.set_biome_backdrop(PAL_Z2_VILLAGE)
    sim.set_bg_enabled(1)
    sim.purge_all_sprites_and_cache()
    sim.begin_frame()
    cx2v, cy2v = 56, 316
    sim.stage_continuous_bg(2, cx2v, cy2v, hud_crop=True)
    _stage_zone_decor(sim, hw, Z2_DECOR, cx2v, cy2v)

    for idx, (pn, px, py) in enumerate((("gore_pool_0", 246, 128), ("gore_pool_big", 156, 174), ("gore_alien_pl_0", 282, 168))):
        sim.stage_puddle(idx, pn, px, py)
    for ln, lx, ly in (("dogtag_silver_0", 250, 126), ("dogtag_gold", 160, 172), ("phead_1", 276, 148)):
        sim.stage_band("loot", ln, lx, ly)

    for hwx, hwy, sos_id in ((176, 432, "sos_beacon_0"), (184, 504, "sos_beacon_1")):
        hsx_c, hsy_c = hwx - cx2v, hwy - cy2v
        sim.stage_band("prop", "hostage_tied_1", hsx_c - 16, hsy_c - 30)
        sim.stage_band("prop", "cage_intact", hsx_c - 16, hsy_c - 30)
        sim.stage_band("prop", sos_id, hsx_c - 8, hsy_c - 45)
    sim.stage_band("prop", "prop_chest_0", 276, 88)

    vill_enemies = [
        ("en_off_atk_0",  152, 118, False),
        ("en_flm_atk_3",  268,  98, True),
        ("en_hvy_brc_0",  294, 138, True),
        ("en_sold_hit_0", 242, 146, True),
        ("en_cmd_atk_2",   98, 172, False),
        ("en_sold_atk_1", 214, 182, True),
    ]
    for _, fx, fy, _ in vill_enemies:
        sim.stage_band("shadow", "fx_shadow_oval", fx - 8, fy - 8)
    sim.stage_band("shadow", "fx_shadow_oval", 196 - 8, 166 - 8)

    for idx, (en, fx, fy, hf) in enumerate(vill_enemies):
        sx, sy = _foot_xy(hw, en, fx, fy)
        sim.stage_enemy(idx, en, sx, sy, hf)

    dsx, dsy = _foot_xy(hw, "st_dillon_fire_2", 196, 166)
    sim.stage_band("fg", "st_dillon_fire_2", dsx, dsy, False)
    for fn, fx, fy in (
        ("wpn_plasma_bolt", 222, 142), ("wpn_fireball_orb", 236, 128),
        ("orb_knife_0", 176, 148), ("orb_knife_1", 216, 152),
        ("gore_geyser_2", 234, 118), ("wpn_slash_r", 208, 142),
    ):
        sim.stage_band("fg", fn, fx, fy)

    _stage_hud_vram(
        sim, "dillon_port", "DILLON", "DIF", 3, "06:32", 90, "080", 74,
        "OTAGES ", 6, (4, 7),
        [(3, 3, False), (2, 3, False), (4, 2, False), (1, 2, False)], 2,
        "0486500", "0164", "1/2", 59,
        [("radar_pip_br_red", 24, 3), ("radar_ping_0", 16, 14), ("radar_ping_1", 11, 13), ("radar_ping_1", 36, 13)],
        ("hud_arr_e_cyan", 116, 56, True),
    )
    sim.present_vblank()
    out["preview_continuous_biome2_village_huts.png"] = sim.rasterize_hardware_vram(
        out_dir / "preview_continuous_biome2_village_huts.png"
    )

    z2_tiles = sim.biome_tile_set(2) | sim.asset_tile_set(("z2_hut_", "en_off_", "en_sold_", "en_cmd_", "en_flm_"))
    sim.set_biome_backdrop(PAL_Z3_TEMPLE, nightfall=False)
    sim.set_bg_enabled(1)
    sim.purge_all_sprites_and_cache()
    sim.begin_frame()
    cx3, cy3 = 160, 68
    sim.stage_continuous_bg(3, cx3, cy3, hud_crop=True)
    _stage_zone_decor(sim, hw, Z3_DECOR, cx3, cy3)

    for idx, (pn, px, py) in enumerate((
        ("gore_alien_pl_0", 88, 142), ("gore_alien_pl_1", 218, 138),
        ("gore_alien_pl_0", 152, 162), ("gore_alien_pl_1", 116, 174),
    )):
        sim.stage_puddle(idx, pn, px, py)
    for ln, lx, ly in (("dogtag_gold", 92, 140), ("dogtag_gold", 222, 136), ("c4_loot_pack", 72, 174)):
        sim.stage_band("loot", ln, lx, ly)
    sim.stage_band("ground", "shockwave_1", 136, 128)

    z3_predators = [
        ("pr_hunt_cloak_1", 68, 138, False),
        ("pr_spr_atk_1",   104, 158, False),
        ("pr_shd_dsh_1",   226, 144, True),
        ("pr_berz_run_3",  248, 176, True),
        ("pr_shd_atk_1",    78, 182, False),
        ("xhound_pnc_1",   206, 184, True),
    ]
    for _, fx, fy, _ in z3_predators:
        sim.stage_band("shadow", "fx_shadow_oval", fx - 8, fy - 8)
    sim.stage_band("shadow", "fx_shadow_oval", 168 - 8, 148 - 8)
    sim.stage_band("shadow", "fx_shadow_oval", 134 - 8, 184 - 8)

    for idx, (en, fx, fy, hf) in enumerate(z3_predators):
        sx, sy = _foot_xy(hw, en, fx, fy)
        sim.stage_enemy(idx, en, sx, sy, hf)

    bsx, bsy = _foot_xy(hw, "pr_elder_swp_1", 168, 148)
    sim.stage_band("fg", "pr_elder_swp_1", bsx, bsy, True)

    hsx, hsy = _foot_xy(hw, "st_dutch_fire_1", 134, 184)
    sim.stage_band("fg", "st_dutch_fire_1", hsx, hsy, False)
    for fn, fx, fy in (
        ("gore_alien_sp_1", 150, 118), ("gore_alien_sp_2", 98, 132), ("gore_alien_sp_0", 218, 120),
        ("wpn_plasma_bolt", 148, 160), ("wpn_fireball_orb", 160, 150),
        ("orb_knife_0", 114, 172), ("orb_knife_1", 156, 172), ("c4_armed_4", 184, 168),
    ):
        sim.stage_band("fg", fn, fx, fy)

    _stage_hud_vram(
        sim, "dutch_port", "DUTCH ", "EXT", 2, "03:42", 85, "060", 92,
        "Z3:TEMPLE ", 1, (0, 0),
        [(0, 5, True), (3, 4, False), (2, 4, False), (5, 3, False)], 4,
        "1284600", "0384", "---", 60,
        [("radar_pip_boss", 24, 8), ("radar_pip_lz", 24, 10), ("radar_ping_0", 22, 11)],
        None,
    )
    sim.puts(10, 5, 3, "ELDER ENRAGÉ: SLAM! ")
    sim.puts(9, 6, 2, "ELDER ENRAGÉ:")
    sim.draw_bar(22, 6, 9, 2, 46)
    sim.present_vblank()
    assert not (sim.active_vram_tiles() & z2_tiles), "Biome 2 village/human tiles leaked into Biome 3 Sanctuary!"
    out["preview_continuous_biome3_stone_head_boss.png"] = sim.rasterize_hardware_vram(
        out_dir / "preview_continuous_biome3_stone_head_boss.png"
    )

    return out
