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


_FONT_5X7: Dict[str, Tuple[int, ...]] = {
    " ": (0, 0, 0, 0, 0, 0, 0),
    "A": (0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11),
    "C": (0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E),
    "D": (0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E),
    "E": (0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F),
    "I": (0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E),
    "J": (0x07, 0x02, 0x02, 0x02, 0x12, 0x12, 0x0C),
    "L": (0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F),
    "N": (0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11),
    "O": (0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E),
    "P": (0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10),
    "R": (0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11),
    "S": (0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E),
    "U": (0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E),
}


def _stamp_steel_text_5x7(canvas: np.ndarray, text: str, cy_top: int) -> None:
    """Stamp crisp brushed-steel 5x7 pixel-art subtitle centered horizontally on a 320x224 RGB array."""
    adv = 6
    total_w = len(text) * adv - 1
    x0 = (canvas.shape[1] - total_w) // 2
    mask = np.zeros((9, total_w + 2), dtype=bool)
    for ci, ch in enumerate(text):
        rows = _FONT_5X7.get(ch, _FONT_5X7[" "])
        gx = 1 + ci * adv
        for ry, bits in enumerate(rows):
            for rx in range(5):
                if (bits >> (4 - rx)) & 1:
                    mask[1 + ry, gx + rx] = True
    # 1px dark steel outline around glyphs
    outline = np.zeros_like(mask)
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            if dy != 0 or dx != 0:
                s = np.zeros_like(mask)
                sy0, sy1 = max(0, dy), mask.shape[0] + min(0, dy)
                sx0, sx1 = max(0, dx), mask.shape[1] + min(0, dx)
                s[sy0:sy1, sx0:sx1] = mask[sy0 - dy:sy1 - dy, sx0 - dx:sx1 - dx]
                outline |= s
    outline &= ~mask
    sub = canvas[cy_top - 1:cy_top + 8, x0 - 1:x0 + total_w + 1]
    sub[outline] = (8, 10, 14)
    for ry in range(7):
        t = ry / 6.0
        col = (
            int(round(224 * (1.0 - t) + 136 * t)),
            int(round(232 * (1.0 - t) + 148 * t)),
            int(round(240 * (1.0 - t) + 160 * t)),
        )
        row_m = mask[1 + ry]
        sub[1 + ry, row_m] = col


def _save_screen_slices_320(arr_rgb: np.ndarray, norm_dir: str, prefix: str) -> List[Dict[str, object]]:
    entries: List[Dict[str, object]] = []
    rgba = _to_safe_opaque_rgba(arr_rgb)
    for idx in range(5):
        name = f"{prefix}_{idx}"
        fpath = os.path.join(norm_dir, f"{name}.png")
        rgba.crop((idx * 64, 0, (idx + 1) * 64, 224)).save(fpath)
        entries.append({
            "name": name, "file": fpath, "group": f"mpal_{prefix}",
            "logical_w": 64, "logical_h": 224, "opaque": True, "multi_pal": True,
        })
    return entries


def build_boot_and_select_screens(assets_dir: str, norm_dir: str) -> List[Dict[str, object]]:
    """Build ui_bellevue_0..4 (#000000), ui_bunker_0..4 (+ subtitle), ui_select_0..4 (clean) & golden rails."""
    out: List[Dict[str, object]] = []

    # 1. Bellevue Studio minimal boot screen on pure #000000 black
    bel = np.array(
        Image.open(resolve_raw_asset(assets_dir, "hd_splash_bellevue")).convert("RGB").resize((320, 224), Image.Resampling.LANCZOS),
        dtype=np.uint8,
    )
    bel[bel.max(axis=2) <= 10] = (0, 0, 0)
    out.extend(_save_screen_slices_320(bel, norm_dir, "ui_bellevue"))

    # 2. Le Bunker boot screen + sober brushed-steel "UN JEU DE NICOLAS DUPLESSIER"
    bun = np.array(
        Image.open(resolve_raw_asset(assets_dir, "hd_splash_bunker")).convert("RGB").resize((320, 224), Image.Resampling.LANCZOS),
        dtype=np.uint8,
    )
    bun[bun.max(axis=2) <= 5] = (0, 0, 0)
    _stamp_steel_text_5x7(bun, "UN JEU DE NICOLAS DUPLESSIER", 198)
    out.extend(_save_screen_slices_320(bun, norm_dir, "ui_bunker"))

    # 3. Clean Commando Selection screen (ZERO painted yellow frame on Dutch, 4 empty dark alcoves)
    sel = np.array(
        Image.open(resolve_raw_asset(assets_dir, "hd_select_commando_clean")).convert("RGB").resize((320, 224), Image.Resampling.LANCZOS),
        dtype=np.uint8,
    )
    out.extend(_save_screen_slices_320(sel, norm_dir, "ui_select"))

    # 4. Luminous golden cursor rails matching the 4 corners from hd_title_logo_v2
    rv = np.zeros((128, 16, 4), dtype=np.uint8)
    rv[:, :, 0], rv[:, :, 2] = 255, 255
    rv[:, 0] = (36, 20, 4, 255)
    rv[:, 1] = (254, 238, 112, 255)
    rv[:, 2] = (242, 180, 24, 255)
    rv[:, 3] = (36, 20, 4, 255)
    rv_path = os.path.join(norm_dir, "sel_rail_v.png")
    Image.fromarray(rv, "RGBA").save(rv_path)
    out.append({"name": "sel_rail_v", "file": rv_path, "group": "sel_cursor", "logical_w": 16, "logical_h": 128, "opaque": False, "multi_pal": False})

    rh = np.zeros((16, 48, 4), dtype=np.uint8)
    rh[:, :, 0], rh[:, :, 2] = 255, 255
    rh[0, :] = (36, 20, 4, 255)
    rh[1, :] = (254, 238, 112, 255)
    rh[2, :] = (242, 180, 24, 255)
    rh[3, :] = (36, 20, 4, 255)
    rh_path = os.path.join(norm_dir, "sel_rail_h.png")
    Image.fromarray(rh, "RGBA").save(rh_path)
    out.append({"name": "sel_rail_h", "file": rh_path, "group": "sel_cursor", "logical_w": 48, "logical_h": 16, "opaque": False, "multi_pal": False})
    return out

