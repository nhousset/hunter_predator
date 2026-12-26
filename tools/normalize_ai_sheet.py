#!/usr/bin/env python3
"""normalize_ai_sheet.py — Strict Uniform-Scale #FF00FF De-Halo Sprite Slicer for Neo Geo CD.

HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, Masterpiece Edition)
Enforces constant character scale (scale = target_h / H_ref measured ONLY on frame 0 standing
pose, ZERO per-frame fit-to-box!), locks feet at Y=46 and torso at X=24 in 48x48 (3x3 tiles),
fills radar_frame interior with opaque dark radar green, and emits build/debug_sprite_scale_strip.png.
"""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
from typing import Dict, List, Optional, Tuple
import numpy as np
from PIL import Image, ImageDraw

from asset_presets import ALL_SPRITE_PRESETS
from asset_utils import matte_magenta_clean, resolve_raw_asset


def dilate_rgb_into_transparent(rgb: np.ndarray, fg: np.ndarray, passes: int = 5) -> np.ndarray:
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


def apply_hardware_checkerboard_dither(alpha_gray: np.ndarray) -> np.ndarray:
    """Convert semi-translucent regions (canopy, rotor blur, ground shadow) into 1px Neo Geo checkerboard."""
    h, w = alpha_gray.shape
    yy, xx = np.mgrid[0:h, 0:w]
    checker = ((xx + yy) & 1) == 0
    return (alpha_gray >= 196) | ((alpha_gray >= 48) & (alpha_gray < 196) & checker)


def crop_and_matte(
    src_img: Image.Image, crop_xywh: Tuple[int, int, int, int],
    dither_holes: bool = False, keep_shadow: bool = False, name: str = "",
) -> Tuple[np.ndarray, np.ndarray]:
    x, y, w, h = crop_xywh
    sw, sh = src_img.size
    rgb = np.array(
        src_img.convert("RGB").crop((max(0, x), max(0, y), min(sw, x + w), min(sh, y + h))),
        dtype=np.uint8,
    )
    clean_rgb, fg = matte_magenta_clean(
        rgb, preserve_dither_holes=True,
        min_comp_px=(2 if dither_holes else 10),
        strip_mag_shadow=(not keep_shadow),
    )
    if name.startswith("logo_sheen_"):
        # Extract ONLY the white/gold diagonal metallic gleam, never a miniature duplicate logo!
        r, g, b = clean_rgb[:, :, 0].astype(np.int16), clean_rgb[:, :, 1].astype(np.int16), clean_rgb[:, :, 2].astype(np.int16)
        fg = fg & (r >= 220) & (g >= 205) & (b >= 150)
    elif name == "prop_auto_mine":
        # Silhouette-mask circular metallic landmine (strip brown ground inside medallion!)
        ch, cw = fg.shape
        yy, xx = np.mgrid[0:ch, 0:cw]
        nx = (xx - cw * 0.5) / max(1.0, cw * 0.45)
        ny = (yy - ch * 0.54) / max(1.0, ch * 0.40)
        fg = (nx * nx + ny * ny) <= 1.0
    elif name.startswith("prop_"):
        # Strip faint outer JPEG shadow/smoke fringe on destructible hut, heli, jeep & crates
        r, g, b = clean_rgb[:, :, 0].astype(np.int16), clean_rgb[:, :, 1].astype(np.int16), clean_rgb[:, :, 2].astype(np.int16)
        mag_tint = (np.minimum(r, b) - g) >= 14
        fg = fg & (~mag_tint)
    if not fg.any():
        raise RuntimeError(f"{name}: empty foreground after #FF00FF matting for crop {crop_xywh}")
    return clean_rgb, fg


def estimate_torso_center_x(sub_fg: np.ndarray) -> float:
    """Find medial head-to-pelvis axis X, 100% immune to protruding rifle/minigun barrels & forward boots."""
    bh, bw = sub_fg.shape
    y0, y1 = int(bh * 0.05), max(int(bh * 0.05) + 4, int(bh * 0.70))
    col_fill = sub_fg[y0:y1, :].sum(axis=0)
    peak = int(col_fill.max()) if bw > 0 else 0
    if peak >= 4:
        thresh = max(3, int(peak * 0.66))
        mask = col_fill >= thresh
        # Select longest contiguous dense horizontal run (the head-torso-pelvis trunk)
        best_len, best_mid, cur_start = 0, float(bw * 0.5), -1
        for x in range(bw + 1):
            if x < bw and bool(mask[x]):
                if cur_start < 0:
                    cur_start = x
            elif cur_start >= 0:
                run_len = x - cur_start
                if run_len > best_len:
                    best_len = run_len
                    best_mid = 0.5 * (cur_start + x - 1)
                cur_start = -1
        if best_len >= 2:
            return best_mid
    ys, xs = np.where(sub_fg)
    return float(np.median(xs))


def build_opaque_radar_frame(clean_rgb: np.ndarray, fg: np.ndarray) -> Image.Image:
    """64x48 Tactical Radar Frame with 100% opaque dark radar screen inside 56x36 bezel."""
    ys, xs = np.where(fg)
    sub_rgb = clean_rgb[int(ys.min()):int(ys.max()) + 1, int(xs.min()):int(xs.max()) + 1]
    sub_fg = fg[int(ys.min()):int(ys.max()) + 1, int(xs.min()):int(xs.max()) + 1]
    bled = dilate_rgb_into_transparent(sub_rgb, sub_fg, passes=4)
    res_rgb = np.array(Image.fromarray(bled, "RGB").resize((64, 48), Image.Resampling.BOX), dtype=np.uint8)
    res_fg = np.array(Image.fromarray((sub_fg.astype(np.uint8)) * 255, "L").resize((64, 48), Image.Resampling.BOX), dtype=np.uint8) >= 84

    out = np.zeros((48, 64, 4), dtype=np.uint8)
    out[:, :, 0], out[:, :, 2] = 255, 255

    # 1. Fill interior 56x36 window (x=4..59, y=6..41) with opaque dark tactical radar green
    out[5:43, 4:60, :3] = [6, 18, 10]
    out[5:43, 4:60, 3] = 255
    for gx in (18, 32, 46):
        out[6:42, gx, :3] = [13, 36, 20]
    for gy in (15, 24, 33):
        out[gy, 5:59, :3] = [13, 36, 20]
    out[6:42, 32:34, :3] = [2, 6, 4]
    out[6:42, 31, :3] = [18, 46, 26]
    out[6:42, 34, :3] = [18, 46, 26]

    # 2. Composite riveted steel bezel on top (corners outside bezel stay index 0 transparent!)
    exact_m = (res_rgb[:, :, 0] == 255) & (res_rgb[:, :, 1] == 0) & (res_rgb[:, :, 2] == 255)
    res_rgb[exact_m, 2] = 254
    out[res_fg, :3] = res_rgb[res_fg]
    out[res_fg, 3] = 255
    return Image.fromarray(out, mode="RGBA")


def normalize_hd_crop(
    src_img: Image.Image, crop_xywh: Tuple[int, int, int, int], target_wh: Tuple[int, int],
    opaque: bool = False, dither_holes: bool = False, name: str = "",
    fixed_scale: Optional[float] = None, foot_y: int = 46,
) -> Image.Image:
    tw, th = target_wh
    if (tw % 16) != 0 or (th % 16) != 0:
        raise ValueError(f"{name}: target size {tw}x{th} must be a multiple of 16")

    if opaque:
        x, y, w, h = crop_xywh
        sw, sh = src_img.size
        rgb = np.array(src_img.convert("RGB").crop((max(0, x), max(0, y), min(sw, x + w), min(sh, y + h))), dtype=np.uint8)
        clean_p, fg_p = matte_magenta_clean(rgb, preserve_dither_holes=False, min_comp_px=8)
        bg_box = np.full_like(clean_p, [20, 30, 24])
        bg_box[fg_p] = clean_p[fg_p]
        arr_out = np.array(Image.fromarray(bg_box, "RGB").resize((tw, th), Image.Resampling.LANCZOS), dtype=np.uint8)
        if "_port" in name:
            arr_out[0, :] = arr_out[-1, :] = arr_out[:, 0] = arr_out[:, -1] = [104, 114, 74]
            arr_out[1, 1:-1] = arr_out[1:-1, 1] = [12, 16, 14]
        arr_out[(arr_out[:, :, 0] == 255) & (arr_out[:, :, 1] == 0) & (arr_out[:, :, 2] == 255), 2] = 254
        rgba = np.zeros((th, tw, 4), dtype=np.uint8)
        rgba[:, :, :3], rgba[:, :, 3] = arr_out, 255
        return Image.fromarray(rgba, mode="RGBA")

    keep_sh = name.startswith(("huey_shadow_", "predator_cloak"))
    clean_rgb, fg = crop_and_matte(src_img, crop_xywh, dither_holes=dither_holes, keep_shadow=keep_sh, name=name)
    if name == "radar_frame":
        return build_opaque_radar_frame(clean_rgb, fg)

    ys, xs = np.where(fg)
    bx0, bx1, by0, by1 = int(xs.min()), int(xs.max()) + 1, int(ys.min()), int(ys.max()) + 1
    bw, bh = bx1 - bx0, by1 - by0
    sub_rgb, sub_fg = clean_rgb[by0:by1, bx0:bx1], fg[by0:by1, bx0:bx1]

    if fixed_scale is not None:
        scale = fixed_scale
        nw = max(1, int(round(bw * scale)))
        nh = max(1, int(round(bh * scale)))
    else:
        scale = min(tw / float(bw), th / float(bh))
        nw = max(1, min(tw, int(round(bw * scale))))
        nh = max(1, min(th, int(round(bh * scale))))

    bled_rgb = dilate_rgb_into_transparent(sub_rgb, sub_fg, passes=4)
    resized_rgb = np.array(Image.fromarray(bled_rgb, "RGB").resize((nw, nh), Image.Resampling.BOX), dtype=np.uint8)
    alpha_gray = np.array(Image.fromarray((sub_fg.astype(np.uint8)) * 255, "L").resize((nw, nh), Image.Resampling.BOX), dtype=np.uint8)

    if dither_holes:
        resized_mask = apply_hardware_checkerboard_dither(alpha_gray)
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
        # Tight silhouette threshold on props & characters so 2-frame white hit-flash has ZERO outer halo!
        alpha_cut = 148 if name.startswith("prop_") else (120 if (fixed_scale is not None) else 92)
        resized_mask = alpha_gray >= alpha_cut

    if fixed_scale is not None:
        # Surgical medial head-pelvis alignment at X = tw // 2 (24) & boots at Y = foot_y (46) — NEVER shifted by gun barrel!
        torso_cx = estimate_torso_center_x(sub_fg) * scale
        ox = int(round((tw * 0.5) - torso_cx))
        oy = (foot_y + 1) - nh
    else:
        ox = (tw - nw) // 2
        oy = (th - nh) if name.startswith("palm_") else ((th - nh) // 2)

    out_rgba = np.zeros((th, tw, 4), dtype=np.uint8)
    out_rgba[:, :, 0], out_rgba[:, :, 2] = 255, 255
    resized_rgb[(resized_rgb[:, :, 0] == 255) & (resized_rgb[:, :, 1] == 0) & (resized_rgb[:, :, 2] == 255), 2] = 254

    sx0, sy0 = max(0, -ox), max(0, -oy)
    dx0, dy0 = max(0, ox), max(0, oy)
    cw, ch = min(nw - sx0, tw - dx0), min(nh - sy0, th - dy0)
    if cw > 0 and ch > 0:
        m_sub = resized_mask[sy0:sy0 + ch, sx0:sx0 + cw]
        c_sub = resized_rgb[sy0:sy0 + ch, sx0:sx0 + cw]
        out_rgba[dy0:dy0 + ch, dx0:dx0 + cw, :3][m_sub] = c_sub[m_sub]
        out_rgba[dy0:dy0 + ch, dx0:dx0 + cw, 3][m_sub] = 255
    return Image.fromarray(out_rgba, mode="RGBA")


def emit_8way_torso_alignment_debug(out_png: Path, norm_dir: str) -> None:
    """Emit build/debug_8way_torse_alignment.png: 8 Dutch directions + overlay proving X=24 & Y=46 invariance."""
    dirs = [
        ("0:N",  "d8_dutch_n_0",  False), ("1:NE", "d8_dutch_ne_0", False),
        ("2:E",  "d8_dutch_e_0",  False), ("3:SE", "d8_dutch_se_0", False),
        ("4:S",  "d8_dutch_s_0",  False), ("5:SW", "d8_dutch_se_0", True),
        ("6:W",  "d8_dutch_e_0",  True),  ("7:NW", "d8_dutch_ne_0", True),
    ]
    cell_w, pad = 56, 10
    canvas = Image.new("RGB", (pad + 9 * cell_w + 8, 136), (20, 28, 18))
    draw = ImageDraw.Draw(canvas)
    overlay = np.zeros((48, 48, 3), dtype=np.int32)
    ov_cnt = np.zeros((48, 48), dtype=np.int32)

    for idx, (_lbl, sname, hflip) in enumerate(dirs):
        arr = np.array(Image.open(os.path.join(norm_dir, f"{sname}.png")).convert("RGBA"), dtype=np.uint8)
        if hflip:
            arr = arr[:, ::-1, :]
        fg = arr[:, :, 3] >= 128
        trunk_c = estimate_torso_center_x(fg)
        assert abs(trunk_c - 23.5) <= 2.0, f"Torso center drift on {_lbl} ({sname} flip={hflip}): {trunk_c:.1f} != 24!"
        overlay[fg] += arr[fg, :3].astype(np.int32)
        ov_cnt[fg] += 1
        for row_i, flip_test in ((0, False), (1, True)):
            x0, y0 = pad + idx * cell_w, 8 + row_i * 62
            sub = arr[:, ::-1, :] if flip_test else arr
            draw.rectangle([x0, y0, x0 + 47, y0 + 47], outline=(46, 62, 42))
            for py in range(48):
                for px in range(48):
                    if sub[py, px, 3] >= 128:
                        canvas.putpixel((x0 + px, y0 + py), tuple(int(v) for v in sub[py, px, :3]))
            draw.line([(x0, y0 + 46), (x0 + 47, y0 + 46)], fill=(235, 36, 36))
            draw.line([(x0 + 24, y0), (x0 + 24, y0 + 47)], fill=(235, 36, 36))

    # Column 8: Superposed 8-direction composite + H-Flip mirror overlay at X=24, Y=46
    for row_i in (0, 1):
        x0, y0 = pad + 8 * cell_w, 8 + row_i * 62
        draw.rectangle([x0, y0, x0 + 47, y0 + 47], outline=(90, 120, 76))
        for py in range(48):
            for px in range(48):
                if ov_cnt[py, px] > 0:
                    rgb_m = overlay[py, px] // ov_cnt[py, px]
                    canvas.putpixel((x0 + px, y0 + py), (int(rgb_m[0]), int(rgb_m[1]), int(rgb_m[2])))
        draw.line([(x0, y0 + 46), (x0 + 47, y0 + 46)], fill=(255, 40, 40))
        draw.line([(x0 + 24, y0), (x0 + 24, y0 + 47)], fill=(255, 40, 40))
    out_png.parent.mkdir(parents=True, exist_ok=True)
    canvas.save(out_png)


def emit_and_verify_scale_strip(out_png: Path, norm_dir: str) -> None:
    """Render build/debug_sprite_scale_strip.png & build/debug_8way_torse_alignment.png."""
    emit_8way_torso_alignment_debug(out_png.parent / "debug_8way_torse_alignment.png", norm_dir)
    rows = [
        ("DUTCH 8W (40px)", 40, ["d8_dutch_s_0", "d8_dutch_se_0", "d8_dutch_e_0", "d8_dutch_e_2", "d8_dutch_e_4", "d8_dutch_ne_0", "d8_dutch_n_0", "d8_dutch_rg_e", "d8_dutch_roll_2"]),
        ("ROLLS 6F (40px)", 40, ["d8_dutch_roll_0", "d8_dutch_roll_1", "d8_dutch_roll_2", "d8_dutch_roll_3", "d8_dutch_roll_4", "d8_dutch_roll_5", "d8_blain_roll_1", "d8_blain_roll_3", "d8_blain_roll_5"]),
        ("BLAIN 8W (40px)", 40, ["d8_blain_s_0", "d8_blain_s_1", "d8_blain_se_0", "d8_blain_se_1", "d8_blain_e_0", "d8_blain_e_1", "d8_blain_n_0", "d8_blain_n_1", "d8_blain_hit_0"]),
        ("BILLY/DIL (40px)",40, ["d8_billy_s_0", "d8_billy_e_0", "d8_billy_ne_0", "d8_billy_n_0", "d8_dillon_s_0", "d8_dillon_se_0", "d8_dillon_e_0", "d8_dillon_e_2", "billy_mach_0"]),
        ("PRED 8W (44px)",  44, ["d8_pred_s_0", "d8_pred_se_0", "d8_pred_e_0", "d8_pred_e_1", "d8_pred_e_3", "d8_pred_e_5", "d8_pred_n_0", "predator_shoot0", "predator_shoot1"]),
        ("NONLA 8W (40px)", 40, ["d8_nonla_s_0", "d8_nonla_se_0", "d8_nonla_e_0", "d8_nonla_e_1", "d8_nonla_e_3", "d8_nonla_e_5", "d8_nonla_n_0", "viet_reg_0", "villager_0"]),
    ]
    cell_w, row_h, left_pad = 56, 60, 12
    strip = Image.new("RGB", (left_pad + 9 * cell_w + 8, len(rows) * row_h + 12), (22, 30, 20))
    draw = ImageDraw.Draw(strip)

    for r_idx, (rlabel, exp_h, names) in enumerate(rows):
        y_top = 6 + r_idx * row_h
        y_foot = y_top + 46
        y_head = y_foot - exp_h + 1
        draw.line([(0, y_head), (strip.width - 1, y_head)], fill=(40, 130, 140))
        draw.line([(0, y_foot), (strip.width - 1, y_foot)], fill=(235, 36, 36))

        upright_heights: List[int] = []
        for c_idx, sname in enumerate(names):
            im = Image.open(os.path.join(norm_dir, f"{sname}.png")).convert("RGBA")
            arr = np.array(im, dtype=np.uint8)
            ys, _ = np.where(arr[:, :, 3] >= 128)
            assert len(ys) > 0, f"{sname}: empty normalized sprite"
            bot_y, h_px = int(ys.max()), int(ys.max() - ys.min() + 1)
            assert abs(bot_y - 46) <= 1, f"{sname}: foot Y={bot_y} != 46!"
            if not any(k in sname for k in ("roll", "mach", "slash", "hit", "pred")):
                upright_heights.append(h_px)
                assert abs(h_px - exp_h) <= 4, f"{sname}: height {h_px}px deviated from {exp_h}px!"

            x0 = left_pad + c_idx * cell_w
            draw.rectangle([x0, y_top, x0 + 47, y_top + 47], outline=(44, 58, 40))
            draw.line([(x0 + 24, y_top), (x0 + 24, y_top + 47)], fill=(36, 48, 34))
            for py in range(48):
                for px in range(48):
                    if arr[py, px, 3] >= 128:
                        strip.putpixel((x0 + px, y_top + py), tuple(int(v) for v in arr[py, px, :3]))

        if upright_heights:
            spread = max(upright_heights) - min(upright_heights)
            assert spread <= 6, f"{rlabel}: body height variation {spread}px > 6px ({upright_heights})!"

    out_png.parent.mkdir(parents=True, exist_ok=True)
    strip.save(out_png)
    print(f"[normalize_ai_sheet] Verified X=24 torso alignment & uniform scale -> {out_png}")


def run_batch(assets_dir: str, out_dir: str, entries: List[Dict[str, object]], debug_strip: Path) -> str:
    os.makedirs(out_dir, exist_ok=True)
    cache: Dict[str, Image.Image] = {}
    group_scales: Dict[str, float] = {}

    # Pass 1: Measure H_ref ONLY on standing reference pose (frame 0) of each character group
    for item in entries:
        sgroup = str(item.get("scale_group", ""))
        if not sgroup or not bool(item.get("is_ref", False)):
            continue
        src_stem = str(item["source"])
        if src_stem not in cache:
            cache[src_stem] = Image.open(resolve_raw_asset(assets_dir, src_stem))
        crop = tuple(int(v) for v in item["crop"])  # type: ignore[arg-type]
        keep_sh = str(item["name"]).startswith(("huey_shadow_", "predator_cloak"))
        _, fg = crop_and_matte(cache[src_stem], crop, keep_shadow=keep_sh, name=str(item["name"]))
        ys = np.where(fg)[0]
        h_ref = int(ys.max() - ys.min() + 1)
        group_scales[sgroup] = float(item["target_h"]) / float(h_ref)  # type: ignore[arg-type]

    # Pass 2: Extract all sprites using exact group_scales[sgroup]
    manifest_out: List[Dict[str, object]] = []
    for item in entries:
        name = str(item["name"])
        src_stem = str(item["source"])
        crop = tuple(int(v) for v in item["crop"])  # type: ignore[arg-type]
        size = tuple(int(v) for v in item["size"])  # type: ignore[arg-type]
        opaque = bool(item.get("opaque", False))
        dither_holes = bool(item.get("dither_holes", False))
        multi_pal = bool(item.get("multi_pal", False))
        sgroup = str(item.get("scale_group", ""))
        fscale = group_scales[sgroup] if sgroup else None
        foot_y = int(item.get("foot_y", 46))  # type: ignore[arg-type]

        if src_stem not in cache:
            cache[src_stem] = Image.open(resolve_raw_asset(assets_dir, src_stem))

        norm_im = normalize_hd_crop(
            cache[src_stem], crop, size, opaque=opaque, dither_holes=dither_holes,
            name=name, fixed_scale=fscale, foot_y=foot_y,  # type: ignore[arg-type]
        )
        out_png = os.path.join(out_dir, f"{name}.png")
        norm_im.save(out_png)
        manifest_out.append({
            "name": name, "file": out_png, "logical_w": size[0], "logical_h": size[1],
            "opaque": opaque, "multi_pal": multi_pal, "group": str(item.get("group", name)),
        })

    emit_and_verify_scale_strip(debug_strip, out_dir)
    manifest_path = os.path.join(out_dir, "manifest_sprites.json")
    with open(manifest_path, "w", encoding="utf-8") as f:
        json.dump(manifest_out, f, indent=2)
    print(f"[normalize_ai_sheet] Extracted {len(manifest_out)} uniform-scale HD sprites -> {manifest_path}")
    return manifest_path


def main() -> None:
    parser = argparse.ArgumentParser(description="Extract HD #FF00FF Neo Geo sprites with uniform scale.")
    parser.add_argument("--assets-dir", default="assets_raw")
    parser.add_argument("--out-dir", default="build/assets_norm")
    parser.add_argument("--debug-strip", type=Path, default=Path("build/debug_sprite_scale_strip.png"))
    args = parser.parse_args()
    run_batch(args.assets_dir, args.out_dir, ALL_SPRITE_PRESETS, args.debug_strip)


if __name__ == "__main__":
    main()
