#!/usr/bin/env python3
"""build_shock_bgs.py — Slice 4 Modular Shock-Troopers Biome Sheets into 64x64/32x32 C-ROM Tiles.

Sheets processed (extension-tolerant .png/.jpg/.jpeg, strict #FF00FF matting preserving reds B < 90):
  1. hd_bg_biome1_canyon      (Zone 1: Canyon ochre cracks, sculpted cliffs, suspension bridges, North Tunnel Arch)
  2. hd_bg_biome2_village     (Zone 2: Mossy earth, paved cobble roads, river + bridges, well, red brick ruins, sandbags)
  3. hd_village_huts_biomes   (Zone 2 & 1: 3 large 64x64 village huts, bamboo arch, palisades, desert/jungle palms)
  4. hd_bg_biome3_sanctuary   (Zone 3: Root/stone temple floor, giant tree walls, Monumental Stone Head, medallions, totems)
"""

from __future__ import annotations

import os
from typing import Dict, List, Optional, Tuple
import numpy as np
from PIL import Image

from asset_utils import matte_magenta_clean, resolve_raw_asset


def _bleed_rgb(rgb: np.ndarray, fg: np.ndarray, passes: int = 5) -> np.ndarray:
    out, mask = rgb.copy(), fg.copy()
    for _ in range(passes):
        emp = ~mask
        if not emp.any():
            break
        for dy, dx in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            sm = np.roll(np.roll(mask, dy, axis=0), dx, axis=1)
            sr = np.roll(np.roll(out, dy, axis=0), dx, axis=1)
            take = emp & sm
            out[take], mask[take] = sr[take], True
    return out


def _slice_bg_tile(
    sheet: Image.Image,
    crop_xywh: Tuple[int, int, int, int],
    target_wh: Tuple[int, int],
    out_dir: str,
    name: str,
    force_opaque_fill: Optional[Tuple[int, int, int]] = None,
    fit_bbox: bool = False,
) -> Dict[str, object]:
    x, y, w, h = crop_xywh
    sw, sh = sheet.size
    raw = np.array(sheet.crop((max(0, x), max(0, y), min(sw, x + w), min(sh, y + h))), dtype=np.uint8)
    clean_rgb, fg = matte_magenta_clean(
        raw, preserve_dither_holes=True, min_comp_px=10, strip_mag_shadow=False, strict_blood_magenta=True
    )
    if not fg.any():
        raise RuntimeError(f"Empty foreground on biome tile {name} at {crop_xywh}")

    if fit_bbox:
        ys, xs = np.where(fg)
        clean_rgb = clean_rgb[int(ys.min()):int(ys.max()) + 1, int(xs.min()):int(xs.max()) + 1]
        fg = fg[int(ys.min()):int(ys.max()) + 1, int(xs.min()):int(xs.max()) + 1]

    tw, th = target_wh
    if force_opaque_fill is not None:
        comp = np.full_like(clean_rgb, force_opaque_fill, dtype=np.uint8)
        comp[fg] = clean_rgb[fg]
        res_rgb = np.array(Image.fromarray(comp, "RGB").resize((tw, th), Image.Resampling.BOX), dtype=np.uint8)
        res_rgb[(res_rgb[:, :, 0] == 255) & (res_rgb[:, :, 1] == 0) & (res_rgb[:, :, 2] == 255), 2] = 254
        rgba = np.zeros((th, tw, 4), dtype=np.uint8)
        rgba[:, :, :3], rgba[:, :, 3] = res_rgb, 255
        is_opaque = True
    else:
        bled = _bleed_rgb(clean_rgb, fg, passes=5)
        if fit_bbox:
            bh, bw = fg.shape
            sc = min(tw / float(bw), th / float(bh))
            nw, nh = max(1, min(tw, int(round(bw * sc)))), max(1, min(th, int(round(bh * sc))))
            sub_c = np.array(Image.fromarray(bled, "RGB").resize((nw, nh), Image.Resampling.BOX), dtype=np.uint8)
            sub_a = np.array(Image.fromarray((fg.astype(np.uint8)) * 255, "L").resize((nw, nh), Image.Resampling.BOX), dtype=np.uint8) >= 104
            rgba = np.zeros((th, tw, 4), dtype=np.uint8)
            rgba[:, :, 0], rgba[:, :, 2] = 255, 255
            ox, oy = (tw - nw) // 2, th - nh
            sub_c[(sub_c[:, :, 0] == 255) & (sub_c[:, :, 1] == 0) & (sub_c[:, :, 2] == 255), 2] = 254
            dst = rgba[oy:oy + nh, ox:ox + nw]
            dst[sub_a, :3], dst[sub_a, 3] = sub_c[sub_a], 255
            rgba[oy:oy + nh, ox:ox + nw] = dst
            is_opaque = False
        else:
            res_c = np.array(Image.fromarray(bled, "RGB").resize((tw, th), Image.Resampling.BOX), dtype=np.uint8)
            res_m = np.array(Image.fromarray((fg.astype(np.uint8)) * 255, "L").resize((tw, th), Image.Resampling.BOX), dtype=np.uint8) >= 104
            res_c[(res_c[:, :, 0] == 255) & (res_c[:, :, 1] == 0) & (res_c[:, :, 2] == 255), 2] = 254
            border_full = bool(res_m[0, :].all() and res_m[-1, :].all() and res_m[:, 0].all() and res_m[:, -1].all())
            is_opaque = border_full or (float(res_m.mean()) >= 0.985)
            rgba = np.zeros((th, tw, 4), dtype=np.uint8)
            if is_opaque:
                rgba[:, :, :3], rgba[:, :, 3] = res_c, 255
            else:
                rgba[:, :, 0], rgba[:, :, 2] = 255, 255
                rgba[res_m, :3], rgba[res_m, 3] = res_c[res_m], 255

    alpha_out = rgba[:, :, 3] > 0
    is_opaque = is_opaque or bool(
        (alpha_out[0, :].all() and alpha_out[-1, :].all() and alpha_out[:, 0].all() and alpha_out[:, -1].all())
        or float(alpha_out.mean()) >= 0.985
    )
    if is_opaque:
        rgba[:, :, 3] = 255
    fpath = os.path.join(out_dir, f"{name}.png")
    Image.fromarray(rgba, mode="RGBA").save(fpath)
    return {
        "name": name, "file": fpath, "group": "mpal_shock_bg",
        "logical_w": tw, "logical_h": th, "opaque": is_opaque, "multi_pal": True,
    }


def build_shock_biome_tiles(assets_dir: str, norm_dir: str) -> List[Dict[str, object]]:
    b1 = Image.open(resolve_raw_asset(assets_dir, "hd_bg_biome1_canyon")).convert("RGB")
    b2 = Image.open(resolve_raw_asset(assets_dir, "hd_bg_biome2_village")).convert("RGB")
    vh = Image.open(resolve_raw_asset(assets_dir, "hd_village_huts_biomes")).convert("RGB")
    b3 = Image.open(resolve_raw_asset(assets_dir, "hd_bg_biome3_sanctuary")).convert("RGB")

    out: List[Dict[str, object]] = []

    # 1. ZONE 1 — CANYON ROCHEUX (#C48E54 backdrop + cliffs, suspension bridges & 128x128 North Tunnel Arch)
    z1_specs = (
        ("z1_cracked_0", ( 578,    2, 282, 284), (64, 64), (196, 142, 84), False),
        ("z1_cracked_1", ( 867,    2, 282, 284), (64, 64), (196, 142, 84), False),
        ("z1_scrub_0",   (1155,    2, 282, 284), (64, 64), (196, 142, 84), False),
        ("z1_trail_v",   (1731,    2, 283, 284), (64, 64), (196, 142, 84), False),
        ("z1_trail_d",   (2020,    2, 282, 284), (64, 64), (196, 142, 84), False),
        ("z1_cliff_l",   (   0,  576, 285, 288), (64, 64), None,           False),
        ("z1_cliff_r",   ( 289,  576, 284, 288), (64, 64), None,           False),
        ("z1_cliff_n",   ( 578,  576, 283, 288), (64, 64), ( 42,  24, 12), False),
        ("z1_cliff_out", ( 867,  576, 282, 284), (64, 64), None,           False),
        ("z1_cliff_in",  (1155,  576, 282, 286), (64, 64), (196, 142, 84), False),
        ("z1_talus",     (1443,  576, 282, 286), (64, 64), (196, 142, 84), False),
        ("z1_rav_l",     (1731,  576, 284, 288), (64, 64), ( 18,  10,  6), False),
        ("z1_rav_r",     (2019,  576, 284, 288), (64, 64), ( 18,  10,  6), False),
        ("z1_bridge_h",  (   0, 1152, 284, 288), (64, 64), ( 18,  10,  6), False),
        ("z1_bridge_v",  ( 289, 1152, 283, 288), (64, 64), ( 18,  10,  6), False),
        ("z1_abyss_l",   (1731, 1152, 284, 288), (64, 64), ( 16,   9,  5), False),
        ("z1_abyss_r",   (2019, 1152, 284, 288), (64, 64), ( 16,   9,  5), False),
        ("z1_arch_tl",   (1154, 1152, 286, 288), (64, 64), ( 36,  20, 10), False),
        ("z1_arch_tr",   (1440, 1152, 286, 288), (64, 64), ( 36,  20, 10), False),
        ("z1_arch_bl",   (1154, 1440, 286, 288), (64, 64), (196, 142, 84), False),
        ("z1_arch_br",   (1440, 1440, 286, 288), (64, 64), (196, 142, 84), False),
    )
    for nm, cr, sz, fill, fb in z1_specs:
        out.append(_slice_bg_tile(b1, cr, sz, norm_dir, nm, force_opaque_fill=fill, fit_bbox=fb))

    # 2. ZONE 2 — VILLAGE FORTIFIÉ (#4B4326 backdrop + cobble roads, turquoise river, bridges, huts, red bricks)
    z2_specs = (
        ("z2_moss_0",     b2, ( 579,    2, 281, 283), (64, 64), (75, 67, 38), False),
        ("z2_moss_1",     b2, ( 579,  291, 281, 284), (64, 64), (75, 67, 38), False),
        ("z2_road_v",     b2, (1155,    2, 282, 283), (64, 64), (75, 67, 38), False),
        ("z2_road_h",     b2, (1444,    2, 281, 283), (64, 64), (75, 67, 38), False),
        ("z2_road_x",     b2, (1732,    2, 281, 283), (64, 64), (75, 67, 38), False),
        ("z2_road_t",     b2, (2021,    2, 282, 283), (64, 64), (75, 67, 38), False),
        ("z2_road_brk",   b2, (1443,  292, 282, 284), (64, 64), (75, 67, 38), False),
        ("z2_palm_l",     b2, (   0,  734, 233, 418), (64, 64), None,         False),
        ("z2_palm_n",     b2, ( 290,  588, 283, 266), (64, 64), None,         False),
        ("z2_palm_r",     b2, ( 621,  734, 240, 418), (64, 64), None,         False),
        ("z2_river_w",    b2, ( 867,  723, 281, 282), (64, 64), (24, 58, 56), False),
        ("z2_river_h",    b2, (1155,  723, 282, 283), (64, 64), (24, 58, 56), False),
        ("z2_river_s",    b2, (1155,  940, 282, 283), (64, 64), (24, 58, 56), False),
        ("z2_bridge_v",   b2, (1444,  792, 281, 292), (64, 64), (24, 58, 56), False),
        ("z2_bridge_rop", b2, (1732,  794, 281, 356), (64, 64), (24, 58, 56), False),
        ("z2_well",       b2, (  15, 1302, 253, 276), (64, 64), None,         True),
        ("z2_brick_0",    b2, ( 290, 1304, 282, 136), (64, 32), None,         True),
        ("z2_brick_1",    b2, ( 290, 1450, 282, 140), (64, 32), None,         True),
        ("z2_sbag_ul",    b2, ( 578, 1306, 283, 283), (64, 64), None,         False),
        ("z2_sbag_ur",    b2, ( 861, 1306, 283, 283), (64, 64), None,         False),
        ("z2_logs",       b2, (1158, 1448, 276, 136), (64, 32), None,         True),
        ("z2_hut_stilt",  vh, (  68,   60, 620, 619), (64, 64), None,         True),
        ("z2_hut_tin",    vh, ( 809,  116, 673, 521), (64, 64), None,         True),
        ("z2_hut_porch",  vh, (1616,   68, 616, 612), (64, 64), None,         True),
        ("z2_arch",       vh, (  57,  760, 462, 391), (64, 64), None,         True),
        ("z2_palisade_h", vh, ( 576,  752, 261, 195), (64, 48), None,         True),
        ("z2_palisade_c", vh, ( 889,  750, 256, 215), (64, 48), None,         True),
        ("z2_sbag_h",     vh, (1959,  777, 287, 112), (64, 32), None,         True),
        ("z1_palm_0",     vh, (1722, 1265, 224, 402), (48, 64), None,         True),
        ("z1_palm_1",     vh, (2025, 1295, 244, 372), (48, 64), None,         True),
        ("z1_boulder",    vh, (1094, 1223, 218, 256), (32, 32), None,         True),
    )
    for nm, src_im, cr, sz, fill, fb in z2_specs:
        out.append(_slice_bg_tile(src_im, cr, sz, norm_dir, nm, force_opaque_fill=fill, fit_bbox=fb))

    # 3. ZONE 3 — SANCTUAIRE PREDATOR (#2D3620 backdrop + roots/slabs, giant tree walls, Stone Head, medallions)
    z3_specs = (
        ("z3_roots_0",   (   1,  288, 282, 287), (64, 64), (45, 54, 32), False),
        ("z3_slabs_0",   ( 289,  288, 283, 287), (64, 64), (45, 54, 32), False),
        ("z3_ferns_0",   ( 577,  288, 284, 287), (64, 64), (45, 54, 32), False),
        ("z3_stairs",    (1443,  288, 284, 287), (64, 64), (45, 54, 32), False),
        ("z3_paving",    (2020,  288, 283, 287), (64, 64), (45, 54, 32), False),
        ("z3_tree_0",    (   1,  751, 282, 287), (64, 64), (16, 24, 12), False),
        ("z3_tree_l",    ( 289,  751, 283, 287), (64, 64), (16, 24, 12), False),
        ("z3_tree_vine", ( 577,  751, 284, 287), (64, 64), (16, 24, 12), False),
        ("z3_tree_r",    (1154,  751, 284, 287), (64, 64), (16, 24, 12), False),
        ("z3_tree_butt", (1443,  751, 283, 287), (64, 64), (16, 24, 12), False),
        ("z3_head_l",    (   0, 1237, 288, 289), (64, 64), (24, 32, 16), False),
        ("z3_head_r",    ( 288, 1237, 288, 289), (64, 64), (24, 32, 16), False),
        ("z3_medal_0",   ( 594, 1237, 285, 289), (64, 64), (45, 54, 32), False),
        ("z3_medal_1",   ( 896, 1237, 285, 289), (64, 64), (45, 54, 32), False),
        ("z3_totem_0",   (1208, 1237, 146, 319), (32, 64), None,         True),
        ("z3_totem_1",   (1410, 1237, 146, 319), (32, 64), None,         True),
        ("z3_altar",     (1593, 1237, 285, 289), (64, 64), (45, 54, 32), False),
        ("z3_obelisk",   (1916, 1237, 146, 146), (32, 32), None,         True),
        ("z3_skulls",    (2100, 1237, 147, 146), (32, 32), None,         True),
    )
    for nm, cr, sz, fill, fb in z3_specs:
        out.append(_slice_bg_tile(b3, cr, sz, norm_dir, nm, force_opaque_fill=fill, fit_bbox=fb))

    return out
