#!/usr/bin/env python3
"""normalize_ai_sheet.py — Extension-Tolerant #FF00FF De-Halo Sprite Slicer for Neo Geo CD.

HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, Masterpiece Edition)
Resolves every hd_* sheet regardless of .png/.jpg/.jpeg extension, removes #FF00FF magenta
without pink halo on 1px outlines, preserves checkerboard translucency on dithered palms/rotors,
and outputs 16x16-aligned RGBA sprites + manifest_sprites.json.
"""

from __future__ import annotations

import argparse
import json
import os
from typing import Dict, List, Tuple
import numpy as np
from PIL import Image

from asset_presets import ALL_SPRITE_PRESETS
from asset_utils import matte_magenta_clean, resolve_raw_asset


def dilate_rgb_into_transparent(rgb: np.ndarray, fg: np.ndarray, passes: int = 4) -> np.ndarray:
    """Bleed foreground RGB outward before downsampling so BOX resampling NEVER mixes magenta."""
    filled_rgb = rgb.copy()
    filled_mask = fg.copy()
    for _ in range(passes):
        empty = ~filled_mask
        if not empty.any():
            break
        for dy, dx in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            s_mask = np.roll(np.roll(filled_mask, dy, axis=0), dx, axis=1)
            s_rgb = np.roll(np.roll(filled_rgb, dy, axis=0), dx, axis=1)
            take = empty & s_mask
            filled_rgb[take] = s_rgb[take]
            filled_mask[take] = True
    return filled_rgb


def apply_hardware_checkerboard_dither(mask: np.ndarray, alpha_gray: np.ndarray) -> np.ndarray:
    """Convert semi-translucent regions (canopy, rotor blur, ground shadow) into 1px Neo Geo checkerboard."""
    h, w = mask.shape
    yy, xx = np.mgrid[0:h, 0:w]
    checker = ((xx + yy) & 1) == 0
    solid = alpha_gray >= 196
    semi = (alpha_gray >= 48) & (alpha_gray < 196)
    return solid | (semi & checker)


def normalize_hd_crop(
    src_img: Image.Image,
    crop_xywh: Tuple[int, int, int, int],
    target_wh: Tuple[int, int],
    opaque: bool = False,
    dither_holes: bool = False,
    name: str = "",
) -> Image.Image:
    tw, th = target_wh
    if (tw % 16) != 0 or (th % 16) != 0:
        raise ValueError(f"{name}: target size {tw}x{th} must be a multiple of 16")

    x, y, w, h = crop_xywh
    sw, sh = src_img.size
    x0c, y0c = max(0, x), max(0, y)
    x1c, y1c = min(sw, x + w), min(sh, y + h)
    rgb = np.array(src_img.convert("RGB").crop((x0c, y0c, x1c, y1c)), dtype=np.uint8)

    if opaque:
        clean_p, fg_p = matte_magenta_clean(rgb, preserve_dither_holes=False, min_comp_px=8)
        bg_box = np.zeros_like(clean_p)
        bg_box[:, :] = [20, 30, 24]
        bg_box[fg_p] = clean_p[fg_p]
        tile_im = Image.fromarray(bg_box, mode="RGB").resize((tw, th), Image.Resampling.LANCZOS)
        arr_out = np.array(tile_im, dtype=np.uint8)
        if "_port" in name:
            arr_out[0, :] = arr_out[-1, :] = arr_out[:, 0] = arr_out[:, -1] = [104, 114, 74]
            arr_out[1, 1:-1] = arr_out[1:-1, 1] = [12, 16, 14]
        exact_mag2 = (arr_out[:, :, 0] == 255) & (arr_out[:, :, 1] == 0) & (arr_out[:, :, 2] == 255)
        arr_out[exact_mag2, 2] = 254
        rgba = np.zeros((th, tw, 4), dtype=np.uint8)
        rgba[:, :, :3], rgba[:, :, 3] = arr_out, 255
        return Image.fromarray(rgba, mode="RGBA")

    clean_rgb, fg = matte_magenta_clean(
        rgb, preserve_dither_holes=True, min_comp_px=(2 if dither_holes else 10)
    )
    ys, xs = np.where(fg)
    if len(xs) == 0:
        raise RuntimeError(f"{name}: empty foreground after #FF00FF matting for crop {crop_xywh}")

    # Keep hollow roulette frames centered on their full square bounding box
    if name.startswith("roul_frame_"):
        bx0, bx1, by0, by1 = int(xs.min()), int(xs.max()) + 1, int(ys.min()), int(ys.max()) + 1
    else:
        bx0, bx1, by0, by1 = int(xs.min()), int(xs.max()) + 1, int(ys.min()), int(ys.max()) + 1

    bw, bh = bx1 - bx0, by1 - by0
    sub_rgb = clean_rgb[by0:by1, bx0:bx1]
    sub_fg = fg[by0:by1, bx0:bx1]

    scale = min(tw / float(bw), th / float(bh))
    nw = max(1, min(tw, int(round(bw * scale))))
    nh = max(1, min(th, int(round(bh * scale))))

    bled_rgb = dilate_rgb_into_transparent(sub_rgb, sub_fg, passes=5)
    resized_rgb = np.array(
        Image.fromarray(bled_rgb, mode="RGB").resize((nw, nh), Image.Resampling.BOX),
        dtype=np.uint8,
    )
    alpha_gray = np.array(
        Image.fromarray((sub_fg.astype(np.uint8)) * 255, mode="L").resize((nw, nh), Image.Resampling.BOX),
        dtype=np.uint8,
    )
    if dither_holes:
        resized_mask = apply_hardware_checkerboard_dither(alpha_gray >= 64, alpha_gray)
        yy, xx = np.mgrid[0:nh, 0:nw]
        chk = ((xx + yy) & 1) == 0
        if name == "palm_dither":
            crown = yy < int(nh * 0.56)
            resized_mask[crown] &= chk[crown]
        elif name.startswith("huey_shadow_"):
            resized_mask &= chk
        elif name.startswith("huey_rotor_"):
            blur = (np.abs(resized_rgb[:, :, 0].astype(np.int16) - resized_rgb[:, :, 1].astype(np.int16)) <= 12) & (resized_rgb[:, :, 1] >= 36)
            resized_mask[blur] &= chk[blur]
    else:
        resized_mask = alpha_gray >= 84

    # Bottom-align standing characters/palms so feet & trunks sit consistently on ground plane
    bottom_align = name.startswith((
        "dutch_", "blain_", "billy_", "dillon_", "anna_",
        "guerrilla_", "predator_", "elder_", "palm_",
    )) and ("_port" not in name)
    ox = (tw - nw) // 2
    oy = (th - nh) if bottom_align else ((th - nh) // 2)

    out_rgba = np.zeros((th, tw, 4), dtype=np.uint8)
    out_rgba[:, :, 0] = 255
    out_rgba[:, :, 2] = 255
    exact_m = (resized_rgb[:, :, 0] == 255) & (resized_rgb[:, :, 1] == 0) & (resized_rgb[:, :, 2] == 255)
    resized_rgb[exact_m, 2] = 254

    sub_out_rgb = out_rgba[oy : oy + nh, ox : ox + nw, :3]
    sub_out_a = out_rgba[oy : oy + nh, ox : ox + nw, 3]
    sub_out_rgb[resized_mask] = resized_rgb[resized_mask]
    sub_out_a[resized_mask] = 255
    return Image.fromarray(out_rgba, mode="RGBA")


def run_batch(assets_dir: str, out_dir: str, entries: List[Dict[str, object]]) -> str:
    os.makedirs(out_dir, exist_ok=True)
    cache: Dict[str, Image.Image] = {}
    manifest_out: List[Dict[str, object]] = []

    for item in entries:
        name = str(item["name"])
        src_stem = str(item["source"])
        crop = tuple(int(v) for v in item["crop"])  # type: ignore[arg-type]
        size = tuple(int(v) for v in item["size"])  # type: ignore[arg-type]
        opaque = bool(item.get("opaque", False))
        dither_holes = bool(item.get("dither_holes", False))
        multi_pal = bool(item.get("multi_pal", False))

        if src_stem not in cache:
            src_path = resolve_raw_asset(assets_dir, src_stem)
            cache[src_stem] = Image.open(src_path)

        norm_im = normalize_hd_crop(
            cache[src_stem], crop, size,
            opaque=opaque, dither_holes=dither_holes, name=name,  # type: ignore[arg-type]
        )
        out_png = os.path.join(out_dir, f"{name}.png")
        norm_im.save(out_png)
        manifest_out.append({
            "name": name,
            "file": out_png,
            "logical_w": size[0],
            "logical_h": size[1],
            "opaque": opaque,
            "multi_pal": multi_pal,
            "group": str(item.get("group", name)),
        })

    manifest_path = os.path.join(out_dir, "manifest_sprites.json")
    with open(manifest_path, "w", encoding="utf-8") as f:
        json.dump(manifest_out, f, indent=2)
    print(f"[normalize_ai_sheet] Extracted {len(manifest_out)} de-haloed HD sprites -> {manifest_path}")
    return manifest_path


def main() -> None:
    parser = argparse.ArgumentParser(description="Extract HD #FF00FF Neo Geo sprites from assets_raw/.")
    parser.add_argument("--assets-dir", default="assets_raw")
    parser.add_argument("--out-dir", default="build/assets_norm")
    args = parser.parse_args()
    run_batch(args.assets_dir, args.out_dir, ALL_SPRITE_PRESETS)


if __name__ == "__main__":
    main()
