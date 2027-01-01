#!/usr/bin/env python3
"""build_shock_bgs.py — Extract Matted Sprite Decor Props (Huts, Palisades, Sandbags, Palms, Totems).

Extracts transparent (#FF00FF -> index 0, preserving all reds B < 90) sprite props placed ON TOP of the
3 continuous maps (slots 22..75):
  - hd_village_huts_biomes  : 3 detailed 64x64 huts, bamboo arch, palisades, fences, crates, drums,
                              sandbags, boulders & 3 palm trees.
  - hd_bg_biome3_sanctuary  : Tribal skull/spear totems, carved stone obelisk/brazier & skull piles.
"""

from __future__ import annotations

import os
from typing import Dict, List, Tuple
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


def _slice_matted_prop(
    sheet: Image.Image,
    crop_xywh: Tuple[int, int, int, int],
    target_wh: Tuple[int, int],
    out_dir: str,
    name: str,
) -> Dict[str, object]:
    x, y, w, h = crop_xywh
    sw, sh = sheet.size
    raw = np.array(sheet.crop((max(0, x), max(0, y), min(sw, x + w), min(sh, y + h))), dtype=np.uint8)
    clean_rgb, fg = matte_magenta_clean(
        raw, preserve_dither_holes=True, min_comp_px=12, strip_mag_shadow=False, strict_blood_magenta=True
    )
    if not fg.any():
        raise RuntimeError(f"Empty foreground on decor prop {name} at {crop_xywh}")

    ys, xs = np.where(fg)
    clean_rgb = clean_rgb[int(ys.min()):int(ys.max()) + 1, int(xs.min()):int(xs.max()) + 1]
    fg = fg[int(ys.min()):int(ys.max()) + 1, int(xs.min()):int(xs.max()) + 1]

    tw, th = target_wh
    bled = _bleed_rgb(clean_rgb, fg, passes=5)
    bh, bw = fg.shape
    # Leave 1px transparent safety margin so verify_transparent_sprites border check always passes
    iw, ih = max(1, tw - 2), max(1, th - 2)
    sc = min(iw / float(bw), ih / float(bh))
    nw, nh = max(1, min(iw, int(round(bw * sc)))), max(1, min(ih, int(round(bh * sc))))
    sub_c = np.array(Image.fromarray(bled, "RGB").resize((nw, nh), Image.Resampling.BOX), dtype=np.uint8)
    sub_a = np.array(Image.fromarray((fg.astype(np.uint8)) * 255, "L").resize((nw, nh), Image.Resampling.BOX), dtype=np.uint8) >= 104

    rgba = np.zeros((th, tw, 4), dtype=np.uint8)
    rgba[:, :, 0], rgba[:, :, 2] = 255, 255
    ox, oy = (tw - nw) // 2, th - 1 - nh
    sub_c[(sub_c[:, :, 0] == 255) & (sub_c[:, :, 1] == 0) & (sub_c[:, :, 2] == 255), 2] = 254
    dst = rgba[oy:oy + nh, ox:ox + nw]
    dst[sub_a, :3], dst[sub_a, 3] = sub_c[sub_a], 255
    rgba[oy:oy + nh, ox:ox + nw] = dst

    fpath = os.path.join(out_dir, f"{name}.png")
    Image.fromarray(rgba, mode="RGBA").save(fpath)
    return {
        "name": name,
        "file": fpath,
        "group": "mpal_shock_props",
        "logical_w": tw,
        "logical_h": th,
        "opaque": False,
        "multi_pal": True,
    }


def build_shock_biome_tiles(assets_dir: str, norm_dir: str) -> List[Dict[str, object]]:
    vh = Image.open(resolve_raw_asset(assets_dir, "hd_village_huts_biomes")).convert("RGB")
    pa = Image.open(resolve_raw_asset(assets_dir, "hd_palm_walls_arena")).convert("RGB")
    pj = Image.open(resolve_raw_asset(assets_dir, "hd_palms_jungle_props")).convert("RGB")

    prop_specs: Tuple[Tuple[str, Image.Image, Tuple[int, int, int, int], Tuple[int, int]], ...] = (
        # Row 1 of hd_village_huts_biomes: 3 detailed 64x64 village huts (stilt, corrugated tin, porch)
        ("z2_hut_stilt",    vh, (  68,   57, 622, 618), (64, 64)),
        ("z2_hut_tin",      vh, ( 809,  116, 673, 521), (64, 64)),
        ("z2_hut_porch",    vh, (1613,   68, 619, 613), (64, 64)),
        # Row 2 of hd_village_huts_biomes: bamboo arch, palisades, rail fence, crates, oil drums, sandbags
        ("z2_arch",         vh, (  57,  760, 462, 391), (64, 64)),
        ("z2_palisade_h",   vh, ( 577,  752, 260, 170), (48, 32)),
        ("z2_palisade_c",   vh, ( 895,  749, 251, 213), (48, 32)),
        ("z2_palisade_gap", vh, ( 576,  982, 262, 172), (48, 32)),
        ("z2_fence_h",      vh, (1183,  774, 311, 137), (48, 32)),
        ("z2_crates_wood",  vh, (1552,  764, 172, 159), (32, 32)),
        ("z2_crates_ammo",  vh, (1742,  792, 159, 128), (32, 32)),
        ("z2_drums",        vh, (1555,  954, 169, 160), (32, 32)),
        ("z2_sbag_h",       vh, (1960,  778, 286,  88), (48, 32)),
        ("z2_sbag_l",       vh, (1960,  926, 286, 168), (48, 32)),
        # Row 3 of hd_village_huts_biomes: canyon/jungle boulders & 3 palm tree variants
        ("z1_boulder",      vh, (1094, 1223, 202, 214), (32, 32)),
        ("z1_boulder_sm",   vh, (1290, 1364, 205, 170), (32, 32)),
        ("z1_palm_0",       vh, (1496, 1225, 226, 441), (48, 64)),
        ("z1_palm_twin",    vh, (1724, 1394, 235, 271), (32, 48)),
        ("z1_palm_1",       vh, (1955, 1270, 283, 394), (48, 64)),
        # Biome 3 Sanctuary pure #FF00FF magenta-matted tribal totems & carved glyph stone monuments
        ("z3_totem_0",      pa, (  30, 1189, 276, 511), (32, 64)),
        ("z3_totem_1",      pa, ( 616, 1189, 276, 511), (32, 64)),
        ("z3_obelisk",      pj, (  20,  744, 254, 108), (32, 32)),
        ("z3_skulls",       pj, ( 392,  748, 230, 104), (32, 32)),
    )
    return [_slice_matted_prop(im, cr, sz, norm_dir, nm) for nm, im, cr, sz in prop_specs]
