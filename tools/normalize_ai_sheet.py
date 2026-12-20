#!/usr/bin/env python3
"""
normalize_ai_sheet.py — Jalons 1..4 (HUNTER PREDATOR / SNK Neo Geo CDZ / NGDevKit)

Slices raw AI-generated concept sheets from assets_raw/, removes the #111316
dark slate background and grid lines via border-seeded flood-fill, trims &
centers sprites cleanly, and resizes to exact multiples of 16x16 with #FF00FF key.
"""

import argparse
from collections import deque
import json
import os
from typing import Dict, List, Optional, Tuple

import numpy as np
from PIL import Image

from asset_presets import (
    JALON1_PRESET,
    JALON2_EXTRA,
    JALON3_EXTRA,
    JALON4_EXTRA,
    build_masked_chopper,
    build_masked_deadfall_log,
    build_procedural_fx_16x16,
)


def remove_dark_slate_background(rgb: np.ndarray, tolerance: int = 24) -> np.ndarray:
    """
    Remove the #111316 AI sheet background & faint slate-blue grid lines while
    preserving dark interior pixels (black ink outlines, rifles, boots, blades).
    """
    h, w, _ = rgb.shape
    arr = rgb.astype(np.int16)

    border_pixels = np.concatenate([
        arr[0:2, :].reshape(-1, 3), arr[-2:, :].reshape(-1, 3),
        arr[:, 0:2].reshape(-1, 3), arr[:, -2:].reshape(-1, 3),
    ], axis=0)
    local_bg = np.median(border_pixels, axis=0).astype(np.int16)

    dist_loc = np.abs(arr - local_bg).sum(axis=2)
    r, g, b = arr[:, :, 0], arr[:, :, 1], arr[:, :, 2]
    luma = (r + g + b) // 3
    chroma = arr.max(axis=2) - arr.min(axis=2)

    cool_grid_line = (luma >= 16) & (luma <= 56) & (chroma <= 18) & (b >= r + 3)
    bg_candidate = ((dist_loc <= tolerance) & (luma >= 15)) | cool_grid_line

    bg_mask = np.zeros((h, w), dtype=bool)
    q: deque[Tuple[int, int]] = deque()

    for x in range(w):
        for by in (0, h - 1):
            if bg_candidate[by, x] and not bg_mask[by, x]:
                bg_mask[by, x] = True; q.append((by, x))
    for y in range(h):
        for bx in (0, w - 1):
            if bg_candidate[y, bx] and not bg_mask[y, bx]:
                bg_mask[y, bx] = True; q.append((y, bx))

    while q:
        cy, cx = q.popleft()
        for ny, nx in ((cy - 1, cx), (cy + 1, cx), (cy, cx - 1), (cy, cx + 1)):
            if 0 <= ny < h and 0 <= nx < w and not bg_mask[ny, nx] and bg_candidate[ny, nx]:
                bg_mask[ny, nx] = True
                q.append((ny, nx))

    fg = ~bg_mask

    # Strip tiny isolated corner dust specks (< 16 px)
    visited = np.zeros((h, w), dtype=bool)
    for sy in range(h):
        for sx in range(w):
            if fg[sy, sx] and not visited[sy, sx]:
                comp: List[Tuple[int, int]] = [(sy, sx)]
                visited[sy, sx] = True
                cq: deque[Tuple[int, int]] = deque([(sy, sx)])
                while cq:
                    cy, cx = cq.popleft()
                    for ny, nx in ((cy - 1, cx), (cy + 1, cx), (cy, cx - 1), (cy, cx + 1)):
                        if 0 <= ny < h and 0 <= nx < w and fg[ny, nx] and not visited[ny, nx]:
                            visited[ny, nx] = True
                            comp.append((ny, nx))
                            cq.append((ny, nx))
                if len(comp) < 16:
                    for py, px in comp:
                        fg[py, px] = False
    return fg


def apply_color_tint(rgb: np.ndarray, fg: np.ndarray, tint: Optional[str]) -> np.ndarray:
    if not tint:
        return rgb
    out = rgb.astype(np.float32).copy()
    if tint == "guerrilla_khaki":
        r, g, b = out[:, :, 0], out[:, :, 1], out[:, :, 2]
        blue_beret = fg & (b > r + 10) & (b > 45)
        out[:, :, 0] = np.clip(r * 1.18 + 14.0, 0, 255)
        out[:, :, 1] = np.clip(g * 0.96 + 4.0, 0, 255)
        out[:, :, 2] = np.clip(b * 0.72, 0, 255)
        out[blue_beret, 0] = np.clip(b[blue_beret] * 1.55 + 35.0, 0, 255)
        out[blue_beret, 1] = np.clip(g[blue_beret] * 0.35, 0, 255)
        out[blue_beret, 2] = np.clip(r[blue_beret] * 0.35, 0, 255)
    elif tint == "dillon_cia":
        out[:, :, 0] = np.clip(out[:, :, 0] * 0.78, 0, 255)
        out[:, :, 1] = np.clip(out[:, :, 1] * 0.84 + 6.0, 0, 255)
        out[:, :, 2] = np.clip(out[:, :, 2] * 0.88 + 8.0, 0, 255)
    elif tint == "elder_rage":
        # Unmasked Phase 2 Elder Predator: warm crimson/amber enrage highlight
        out[:, :, 0] = np.clip(out[:, :, 0] * 1.32 + 22.0, 0, 255)
        out[:, :, 1] = np.clip(out[:, :, 1] * 0.82, 0, 255)
        out[:, :, 2] = np.clip(out[:, :, 2] * 0.68, 0, 255)
    elif tint == "mud_rich":
        out[:, :, 0] = np.clip(out[:, :, 0] * 1.08 + 6.0, 0, 255)
        out[:, :, 1] = np.clip(out[:, :, 1] * 0.84, 0, 255)
        out[:, :, 2] = np.clip(out[:, :, 2] * 0.72, 0, 255)
    elif tint == "tree_deep":
        out[:, :, 0] = np.clip(out[:, :, 0] * 0.72, 0, 255)
        out[:, :, 1] = np.clip(out[:, :, 1] * 0.95 + 6.0, 0, 255)
        out[:, :, 2] = np.clip(out[:, :, 2] * 0.68, 0, 255)
        out[0, :, :] *= 0.45; out[-1, :, :] *= 0.45; out[:, 0, :] *= 0.45; out[:, -1, :] *= 0.45
    elif tint == "rock_cool":
        out[:, :, 0] = np.clip(out[:, :, 0] * 0.92 + 12.0, 0, 255)
        out[:, :, 1] = np.clip(out[:, :, 1] * 0.90 + 12.0, 0, 255)
        out[:, :, 2] = np.clip(out[:, :, 2] * 1.05 + 18.0, 0, 255)
        out[0, :, :] *= 0.45; out[-1, :, :] *= 0.45; out[:, 0, :] *= 0.45; out[:, -1, :] *= 0.45
    return out.astype(np.uint8)


def normalize_crop(
    src_img: Image.Image,
    crop_xywh: Tuple[int, int, int, int],
    target_wh: Tuple[int, int],
    opaque: bool = False,
    tint: Optional[str] = None,
    tolerance: int = 24,
    grid_multiple: int = 16,
) -> Image.Image:
    tw, th = target_wh
    if (tw % grid_multiple) != 0 or (th % grid_multiple) != 0:
        raise ValueError(f"Target size {tw}x{th} must be a multiple of {grid_multiple}")

    if tint == "masked_log":
        return build_masked_deadfall_log(src_img, crop_xywh)
    if tint == "chopper":
        return build_masked_chopper(src_img, crop_xywh)

    x, y, w, h = crop_xywh
    sub = src_img.convert("RGB").crop((x, y, x + w, y + h))
    rgb = np.array(sub, dtype=np.uint8)

    if opaque:
        fg = np.ones((h, w), dtype=bool)
        rgb = apply_color_tint(rgb, fg, tint)
        tile_im = Image.fromarray(rgb, mode="RGB").resize((tw, th), Image.Resampling.BOX)
        rgba = np.zeros((th, tw, 4), dtype=np.uint8)
        rgba[:, :, :3] = np.array(tile_im, dtype=np.uint8)
        rgba[:, :, 3] = 255
        return Image.fromarray(rgba, mode="RGBA")

    fg = remove_dark_slate_background(rgb, tolerance=tolerance)
    rgb = apply_color_tint(rgb, fg, tint)

    ys, xs = np.where(fg)
    if len(xs) == 0:
        raise RuntimeError(f"Empty foreground after background removal for crop {crop_xywh}")

    x0, x1 = int(xs.min()), int(xs.max()) + 1
    y0, y1 = int(ys.min()), int(ys.max()) + 1
    bw, bh = x1 - x0, y1 - y0
    crop_rgb = rgb[y0:y1, x0:x1]
    crop_fg = fg[y0:y1, x0:x1]

    scale = min(tw / float(bw), th / float(bh))
    nw = max(1, min(tw, int(round(bw * scale))))
    nh = max(1, min(th, int(round(bh * scale))))

    filled_rgb = crop_rgb.copy()
    filled_mask = crop_fg.copy()
    for _ in range(4):
        empty = ~filled_mask
        if not empty.any():
            break
        for dy, dx in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            s_mask = np.roll(np.roll(filled_mask, dy, axis=0), dx, axis=1)
            s_rgb = np.roll(np.roll(filled_rgb, dy, axis=0), dx, axis=1)
            take = empty & s_mask
            filled_rgb[take] = s_rgb[take]
            filled_mask[take] = True

    resized_rgb = np.array(Image.fromarray(filled_rgb, mode="RGB").resize((nw, nh), Image.Resampling.BOX), dtype=np.uint8)
    mask_u8 = (crop_fg.astype(np.uint8)) * 255
    resized_mask = np.array(Image.fromarray(mask_u8, mode="L").resize((nw, nh), Image.Resampling.BOX), dtype=np.uint8) >= 84

    out_rgba = np.zeros((th, tw, 4), dtype=np.uint8)
    out_rgba[:, :, 0] = 255; out_rgba[:, :, 2] = 255

    ox, oy = (tw - nw) // 2, (th - nh) // 2
    out_rgba[oy : oy + nh, ox : ox + nw, :3][resized_mask] = resized_rgb[resized_mask]
    out_rgba[oy : oy + nh, ox : ox + nw, 3][resized_mask] = 255
    return Image.fromarray(out_rgba, mode="RGBA")


def run_batch(assets_dir: str, out_dir: str, entries: List[Dict[str, object]], tolerance: int, tag: str) -> str:
    os.makedirs(out_dir, exist_ok=True)
    cache: Dict[str, Image.Image] = {}
    manifest_out: List[Dict[str, object]] = []

    for item in entries:
        name = str(item["name"])
        src_name = str(item["source"])
        crop = tuple(int(v) for v in item["crop"])  # type: ignore[arg-type]
        size = tuple(int(v) for v in item["size"])  # type: ignore[arg-type]
        opaque = bool(item.get("opaque", False))
        tint = item.get("tint")

        if src_name == "__procedural__":
            norm_im = build_procedural_fx_16x16(str(tint or "bullet"))
        else:
            src_path = os.path.join(assets_dir, src_name)
            if src_path not in cache:
                cache[src_path] = Image.open(src_path)
            norm_im = normalize_crop(cache[src_path], crop, size, opaque=opaque, tint=str(tint) if tint else None, tolerance=tolerance)  # type: ignore[arg-type]

        out_png = os.path.join(out_dir, f"{name}.png")
        norm_im.save(out_png)
        manifest_out.append({"name": name, "file": out_png, "width": size[0], "height": size[1], "opaque": opaque, "group": str(item.get("group", name))})
        print(f"[normalize_ai_sheet] {src_name} -> {out_png} ({size[0]}x{size[1]})")

    manifest_path = os.path.join(out_dir, f"manifest_{tag}.json")
    with open(manifest_path, "w", encoding="utf-8") as f:
        json.dump(manifest_out, f, indent=2)
    return manifest_path


def main() -> None:
    parser = argparse.ArgumentParser(description="Normalize AI sprite/tile sheets for Neo Geo 16x16 CROM pipeline.")
    parser.add_argument("--assets-dir", default="assets_raw")
    parser.add_argument("--out-dir", default="build/assets_norm")
    parser.add_argument("--preset", choices=("jalon1", "jalon2", "jalon3", "jalon4"), default="jalon4")
    parser.add_argument("--manifest", default=None)
    parser.add_argument("--input", default=None)
    parser.add_argument("--crop", default=None)
    parser.add_argument("--size", default="32x32")
    parser.add_argument("--output", default=None)
    parser.add_argument("--opaque", action="store_true")
    parser.add_argument("--tolerance", type=int, default=24)
    args = parser.parse_args()

    if args.input and args.crop and args.output:
        cx, cy, cw, ch = (int(v) for v in args.crop.split(","))
        tw, th = (int(v) for v in args.size.lower().split("x"))
        res = normalize_crop(Image.open(args.input), (cx, cy, cw, ch), (tw, th), opaque=args.opaque, tolerance=args.tolerance)
        os.makedirs(os.path.dirname(os.path.abspath(args.output)), exist_ok=True)
        res.save(args.output)
        return

    tag = args.preset or "jalon4"
    if args.manifest:
        with open(args.manifest, "r", encoding="utf-8") as f:
            entries = json.load(f)
        tag = "custom"
    elif args.preset == "jalon1":
        entries = JALON1_PRESET
    elif args.preset == "jalon2":
        entries = JALON1_PRESET + JALON2_EXTRA
    elif args.preset == "jalon3":
        entries = JALON1_PRESET + JALON2_EXTRA + JALON3_EXTRA
    else:
        entries = JALON1_PRESET + JALON2_EXTRA + JALON3_EXTRA + JALON4_EXTRA

    manifest_path = run_batch(args.assets_dir, args.out_dir, entries, args.tolerance, tag)
    print(f"[normalize_ai_sheet] Wrote manifest -> {manifest_path}")


if __name__ == "__main__":
    main()
