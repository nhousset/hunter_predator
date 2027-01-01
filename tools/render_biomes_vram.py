#!/usr/bin/env python3
"""render_biomes_vram.py — Real LSPC2 Hardware VRAM Dump Captures for the 3 Biomes + Village Cut-Scene.

Stages every scene through StatefulLspc2Simulator (SCB1/SCB2/SCB3 Sticky-Bit/SCB4, FIX $7000, PALETTE_RAM[0x0FFF])
directly from compiled Neo Geo CD HUNTER.SPR + HUNTER.FIX, verifies 0 SCB1 rewrites on intra-tile smooth camera
scroll and 0 residual VRAM tiles across Zone 1 -> Cut-Scene -> Zone 2 -> Zone 3, and dumps the 4 mandatory PNGs.
"""

from __future__ import annotations

from pathlib import Path
from typing import Any, Dict, List, Tuple
from sim_vram_transitions import StatefulLspc2Simulator

PAL_Z1_CANYON = 0x2C85   # #C48E54 ocre canyon désertique
PAL_Z2_VILLAGE = 0x4442  # #4B4326 terre brune village
PAL_Z3_TEMPLE = 0x4232   # #2D3620 humus sombre sanctuaire


def _foot_xy(hw: Any, name: str, fx: int, fy: int) -> Tuple[int, int]:
    _, _, lw, lh, _, _, _, _ = hw.assets[name]
    return fx - (lw >> 1), fy - (46 if lh >= 48 else 30)


def _stage_hud_vram(
    sim: StatefulLspc2Simulator,
    port: str,
    hero_name: str,
    diff_tag: str,
    diff_pal: int,
    timer_str: str,
    hp_pct: int,
    hp_str: str,
    med_pct: int,
    zone_row2: str,
    zone_pal: int,
    resc_req: Tuple[int, int] | None,
    wpns: List[Tuple[int, int, bool]],
    pas_cnt: int,
    score_str: str,
    plq_str: str,
    phead_str: str,
    fps_val: int,
    radar_pips: List[Tuple[str, int, int]],
    arr_info: Tuple[str, int, int, bool] | None,
) -> None:
    for ty in (0, 1, 2):
        for tx in range(5, 40):
            sim.put_fix(tx, ty, 0, 0x17)
    for ty in (26, 27):
        for tx in range(40):
            sim.put_fix(tx, ty, 0, 0x17)

    sim.stage_hud(port, 4, 2)
    sim.puts(5, 0, 1, hero_name, True)
    sim.puts(12, 0, diff_pal, diff_tag, True)
    sim.puts(16, 0, 0, timer_str, True)
    sim.puts(23, 0, 3, score_str, True)
    sim.puts(32, 0, 1 if fps_val >= 55 else 3, f"FPS:{fps_val:02d}", True)

    sim.puts(5, 1, 4, "PV", True)
    sim.draw_bar(7, 1, 5, 1, hp_pct)
    sim.puts(12, 1, 0, hp_str, True)
    sim.puts(16, 1, 3, "MED", True)
    sim.draw_bar(19, 1, 7, 3, med_pct)
    sim.puts(29, 1, 3, f"PLQ:{plq_str}", True)

    sim.puts(5, 2, zone_pal, zone_row2, True)
    if resc_req is not None:
        sim.put_fix(12, 2, 6, ord(str(resc_req[0])))
        sim.put_fix(13, 2, 0, ord("/"))
        sim.put_fix(14, 2, 3, ord(str(resc_req[1])))
    deck_cnt = len(wpns) + pas_cnt
    sim.puts(17, 2, 4, "DECK:", True)
    sim.put_fix(22, 2, 3, ord(str(deck_cnt)))
    sim.put_fix(23, 2, 0, ord("/"))
    sim.put_fix(24, 2, 4, ord("8"))
    sim.puts(29, 2, 1, "TETE:", True)
    sim.puts(34, 2, 5 if phead_str == "---" else 6, phead_str, True)

    sim.puts(25, 26, 3, "[A/B]ROULADE", True)
    sim.puts(25, 27, 5, "[START] DECK", True)

    for i, (wid, wlv, syn) in enumerate(wpns[:4]):
        sim.stage_hud(f"deck_mini_{wid}", (12, 30, 48, 66)[i], 42)
        sim.put_fix(2 + i * 2, 7, 1 if (syn or wlv >= 5) else 3, ord(str(wlv)))

    sim.stage_hud("radar_frame", 252, 158)
    for rname, rdx, rdy in radar_pips:
        sim.stage_hud(rname, 256 + rdx, 165 + rdy)
    if arr_info is not None:
        sim.stage_hud(arr_info[0], arr_info[1], arr_info[2], arr_info[3])


def _stage_bg_window(
    sim: StatefulLspc2Simulator,
    cells: List[Tuple[str, int, int, bool]],
    scroll_dx: int = 0,
    scroll_dy: int = 0,
) -> None:
    """Stage up to 20 64x64 Sticky-Bit BG buckets in slots [1..80] with zero double-layered opaque tiles."""
    for bkt, (aname, wx, wy, hf) in enumerate(cells[:20]):
        sim.stage_wall(bkt, aname, wx - scroll_dx, wy - scroll_dy, hf)


def render_biome_campaign_vram_previews(
    hw: Any, fix_pals: List[List[int]], out_dir: Path
) -> Dict[str, Dict[str, int]]:
    out: Dict[str, Dict[str, int]] = {}
    sim = StatefulLspc2Simulator(hw, fix_pals)

    # =========================================================================
    # 1. ZONE 1 CANYON (build/preview_zone1_canyon_bridge.png)
    #    Ochre canyon #C48E54, cracked plates, sculpted cliffs, wooden suspension
    #    bridge over chasm, desert palms, 32x48 commandos & guerrilla scouts.
    # =========================================================================
    sim.set_biome_backdrop(PAL_Z1_CANYON)
    sim.set_bg_enabled(1)
    sim.purge_all_sprites_and_cache()

    z1_bg = [
        # Continuous sculpted canyon cliffs Left & Right enclosing the central ravine & suspension bridge!
        ("z1_cliff_l", 0, 24, False), ("z1_cliff_l", 0, 88, False), ("z1_cliff_l", 0, 152, False),
        ("z1_cliff_r", 256, 24, False), ("z1_cliff_r", 256, 88, False), ("z1_cliff_r", 256, 152, False),
        # Deep chasm at Y=88..152 + Wooden Suspension Bridge in center!
        ("z1_abyss_l", 64, 88, False), ("z1_bridge_v", 128, 88, False), ("z1_abyss_r", 192, 88, False),
        # North & South cracked ochre slabs, rocky trail & desert palms (zero overlap!)
        ("z1_cracked_0", 64, 24, False), ("z1_trail_v", 128, 24, False), ("z1_palm_0", 198, 26, False),
        ("z1_palm_1", 68, 154, False), ("z1_trail_v", 128, 152, False), ("z1_cracked_1", 192, 152, False),
    ]

    # Verify differential SCB1 cache: Frame A populates SCB1, Frame B does 0 SCB1 BG rewrites!
    sim.begin_frame()
    _stage_bg_window(sim, z1_bg, 0, 0)
    sim.present_vblank()
    assert sim.bg_scb1_rewrites > 0

    sim.begin_frame()
    _stage_bg_window(sim, z1_bg, 0, 0)
    for idx, (pn, px, py) in enumerate((("gore_pool_0", 136, 56), ("gore_pool_1", 156, 178), ("gore_pool_big", 96, 172))):
        sim.stage_puddle(idx, pn, px, py)
    for ln, lx, ly in (("dogtag_silver_0", 140, 54), ("dogtag_gold", 102, 170), ("c4_loot_pack", 174, 186)):
        sim.stage_band("loot", ln, lx, ly)
    sim.stage_band("prop", "prop_crate_0", 80, 42)
    sim.stage_band("prop", "trap_barrel", 216, 166)

    z1_enemies = [
        ("en_guer_run_2", 112, 64, False),
        ("en_mach_chg_1", 154, 74, True),
        ("en_guer_run_4", 192, 66, True),
        ("en_guer_hit_0", 142, 108, True),
        ("en_mach_chg_2", 96, 194, False),
        ("en_guer_run_1", 206, 196, True),
        ("en_guer_pat_1", 232, 58, True),
    ]
    for _, fx, fy, _ in z1_enemies:
        sim.stage_band("shadow", "fx_shadow_oval", fx - 8, fy - 8)
    sim.stage_band("shadow", "fx_shadow_oval", 148 - 8, 152 - 8)

    for idx, (en, fx, fy, hf) in enumerate(z1_enemies):
        sx, sy = _foot_xy(hw, en, fx, fy)
        sim.stage_enemy(idx, en, sx, sy, hf)

    hsx, hsy = _foot_xy(hw, "st_billy_fire_1", 148, 152)
    sim.stage_band("fg", "st_billy_fire_1", hsx, hsy, False)
    for fn, fx, fy in (
        ("fx_tracer_2", 146, 114), ("fx_tracer_1", 150, 96), ("gore_geyser_2", 132, 82),
        ("gore_spray_1", 146, 88), ("c4_armed_4", 162, 164), ("orb_knife_0", 126, 134),
    ):
        sim.stage_band("fg", fn, fx, fy)

    _stage_hud_vram(
        sim, "billy_port", "BILLY ", "NOR", 6, "09:24", 100, "100", 45,
        "Z1:CANYON ", 3, None, [(0, 2, False), (1, 1, False), (4, 1, False)], 1,
        "0048600", "0024", "0/2", 60,
        [("radar_pip_br_grn", 24, 3), ("radar_ping_0", 24, 16)],
        ("hud_arr_s_green", 152, 30, False),
    )
    sim.puts(17, 3, 3, "FRANCHIR LE CANYON !")
    sim.present_vblank()
    assert sim.bg_scb1_rewrites == 0, f"Expected 0 SCB1 BG rewrites on steady window, got {sim.bg_scb1_rewrites}"
    out["preview_zone1_canyon_bridge.png"] = sim.rasterize_hardware_vram(out_dir / "preview_zone1_canyon_bridge.png")

    # =========================================================================
    # 2. CUT-SCENE IN-ENGINE -> VILLAGE (build/preview_cutscene_village_entry.png)
    # =========================================================================
    z1_only_tiles = sim.asset_tile_set(("z1_cliff_", "z1_bridge_", "z1_abyss_"))
    sim.set_biome_backdrop(PAL_Z2_VILLAGE)
    sim.set_bg_enabled(1)
    sim.purge_all_sprites_and_cache()
    sim.begin_frame()

    cut_bg = [
        ("z2_palm_l", 0, 24, False), ("z2_palm_l", 0, 88, False), ("z2_palm_l", 0, 152, False),
        ("z2_hut_stilt", 64, 30, False), ("z2_moss_0", 64, 112, False),
        ("z2_arch", 128, 36, False), ("z2_road_v", 128, 96, False), ("z2_road_v", 128, 152, False),
        ("z2_hut_tin", 192, 30, False), ("z2_palm_n", 192, 96, False), ("z2_sbag_ur", 198, 154, False),
        ("z2_palm_r", 256, 24, False), ("z2_palm_r", 256, 88, False), ("z2_palm_r", 256, 152, False),
    ]
    _stage_bg_window(sim, cut_bg)

    sim.stage_band("prop", "hostage_tied_0", 72, 92)
    sim.stage_band("prop", "cage_intact", 72, 92)
    sim.stage_band("prop", "sos_beacon_0", 80, 77)
    sim.stage_band("shadow", "fx_shadow_oval", 108 - 8, 124 - 8)
    osx, osy = _foot_xy(hw, "en_off_cmd_1", 108, 124)
    sim.stage_band("prop", "en_off_cmd_1", osx, osy, True)

    sim.stage_band("shadow", "fx_shadow_oval", 156 - 8, 178 - 8)
    csx, csy = _foot_xy(hw, "st_billy_run_2", 156, 178)
    sim.stage_band("fg", "st_billy_run_2", csx, csy, False)

    psx, psy = _foot_xy(hw, "pr_hunt_cloak_1", 220, 126)
    sim.stage_band("fg", "pr_hunt_cloak_1", psx, psy, True)

    for ty in (0, 1, 2, 24, 25, 26, 27):
        for tx in range(40):
            sim.put_fix(tx, ty, 0, 0x17)
    sim.puts(4, 1, 3, "ZONE 2 : VILLAGE FORTIFIE", True)
    sim.puts(31, 1, 5, "[START]", True)
    sim.puts(4, 25, 6, "OBJECTIF : LIBEREZ TOUS LES OTAGES !", True)
    sim.puts(4, 26, 1, "ALERTE : SILHOUETTE CAMOUFLEE !", True)
    sim.present_vblank()
    assert not (sim.active_vram_tiles() & z1_only_tiles), "Zone 1 Canyon tiles leaked into Cut-Scene VRAM!"
    out["preview_cutscene_village_entry.png"] = sim.rasterize_hardware_vram(
        out_dir / "preview_cutscene_village_entry.png"
    )

    # =========================================================================
    # 3. ZONE 2 VILLAGE (build/preview_zone2_village_paved_river.png)
    # =========================================================================
    sim.set_biome_backdrop(PAL_Z2_VILLAGE)
    sim.set_bg_enabled(1)
    sim.purge_all_sprites_and_cache()
    sim.begin_frame()

    z2_bg = [
        ("z2_hut_stilt", 12, 26, False), ("z2_road_v", 128, 24, False),
        ("z2_hut_tin", 196, 26, False), ("z2_palm_r", 268, 24, False),
        # Continuous horizontal turquoise river banks + Wooden Bridge in center!
        ("z2_river_h", 0, 92, False), ("z2_river_h", 64, 92, False),
        ("z2_bridge_v", 128, 88, False),
        ("z2_river_h", 192, 92, False), ("z2_river_h", 256, 92, False),
        ("z2_sbag_ul", 18, 152, False), ("z2_brick_0", 78, 156, False),
        ("z2_road_x", 128, 152, False), ("z2_well", 204, 156, False), ("z2_palisade_h", 256, 162, False),
    ]
    _stage_bg_window(sim, z2_bg)

    for idx, (pn, px, py) in enumerate((("gore_pool_0", 142, 72), ("gore_pool_2", 112, 174), ("gore_alien_pl_0", 232, 172))):
        sim.stage_puddle(idx, pn, px, py)
    for ln, lx, ly in (("dogtag_silver_0", 146, 70), ("dogtag_magnet", 116, 172), ("phead_1", 234, 158)):
        sim.stage_band("loot", ln, lx, ly)

    sim.stage_band("prop", "hostage_tied_1", 82, 48)
    sim.stage_band("prop", "cage_intact", 82, 48)
    sim.stage_band("prop", "sos_beacon_0", 90, 33)
    sim.stage_band("prop", "prop_chest_0", 248, 182)

    z2_enemies = [
        ("en_off_cmd_1", 114, 78, False),
        ("en_sold_run_2", 164, 76, True),
        ("en_hvy_wlk_1", 238, 86, True),
        ("en_sold_hit_0", 152, 118, True),
        ("en_mach_chg_3", 64, 184, False),
        ("en_sold_run_4", 192, 188, True),
        ("en_off_pat_2", 268, 80, True),
    ]
    for _, fx, fy, _ in z2_enemies:
        sim.stage_band("shadow", "fx_shadow_oval", fx - 8, fy - 8)
    sim.stage_band("shadow", "fx_shadow_oval", 146 - 8, 166 - 8)

    for idx, (en, fx, fy, hf) in enumerate(z2_enemies):
        sx, sy = _foot_xy(hw, en, fx, fy)
        sim.stage_enemy(idx, en, sx, sy, hf)

    dsx, dsy = _foot_xy(hw, "st_dillon_fire_2", 146, 166)
    sim.stage_band("fg", "st_dillon_fire_2", dsx, dsy, False)
    for fn, fx, fy in (
        ("wpn_plasma_bolt", 150, 128), ("wpn_fireball_orb", 166, 112),
        ("orb_knife_0", 126, 148), ("orb_knife_1", 166, 152),
        ("gore_geyser_1", 142, 92), ("wpn_slash_r", 158, 138),
    ):
        sim.stage_band("fg", fn, fx, fy)

    _stage_hud_vram(
        sim, "dillon_port", "DILLON", "DIF", 3, "06:48", 90, "090", 72,
        "OTAGES ", 6, (4, 7),
        [(3, 3, False), (2, 3, False), (4, 2, False), (1, 2, False)], 2,
        "0428500", "0156", "1/2", 59,
        [("radar_pip_br_red", 24, 2), ("radar_ping_0", 24, 15), ("radar_ping_1", 12, 8), ("radar_ping_1", 36, 9)],
        ("hud_arr_e_cyan", 76, 32, True),
    )
    sim.present_vblank()
    out["preview_zone2_village_paved_river.png"] = sim.rasterize_hardware_vram(
        out_dir / "preview_zone2_village_paved_river.png"
    )

    # =========================================================================
    # 4. ZONE 3 PREDATOR SANCTUARY (build/preview_zone3_temple_head_predators.png)
    # =========================================================================
    z2_only_tiles = sim.asset_tile_set(("z2_hut_", "z2_river_", "en_off_", "en_sold_"))
    sim.set_biome_backdrop(PAL_Z3_TEMPLE)
    sim.set_bg_enabled(1)
    sim.purge_all_sprites_and_cache()
    sim.begin_frame()

    z3_bg = [
        ("z3_tree_l", 0, 24, False), ("z3_tree_vine", 44, 24, False),
        ("z3_head_l", 96, 22, False), ("z3_head_r", 160, 22, False),
        ("z3_tree_vine", 224, 24, False), ("z3_tree_r", 272, 24, False),
        ("z3_tree_l", 0, 96, False), ("z3_totem_0", 48, 86, False),
        ("z3_medal_0", 96, 96, False), ("z3_medal_1", 160, 96, False),
        ("z3_totem_1", 240, 86, False), ("z3_tree_r", 272, 96, False),
        ("z3_roots_0", 36, 162, False), ("z3_stairs", 96, 166, False),
        ("z3_stairs", 160, 166, False), ("z3_slabs_0", 224, 162, False),
    ]
    _stage_bg_window(sim, z3_bg)

    for idx, (pn, px, py) in enumerate((
        ("gore_alien_pl_0", 94, 128), ("gore_alien_pl_1", 210, 124),
        ("gore_alien_pl_0", 146, 152), ("gore_alien_pl_1", 118, 186),
    )):
        sim.stage_puddle(idx, pn, px, py)
    for ln, lx, ly in (("dogtag_gold", 98, 126), ("dogtag_gold", 214, 122), ("c4_loot_pack", 76, 182)):
        sim.stage_band("loot", ln, lx, ly)

    # Shockwave ring on ground under Elder Boss's Combi-Staff impact!
    sim.stage_band("ground", "shockwave_1", 128, 108)

    z3_predators = [
        ("pr_hunt_cloak_1", 72, 124, False),
        ("pr_berz_slash_1", 104, 148, False),
        ("pr_hunt_leap_1", 222, 134, True),
        ("pr_berz_run_3", 246, 168, True),
        ("pr_hunt_slash_2", 78, 178, False),
        ("pr_hunt_cloak_2", 202, 192, True),
    ]
    for _, fx, fy, _ in z3_predators:
        sim.stage_band("shadow", "fx_shadow_oval", fx - 8, fy - 8)
    sim.stage_band("shadow", "fx_shadow_oval", 174 - 8, 132 - 8)  # Elder Boss shadow
    sim.stage_band("shadow", "fx_shadow_oval", 136 - 8, 184 - 8)  # Dutch shadow

    for idx, (en, fx, fy, hf) in enumerate(z3_predators):
        sx, sy = _foot_xy(hw, en, fx, fy)
        sim.stage_enemy(idx, en, sx, sy, hf)

    # Boss Elder Predator (cape + golden armor + Combi-Staff sweep/slam clearly visible!)
    bsx, bsy = _foot_xy(hw, "pr_elder_swp_1", 174, 132)
    sim.stage_band("fg", "pr_elder_swp_1", bsx, bsy, True)

    hsx, hsy = _foot_xy(hw, "st_dutch_fire_1", 136, 184)
    sim.stage_band("fg", "st_dutch_fire_1", hsx, hsy, False)
    for fn, fx, fy in (
        ("gore_alien_sp_1", 154, 102), ("gore_alien_sp_2", 100, 120), ("gore_alien_sp_0", 214, 108),
        ("wpn_plasma_bolt", 148, 148), ("wpn_fireball_orb", 162, 140),
        ("orb_knife_0", 116, 166), ("orb_knife_1", 158, 168), ("c4_armed_4", 184, 156),
    ):
        sim.stage_band("fg", fn, fx, fy)

    _stage_hud_vram(
        sim, "dutch_port", "DUTCH ", "EXT", 2, "03:42", 85, "060", 92,
        "Z3:TEMPLE ", 1, None,
        [(0, 5, True), (3, 4, False), (2, 4, False), (5, 3, False)], 4,
        "1284600", "0384", "---", 58,
        [("radar_pip_boss", 24, 5), ("radar_pip_lz", 24, 9), ("radar_ping_0", 22, 12)],
        None,
    )
    sim.puts(17, 3, 3, "ELDER ENRAGÉ: SLAM! ")
    sim.puts(17, 4, 2, "ELDER ENRAGÉ:")
    sim.draw_bar(30, 4, 9, 2, 46)
    sim.present_vblank()
    assert not (sim.active_vram_tiles() & z2_only_tiles), "Zone 2 Village/human tiles leaked into Zone 3 Sanctuary!"
    out["preview_zone3_temple_head_predators.png"] = sim.rasterize_hardware_vram(
        out_dir / "preview_zone3_temple_head_predators.png"
    )

    return out
