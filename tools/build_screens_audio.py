#!/usr/bin/env python3
"""build_screens_audio.py — Multi-Palette 4:3 Screens, Biome Mosaics, Traps & YM2610 ADPCM-A SFX."""

from __future__ import annotations

import argparse, json, os
from typing import Dict, List, Tuple
import numpy as np
from PIL import Image, ImageEnhance

from asset_utils import resolve_raw_asset
from build_adpcma_sfx import build_vrom_and_inc


def to_safe_rgba(rgb_im: Image.Image) -> Image.Image:
    arr = np.array(rgb_im.convert("RGBA"), dtype=np.uint8)
    mag = (arr[:, :, 0] == 255) & (arr[:, :, 1] == 0) & (arr[:, :, 2] == 255)
    arr[mag, 2] = 254
    arr[:, :, 3] = 255
    return Image.fromarray(arr, mode="RGBA")


def resize_crisp(img: Image.Image, w: int, h: int, contrast: float = 1.06) -> Image.Image:
    sub = img.convert("RGB")
    if contrast != 1.0:
        sub = ImageEnhance.Contrast(sub).enhance(contrast)
    return to_safe_rgba(sub.resize((w, h), Image.Resampling.LANCZOS))


def save_multi_slices(
    panel_rgba: Image.Image, out_dir: str, prefix: str, slice_widths: List[int],
    pal_slots: List[int] | None = None,
) -> List[Dict[str, object]]:
    entries: List[Dict[str, object]] = []
    x_off, h = 0, panel_rgba.height
    for idx, sw in enumerate(slice_widths):
        part = panel_rgba.crop((x_off, 0, x_off + sw, h))
        x_off += sw
        name = f"{prefix}_{idx}"
        fpath = os.path.join(out_dir, f"{name}.png")
        part.save(fpath)
        entry: Dict[str, object] = {"name": name, "file": fpath, "logical_w": sw, "logical_h": h, "opaque": True}
        if pal_slots is not None:
            ps = pal_slots[idx]
            entry.update({"group": f"grp_{prefix}_{ps}", "palette_slot": ps, "multi_pal": False})
        else:
            entry.update({"group": f"mpal_{prefix}", "multi_pal": True})
        entries.append(entry)
    return entries


def save_asset(rgba: Image.Image, out_dir: str, name: str, group: str,
               pal_slot: int | None = None, multi_pal: bool = False, opaque: bool = True) -> Dict[str, object]:
    fpath = os.path.join(out_dir, f"{name}.png")
    rgba.save(fpath)
    d: Dict[str, object] = {
        "name": name, "file": fpath, "group": group,
        "logical_w": rgba.width, "logical_h": rgba.height,
        "opaque": opaque, "multi_pal": multi_pal,
    }
    if pal_slot is not None:
        d["palette_slot"] = pal_slot
    return d


def build_howtoplay_overlays(htp_320: Image.Image, out_dir: str) -> List[Dict[str, object]]:
    arr = np.array(htp_320.convert("RGB"), dtype=np.uint8)
    out: List[Dict[str, object]] = []
    st_base = arr[126:158, 24:72].copy()
    r, g, b = st_base[:, :, 0].astype(np.int16), st_base[:, :, 1].astype(np.int16), st_base[:, :, 2].astype(np.int16)
    yy, xx = np.mgrid[0:32, 0:48]
    red_knob = (yy <= 16) & ((r > g + 35) | ((yy <= 14) & (r < 65) & (g < 65) & (b < 65) & ((xx - 23) ** 2 + (yy - 6) ** 2 <= 95)))
    bg_white = np.median(st_base[2:12, 0:4], axis=(0, 1)).astype(np.uint8)

    tilts = [
        ("htp_stick_left",  -4,  0, (slice(18, 28), slice( 3, 13))),
        ("htp_stick_up",     0, -2, (slice(12, 19), slice(18, 29))),
        ("htp_stick_right",  4,  0, (slice(18, 28), slice(34, 45))),
        ("htp_stick_down",   0,  3, (slice(26, 32), slice(18, 29))),
    ]
    for tname, dx, dy, (ay, ax) in tilts:
        frame = st_base.copy()
        frame[red_knob] = bg_white
        sub_a = frame[ay, ax]
        sub_a[sub_a.mean(axis=2) < 175] = [235, 38, 24]
        frame[ay, ax] = sub_a
        for py, px in zip(*np.where(red_knob)):
            if 0 <= py + dy < 32 and 0 <= px + dx < 48:
                frame[py + dy, px + dx] = st_base[py, px]
        out.append(save_asset(to_safe_rgba(Image.fromarray(frame, "RGB")), out_dir, tname, "htp_stick_ov", 81))

    btn_specs = [
        ("a",  84,  80, 135, 82, 85, (255, 212, 52), lambda rr, gg, bb: (rr > 105) & (gg < 90)),
        ("b", 140, 136, 192, 83, 86, (255, 232, 64), lambda rr, gg, bb: (rr > 110) & (gg > 95) & (bb < 110)),
        ("c", 196, 192, 248, 84, 87, (148, 255, 96), lambda rr, gg, bb: (gg > 100) & (rr < 105)),
    ]
    for tag, bx, cx0, cx1, btn_slot, hi_slot, glow_bg, cap_fn in btn_specs:
        cell = arr[120:152, bx : bx + 48].copy()
        cr, cg, cb = cell[:, :, 0].astype(np.int16), cell[:, :, 1].astype(np.int16), cell[:, :, 2].astype(np.int16)
        byy, bxx = np.mgrid[0:32, 0:48]
        in_oval = (((bxx - 24) ** 2) / 420.0 + ((byy - 16) ** 2) / 210.0) <= 1.0
        cap_mask = in_oval & (cap_fn(cr, cg, cb) | (in_oval & (byy >= 4) & (byy <= 23) & (cr < 70) & (cg < 70) & (cb < 70)))
        pressed = cell.copy()
        pressed[cap_mask & (byy < 7)] = np.median(cell[0:3, 0:4], axis=(0, 1)).astype(np.uint8)
        for py, px in zip(*np.where(cap_mask)):
            if py + 2 < 30:
                pressed[py + 2, px] = np.clip(cell[py, px].astype(np.int16) + 22, 0, 255).astype(np.uint8)
        out.append(save_asset(to_safe_rgba(Image.fromarray(pressed, "RGB")), out_dir, f"htp_btn_{tag}_down", f"htp_btn_{tag}", btn_slot))

        sx0 = (cx0 // 16) * 16
        for part_name, py0, y_in0, y_in1 in ((f"htp_hi_{tag}_top", 88, 93, 115), (f"htp_hi_{tag}_bot", 176, 180, 203)):
            rgba_hi = np.zeros((32, 64, 4), dtype=np.uint8)
            rgba_hi[:, :, 0] = 255
            rgba_hi[:, :, 2] = 255
            for yy_abs in range(y_in0, y_in1):
                for xx_abs in range(cx0 + 1, min(cx1, sx0 + 64)):
                    is_b = yy_abs in (y_in0, y_in1 - 1) or xx_abs in (cx0 + 1, cx1 - 1)
                    hi_rgb = [255, 255, 240] if is_b else ([16, 12, 8] if arr[yy_abs, xx_abs].mean() < 92 else list(glow_bg))
                    rgba_hi[yy_abs - py0, xx_abs - sx0] = (*hi_rgb, 255)
            out.append(save_asset(Image.fromarray(rgba_hi, "RGBA"), out_dir, part_name, f"htp_hi_{tag}", hi_slot, opaque=False))

    out.append(save_asset(to_safe_rgba(Image.fromarray(arr[208:224, 64:256].copy(), "RGB")), out_dir, "htp_prompt_fr", "htp_prompt", 80))
    return out


def clean_pause_and_ui_screens(assets_dir: str) -> Tuple[Image.Image, Image.Image, Image.Image, Image.Image]:
    upg = np.array(Image.open(resolve_raw_asset(assets_dir, "hd_collected_upgrades")).convert("RGB").resize((320, 224), Image.Resampling.LANCZOS), dtype=np.uint8)
    locked_tile = upg[149:189, 92:157].copy()
    for ry in (62, 105, 149):
        for cx in (24, 92, 160, 228):
            upg[ry : ry + 40, cx : cx + 65] = locked_tile
    upg[11:51, 18:62] = [18, 26, 24]
    upg[29:42, 270:306] = [26, 32, 34]
    upg[198:211, 27:58] = [30, 34, 28]

    hs = np.array(Image.open(resolve_raw_asset(assets_dir, "hd_highscore_screen")).convert("RGB").resize((320, 224), Image.Resampling.LANCZOS), dtype=np.uint8)
    for idx, y0 in enumerate((77, 98, 118, 139, 159)):
        hs[y0 : y0 + 19, 22:298] = [42, 46, 34] if (idx % 2 == 0) else [34, 38, 28]
        hs[y0 + 19 : y0 + 20, 22:298] = [62, 66, 50]
    hs[180:198, 102:218] = [48, 52, 40]

    dr = np.array(Image.open(resolve_raw_asset(assets_dir, "hd_drop_cards_screen")).convert("RGB").resize((320, 224), Image.Resampling.LANCZOS), dtype=np.uint8)
    dr[29:43, 274:308] = [26, 30, 24]
    for cx0 in (24, 121, 218):
        dr[75:87, cx0 : cx0 + 78] = [32, 30, 26]
        dr[90:138, cx0 + 3 : cx0 + 75] = [20, 24, 20]
        dr[142:173, cx0 : cx0 + 78] = [28, 30, 26]
    dr[198:217, 98:222] = [38, 42, 34]

    try:
        hq_im = resize_crisp(Image.open(resolve_raw_asset(assets_dir, "hd_hq_screen")), 320, 224, contrast=1.04)
    except FileNotFoundError:
        hq = upg.copy()
        hq[6:54, 72:246] = [56, 60, 48]
        hq[8:52, 74:244] = [44, 48, 38]
        hq[58:192, 18:302] = [24, 28, 22]
        hq[195:213, 20:300] = [30, 34, 26]
        hq_im = to_safe_rgba(Image.fromarray(hq, "RGB"))

    return (
        to_safe_rgba(Image.fromarray(upg, "RGB")),
        to_safe_rgba(Image.fromarray(hs, "RGB")),
        to_safe_rgba(Image.fromarray(dr, "RGB")),
        hq_im,
    )


def make_soft_decal_32(src_im: Image.Image, box: Tuple[int, int, int, int], contrast: float = 0.85) -> Image.Image:
    sub = ImageEnhance.Contrast(src_im.crop((box[0], box[1], box[0] + box[2], box[1] + box[3])).convert("RGB")).enhance(contrast)
    arr = np.array(sub.resize((32, 32), Image.Resampling.LANCZOS), dtype=np.uint8)
    yy, xx = np.mgrid[0:32, 0:32]
    dist2 = ((xx - 15.5) ** 2 + (yy - 15.5) ** 2) / 210.0
    chk = ((xx + yy) & 1) == 0
    fg = (dist2 <= 0.72) | ((dist2 <= 1.0) & chk)
    rgba = np.zeros((32, 32, 4), dtype=np.uint8)
    rgba[:, :, 0], rgba[:, :, 2] = 255, 255
    mag = (arr[:, :, 0] == 255) & (arr[:, :, 1] == 0) & (arr[:, :, 2] == 255)
    arr[mag, 2] = 254
    rgba[fg, :3] = arr[fg]
    rgba[fg, 3] = 255
    return Image.fromarray(rgba, mode="RGBA")


def build_biomes_and_traps(assets_dir: str, norm_dir: str) -> List[Dict[str, object]]:
    from asset_utils import matte_magenta_clean
    out: List[Dict[str, object]] = []
    bio = Image.open(resolve_raw_asset(assets_dir, "hd_jungle_biomes")).convert("RGB")
    clf = Image.open(resolve_raw_asset(assets_dir, "hd_cliffs_ravine_bridges")).convert("RGB")

    # Coherent 64x64 Cliff & Ravine Blocks (replaces 16x16 barcode walls)
    block_specs = [
        ("cliff_block_64", clf, ( 30, 120, 130, 125), True),
        ("cliff_top_64",   clf, ( 30,  22, 130, 145), False),
        ("cliff_vine_64",  clf, (725,  55, 118, 128), True),
        ("rav_left_64",    clf, (425, 315, 115, 140), False),
        ("rav_right_64",   clf, (580, 315, 115, 140), False),
        ("rav_abyss_64",   clf, (256, 320, 112, 128), True),
    ]
    for bname, src_im, (x, y, w, h), is_opq in block_specs:
        sub = np.array(src_im.crop((x, y, x + w, y + h)), dtype=np.uint8)
        if is_opq:
            mag = (np.minimum(sub[:, :, 0].astype(np.int16), sub[:, :, 2].astype(np.int16)) - sub[:, :, 1].astype(np.int16)) > 48
            sub[mag] = [18, 22, 16]
            im_out = resize_crisp(Image.fromarray(sub, "RGB"), 64, 64, 1.06)
        else:
            clean_rgb, fg = matte_magenta_clean(sub, preserve_dither_holes=False, min_comp_px=8)
            rgb_64 = np.array(Image.fromarray(clean_rgb, "RGB").resize((64, 64), Image.Resampling.BOX), dtype=np.uint8)
            fg_64 = np.array(Image.fromarray((fg.astype(np.uint8)) * 255, "L").resize((64, 64), Image.Resampling.BOX), dtype=np.uint8) >= 96
            rgba = np.zeros((64, 64, 4), dtype=np.uint8)
            rgba[:, :, 0], rgba[:, :, 2] = 255, 255
            rgba[fg_64, :3], rgba[fg_64, 3] = rgb_64[fg_64], 255
            im_out = Image.fromarray(rgba, mode="RGBA")
        out.append(save_asset(im_out, norm_dir, bname, "mpal_biomes", multi_pal=True, opaque=is_opq))

    # Sparse low-contrast 32x32 ground tufts & mud/water decals
    out.append(save_asset(make_soft_decal_32(bio, ( 48, 180, 96, 96), 0.80), norm_dir, "ground_tuft_32", "mpal_biomes", multi_pal=True, opaque=False))
    out.append(save_asset(make_soft_decal_32(bio, (180, 290, 96, 96), 0.95), norm_dir, "mud_patch_32",   "mpal_biomes", multi_pal=True, opaque=False))
    out.append(save_asset(make_soft_decal_32(bio, (680, 120, 96, 96), 1.05), norm_dir, "water_patch_32", "mpal_biomes", multi_pal=True, opaque=False))

    trp = Image.open(resolve_raw_asset(assets_dir, "traps_boss", ("hd_jungle_biomes",))).convert("RGB")
    for st, box in enumerate(((88, 164, 142, 34), (352, 174, 148, 36), (78, 340, 162, 76), (348, 344, 156, 68))):
        tex = np.array(trp.crop((box[0], box[1], box[0] + box[2], box[1] + box[3])).resize((60, 20), Image.Resampling.LANCZOS), dtype=np.uint8)
        rgba = np.zeros((32, 64, 4), dtype=np.uint8)
        rgba[:, :, 0], rgba[:, :, 2] = 255, 255
        yb, tilt = (5, 9, 13, 14)[st], (0, 4, 0, 2)[st]
        for rx in (12, 13, 50, 51):
            for ry in range(0, yb if st <= 1 else 4):
                rgba[ry, rx] = (198, 166, 96, 255)
        for ly in range(15):
            for lx in range(2, 58):
                oy = min(31, yb + ly + (lx * tilt) // 60)
                px = tex[min(19, ly + 2), lx]
                rgba[oy, 2 + lx] = (30, 20, 12, 255) if ly in (0, 14) else (int(px[0]), int(px[1]), int(px[2]), 255)
        out.append(save_asset(Image.fromarray(rgba, "RGBA"), norm_dir, f"trap_log_{st}", "palm_dmg", opaque=False))

    punji = resize_crisp(bio.crop((856, 694, 990, 804)), 32, 32, contrast=1.10)
    barrel_crop = np.array(bio.crop((198, 728, 266, 814)).resize((16, 16), Image.Resampling.LANCZOS), dtype=np.uint8)
    b_rgba = np.zeros((16, 16, 4), dtype=np.uint8)
    b_rgba[:, :, 0], b_rgba[:, :, 2] = 255, 255
    yy, xx = np.mgrid[0:16, 0:16]
    b_fg = (xx >= 3) & (xx <= 12) & (yy >= 1) & (yy <= 14)
    b_rgba[b_fg, :3], b_rgba[b_fg, 3] = barrel_crop[b_fg], 255
    out.append(save_asset(punji, norm_dir, "trap_punji", "palm_dmg", opaque=True))
    out.append(save_asset(Image.fromarray(b_rgba, "RGBA"), norm_dir, "trap_barrel", "fx_laser", opaque=False))
    out.append(save_asset(Image.fromarray(b_rgba, "RGBA"), norm_dir, "trap_lever", "roul_gold", opaque=False))
    return out


def build_screen_manifest(assets_dir: str, norm_dir: str, base_manifest: str, out_manifest: str) -> None:
    with open(base_manifest, "r", encoding="utf-8") as f:
        manifest: List[Dict[str, object]] = json.load(f)

    title_im = resize_crisp(Image.open(resolve_raw_asset(assets_dir, "hd_title_screen")), 320, 224, contrast=1.05)
    t_arr = np.array(title_im.convert("RGB"), dtype=np.uint8)
    water_mask = to_safe_rgba(Image.fromarray(t_arr[178:194, 88:232].copy(), "RGB"))
    manifest.extend(save_multi_slices(title_im, norm_dir, "ui_title", [64, 64, 64, 64, 64]))
    manifest.append(save_asset(water_mask, norm_dir, "ui_title_blink_mask", "mpal_ui_title", multi_pal=True))

    for scr_key, raw_name in (
        ("ui_splash",       "hd_splash_studios"),
        ("ui_title_bg",     "hd_title_bg_clean"),
        ("ui_select",       "hd_select_commando"),
        ("ui_controls",     "hd_controls_screen"),
        ("ui_mission_goal", "hd_mission_goal"),
    ):
        scr_im = resize_crisp(Image.open(resolve_raw_asset(assets_dir, raw_name)), 320, 224, contrast=1.05)
        manifest.extend(save_multi_slices(scr_im, norm_dir, scr_key, [64, 64, 64, 64, 64]))

    htp_raw = Image.open(resolve_raw_asset(assets_dir, "howtoplay_screen")).convert("RGB")
    htp_320 = htp_raw.resize((640, 448), Image.Resampling.BILINEAR).resize((320, 224), Image.Resampling.NEAREST)
    overlays = build_howtoplay_overlays(htp_320, norm_dir)
    htp_base_arr = np.array(htp_320, dtype=np.uint8)
    htp_base_arr[208:217, 72:245] = [18, 18, 4]
    htp_base = to_safe_rgba(Image.fromarray(htp_base_arr, mode="RGB"))
    manifest.extend(save_multi_slices(htp_base.crop((0, 0, 320, 80)), norm_dir, "ui_htp_top", [96, 128, 96]))
    manifest.extend(save_multi_slices(htp_base.crop((0, 80, 320, 224)), norm_dir, "ui_htp_col", [80, 64, 48, 64, 64], [75, 76, 77, 78, 79]))
    manifest.extend(overlays)

    upg_im, hs_im, dr_im, hq_im = clean_pause_and_ui_screens(assets_dir)
    manifest.extend(save_multi_slices(upg_im, norm_dir, "ui_pause",   [64, 64, 64, 64, 64]))
    manifest.extend(save_multi_slices(hs_im,  norm_dir, "ui_hiscore", [64, 64, 64, 64, 64]))
    manifest.extend(save_multi_slices(dr_im,  norm_dir, "ui_drop",    [64, 64, 64, 64, 64]))
    manifest.extend(save_multi_slices(hq_im,  norm_dir, "ui_hq",      [64, 64, 64, 64, 64]))

    pc_im = Image.open(resolve_raw_asset(assets_dir, "hd_portraits_cutscenes")).convert("RGB")
    vig_cigar = resize_crisp(pc_im.crop((21, 544, 566, 757)), 256, 112, contrast=1.06)
    vig_arm   = resize_crisp(pc_im.crop((586, 544, 1131, 757)), 256, 112, contrast=1.06)
    try:
        vig_nuke = resize_crisp(Image.open(resolve_raw_asset(assets_dir, "end_screen")).convert("RGB").crop((44, 146, 548, 356)), 256, 112, contrast=1.10)
    except FileNotFoundError:
        vig_nuke = vig_cigar
    manifest.extend(save_multi_slices(vig_cigar, norm_dir, "ui_cut_cigar", [64, 64, 64, 64]))
    manifest.extend(save_multi_slices(vig_arm,   norm_dir, "ui_cut_arm",   [64, 64, 64, 64]))
    manifest.extend(save_multi_slices(vig_nuke,  norm_dir, "ui_cut_nuke",  [64, 64, 64, 64]))
    manifest.extend(build_biomes_and_traps(assets_dir, norm_dir))

    with open(out_manifest, "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)
    print(f"[build_screens_audio] Wrote {len(manifest)} CROM entries -> {out_manifest}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Build multi-palette 4:3 screens, biomes & YM2610 PCM.")
    parser.add_argument("--assets-dir", default="assets_raw")
    parser.add_argument("--norm-dir", required=True)
    parser.add_argument("--base-manifest", required=True)
    parser.add_argument("--out-manifest", required=True)
    parser.add_argument("--adpcmtool", default="/usr/bin/adpcmtool.py")
    parser.add_argument("--vrom-out", required=True)
    parser.add_argument("--inc-out", required=True)
    parser.add_argument("--vrom-size", type=lambda x: int(x, 0), default=0x080000)
    args = parser.parse_args()

    os.makedirs(args.norm_dir, exist_ok=True)
    build_screen_manifest(args.assets_dir, args.norm_dir, args.base_manifest, args.out_manifest)
    build_vrom_and_inc(args.adpcmtool, args.vrom_out, args.inc_out, args.vrom_size)


if __name__ == "__main__":
    main()
