#!/usr/bin/env python3
"""build_screens_audio.py — Multi-Palette 4:3 Screens, Seamless 64x64 Cliffs, Organic Puddles & PCM."""

from __future__ import annotations

import argparse, json, os
from typing import Dict, List, Tuple
import numpy as np
from PIL import Image, ImageEnhance

from asset_utils import matte_magenta_clean, resolve_raw_asset
from build_adpcma_sfx import build_vrom_and_inc
from build_deck_assets import build_deck_and_carryover_assets
from build_jungle_decor import build_boot_and_select_screens, patch_weapon_medallions
from build_shock_anims import build_shock_char_animations
from build_shock_bgs import build_shock_biome_tiles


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


def _bleed_fg_rgb(rgb: np.ndarray, fg: np.ndarray, passes: int = 4) -> np.ndarray:
    out_rgb, mask = rgb.copy(), fg.copy()
    for _ in range(passes):
        emp = ~mask
        if not emp.any():
            break
        for dy, dx in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            sm = np.roll(np.roll(mask, dy, axis=0), dx, axis=1)
            sr = np.roll(np.roll(out_rgb, dy, axis=0), dx, axis=1)
            take = emp & sm
            out_rgb[take], mask[take] = sr[take], True
    return out_rgb


def _slice_pivot_sprite(
    clean_rgb: np.ndarray, fg: np.ndarray, pcx: int, pcy: int,
    rx0: int, ry0: int, rw: int, rh: int,
    dw: int, dh: int, cw: int, ch: int, ox: int, oy: int,
    cell_bounds: Tuple[int, int, int, int],
) -> Image.Image:
    sh, sw = fg.shape
    ix0, iy0, ix1, iy1 = cell_bounds
    box_rgb = np.zeros((rh, rw, 3), dtype=np.uint8)
    box_fg = np.zeros((rh, rw), dtype=bool)
    sx0, sy0 = pcx + rx0, pcy + ry0
    cx0, cy0 = max(0, max(ix0, sx0)), max(0, max(iy0, sy0))
    cx1, cy1 = min(sw, min(ix1, sx0 + rw)), min(sh, min(iy1, sy0 + rh))
    if cx1 > cx0 and cy1 > cy0:
        box_rgb[cy0 - sy0:cy1 - sy0, cx0 - sx0:cx1 - sx0] = clean_rgb[cy0:cy1, cx0:cx1]
        box_fg[cy0 - sy0:cy1 - sy0, cx0 - sx0:cx1 - sx0] = fg[cy0:cy1, cx0:cx1]
    bled = _bleed_fg_rgb(box_rgb, box_fg, passes=4)
    res_rgb = np.array(Image.fromarray(bled, "RGB").resize((dw, dh), Image.Resampling.BOX), dtype=np.uint8)
    res_m = np.array(Image.fromarray((box_fg.astype(np.uint8)) * 255, "L").resize((dw, dh), Image.Resampling.BOX), dtype=np.uint8) >= 112
    res_rgb[(res_rgb[:, :, 0] == 255) & (res_rgb[:, :, 1] == 0) & (res_rgb[:, :, 2] == 255), 2] = 254
    out = np.zeros((ch, cw, 4), dtype=np.uint8)
    out[:, :, 0], out[:, :, 2] = 255, 255
    sub = out[oy:oy + dh, ox:ox + dw]
    sub[res_m, :3], sub[res_m, 3] = res_rgb[res_m], 255
    out[oy:oy + dh, ox:ox + dw] = sub
    return Image.fromarray(out, mode="RGBA")


def build_howto_controls_sprites(assets_dir: str, out_dir: str) -> List[Dict[str, object]]:
    raw = np.array(Image.open(resolve_raw_asset(assets_dir, "hd_howto_controls_anim")).convert("RGB"), dtype=np.uint8)
    clean_rgb, fg = matte_magenta_clean(raw, preserve_dither_holes=True, min_comp_px=12, strip_mag_shadow=True)
    r16, g16, b16 = clean_rgb[:, :, 0].astype(np.int16), clean_rgb[:, :, 1].astype(np.int16), clean_rgb[:, :, 2].astype(np.int16)
    fg = fg & (~((np.minimum(r16, b16) - g16) >= 10))
    clean_rgb[1305:1650, :910, 0] = np.minimum(clean_rgb[1305:1650, :910, 0], np.clip(g16[1305:1650, :910] + 4, 0, 254).astype(np.uint8))
    clean_rgb[1305:1650, :910, 2] = np.minimum(clean_rgb[1305:1650, :910, 2], np.clip(g16[1305:1650, :910] + 3, 0, 254).astype(np.uint8))
    out: List[Dict[str, object]] = []
    joy_specs = ((241, 494, (80, 140, 410, 750)), (739, 489, (440, 140, 910, 750)), (1104, 489, (940, 140, 1390, 750)),
                 (1565, 489, (1410, 140, 1870, 750)), (2080, 317, (1910, 140, 2260, 750)))
    for idx, (pcx, pcy, cb) in enumerate(joy_specs):
        out.append(save_asset(_slice_pivot_sprite(clean_rgb, fg, pcx, pcy, -280, -345, 560, 768, 35, 48, 48, 48, 6, 0, cb), out_dir, f"htp_joy_{idx}", "htp_joy", opaque=False))
    for tag, grp, items in (("a", "htp_btn_a", ((202, (35, 835, 380, 1142)), (576, (405, 835, 742, 1142)), (952, (748, 835, 1165, 1142)))),
                            ("b", "htp_btn_b", ((1351, (1180, 835, 1525, 1142)), (1725, (1555, 835, 1890, 1142)), (2100, (1895, 835, 2303, 1142))))):
        for f_idx, (pcx, cb) in enumerate(items):
            out.append(save_asset(_slice_pivot_sprite(clean_rgb, fg, pcx, 1122, -208, -286, 416, 312, 32, 24, 32, 32, 0, 4, cb), out_dir, f"htp_btn_{tag}_{f_idx}", grp, opaque=False))
    for f_idx, (pcx, cb) in enumerate(((230, (30, 1305, 440, 1650)), (690, (490, 1305, 900, 1650)))):
        out.append(save_asset(_slice_pivot_sprite(clean_rgb, fg, pcx, 1595, -200, -230, 400, 240, 22, 13, 32, 16, 5, 1, cb), out_dir, f"htp_btn_start_{f_idx}", "htp_start", opaque=False))
    for bname, pcx, cb in (("htp_badge_2", 1151, (950, 1305, 1360, 1650)), ("htp_badge_1", 1612, (1410, 1305, 1820, 1650)), ("htp_badge_flash", 2072, (1870, 1305, 2280, 1650))):
        out.append(save_asset(_slice_pivot_sprite(clean_rgb, fg, pcx, 1477, -204, -170, 408, 340, 38, 32, 48, 32, 5, 0, cb), out_dir, bname, "htp_badge", opaque=False))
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
    arr = np.clip((src_a * 3 + fol * 8) // 14 + np.array([8, 22, 7], dtype=np.int16), 16, 98).astype(np.uint8)
    blend = arr.copy().astype(np.int16)
    for b in range(8):
        w = (b + 1) / 9.0
        blend[:, b] = np.round(arr[:, b] * w + arr[:, 63 - b] * (1.0 - w)).astype(np.int16)
        blend[:, 63 - b] = np.round(arr[:, 63 - b] * w + arr[:, b] * (1.0 - w)).astype(np.int16)
    for b in range(8):
        w = (b + 1) / 9.0
        blend[b, :] = np.round(blend[b, :] * w + blend[63 - b, :] * (1.0 - w)).astype(np.int16)
        blend[63 - b, :] = np.round(blend[63 - b, :] * w + blend[b, :] * (1.0 - w)).astype(np.int16)
    return to_safe_rgba(Image.fromarray(np.clip(blend, 14, 104).astype(np.uint8), "RGB"))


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
    jb_verge = np.array(Image.open(resolve_raw_asset(assets_dir, "hd_jungle_biomes")).convert("RGB").crop((536, 312, 668, 420)).resize((64, 64), Image.Resampling.BILINEAR), dtype=np.int16)
    verge_u8 = np.clip(((jb_verge - jb_verge.mean(axis=(0, 1), keepdims=True)) * 0.45 + np.array([66, 78, 41])).round(), 30, 122).astype(np.uint8)
    s_u8 = np.clip(s_rgb, 0, 254).astype(np.uint8)
    comp_top = verge_u8.copy()
    comp_top[s_fg] = s_u8[s_fg]

    abyss = np.full((64, 64, 3), [4, 5, 7], dtype=np.uint8)
    out.append(save_asset(canopy_0, norm_dir, "cliff_block_64", "mpal_biomes", multi_pal=True, opaque=True))
    out.append(save_asset(to_safe_rgba(Image.fromarray(comp_top, "RGB")), norm_dir, "cliff_top_64", "mpal_biomes", multi_pal=True, opaque=True))
    out.append(save_asset(canopy_1, norm_dir, "cliff_vine_64", "mpal_biomes", multi_pal=True, opaque=True))
    out.append(save_asset(to_safe_rgba(Image.fromarray(abyss, "RGB")), norm_dir, "rav_abyss_64", "mpal_biomes", multi_pal=True, opaque=True))

    for rname, box, abyss_right in (("rav_left_64", (436, 326, 106, 166), True), ("rav_right_64", (580, 326, 106, 166), False)):
        raw_r, _ = matte_magenta_clean(np.array(clf.crop((box[0], box[1], box[0] + box[2], box[1] + box[3])), dtype=np.uint8), preserve_dither_holes=False)
        r_sub = np.array(Image.fromarray(raw_r, "RGB").resize((64, 64), Image.Resampling.BILINEAR), dtype=np.int16)
        rb = r_sub.copy()
        for b in range(6):
            w = (b + 1) / 7.0
            r_sub[b, :] = np.round(rb[b, :] * w + rb[63 - b, :] * (1.0 - w)).astype(np.int16)
            r_sub[63 - b, :] = np.round(rb[63 - b, :] * w + rb[b, :] * (1.0 - w)).astype(np.int16)
        r_u8 = np.clip(r_sub, 0, 254).astype(np.uint8)
        mag_leak = (r_u8[:, :, 0].astype(np.int16) - r_u8[:, :, 1].astype(np.int16) > 55) & (r_u8[:, :, 2].astype(np.int16) - r_u8[:, :, 1].astype(np.int16) > 45)
        r_u8[mag_leak] = verge_u8[mag_leak]
        yy, xx = np.mgrid[0:64, 0:64]
        chk = ((xx + yy) & 1) == 0
        fg_r = ((xx >= 4) | ((xx >= 2) & chk)) if abyss_right else ((xx <= 59) | ((xx <= 61) & chk))
        if abyss_right:
            r_u8[:, 46:64] = [4, 5, 7]
        else:
            r_u8[:, 0:18] = [4, 5, 7]
        comp_rav = verge_u8.copy()
        comp_rav[fg_r] = r_u8[fg_r]
        out.append(save_asset(to_safe_rgba(Image.fromarray(comp_rav, "RGB")), norm_dir, rname, "mpal_biomes", multi_pal=True, opaque=True))

    # Discreet 16x16 dark grass tufts (#25361E), pebbles (#2C3325) & 16x16 boot oval shadow (1x1 sprite!)
    t_rgba, pb_rgba, sh_rgba = np.zeros((16, 16, 4), dtype=np.uint8), np.zeros((16, 16, 4), dtype=np.uint8), np.zeros((16, 16, 4), dtype=np.uint8)
    t_rgba[:, :, 0] = t_rgba[:, :, 2] = pb_rgba[:, :, 0] = pb_rgba[:, :, 2] = sh_rgba[:, :, 0] = sh_rgba[:, :, 2] = 255
    for px, py, col in ((6,10,(37,54,30)),(5,9,(37,54,30)),(5,8,(45,66,36)),(8,10,(31,46,25)),(8,9,(37,54,30)),(8,8,(45,66,36)),(8,7,(50,72,40)),(10,10,(37,54,30)),(11,9,(37,54,30)),(11,8,(43,62,34))):
        t_rgba[py, px] = (*col, 255)
    for px, py, col in ((6,9,(44,51,37)),(7,9,(52,60,44)),(6,10,(32,38,27)),(7,10,(38,44,32)),(10,11,(44,51,37)),(11,11,(34,40,29))):
        pb_rgba[py, px] = (*col, 255)
    syy, sxx = np.mgrid[0:16, 0:16]
    sh_rgba[((((sxx - 7.5) / 6.2) ** 2 + ((syy - 8.0) / 2.6) ** 2) <= 1.0) & (((sxx + syy) & 1) == 0)] = (10, 14, 8, 255)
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

    # Blinking 16x16 cyan SOS beacon badge above unrescued hostage cages (1x1 LSPC2 sprite)
    for st_i, fg_c, bg_c in ((0, (72, 248, 254), (8, 32, 42)), (1, (242, 254, 254), (16, 86, 110))):
        sos = np.zeros((16, 16, 4), dtype=np.uint8)
        sos[:, :, 0], sos[:, :, 2] = 255, 255
        sos[2:12, 0:16] = (8, 12, 14, 255)
        sos[3:11, 1:15] = (*bg_c, 255)
        sos[12, 6:10], sos[13, 7:9] = (8, 12, 14, 255), (*fg_c, 255)
        for ox, glyph in ((2, (7, 4, 7, 1, 7)), (6, (7, 5, 5, 5, 7)), (10, (7, 4, 7, 1, 7))):
            for gy, bits in enumerate(glyph):
                for gx in range(3):
                    if (bits >> (2 - gx)) & 1:
                        sos[4 + gy, ox + gx] = (*fg_c, 255)
        out.append(save_asset(Image.fromarray(sos, "RGBA"), norm_dir, f"sos_beacon_{st_i}", "hud_arr_cool", opaque=False))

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
    manifest.extend(build_boot_and_select_screens(assets_dir, norm_dir))
    for scr_key, raw_name in (("ui_title_bg", "hd_title_bg_clean"), ("ui_controls", "hd_controls_screen"), ("ui_hostage_howto", "hd_hostage_howto_screen")):
        scr_im = resize_crisp(Image.open(resolve_raw_asset(assets_dir, raw_name)), 320, 224, contrast=1.05)
        manifest.extend(save_multi_slices(scr_im, norm_dir, scr_key, [64, 64, 64, 64, 64]))
    manifest.extend(build_howto_controls_sprites(assets_dir, norm_dir))
    upg_im, pmap_im, hs_im, dr_im, hq_im = clean_pause_and_ui_screens(assets_dir)
    for key, im in (("ui_pause", upg_im), ("ui_pause_map", pmap_im), ("ui_hiscore", hs_im), ("ui_drop", dr_im), ("ui_hq", hq_im)):
        manifest.extend(save_multi_slices(im, norm_dir, key, [64, 64, 64, 64, 64]))
    pc_im = Image.open(resolve_raw_asset(assets_dir, "hd_portraits_cutscenes")).convert("RGB")
    vig_cigar = resize_crisp(pc_im.crop((21, 544, 566, 757)), 256, 112, contrast=1.06)
    vig_arm = resize_crisp(pc_im.crop((586, 544, 1131, 757)), 256, 112, contrast=1.06)
    vig_nuke = resize_crisp(Image.open(resolve_raw_asset(assets_dir, "end_screen")).convert("RGB").crop((44, 146, 548, 356)), 256, 112, contrast=1.10)
    for key, im in (("ui_cut_cigar", vig_cigar), ("ui_cut_arm", vig_arm), ("ui_cut_nuke", vig_nuke)):
        manifest.extend(save_multi_slices(im, norm_dir, key, [64, 64, 64, 64]))
    patch_weapon_medallions(assets_dir, norm_dir)
    manifest.extend(build_biomes_and_traps(assets_dir, norm_dir))
    manifest.extend(build_deck_and_carryover_assets(assets_dir, norm_dir))
    manifest.extend(build_shock_biome_tiles(assets_dir, norm_dir))
    manifest.extend(build_shock_char_animations(assets_dir, norm_dir))
    verify_transparent_sprites(manifest)
    with open(out_manifest, "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)
    print(f"[build_screens_audio] Wrote {len(manifest)} verified CROM entries -> {out_manifest}")


def main() -> None:
    p = argparse.ArgumentParser(description="Build multi-palette 4:3 screens, biomes & YM2610 PCM.")
    for flag, req, dflt in (("--assets-dir", False, "assets_raw"), ("--norm-dir", True, None), ("--base-manifest", True, None),
                            ("--out-manifest", True, None), ("--adpcmtool", False, "/usr/bin/adpcmtool.py"),
                            ("--vrom-out", True, None), ("--inc-out", True, None)):
        p.add_argument(flag, required=req, default=dflt)
    p.add_argument("--vrom-size", type=lambda x: int(x, 0), default=0x080000)
    args = p.parse_args()
    os.makedirs(args.norm_dir, exist_ok=True)
    build_screen_manifest(args.assets_dir, args.norm_dir, args.base_manifest, args.out_manifest)
    build_vrom_and_inc(args.adpcmtool, args.vrom_out, args.inc_out, args.vrom_size)


if __name__ == "__main__":
    main()
