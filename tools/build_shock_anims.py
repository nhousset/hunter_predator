#!/usr/bin/env python3
"""build_shock_anims.py — Slice Shock-Troopers Character Animation Sheets (32x48 & 48x48, Locked Feet Y=46).

Sheets processed (strict #FF00FF matting R>=180 && G<=70 && B>=170 && (B-G)>=100 preserving bandanas & berets):
  5. hd_squad_animations    (Dutch, Billy, Blain, Dillon: Idle, Run 6f, Fire 4f, Roll 4f, Melee 3f, Hit 2f)
  6. hd_enemy_animations    (Guerrillas, Machete Chargers, Soldiers, Red-Beret Officers, Heavy Troops)
  7. hd_predator_animations (Bio-Mask Hunter + Optical Cloak 4f, Berserker Unmasked, Boss Elder Combi-Staff & Slam 4f)
"""

from __future__ import annotations

import os
from typing import Dict, List, Tuple
import numpy as np
from PIL import Image, ImageEnhance
from scipy import ndimage

from asset_utils import matte_magenta_clean, resolve_raw_asset
from build_enemy_ext_anims import build_extended_enemy_animations


def _dilate_rgb(rgb: np.ndarray, fg: np.ndarray, passes: int = 4) -> np.ndarray:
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


def _torso_center_x(sub_fg: np.ndarray) -> float:
    bh, bw = sub_fg.shape
    y0, y1 = int(bh * 0.06), max(int(bh * 0.06) + 4, int(bh * 0.72))
    col = sub_fg[y0:y1, :].sum(axis=0)
    pk = int(col.max()) if bw > 0 else 0
    if pk >= 4:
        mask = col >= max(3, int(pk * 0.62))
        xs = np.where(mask)[0]
        if len(xs) >= 2:
            return float(np.median(xs))
    _, xs_all = np.where(sub_fg)
    return float(np.median(xs_all))


def _isolate_main_body(fg: np.ndarray) -> np.ndarray:
    """Keep dominant 2D character body + nearby muzzle-flash/rock satellites, stripping neighbor spear tips."""
    lbl, n = ndimage.label(fg, structure=np.ones((3, 3), dtype=bool))
    if n <= 1:
        return fg
    cnts = np.bincount(lbl.ravel())
    cnts[0] = 0
    main_id = int(np.argmax(cnts))
    main_mask = lbl == main_id
    near = ndimage.binary_dilation(main_mask, structure=np.ones((3, 3), dtype=bool), iterations=14)
    keep_ids = np.unique(lbl[near & (lbl > 0)])
    # Exclude huge secondary bodies (> 35% of main) that wandered in from an adjacent column
    valid = [i for i in keep_ids if i == main_id or cnts[i] < int(cnts[main_id] * 0.35)]
    lut = np.zeros(n + 1, dtype=bool)
    lut[valid] = True
    return lut[lbl]


def _slice_char_frame(
    sheet: Image.Image,
    crop_xywh: Tuple[int, int, int, int],
    target_wh: Tuple[int, int],
    scale: float,
    out_dir: str,
    name: str,
    group: str,
    foot_y: int = 46,
    cloak_stage: int = -1,
) -> Dict[str, object]:
    x, y, w, h = crop_xywh
    sw, sh = sheet.size
    raw = np.array(sheet.crop((max(0, x), max(0, y), min(sw, x + w), min(sh, y + h))), dtype=np.uint8)

    if cloak_stage >= 0:
        # Optical camouflage transition over #FF00FF: extract ghosted silhouette & convert to Neo Geo dither!
        r16, g16, b16 = raw[:, :, 0].astype(np.int16), raw[:, :, 1].astype(np.int16), raw[:, :, 2].astype(np.int16)
        dist_mag = np.abs(255 - r16) + g16 * 2 + np.abs(255 - b16)
        fg = dist_mag >= 34
        clean_rgb = raw.copy()
        # Tint translucent optical shimmer toward crisp electric cyan-violet so index != #FF00FF
        luma = np.clip((r16 + g16 * 2 + b16) // 3, 24, 245).astype(np.uint8)
        clean_rgb[:, :, 0] = np.clip((luma.astype(np.uint16) * 3) // 5 + 24, 20, 220).astype(np.uint8)
        clean_rgb[:, :, 1] = np.clip(luma.astype(np.uint16) + 28, 36, 250).astype(np.uint8)
        clean_rgb[:, :, 2] = np.clip(luma.astype(np.uint16) + 46, 56, 254).astype(np.uint8)
    else:
        clean_rgb, fg = matte_magenta_clean(
            raw, preserve_dither_holes=True, min_comp_px=8, strip_mag_shadow=True, strict_blood_magenta=True
        )
        fg = _isolate_main_body(fg)

    ys, xs = np.where(fg)
    bx0, bx1, by0, by1 = int(xs.min()), int(xs.max()) + 1, int(ys.min()), int(ys.max()) + 1
    sub_rgb, sub_fg = clean_rgb[by0:by1, bx0:bx1], fg[by0:by1, bx0:bx1]
    bw, bh = bx1 - bx0, by1 - by0
    tw, th = target_wh

    eff_scale = min(scale, (th - 2) / float(max(1, bh)))
    nw, nh = max(1, int(round(bw * eff_scale))), max(1, int(round(bh * eff_scale)))
    bled = _dilate_rgb(sub_rgb, sub_fg, passes=4)
    bled_im = Image.fromarray(bled, "RGB")
    if cloak_stage < 0:
        bled_im = ImageEnhance.Sharpness(ImageEnhance.Contrast(bled_im).enhance(1.07)).enhance(1.18)
    res_rgb = np.array(bled_im.resize((nw, nh), Image.Resampling.BOX), dtype=np.uint8)
    res_a = np.array(Image.fromarray((sub_fg.astype(np.uint8)) * 255, "L").resize((nw, nh), Image.Resampling.BOX), dtype=np.uint8)

    if cloak_stage >= 0:
        yy, xx = np.mgrid[0:nh, 0:nw]
        if cloak_stage == 0:
            res_m = res_a >= 92
        elif cloak_stage in (1, 2):
            res_m = (res_a >= 84) & (((xx + yy) & 1) == 0)
        else:
            pad = np.pad(res_a >= 76, 1, mode="constant", constant_values=False)
            inner = pad[1:-1, 1:-1] & pad[:-2, 1:-1] & pad[2:, 1:-1] & pad[1:-1, :-2] & pad[1:-1, 2:]
            edge = (res_a >= 76) & (~inner)
            res_m = edge | ((res_a >= 84) & ((xx & 1) == 0) & ((yy & 1) == 0))
    else:
        res_m = res_a >= 100

    tcx = _torso_center_x(sub_fg) * eff_scale
    ox = int(round((tw * 0.5) - tcx))
    if nw <= tw:
        ox = max(0, min(tw - nw, ox))
    oy = (foot_y + 1) - nh

    rgba = np.zeros((th, tw, 4), dtype=np.uint8)
    rgba[:, :, 0], rgba[:, :, 2] = 255, 255
    res_rgb[(res_rgb[:, :, 0] == 255) & (res_rgb[:, :, 1] == 0) & (res_rgb[:, :, 2] == 255), 2] = 254

    sx0, sy0 = max(0, -ox), max(0, -oy)
    dx0, dy0 = max(0, ox), max(0, oy)
    cw, ch = min(nw - sx0, tw - dx0), min(nh - sy0, th - dy0)
    if cw > 0 and ch > 0:
        ms, cs = res_m[sy0:sy0 + ch, sx0:sx0 + cw], res_rgb[sy0:sy0 + ch, sx0:sx0 + cw]
        rgba[dy0:dy0 + ch, dx0:dx0 + cw, :3][ms] = cs[ms]
        rgba[dy0:dy0 + ch, dx0:dx0 + cw, 3][ms] = 255

    if cloak_stage < 0:
        fg_o = rgba[:, :, 3] == 255
        p_fg = np.pad(fg_o, 1, mode="constant", constant_values=False)
        inter = p_fg[1:-1, 1:-1] & p_fg[:-2, 1:-1] & p_fg[2:, 1:-1] & p_fg[1:-1, :-2] & p_fg[1:-1, 2:]
        edge_px = fg_o & (~inter)
        # Preserve glowing muzzle/flame flashes, cyan/silver slash arcs & vivid beret crests on outer pixels
        c_ed = rgba[edge_px, :3].astype(np.int16)
        c_max, c_min = c_ed.max(axis=1), c_ed.min(axis=1)
        bright_fx = ((c_ed[:, 0] + c_ed[:, 1] + c_ed[:, 2]) >= 470) | ((c_max >= 210) & ((c_max - c_min) >= 115))
        dark_ed = ((c_ed.astype(np.uint16) + np.array([18, 20, 16], dtype=np.uint16)) // 4).astype(np.uint8)
        dark_ed[bright_fx] = rgba[edge_px, :3][bright_fx]
        rgba[edge_px, :3] = dark_ed

    fpath = os.path.join(out_dir, f"{name}.png")
    Image.fromarray(rgba, mode="RGBA").save(fpath)
    return {
        "name": name, "file": fpath, "group": group,
        "logical_w": tw, "logical_h": th, "opaque": False, "multi_pal": False,
    }


def _ref_scale(sheet: Image.Image, crop_xywh: Tuple[int, int, int, int], target_h: float) -> float:
    x, y, w, h = crop_xywh
    raw = np.array(sheet.crop((x, y, x + w, y + h)), dtype=np.uint8)
    _, fg = matte_magenta_clean(raw, strict_blood_magenta=True)
    ys, _ = np.where(_isolate_main_body(fg))
    return target_h / float(max(1, int(ys.max() - ys.min() + 1)))


def build_shock_char_animations(assets_dir: str, norm_dir: str) -> List[Dict[str, object]]:
    sq = Image.open(resolve_raw_asset(assets_dir, "hd_squad_animations")).convert("RGB")
    en = Image.open(resolve_raw_asset(assets_dir, "hd_enemy_animations")).convert("RGB")
    pr = Image.open(resolve_raw_asset(assets_dir, "hd_predator_animations")).convert("RGB")
    out: List[Dict[str, object]] = []

    # 1. SQUAD COMMANDOS (32x48 = 2x3 tiles, 48x48 on wide machete arc; locked feet Y=46)
    sc_du = _ref_scale(sq, (45, 82, 145, 235), 39.0)
    sc_bi = _ref_scale(sq, (49, 750, 132, 248), 39.0)
    sc_bl = _ref_scale(sq, (42, 1096, 169, 238), 39.0)
    sc_di = _ref_scale(sq, (826, 1438, 172, 235), 39.0)

    dutch_roll = ((36, 513, 234, 141), (270, 505, 152, 149), (455, 497, 153, 156), (619, 496, 154, 158))
    dillon_roll = ((1512, 1540, 238, 131), (1752, 1526, 160, 143), (1936, 1512, 140, 159), (2096, 1502, 166, 171))
    dutch_mel = ((817, 436, 229, 219), (1026, 412, 234, 243), (1236, 437, 217, 218))
    billy_mel = ((1635, 759, 185, 235), (1840, 782, 231, 212), (2036, 784, 248, 211))

    heroes = (
        ("blain", "blain_normal", sc_bl,
         ((42, 1096, 169, 238), (228, 1096, 169, 238)),
         ((434, 1110, 188, 226), (630, 1110, 172, 224), (805, 1111, 172, 223), (982, 1112, 164, 222), (1146, 1113, 192, 221), (805, 1111, 172, 223)),
         ((1362, 1096, 212, 238), (1586, 1096, 211, 238), (1797, 1096, 231, 238), (2028, 1096, 263, 238)),
         dutch_roll, dutch_mel, ((1477, 431, 165, 224), (1656, 499, 195, 157))),
        ("billy", "billy_normal", sc_bi,
         ((49, 750, 132, 248), (206, 752, 135, 246)),
         ((387, 774, 153, 222), (554, 776, 140, 220), (698, 777, 150, 219), (858, 776, 139, 219), (1007, 774, 141, 222), (698, 777, 150, 219)),
         ((1146, 762, 152, 234), (1300, 756, 214, 240), (1515, 769, 128, 227), (1300, 756, 214, 240)),
         dillon_roll, billy_mel, ((1515, 769, 128, 227), (1635, 759, 185, 235))),
        ("dillon", "dillon_normal", sc_di,
         ((826, 1438, 172, 235), (48, 1446, 144, 228)),
         ((48, 1446, 144, 228), (204, 1446, 144, 228), (354, 1444, 137, 229), (500, 1448, 135, 224), (637, 1448, 157, 226), (354, 1444, 137, 229)),
         ((826, 1438, 172, 235), (1001, 1438, 173, 235), (1170, 1438, 168, 235), (1338, 1438, 222, 235)),
         dillon_roll, dutch_mel, ((1477, 431, 165, 224), (2096, 1502, 166, 171))),
        ("dutch", "dutch_normal", sc_du,
         ((45, 82, 145, 235), (204, 82, 147, 235)),
         ((392, 90, 161, 227), (565, 88, 148, 225), (712, 90, 148, 224), (858, 91, 146, 223), (1134, 92, 159, 225), (1284, 92, 163, 225)),
         ((1476, 88, 165, 228), (1655, 89, 194, 226), (1846, 95, 200, 221), (2047, 96, 211, 220)),
         dutch_roll, dutch_mel, ((1477, 431, 165, 224), (1656, 499, 195, 157))),
    )
    for htag, grp, sc, idles, runs, fires, rolls, mels, hits in heroes:
        for i, cr in enumerate(idles):
            out.append(_slice_char_frame(sq, cr, (32, 48), sc, norm_dir, f"st_{htag}_idle_{i}", grp))
        for i, cr in enumerate(runs):
            out.append(_slice_char_frame(sq, cr, (32, 48), sc, norm_dir, f"st_{htag}_run_{i}", grp))
        for i, cr in enumerate(fires):
            out.append(_slice_char_frame(sq, cr, (32, 48), sc, norm_dir, f"st_{htag}_fire_{i}", grp))
        for i, cr in enumerate(rolls):
            out.append(_slice_char_frame(sq, cr, (32, 48), sc, norm_dir, f"st_{htag}_roll_{i}", grp))
        for i, cr in enumerate(mels):
            out.append(_slice_char_frame(sq, cr, (48, 48), sc, norm_dir, f"st_{htag}_melee_{i}", grp))
        for i, cr in enumerate(hits):
            out.append(_slice_char_frame(sq, cr, (32, 48), sc, norm_dir, f"st_{htag}_hit_{i}", grp))

    # 2. HUMAN ENEMIES (32x48 = 2x3 tiles; Guerrilla, Machete Charger, Helmet Soldier, Red-Beret Officer, Heavy)
    sc_en = _ref_scale(en, (61, 67, 147, 271), 39.0)
    enemy_sets = (
        ("en_guer_pat", "guerrilla", (32, 48), ((61, 67, 147, 271), (224, 67, 148, 271))),
        ("en_guer_run", "guerrilla", (32, 48), ((407, 84, 167, 255), (582, 84, 174, 256), (780, 82, 150, 256),
                                                (953, 81, 150, 255), (1126, 85, 149, 252), (1278, 85, 177, 255))),
        ("en_guer_hit", "guerrilla", (32, 48), ((968, 402, 144, 272), (1138, 421, 157, 253))),
        ("en_mach_chg", "enemy_machete", (48, 48), ((56, 389, 174, 285), (252, 443, 250, 228), (502, 422, 248, 249), (750, 440, 172, 234))),
        ("en_sold_pat", "enemy_soldier", (32, 48), ((60, 739, 149, 270), (224, 739, 149, 270))),
        ("en_sold_run", "enemy_soldier", (32, 48), ((408, 755, 168, 254), (582, 754, 176, 255), (782, 753, 150, 255),
                                                    (956, 751, 150, 255), (1129, 754, 149, 251), (1282, 754, 175, 254))),
        ("en_sold_hit", "enemy_soldier", (32, 48), ((1795, 1453, 198, 230), (2005, 1483, 254, 203))),
        ("en_off_pat",  "enemy_officer", (32, 48), ((59, 1078, 119, 269), (195, 1078, 122, 269), (332, 1078, 120, 269), (470, 1078, 121, 268))),
        ("en_off_cmd",  "enemy_officer", (32, 48), ((605, 1080, 181, 267), (1317, 1080, 119, 268), (1455, 1080, 119, 267))),
        ("en_off_hit",  "enemy_officer", (32, 48), ((1750, 1099, 164, 247), (1916, 1140, 158, 201))),
        ("en_hvy_wlk",  "enemy_heavy",   (32, 48), ((56, 1416, 182, 266), (259, 1416, 184, 269), (464, 1417, 184, 265), (669, 1418, 184, 265))),
        ("en_hvy_brc",  "enemy_heavy",   (32, 48), ((884, 1479, 189, 204), (1094, 1479, 188, 204))),
    )
    for pref, grp, wh, boxes in enemy_sets:
        for i, cr in enumerate(boxes):
            out.append(_slice_char_frame(en, cr, wh, sc_en, norm_dir, f"{pref}_{i}", grp))

    # 3. PREDATORS (Bio-Mask Hunter + 4f Optical Cloak, Berserker Unmasked) & BOSS ELDER COMBI-STAFF / SLAM (48x48)
    sc_pr = _ref_scale(pr, (17, 100, 155, 246), 41.0)
    sc_el = _ref_scale(pr, (10, 978, 199, 310), 43.0)
    pred_sets = (
        ("pr_hunt_idle",  "pred_hunter",  sc_pr, (32, 48), ((17, 100, 155, 246), (178, 100, 159, 246))),
        ("pr_hunt_run",   "pred_hunter",  sc_pr, (32, 48), ((361, 130, 159, 210), (533, 125, 133, 218), (662, 116, 165, 227),
                                                            (815, 115, 158, 227), (954, 115, 190, 225), (662, 116, 165, 227))),
        ("pr_hunt_slash", "pred_hunter",  sc_pr, (48, 48), ((1158, 71, 145, 275), (1284, 103, 178, 243), (1459, 102, 164, 244), (1633, 89, 214, 258))),
        ("pr_hunt_leap",  "pred_hunter",  sc_pr, (48, 48), ((1829, 36, 135, 287), (1974, 38, 190, 254), (2116, 114, 184, 228))),
        ("pr_hunt_hit",   "pred_hunter",  sc_pr, (32, 48), ((1337, 410, 151, 238), (1489, 413, 158, 235))),
        ("pr_berz_run",   "pred_berserk", sc_pr, (32, 48), ((18, 714, 164, 239), (190, 716, 164, 235), (365, 722, 160, 230),
                                                            (546, 724, 160, 232), (715, 723, 184, 233), (365, 722, 160, 230))),
        ("pr_berz_slash", "pred_berserk", sc_pr, (48, 48), ((919, 690, 163, 268), (1094, 698, 204, 259), (1274, 717, 206, 239), (1462, 713, 222, 244))),
        ("pr_berz_roar",  "pred_berserk", sc_pr, (32, 48), ((1689, 706, 180, 251), (2076, 707, 198, 250))),
        ("pr_elder_idle", "elder_staff",  sc_el, (48, 48), ((10, 978, 199, 356), (220, 979, 199, 356))),
        ("pr_elder_walk", "elder_staff",  sc_el, (48, 48), ((436, 1035, 240, 298), (642, 1040, 241, 291), (848, 1040, 242, 294),
                                                            (1058, 1040, 238, 290), (1275, 1054, 261, 280))),
        ("pr_elder_swp",  "elder_staff",  sc_el, (48, 48), ((1478, 1078, 352, 255), (1763, 1090, 313, 241), (2008, 1070, 291, 264))),
        ("pr_elder_slm",  "elder_staff",  sc_el, (48, 48), ((17, 1384, 318, 318), (306, 1370, 266, 332), (583, 1479, 224, 226), (821, 1427, 277, 277))),
        ("pr_elder_def",  "elder_staff",  sc_el, (48, 48), ((1103, 1427, 257, 275), (1378, 1480, 149, 217), (1563, 1512, 171, 186))),
    )
    for pref, grp, sc, wh, boxes in pred_sets:
        for i, cr in enumerate(boxes):
            out.append(_slice_char_frame(pr, cr, wh, sc, norm_dir, f"{pref}_{i}", grp))

    cloak_boxes = ((710, 399, 145, 249), (868, 399, 144, 249), (1024, 399, 144, 249), (1180, 399, 138, 249))
    for ci, cr in enumerate(cloak_boxes):
        out.append(_slice_char_frame(pr, cr, (32, 48), sc_pr, norm_dir, f"pr_hunt_cloak_{ci}", "predator_cloak", cloak_stage=ci))

    out.extend(build_extended_enemy_animations(assets_dir, norm_dir, _slice_char_frame, _ref_scale))
    return out
