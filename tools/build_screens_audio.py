#!/usr/bin/env python3
"""build_screens_audio.py — Multi-Palette 4:3 Screens, Seamless 64x64 Cliffs, Organic Puddles & PCM."""

from __future__ import annotations

import argparse, json, os
from typing import Dict, List, Tuple
import numpy as np
from PIL import Image, ImageEnhance

from asset_utils import matte_magenta_clean, resolve_raw_asset
from build_adpcma_sfx import build_vrom_and_inc


def to_safe_rgba(rgb_im: Image.Image) -> Image.Image:
    arr = np.array(rgb_im.convert("RGBA"), dtype=np.uint8)
    arr[(arr[:, :, 0] == 255) & (arr[:, :, 1] == 0) & (arr[:, :, 2] == 255), 2] = 254
    arr[:, :, 3] = 255
    return Image.fromarray(arr, mode="RGBA")


def resize_crisp(img: Image.Image, w: int, h: int, contrast: float = 1.06) -> Image.Image:
    sub = img.convert("RGB")
    if contrast != 1.0:
        sub = ImageEnhance.Contrast(sub).enhance(contrast)
    return to_safe_rgba(sub.resize((w, h), Image.Resampling.LANCZOS))


def save_multi_slices(panel_rgba: Image.Image, out_dir: str, prefix: str, slice_widths: List[int],
                      pal_slots: List[int] | None = None) -> List[Dict[str, object]]:
    entries, x_off, h = [], 0, panel_rgba.height
    for idx, sw in enumerate(slice_widths):
        part, name = panel_rgba.crop((x_off, 0, x_off + sw, h)), f"{prefix}_{idx}"
        x_off += sw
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
        "logical_w": rgba.width, "logical_h": rgba.height, "opaque": opaque, "multi_pal": multi_pal,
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

    for tname, dx, dy, (ay, ax) in (
        ("htp_stick_left",  -4,  0, (slice(18, 28), slice( 3, 13))),
        ("htp_stick_up",     0, -2, (slice(12, 19), slice(18, 29))),
        ("htp_stick_right",  4,  0, (slice(18, 28), slice(34, 45))),
        ("htp_stick_down",   0,  3, (slice(26, 32), slice(18, 29))),
    ):
        frame = st_base.copy()
        frame[red_knob] = bg_white
        sub_a = frame[ay, ax]
        sub_a[sub_a.mean(axis=2) < 175] = [235, 38, 24]
        frame[ay, ax] = sub_a
        for py, px in zip(*np.where(red_knob)):
            if 0 <= py + dy < 32 and 0 <= px + dx < 48:
                frame[py + dy, px + dx] = st_base[py, px]
        out.append(save_asset(to_safe_rgba(Image.fromarray(frame, "RGB")), out_dir, tname, "htp_stick_ov", 81))

    for tag, bx, cx0, cx1, btn_slot, hi_slot, glow_bg, cap_fn in (
        ("a",  84,  80, 135, 82, 85, (255, 212, 52), lambda rr, gg, _bb: (rr > 105) & (gg < 90)),
        ("b", 140, 136, 192, 83, 86, (255, 232, 64), lambda rr, gg, bb: (rr > 110) & (gg > 95) & (bb < 110)),
        ("c", 196, 192, 248, 84, 87, (148, 255, 96), lambda rr, gg, _bb: (gg > 100) & (rr < 105)),
    ):
        cell = arr[120:152, bx:bx + 48].copy()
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
            rgba_hi[:, :, 0], rgba_hi[:, :, 2] = 255, 255
            for yy_abs in range(y_in0, y_in1):
                for xx_abs in range(cx0 + 1, min(cx1, sx0 + 64)):
                    is_b = yy_abs in (y_in0, y_in1 - 1) or xx_abs in (cx0 + 1, cx1 - 1)
                    hi_rgb = [255, 255, 240] if is_b else ([16, 12, 8] if arr[yy_abs, xx_abs].mean() < 92 else list(glow_bg))
                    rgba_hi[yy_abs - py0, xx_abs - sx0] = (*hi_rgb, 255)
            out.append(save_asset(Image.fromarray(rgba_hi, "RGBA"), out_dir, part_name, f"htp_hi_{tag}", hi_slot, opaque=False))

    out.append(save_asset(to_safe_rgba(Image.fromarray(arr[208:224, 64:256].copy(), "RGB")), out_dir, "htp_prompt_fr", "htp_prompt", 80))
    return out


def clean_pause_and_ui_screens(assets_dir: str) -> Tuple[Image.Image, Image.Image, Image.Image, Image.Image, Image.Image]:
    upg = np.array(Image.open(resolve_raw_asset(assets_dir, "hd_collected_upgrades")).convert("RGB").resize((320, 224), Image.Resampling.LANCZOS), dtype=np.uint8)
    locked_tile = upg[149:189, 92:157].copy()
    for ry in (62, 105, 149):
        for cx in (24, 92, 160, 228):
            upg[ry:ry + 40, cx:cx + 65] = locked_tile
    upg[11:51, 18:62], upg[29:42, 270:306], upg[198:211, 27:58] = [18, 26, 24], [26, 32, 34], [30, 34, 28]
    upg[212:224, 220:318] = upg[212:224, 96:194]

    # Combined Pause Map + Collected Upgrades opaque riveted steel screen (monitor bezel y=44..147 -> FIX ty=6..17 => y=48..143)
    pmap = upg.copy()
    pmap[8:44, 72:246], pmap[10:42, 74:244] = [44, 48, 38], [26, 30, 24]
    pmap[44:148, 26:294], pmap[46:146, 28:292], pmap[48:144, 32:288] = [66, 72, 58], [14, 18, 14], [6, 16, 10]
    pmap[150:213, 18:302], pmap[152:211, 20:300] = [56, 62, 48], [22, 26, 20]

    hs = np.array(Image.open(resolve_raw_asset(assets_dir, "hd_highscore_screen")).convert("RGB").resize((320, 224), Image.Resampling.LANCZOS), dtype=np.uint8)
    for idx, y0 in enumerate((77, 98, 118, 139, 159)):
        hs[y0:y0 + 19, 22:298] = [42, 46, 34] if (idx % 2 == 0) else [34, 38, 28]
        hs[y0 + 19:y0 + 20, 22:298] = [62, 66, 50]
    hs[180:198, 102:218] = [48, 52, 40]

    dr = np.array(Image.open(resolve_raw_asset(assets_dir, "hd_drop_cards_screen")).convert("RGB").resize((320, 224), Image.Resampling.LANCZOS), dtype=np.uint8)
    dr[29:43, 274:308] = [26, 30, 24]
    for cx0 in (24, 121, 218):
        dr[75:87, cx0:cx0 + 78], dr[90:138, cx0 + 3:cx0 + 75], dr[142:173, cx0:cx0 + 78] = [32, 30, 26], [20, 24, 20], [28, 30, 26]
    dr[198:217, 98:222] = [38, 42, 34]

    hq = upg.copy()
    hq[6:54, 72:246], hq[8:52, 74:244], hq[58:192, 18:302], hq[195:213, 20:300] = [56, 60, 48], [44, 48, 38], [24, 28, 22], [30, 34, 26]
    return tuple(to_safe_rgba(Image.fromarray(a, "RGB")) for a in (upg, pmap, hs, dr, hq))  # type: ignore[return-value]


def make_seamless_canopy_64(clf: Image.Image, plm: Image.Image, variant: int) -> Image.Image:
    """Dark vegetated mountain plateau 64x64 (zero vertical rock barcode!)."""
    src_a = np.array(clf.crop((34, 24, 166, 86)).resize((64, 64), Image.Resampling.LANCZOS), dtype=np.int16)
    fol_box = (690, 60, 900, 240) if variant == 0 else (430, 40, 640, 220)
    fol_rgb, fol_fg = matte_magenta_clean(np.array(plm.crop(fol_box), dtype=np.uint8), preserve_dither_holes=False)
    fol = src_a.copy()
    fol_res = np.array(Image.fromarray(fol_rgb, "RGB").resize((64, 64), Image.Resampling.LANCZOS), dtype=np.int16)
    fol_m = np.array(Image.fromarray((fol_fg.astype(np.uint8)) * 255, "L").resize((64, 64), Image.Resampling.BOX), dtype=np.uint8) >= 128
    fol[fol_m] = fol_res[fol_m]
    arr = np.clip((src_a * 4 + fol * 6) // 18 + np.array([6, 13, 5], dtype=np.int16), 12, 68).astype(np.uint8)
    blend = arr.copy().astype(np.int16)
    for b in range(8):
        w = (b + 1) / 9.0
        blend[:, b] = np.round(arr[:, b] * w + arr[:, 63 - b] * (1.0 - w)).astype(np.int16)
        blend[:, 63 - b] = np.round(arr[:, 63 - b] * w + arr[:, b] * (1.0 - w)).astype(np.int16)
    for b in range(8):
        w = (b + 1) / 9.0
        blend[b, :] = np.round(blend[b, :] * w + blend[63 - b, :] * (1.0 - w)).astype(np.int16)
        blend[63 - b, :] = np.round(blend[63 - b, :] * w + blend[b, :] * (1.0 - w)).astype(np.int16)
    return to_safe_rgba(Image.fromarray(np.clip(blend, 10, 76).astype(np.uint8), "RGB"))


def make_organic_puddle(is_water: bool) -> Image.Image:
    """48x32 irregular organic dark mud puddle or jungle water pool (100% index 0 outside!)."""
    h, w = 32, 48
    yy, xx = np.mgrid[0:h, 0:w]
    nx, ny = (xx - 23.5) / 20.5, (yy - 15.5) / 12.5
    ang = np.arctan2(ny, nx)
    rad = np.sqrt(nx * nx + ny * ny) + 0.16 * np.sin(3.0 * ang + 0.7) + 0.11 * np.cos(5.0 * ang - 1.1)
    fg = (rad <= 0.84) | ((rad > 0.84) & (rad <= 0.96) & (((xx + yy) & 1) == 0))
    rgba = np.zeros((h, w, 4), dtype=np.uint8)
    rgba[:, :, 0], rgba[:, :, 2] = 255, 255
    ripple = ((np.sin(xx * 0.45 + yy * 0.3) + np.cos(xx * 0.25 - yy * 0.5)) * 6.0).astype(np.int16)
    for y, x in zip(*np.where(fg)):
        d, rp = rad[y, x], int(ripple[y, x])
        if is_water:
            c = [18, 42, 48] if d > 0.74 else [24 + rp, 62 + rp, 72 + rp]
        else:
            c = [24, 19, 13] if d > 0.74 else [42 + rp // 2, 31 + rp // 2, 20]
        rgba[y, x] = (max(8, min(110, c[0])), max(8, min(120, c[1])), max(8, min(130, c[2])), 255)
    return Image.fromarray(rgba, mode="RGBA")


def make_radar_pip_16(core_rgb: Tuple[int, int, int], w_px: int = 3, h_px: int = 3,
                      accent_rgb: Tuple[int, int, int] | None = None) -> Image.Image:
    rgba = np.zeros((16, 16, 4), dtype=np.uint8)
    rgba[:, :, 0], rgba[:, :, 2] = 255, 255
    rgba[0:h_px + 2, 0:w_px + 2] = (8, 10, 8, 255)
    rgba[1:h_px + 1, 1:w_px + 1] = (*core_rgb, 255)
    if accent_rgb is not None and w_px >= 3 and h_px >= 3:
        rgba[1 + h_px // 2, 1 + w_px // 2] = (*accent_rgb, 255)
    return Image.fromarray(rgba, mode="RGBA")


def build_biomes_and_traps(assets_dir: str, norm_dir: str) -> List[Dict[str, object]]:
    out: List[Dict[str, object]] = []
    clf = Image.open(resolve_raw_asset(assets_dir, "hd_cliffs_ravine_bridges")).convert("RGB")
    plm = Image.open(resolve_raw_asset(assets_dir, "hd_palms_jungle_props")).convert("RGB")

    canopy_0, canopy_1 = make_seamless_canopy_64(clf, plm, 0), make_seamless_canopy_64(clf, plm, 1)
    can_arr = np.array(canopy_0.convert("RGB"), dtype=np.int16)
    south_sub, south_fg = matte_magenta_clean(np.array(clf.crop((36, 98, 166, 244)), dtype=np.uint8), preserve_dither_holes=False)
    s_rgb = np.array(Image.fromarray(south_sub, "RGB").resize((64, 64), Image.Resampling.LANCZOS), dtype=np.int16)
    s_fg = np.array(Image.fromarray((south_fg.astype(np.uint8)) * 255, "L").resize((64, 64), Image.Resampling.BOX), dtype=np.uint8) >= 96
    s_fg[:26, :] = True
    s_rgb[:14, :] = can_arr[:14, :]
    for y in range(14, 28):
        a = (y - 14) / 14.0
        s_rgb[y, :] = np.round(can_arr[y, :] * (1.0 - a) + s_rgb[y, :] * a).astype(np.int16)
    s_base = s_rgb.copy()
    for b in range(7):
        w = (b + 1) / 8.0
        s_rgb[:, b] = np.round(s_base[:, b] * w + s_base[:, 63 - b] * (1.0 - w)).astype(np.int16)
        s_rgb[:, 63 - b] = np.round(s_base[:, 63 - b] * w + s_base[:, b] * (1.0 - w)).astype(np.int16)
    s_rgba = np.zeros((64, 64, 4), dtype=np.uint8)
    s_rgba[:, :, 0], s_rgba[:, :, 2] = 255, 255
    s_u8 = np.clip(s_rgb, 0, 254).astype(np.uint8)
    s_rgba[s_fg, :3], s_rgba[s_fg, 3] = s_u8[s_fg], 255

    abyss = np.full((64, 64, 3), [4, 5, 7], dtype=np.uint8)
    out.append(save_asset(canopy_0, norm_dir, "cliff_block_64", "mpal_biomes", multi_pal=True, opaque=True))
    out.append(save_asset(Image.fromarray(s_rgba, "RGBA"), norm_dir, "cliff_top_64", "mpal_biomes", multi_pal=True, opaque=False))
    out.append(save_asset(canopy_1, norm_dir, "cliff_vine_64", "mpal_biomes", multi_pal=True, opaque=True))
    out.append(save_asset(to_safe_rgba(Image.fromarray(abyss, "RGB")), norm_dir, "rav_abyss_64", "mpal_biomes", multi_pal=True, opaque=True))

    for rname, box, abyss_right in (("rav_left_64", (432, 316, 114, 184), True), ("rav_right_64", (576, 316, 114, 184), False)):
        r_sub = np.array(clf.crop((box[0], box[1], box[0] + box[2], box[1] + box[3])).resize((64, 64), Image.Resampling.LANCZOS), dtype=np.int16)
        rb = r_sub.copy()
        for b in range(6):
            w = (b + 1) / 7.0
            r_sub[b, :] = np.round(rb[b, :] * w + rb[63 - b, :] * (1.0 - w)).astype(np.int16)
            r_sub[63 - b, :] = np.round(rb[63 - b, :] * w + rb[b, :] * (1.0 - w)).astype(np.int16)
        r_rgba = np.zeros((64, 64, 4), dtype=np.uint8)
        r_rgba[:, :, 0], r_rgba[:, :, 2] = 255, 255
        r_u8 = np.clip(r_sub, 0, 254).astype(np.uint8)
        yy, xx = np.mgrid[0:64, 0:64]
        chk = ((xx + yy) & 1) == 0
        fg_r = ((xx >= 3) | ((xx >= 1) & chk)) if abyss_right else ((xx <= 60) | ((xx <= 62) & chk))
        if abyss_right:
            fg_r[0, 0] = fg_r[63, 0] = False
            r_u8[:, 46:64] = [4, 5, 7]
        else:
            fg_r[0, 63] = fg_r[63, 63] = False
            r_u8[:, 0:18] = [4, 5, 7]
        r_rgba[fg_r, :3], r_rgba[fg_r, 3] = r_u8[fg_r], 255
        out.append(save_asset(Image.fromarray(r_rgba, "RGBA"), norm_dir, rname, "mpal_biomes", multi_pal=True, opaque=False))

    # Discreet 16x16 dark grass tufts (#25361E) & dark pebbles (#2C3325), 100% index 0 outside!
    t_rgba, pb_rgba, sh_rgba = np.zeros((16, 16, 4), dtype=np.uint8), np.zeros((16, 16, 4), dtype=np.uint8), np.zeros((16, 32, 4), dtype=np.uint8)
    t_rgba[:, :, 0] = t_rgba[:, :, 2] = pb_rgba[:, :, 0] = pb_rgba[:, :, 2] = sh_rgba[:, :, 0] = sh_rgba[:, :, 2] = 255
    for px, py, col in ((6,10,(37,54,30)),(5,9,(37,54,30)),(5,8,(45,66,36)),(8,10,(31,46,25)),(8,9,(37,54,30)),(8,8,(45,66,36)),(8,7,(50,72,40)),(10,10,(37,54,30)),(11,9,(37,54,30)),(11,8,(43,62,34))):
        t_rgba[py, px] = (*col, 255)
    for px, py, col in ((6,9,(44,51,37)),(7,9,(52,60,44)),(6,10,(32,38,27)),(7,10,(38,44,32)),(10,11,(44,51,37)),(11,11,(34,40,29))):
        pb_rgba[py, px] = (*col, 255)
    syy, sxx = np.mgrid[0:16, 0:32]
    sh_rgba[((((sxx - 15.5) / 9.0) ** 2 + ((syy - 8.0) / 3.5) ** 2) <= 1.0) & (((sxx + syy) & 1) == 0)] = (10, 15, 8, 255)
    out.append(save_asset(Image.fromarray(t_rgba, "RGBA"), norm_dir, "ground_tuft_32", "palm_green", opaque=False))
    out.append(save_asset(Image.fromarray(pb_rgba, "RGBA"), norm_dir, "ground_pebble_16", "palm_green", opaque=False))
    out.append(save_asset(Image.fromarray(sh_rgba, "RGBA"), norm_dir, "fx_shadow_oval", "huey_shadow", opaque=False))
    out.append(save_asset(make_organic_puddle(False), norm_dir, "mud_patch_32", "palm_dmg", opaque=False))
    out.append(save_asset(make_organic_puddle(True), norm_dir, "water_patch_32", "mpal_biomes", multi_pal=True, opaque=False))

    trp = Image.open(resolve_raw_asset(assets_dir, "traps_boss", ("hd_jungle_biomes",))).convert("RGB")
    for st, box in enumerate(((88, 164, 142, 34), (352, 174, 148, 36), (78, 340, 162, 76), (348, 344, 156, 68))):
        tex = np.array(trp.crop((box[0], box[1], box[0] + box[2], box[1] + box[3])).resize((60, 20), Image.Resampling.LANCZOS), dtype=np.uint8)
        rgba = np.zeros((32, 64, 4), dtype=np.uint8)
        rgba[:, :, 0], rgba[:, :, 2] = 255, 255
        yb, tilt = (5, 9, 13, 14)[st], (0, 4, 0, 2)[st]
        for rx in (12, 13, 50, 51):
            for ry in range(1, yb if st <= 1 else 4):
                rgba[ry, rx] = (188, 156, 88, 255)
        for ly in range(15):
            for lx in range(2, 58):
                oy, px = min(30, yb + ly + (lx * tilt) // 60), tex[min(19, ly + 2), lx]
                rgba[oy, 2 + lx] = (26, 18, 10, 255) if ly in (0, 14) else (int(px[0]), int(px[1]), int(px[2]), 255)
        out.append(save_asset(Image.fromarray(rgba, "RGBA"), norm_dir, f"trap_log_{st}", "palm_dmg", opaque=False))

    p_rgba = np.zeros((32, 32, 4), dtype=np.uint8)
    p_rgba[:, :, 0], p_rgba[:, :, 2] = 255, 255
    pyy, pxx = np.mgrid[0:32, 0:32]
    pd = ((pxx - 15.5) / 13.0) ** 2 + ((pyy - 16.5) / 9.5) ** 2
    p_rgba[(pd <= 1.0) & (pd > 0.72)] = (38, 28, 18, 255)
    p_rgba[pd <= 0.72] = (10, 10, 8, 255)
    for sx in (8, 11, 14, 17, 20, 23):
        for sy in range(12, 22):
            if pd[sy, sx] <= 0.72:
                p_rgba[sy, sx] = (210, 188, 122, 255) if sy < 16 else (132, 104, 58, 255)
    out.append(save_asset(Image.fromarray(p_rgba, "RGBA"), norm_dir, "trap_punji", "palm_dmg", opaque=False))

    b_rgba, l_rgba = np.zeros((16, 16, 4), dtype=np.uint8), np.zeros((16, 16, 4), dtype=np.uint8)
    b_rgba[:, :, 0] = b_rgba[:, :, 2] = l_rgba[:, :, 0] = l_rgba[:, :, 2] = 255
    for y in range(2, 15):
        for x in range(4, 12):
            col = (14, 12, 12) if (x in (4, 11) or y in (2, 14)) else ((232, 188, 42) if y in (6, 10) else ((214, 38, 28) if x < 9 else (148, 22, 18)))
            b_rgba[y, x] = (*col, 255)
    l_rgba[10:15, 4:12], l_rgba[11:14, 5:11] = (20, 22, 18, 255), (92, 98, 84, 255)
    for s in range(7):
        l_rgba[4 + s, 6 + (s // 2)], l_rgba[4 + s, 7 + (s // 2)] = (22, 16, 12, 255), (220, 180, 56, 255)
    l_rgba[3:6, 5:8] = (232, 54, 36, 255)
    out.append(save_asset(Image.fromarray(b_rgba, "RGBA"), norm_dir, "trap_barrel", "fx_laser", opaque=False))
    out.append(save_asset(Image.fromarray(l_rgba, "RGBA"), norm_dir, "trap_lever", "roul_gold", opaque=False))

    out.append(save_asset(make_radar_pip_16((250, 252, 250), 3, 3), norm_dir, "radar_ping_0", "fx_weapons", opaque=False))
    out.append(save_asset(make_radar_pip_16((56, 248, 252), 3, 3, (240, 254, 254)), norm_dir, "radar_ping_1", "hud_arr_cool", opaque=False))
    out.append(save_asset(make_radar_pip_16((248, 42, 36), 4, 4, (252, 212, 64)), norm_dir, "radar_pip_boss", "fx_laser", opaque=False))
    out.append(save_asset(make_radar_pip_16((56, 244, 88), 4, 4, (236, 254, 236)), norm_dir, "radar_pip_lz", "loot_green", opaque=False))
    out.append(save_asset(make_radar_pip_16((246, 38, 32), 5, 3), norm_dir, "radar_pip_br_red", "fx_laser", opaque=False))
    out.append(save_asset(make_radar_pip_16((72, 248, 96), 5, 3, (252, 224, 64)), norm_dir, "radar_pip_br_grn", "loot_green", opaque=False))
    return out


def verify_transparent_sprites(manifest: List[Dict[str, object]]) -> None:
    """Assert zero unmatted opaque rectangular backgrounds exist on any transparent sprite."""
    for item in manifest:
        if bool(item.get("opaque", False)):
            continue
        alpha = np.array(Image.open(str(item["file"])).convert("RGBA"), dtype=np.uint8)[:, :, 3]
        border_full = bool(alpha[0, :].all() and alpha[-1, :].all() and alpha[:, 0].all() and alpha[:, -1].all())
        assert not border_full and (alpha > 0).mean() < 0.99, f"{item['name']}: unmatted opaque background!"


def build_screen_manifest(assets_dir: str, norm_dir: str, base_manifest: str, out_manifest: str) -> None:
    with open(base_manifest, "r", encoding="utf-8") as f:
        manifest: List[Dict[str, object]] = json.load(f)

    title_im = resize_crisp(Image.open(resolve_raw_asset(assets_dir, "hd_title_screen")), 320, 224, contrast=1.05)
    t_arr = np.array(title_im.convert("RGB"), dtype=np.uint8)
    manifest.extend(save_multi_slices(title_im, norm_dir, "ui_title", [64, 64, 64, 64, 64]))
    manifest.append(save_asset(to_safe_rgba(Image.fromarray(t_arr[178:194, 88:232].copy(), "RGB")), norm_dir, "ui_title_blink_mask", "mpal_ui_title", multi_pal=True))

    for scr_key, raw_name in (
        ("ui_splash", "hd_splash_studios"), ("ui_title_bg", "hd_title_bg_clean"),
        ("ui_select", "hd_select_commando"), ("ui_controls", "hd_controls_screen"), ("ui_mission_goal", "hd_mission_goal"),
    ):
        scr_im = resize_crisp(Image.open(resolve_raw_asset(assets_dir, raw_name)), 320, 224, contrast=1.05)
        manifest.extend(save_multi_slices(scr_im, norm_dir, scr_key, [64, 64, 64, 64, 64]))

    htp_320 = Image.open(resolve_raw_asset(assets_dir, "howtoplay_screen")).convert("RGB").resize((640, 448), Image.Resampling.BILINEAR).resize((320, 224), Image.Resampling.NEAREST)
    overlays = build_howtoplay_overlays(htp_320, norm_dir)
    htp_base_arr = np.array(htp_320, dtype=np.uint8)
    htp_base_arr[208:217, 72:245] = [18, 18, 4]
    htp_base = to_safe_rgba(Image.fromarray(htp_base_arr, mode="RGB"))
    manifest.extend(save_multi_slices(htp_base.crop((0, 0, 320, 80)), norm_dir, "ui_htp_top", [96, 128, 96]))
    manifest.extend(save_multi_slices(htp_base.crop((0, 80, 320, 224)), norm_dir, "ui_htp_col", [80, 64, 48, 64, 64], [75, 76, 77, 78, 79]))
    manifest.extend(overlays)

    upg_im, pmap_im, hs_im, dr_im, hq_im = clean_pause_and_ui_screens(assets_dir)
    for key, im in (("ui_pause", upg_im), ("ui_pause_map", pmap_im), ("ui_hiscore", hs_im), ("ui_drop", dr_im), ("ui_hq", hq_im)):
        manifest.extend(save_multi_slices(im, norm_dir, key, [64, 64, 64, 64, 64]))

    pc_im = Image.open(resolve_raw_asset(assets_dir, "hd_portraits_cutscenes")).convert("RGB")
    vig_cigar = resize_crisp(pc_im.crop((21, 544, 566, 757)), 256, 112, contrast=1.06)
    vig_arm = resize_crisp(pc_im.crop((586, 544, 1131, 757)), 256, 112, contrast=1.06)
    vig_nuke = resize_crisp(Image.open(resolve_raw_asset(assets_dir, "end_screen")).convert("RGB").crop((44, 146, 548, 356)), 256, 112, contrast=1.10)
    for key, im in (("ui_cut_cigar", vig_cigar), ("ui_cut_arm", vig_arm), ("ui_cut_nuke", vig_nuke)):
        manifest.extend(save_multi_slices(im, norm_dir, key, [64, 64, 64, 64]))
    manifest.extend(build_biomes_and_traps(assets_dir, norm_dir))

    verify_transparent_sprites(manifest)
    with open(out_manifest, "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)
    print(f"[build_screens_audio] Wrote {len(manifest)} verified CROM entries -> {out_manifest}")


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
