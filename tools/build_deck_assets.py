#!/usr/bin/env python3
"""build_deck_assets.py — Strict Separation of CARD_BIG_TILE[10] (48x64) & CARD_MINI_TILE[10] (16x16)."""

from __future__ import annotations

import os
from typing import Dict, List, Tuple
import numpy as np
from PIL import Image, ImageEnhance

from asset_utils import matte_magenta_clean, resolve_raw_asset

PHEAD_BOXES: Tuple[Tuple[int, int, int, int], ...] = (
    (102, 139, 518, 544),    # 0: Biomask green glow
    (652, 110, 1093, 543),   # 1: Predator Skull open mandibles + green aura rays
    (1230, 130, 1646, 546),  # 2: Predator Skull open mandibles + sparkles
    (1783, 104, 2206, 559),  # 3: Open Xeno Relic Case
)

# Exact visual order 0..9 in assets_raw/hd_predator_heads_deck_cards:
# Row 2 (Weapons 0..5): 0=Minigun, 1=Machete, 2=Fireballs, 3=Plasma Laser, 4=Orbiting Knives, 5=Auto Mortar
# Row 3 (Passives 6..9): 6=Magnet+Tags, 7=Winged Boots, 8=Kevlar Vest, 9=Heavy Ammo Crate
CARD_BOXES: Tuple[Tuple[int, int, int, int], ...] = (
    (70, 652, 401, 1079),
    (437, 652, 768, 1079),
    (803, 652, 1134, 1079),
    (1170, 652, 1501, 1079),
    (1537, 652, 1868, 1079),
    (1903, 652, 2234, 1079),
    (70, 1186, 401, 1613),
    (437, 1186, 768, 1613),
    (804, 1186, 1135, 1613),
    (1170, 1186, 1501, 1613),
)

CURSOR_BOX: Tuple[int, int, int, int] = (1527, 1174, 1877, 1625)


def _save_entry(rgba: Image.Image, out_dir: str, name: str, group: str,
                multi_pal: bool = False, opaque: bool = False) -> Dict[str, object]:
    fpath = os.path.join(out_dir, f"{name}.png")
    rgba.save(fpath)
    return {
        "name": name, "file": fpath, "group": group,
        "logical_w": rgba.width, "logical_h": rgba.height,
        "opaque": opaque, "multi_pal": multi_pal,
    }


def _save_screen_320(img: Image.Image, out_dir: str, prefix: str) -> List[Dict[str, object]]:
    sub = ImageEnhance.Contrast(img.convert("RGB")).enhance(1.05).resize((320, 224), Image.Resampling.LANCZOS)
    arr = np.array(sub.convert("RGBA"), dtype=np.uint8)
    arr[(arr[:, :, 0] == 255) & (arr[:, :, 1] == 0) & (arr[:, :, 2] == 255), 2] = 254
    arr[:, :, 3] = 255
    panel = Image.fromarray(arr, mode="RGBA")
    return [
        _save_entry(panel.crop((i * 64, 0, (i + 1) * 64, 224)), out_dir, f"{prefix}_{i}", f"mpal_{prefix}", multi_pal=True, opaque=True)
        for i in range(5)
    ]


def _new_magenta_arr(w: int, h: int) -> np.ndarray:
    arr = np.zeros((h, w, 4), dtype=np.uint8)
    arr[:, :, 0] = 255
    arr[:, :, 2] = 255
    return arr


def _add_1px_outline(arr: np.ndarray) -> np.ndarray:
    out = arr.copy()
    fg = out[:, :, 3] >= 128
    h, w = fg.shape
    for dy, dx in ((-1, 0), (1, 0), (0, -1), (0, 1)):
        y0, y1 = max(0, dy), min(h, h + dy)
        x0, x1 = max(0, dx), min(w, w + dx)
        nbr = np.zeros_like(fg)
        nbr[y0:y1, x0:x1] = fg[y0 - dy:y1 - dy, x0 - dx:x1 - dx]
        out[(~fg) & nbr] = (14, 18, 16, 255)
    out[0, :] = out[-1, :] = out[:, 0] = out[:, -1] = (255, 0, 255, 0)
    return out


def _resize_rgba_clean(crop_rgba: Image.Image, target_w: int, target_h: int,
                       alpha_thresh: float = 116.0, boost_contrast: float = 1.0) -> np.ndarray:
    """Resize matted RGBA sprite without bleeding transparent #FF00FF into edge RGB pixels."""
    if boost_contrast != 1.0:
        r, g, b, a = crop_rgba.split()
        rgb_b = ImageEnhance.Contrast(Image.merge("RGB", (r, g, b))).enhance(boost_contrast)
        rb, gb, bb = rgb_b.split()
        crop_rgba = Image.merge("RGBA", (rb, gb, bb, a))
    arr = np.array(crop_rgba, dtype=np.float32)
    alpha = arr[:, :, 3:4] / 255.0
    premul = np.concatenate([arr[:, :, :3] * alpha, arr[:, :, 3:4]], axis=2)
    pm_im = Image.fromarray(np.clip(premul, 0, 255).astype(np.uint8), mode="RGBA")
    scaled_pm = np.array(pm_im.resize((target_w, target_h), Image.Resampling.LANCZOS), dtype=np.float32)
    a_out = scaled_pm[:, :, 3]
    fg = a_out >= alpha_thresh
    out = _new_magenta_arr(target_w, target_h)
    if fg.any():
        denom = np.maximum(a_out[fg], 1.0)[:, None] / 255.0
        rgb = np.clip(np.rint(scaled_pm[:, :, :3][fg] / denom), 0, 255).astype(np.uint8)
        r_i, g_i, b_i = rgb[:, 0].astype(np.int32), rgb[:, 1].astype(np.int32), rgb[:, 2].astype(np.int32)
        fringe = ((r_i > 185) & (b_i > 170) & ((b_i - g_i) > 75)) | ((a_out[fg] < 210.0) & (r_i > 195) & (g_i > 195) & (b_i > 185))
        for k, (yy, xx) in enumerate(np.argwhere(fg)):
            if not fringe[k]:
                out[yy, xx, :3] = rgb[k]
                out[yy, xx, 3] = 255
    return out


def build_deck_and_carryover_assets(assets_dir: str, norm_dir: str) -> List[Dict[str, object]]:
    out: List[Dict[str, object]] = []

    # 1. Fullscreen 320x224 chassis: ARSENAL TACTIQUE & DIFFICULTE SUIVANTE (5 x 64x224 multi-pal)
    for scr_key, raw_name in (
        ("ui_deck_draft", "hd_deck_builder_screen"),
        ("ui_carryover", "hd_deck_carryover_save"),
    ):
        out.extend(_save_screen_320(Image.open(resolve_raw_asset(assets_dir, raw_name)), norm_dir, scr_key))

    # 2. Matte hd_predator_heads_deck_cards (#FF00FF -> index 0 transparent, preserving all reds B < 90)
    sheet_np = np.array(Image.open(resolve_raw_asset(assets_dir, "hd_predator_heads_deck_cards")).convert("RGB"), dtype=np.uint8)
    clean_rgb, fg_mask = matte_magenta_clean(sheet_np, preserve_dither_holes=True, strict_blood_magenta=True)
    rgba_np = _new_magenta_arr(sheet_np.shape[1], sheet_np.shape[0])
    rgba_np[fg_mask, :3] = clean_rgb[fg_mask]
    rgba_np[fg_mask, 3] = 255
    sheet_rgba = Image.fromarray(rgba_np, mode="RGBA")

    # Row 1: 4 Luminescent Predator Head / Xeno Trophy sprites (32x32 = 2x2 tiles)
    for idx, box in enumerate(PHEAD_BOXES):
        canvas = _new_magenta_arr(32, 32)
        canvas[3:29, 3:29] = _resize_rgba_clean(sheet_rgba.crop(box), 26, 26, alpha_thresh=168.0)
        canvas = _add_1px_outline(canvas)
        out.append(_save_entry(Image.fromarray(canvas, "RGBA"), norm_dir, f"phead_{idx}", "pred_head_drop"))

    # SET A (CONTIGUOUS 0..9): CARD_BIG_TILE[10] — 48x64 px (3x4 LSPC2 tiles), ONLY for large card frames!
    for idx, box in enumerate(CARD_BOXES):
        card_arr = _new_magenta_arr(48, 64)
        card_arr[3:61, 1:47] = _resize_rgba_clean(sheet_rgba.crop(box), 46, 58)
        out.append(_save_entry(Image.fromarray(card_arr, "RGBA"), norm_dir, f"deck_card_{idx}", f"deck_card_{idx}", multi_pal=True))

    # SET B (CONTIGUOUS 0..9): CARD_MINI_TILE[10] — 16x16 px (1x1 LSPC2 tile), vivid fixed palettes 102..106!
    for idx, box in enumerate(CARD_BOXES):
        x0, y0, x1, y1 = box
        ms = _resize_rgba_clean(sheet_rgba.crop((x0 + 48, y0 + 70, x1 - 48, y1 - 70)), 14, 14, boost_contrast=1.12)
        mini_arr = _new_magenta_arr(16, 16)
        mini_arr[1:15, 1:15] = (20, 24, 22, 255)
        fg_m = ms[:, :, 3] >= 128
        mini_arr[2:14, 2:14] = (34, 40, 36, 255)
        mini_arr[1:15, 1:15][fg_m] = ms[fg_m]
        # Clean 1px dark border around active 14x14 icon + 1px transparent perimeter
        mini_arr[1, 2:14] = mini_arr[14, 2:14] = (14, 18, 16, 255)
        mini_arr[2:14, 1] = mini_arr[2:14, 14] = (14, 18, 16, 255)
        mini_arr[1, 1] = mini_arr[1, 14] = mini_arr[14, 1] = mini_arr[14, 14] = (255, 0, 255, 0)
        grp = f"deck_mini_p{idx // 2}"
        out.append(_save_entry(Image.fromarray(mini_arr, "RGBA"), norm_dir, f"deck_mini_{idx}", grp))

    # Row 3 Right: Hollow Golden Cursor Frame (64x80 for large cards + 32x32 square cursor for 8 notches)
    cs = _resize_rgba_clean(sheet_rgba.crop(CURSOR_BOX), 58, 74)
    cur_arr = _new_magenta_arr(64, 80)
    cur_arr[3:77, 3:61] = cs
    cur_arr[11:69, 9:55] = (255, 0, 255, 0)
    out.append(_save_entry(Image.fromarray(cur_arr, "RGBA"), norm_dir, "deck_cursor", "deck_cursor"))

    nc = _new_magenta_arr(32, 32)
    nc[3:16, 3:16], nc[3:16, 16:29] = cs[0:13, 0:13], cs[0:13, 45:58]
    nc[16:29, 3:16], nc[16:29, 16:29] = cs[61:74, 0:13], cs[61:74, 45:58]
    nc[7:25, 7:25] = (255, 0, 255, 0)
    out.append(_save_entry(Image.fromarray(nc, "RGBA"), norm_dir, "deck_notch_cur", "deck_cursor"))

    chk = _new_magenta_arr(16, 16)
    chk[1:8, 8:15] = (10, 24, 12, 255)
    chk[2:7, 9:14] = (48, 224, 76, 255)
    chk[4, 10] = chk[5, 11] = chk[4, 12] = chk[3, 13] = (245, 255, 245, 255)
    out.append(_save_entry(Image.fromarray(chk, "RGBA"), norm_dir, "deck_notch_chk", "loot_green"))

    # 3. Modern Opaque-on-Olive-Steel 16x16 Bottom-Bar HUD Widgets (hd_hud_modern.png)
    hud_np = np.array(Image.open(resolve_raw_asset(assets_dir, "hd_hud_modern")).convert("RGB"), dtype=np.uint8)
    hud_clean, hud_fg = matte_magenta_clean(hud_np, preserve_dither_holes=True, strict_blood_magenta=True)
    hud_rgba_np = _new_magenta_arr(hud_np.shape[1], hud_np.shape[0])
    hud_rgba_np[hud_fg, :3], hud_rgba_np[hud_fg, 3] = hud_clean[hud_fg], 255
    hud_rgba = Image.fromarray(hud_rgba_np, mode="RGBA")

    def _olive_16_canvas() -> np.ndarray:
        c = np.zeros((16, 16, 4), dtype=np.uint8)
        c[:, :] = (68, 84, 52, 255)
        c[1, :3] = c[5, :3] = c[9, :3] = c[13, :3] = (62, 78, 48, 255)
        return c

    slot_im = _resize_rgba_clean(hud_rgba.crop((715, 342, 792, 419)), 16, 16, alpha_thresh=96.0)
    slot_c = _olive_16_canvas()
    sfg = slot_im[:, :, 3] >= 128
    slot_c[sfg] = slot_im[sfg]
    out.append(_save_entry(Image.fromarray(slot_c, "RGBA"), norm_dir, "hud_wpn_slot", "radar_hud", opaque=True))

    for wname, grp, box in (
        ("hud_dogtag_icon",  "prop_metal", (41, 479, 124, 579)),
        ("hud_hostage_head", "hth_pow",    (137, 752, 217, 832)),
    ):
        ic = _add_1px_outline(_new_magenta_arr(16, 16))
        sub = _resize_rgba_clean(hud_rgba.crop(box), 14, 14, alpha_thresh=108.0, boost_contrast=1.10)
        tmp = _new_magenta_arr(16, 16)
        tmp[1:15, 1:15] = sub
        ic = _add_1px_outline(tmp)
        canv = _olive_16_canvas()
        ifg = ic[:, :, 3] >= 128
        canv[ifg] = ic[ifg]
        out.append(_save_entry(Image.fromarray(canv, "RGBA"), norm_dir, wname, grp, opaque=True))

    return out

