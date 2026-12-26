#!/usr/bin/env python3
"""build_jungle_decor.py — Seamless 64x64 Textured Jungle Floor Tiles & Harmonized Bonus Medallions.

HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
"""

from __future__ import annotations

import os
from typing import Dict, List, Tuple
import numpy as np
from PIL import Image

from asset_utils import matte_magenta_clean, resolve_raw_asset


def _to_safe_opaque_rgba(arr_u8: np.ndarray) -> Image.Image:
    out = arr_u8.copy()
    out[(out[:, :, 0] == 255) & (out[:, :, 1] == 0) & (out[:, :, 2] == 255), 2] = 254
    rgba = np.zeros((out.shape[0], out.shape[1], 4), dtype=np.uint8)
    rgba[:, :, :3], rgba[:, :, 3] = out, 255
    return Image.fromarray(rgba, mode="RGBA")


def _wrap_blend_to_anchor(tile: np.ndarray, anchor: np.ndarray, margin: int = 10) -> np.ndarray:
    """Blend outer margin toward a shared seamless anchor so any 2 floor variants join cleanly."""
    h, w, _ = tile.shape
    yy, xx = np.mgrid[0:h, 0:w]
    dx = np.minimum(xx, w - 1 - xx).astype(np.float32)
    dy = np.minimum(yy, h - 1 - yy).astype(np.float32)
    d = np.minimum(dx, dy)
    alpha = np.clip((d + 0.5) / float(margin), 0.0, 1.0)[:, :, None]
    # First make anchor itself toroidally periodic
    anc = anchor.astype(np.float32).copy()
    for b in range(6):
        t = (b + 1) / 7.0
        anc[:, b] = anchor[:, b] * t + anchor[:, w - 1 - b] * (1.0 - t)
        anc[:, w - 1 - b] = anchor[:, w - 1 - b] * t + anchor[:, b] * (1.0 - t)
    for b in range(6):
        t = (b + 1) / 7.0
        anc[b, :] = anc[b, :] * t + anc[h - 1 - b, :] * (1.0 - t)
        anc[h - 1 - b, :] = anc[h - 1 - b, :] * t + anc[b, :] * (1.0 - t)
    mixed = tile.astype(np.float32) * alpha + anc * (1.0 - alpha)
    return np.clip(np.round(mixed), 28, 146).astype(np.uint8)


def _tone_jungle_patch(patch_rgb: np.ndarray, target_rgb: Tuple[float, float, float],
                       contrast: float = 0.62) -> np.ndarray:
    """Keep authentic 16-bit pixel-art grain while capping extremes for bullet & Dog-Tag contrast."""
    arr = patch_rgb.astype(np.float32)
    mean = arr.mean(axis=(0, 1), keepdims=True)
    tgt = np.array(target_rgb, dtype=np.float32).reshape((1, 1, 3))
    out = (arr - mean) * contrast + tgt
    return np.clip(np.round(out), 34, 138).astype(np.uint8)


def build_jungle_floor_tiles(assets_dir: str, norm_dir: str) -> List[Dict[str, object]]:
    """Build 4 seamless 64x64 beaten-earth & short-grass floor tiles (zero grid seams, sober contrast)."""
    jb = Image.open(resolve_raw_asset(assets_dir, "hd_jungle_biomes")).convert("RGB")

    # Clean flat jungle floor patches from hd_jungle_biomes (zero staircase or grid lines)
    p_dirt0 = np.array(jb.crop((196, 286, 332, 396)).resize((64, 64), Image.Resampling.BILINEAR), dtype=np.uint8)
    p_dirt1 = np.array(jb.crop((216, 304, 344, 412)).transpose(Image.Transpose.FLIP_LEFT_RIGHT).resize((64, 64), Image.Resampling.BILINEAR), dtype=np.uint8)
    p_grass = np.array(jb.crop((520, 290, 656, 404)).resize((64, 64), Image.Resampling.BILINEAR), dtype=np.uint8)
    p_verge = np.array(jb.crop((536, 312, 668, 420)).transpose(Image.Transpose.FLIP_TOP_BOTTOM).resize((64, 64), Image.Resampling.BILINEAR), dtype=np.uint8)

    t_dirt0 = _tone_jungle_patch(p_dirt0, (94.0, 81.0, 49.0), contrast=0.52)
    t_dirt1 = _tone_jungle_patch(p_dirt1, (89.0, 78.0, 47.0), contrast=0.48)
    t_grass = _tone_jungle_patch(p_grass, (78.0, 90.0, 45.0), contrast=0.52)
    t_verge = _tone_jungle_patch(p_verge, (66.0, 78.0, 41.0), contrast=0.48)

    # Subtle 16-bit pixel-art soil grain, short grass blades & discreet canopy dapple shadow
    rng = np.random.default_rng(1987)
    for arr, blade_rgb, speck_rgb in (
        (t_dirt0, (74, 86, 43), (108, 92, 56)),
        (t_dirt1, (72, 84, 42), (104, 88, 54)),
        (t_grass, (64, 82, 38), (92, 102, 50)),
        (t_verge, (54, 68, 34), (78, 88, 45)),
    ):
        for _ in range(26):
            gx, gy = int(rng.integers(6, 58)), int(rng.integers(6, 58))
            arr[gy, gx] = speck_rgb
        for _ in range(18):
            bx, by = int(rng.integers(8, 56)), int(rng.integers(8, 56))
            arr[by, bx] = blade_rgb
            if by > 1:
                arr[by - 1, bx] = blade_rgb

    yy, xx = np.mgrid[0:64, 0:64]
    dapple = ((np.sin(xx * 0.18 + yy * 0.14) + np.cos(xx * 0.13 - yy * 0.20)) < -0.75)
    t_verge[dapple] = np.clip(t_verge[dapple].astype(np.int16) - np.array([10, 10, 7]), 34, 134).astype(np.uint8)

    anchor = ((t_dirt0.astype(np.int16) + t_grass.astype(np.int16)) // 2).astype(np.uint8)

    out: List[Dict[str, object]] = []
    for name, raw_t in (
        ("floor_dirt_0",  t_dirt0),
        ("floor_dirt_1",  t_dirt1),
        ("floor_grass_0", t_grass),
        ("floor_verge_0", t_verge),
    ):
        seamless = _wrap_blend_to_anchor(raw_t, anchor, margin=18)
        fpath = os.path.join(norm_dir, f"{name}.png")
        _to_safe_opaque_rgba(seamless).save(fpath)
        out.append({
            "name": name, "file": fpath, "group": "jungle_floor",
            "logical_w": 64, "logical_h": 64, "opaque": True, "multi_pal": False,
        })
    return out


def patch_weapon_medallions(assets_dir: str, norm_dir: str) -> None:
    """Composite exact weapon symbols (Machete, Plasma, Mortar, Knives, Fireballs) into riveted medallions."""
    med_sheet = Image.open(resolve_raw_asset(assets_dir, "hd_bonus_icons_clean")).convert("RGB")
    ars_sheet = Image.open(resolve_raw_asset(assets_dir, "hd_auto_bombs_arsenal")).convert("RGB")

    # (upg_id, hd_auto_bombs_arsenal Row-4 square icon crop [x, y, w, h])
    replacements = (
        (1,  ( 190, 1450, 148, 146)),  # UPG_MACHETE  : Taillade Machette
        (2,  (1258, 1450, 146, 146)),  # UPG_PLASMA   : Plasma Ricochet
        (3,  (1966, 1450, 148, 146)),  # UPG_MORTAR   : Mortier Ciblé
        (9,  (1612, 1450, 148, 146)),  # UPG_KNIVES   : Couteaux Orbitaux
        (10, ( 902, 1450, 146, 146)),  # UPG_FIREBALL : Boules de Feu
    )

    for uid, (ax, ay, aw, ah) in replacements:
        r, c = uid // 4, uid % 4
        mx, my = 12 + c * 288, 13 + r * 287
        med_crop = np.array(med_sheet.crop((mx, my, mx + 264, my + 263)), dtype=np.uint8)
        clean_med, fg_med = matte_magenta_clean(med_crop, preserve_dither_holes=True, min_comp_px=10)

        ys, xs = np.where(fg_med)
        x0, x1, y0, y1 = int(xs.min()), int(xs.max()) + 1, int(ys.min()), int(ys.max()) + 1
        sub_rgb = clean_med[y0:y1, x0:x1].copy()
        sub_fg = fg_med[y0:y1, x0:x1].copy()
        bh, bw = sub_fg.shape

        # Circular inner face inside the riveted metallic medallion bezel (r <= 0.75)
        yy, xx = np.mgrid[0:bh, 0:bw]
        nx = (xx - bw * 0.5) / (bw * 0.5)
        ny = (yy - bh * 0.5) / (bh * 0.5)
        rad = np.sqrt(nx * nx + ny * ny)
        inner = rad <= 0.75

        icon_res = np.array(
            ars_sheet.crop((ax, ay, ax + aw, ay + ah)).resize((bw, bh), Image.Resampling.LANCZOS),
            dtype=np.float32,
        )
        # Soft radial vignette at rim edge (0.66..0.75) so emblem sits naturally inside the steel bezel
        rim_shade = np.clip(1.0 - np.maximum(0.0, (rad - 0.65) / 0.12) * 0.45, 0.45, 1.0)[:, :, None]
        emb_u8 = np.clip(np.round(icon_res * rim_shade), 10, 254).astype(np.uint8)
        sub_rgb[inner] = emb_u8[inner]

        for prefix, side in (("upg_icon", 48), ("upg_sm", 32)):
            res_rgb = np.array(Image.fromarray(sub_rgb, "RGB").resize((side, side), Image.Resampling.BOX), dtype=np.uint8)
            res_m = np.array(Image.fromarray((sub_fg.astype(np.uint8)) * 255, "L").resize((side, side), Image.Resampling.BOX), dtype=np.uint8) >= 104
            res_rgb[(res_rgb[:, :, 0] == 255) & (res_rgb[:, :, 1] == 0) & (res_rgb[:, :, 2] == 255), 2] = 254
            out = np.zeros((side, side, 4), dtype=np.uint8)
            out[:, :, 0], out[:, :, 2] = 255, 255
            out[res_m, :3], out[res_m, 3] = res_rgb[res_m], 255
            Image.fromarray(out, mode="RGBA").save(os.path.join(norm_dir, f"{prefix}_{uid}.png"))
