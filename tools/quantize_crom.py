#!/usr/bin/env python3
"""quantize_crom.py — SNK Multi-Palette RGB555 Per-16x16-Tile Cluster Quantizer + Bayer 2x2."""

from __future__ import annotations

import argparse, json, os
from typing import Dict, List, Tuple
import numpy as np
from PIL import Image

from asset_utils import (
    apply_bayer_dither_rgb,
    derive_mud_palette_ng,
    neogeo16_to_rgb24,
    rgb24_to_neogeo16,
)

FIXED_GROUP_SLOT: Dict[str, int] = {
    "dutch_normal": 16, "dutch_mud": 17, "blain_normal": 18, "blain_mud": 19,
    "billy_normal": 20, "billy_mud": 21, "dillon_normal": 22, "dillon_mud": 23,
    "anna_normal": 24,  "anna_mud": 25,
    "port_dutch": 26,   "port_blain": 27, "port_billy": 28, "port_dillon": 29,
    "port_anna": 30,    "port_mud": 31,
    "guerrilla": 32,    "predator": 33,  "hound": 35, "predator_cloak": 36,
    "elder_p1": 37,     "elder_p2": 38,
    "palm_green": 39,   "palm_dmg": 40,  "ruin_stone": 41, "cliff_rock": 42,
    "prop_wood": 43,    "prop_metal": 44,"prop_veh": 45,   "prop_wreck": 46,
    "loot_gold": 47,    "loot_green": 48,"roul_gold": 49,
    "fx_weapons": 50,   "fx_laser": 51,  "fx_plasma": 52,  "fx_explosion": 53,
    "hud_arr_warm": 54, "hud_arr_cool": 55,
    "huey_body": 56,    "huey_fx": 57,   "huey_dust": 58,  "huey_shadow": 59,
    "medallion_0": 60,  "medallion_1": 61, "medallion_2": 62, "medallion_3": 63,
    "medallion_4": 64,  "medallion_5": 65, "medallion_6": 66, "medallion_7": 67,
    "medallion_8": 68,  "medallion_9": 69, "medallion_10": 70,"medallion_11": 71,
    "radar_hud": 72,    "c4_bomb": 73,
    "htp_joy": 74,      "htp_btn_a": 75,  "htp_btn_b": 76, "htp_start": 77,
    "htp_badge": 78,    "jungle_floor": 79,
    "bellevue_url": 80, "logo_hunter": 81, "sel_cursor": 82,
    "start_off": 83,    "start_on": 84,
    "palm_wall": 85,    "palm_arch": 86,   "floor_decal": 87,
    "gore_crimson": 88, "gore_puddle": 89, "gore_alien": 90,
    "bunker_url": 91,   "port_dim_0": 92,  "port_dim_1": 93,
    "port_dim_2": 94,   "port_dim_3": 95,  "hth_cage": 96,
    "hth_pow": 97,      "hth_medkit": 98,  "hth_bridge": 99,
    "pred_head_drop": 100, "deck_cursor": 101,
    "deck_mini_p0": 102,   "deck_mini_p1": 103, "deck_mini_p2": 104,
    "deck_mini_p3": 105,   "deck_mini_p4": 106,
    "enemy_officer": 107,  "enemy_soldier": 108,
    "pred_berserk": 109,   "elder_staff": 110,
    "pred_hunter": 111,    "enemy_machete": 112,
    "enemy_heavy": 113,    "enemy_commando": 114,
    "enemy_flamer": 115,   "pred_spear": 116,
    "pred_shadow": 117,
}

HERO_MUD_DERIVE: Tuple[Tuple[int, int, str, bool], ...] = (
    (16, 17, "dutch_mud",  True),   # Preserves Dutch's signature red headband + 1px black outline!
    (18, 19, "blain_mud",  False),
    (20, 21, "billy_mud",  True),
    (22, 23, "dillon_mud", False),
    (24, 25, "anna_mud",   True),
)

from build_continuous_maps import build_all_continuous_maps, emit_continuous_maps_c

MPAL_FIRST_SLOT = 118
MPAL_CLUSTER_COUNT = 108


def extract_15_ng_colors(pixels_rgb: np.ndarray) -> Tuple[np.ndarray, List[int]]:
    if pixels_rgb.shape[0] == 0:
        return np.zeros((15, 3), dtype=np.int32), [0x8000] * 16
    sample = pixels_rgb[:: max(1, pixels_rgb.shape[0] // 20480)] if pixels_rgb.shape[0] > 20480 else pixels_rgb
    c_max, c_min = sample.max(axis=1), sample.min(axis=1)
    vivid = sample[((c_max.astype(np.int16) - c_min.astype(np.int16)) >= 90) & (c_max >= 155)]
    if 0 < vivid.shape[0] < (sample.shape[0] // 4):
        v_sub = vivid[:: max(1, vivid.shape[0] // 4096)]
        sample = np.concatenate([sample, v_sub, v_sub, v_sub], axis=0)
    q = Image.fromarray(sample.reshape(1, -1, 3), mode="RGB").quantize(
        colors=15, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE
    )
    raw_pal = q.getpalette() or []
    used = [int(v) for v in np.unique(np.asarray(q, dtype=np.uint8))]
    paired: List[Tuple[Tuple[int, int, int], int]] = []
    for idx in used[:15]:
        w = rgb24_to_neogeo16(raw_pal[idx * 3], raw_pal[idx * 3 + 1], raw_pal[idx * 3 + 2])
        paired.append((neogeo16_to_rgb24(w), w))
    paired.sort(key=lambda cw: 299 * cw[0][0] + 587 * cw[0][1] + 114 * cw[0][2])
    while len(paired) < 15:
        paired.append(((0, 0, 0), 0x8000))
    return np.array([p[0] for p in paired[:15]], dtype=np.int32), [0x8000] + [p[1] for p in paired[:15]]


def map_pixels_to_pal(rgb_dithered: np.ndarray, fg: np.ndarray, pal_15: np.ndarray) -> np.ndarray:
    idx_map = np.zeros(rgb_dithered.shape[:2], dtype=np.uint8)
    if not fg.any():
        return idx_map
    diff = rgb_dithered[fg].astype(np.int32)[:, None, :] - pal_15[None, :, :]
    dist = 2 * (diff[:, :, 0] ** 2) + 4 * (diff[:, :, 1] ** 2) + 3 * (diff[:, :, 2] ** 2)
    idx_map[fg] = np.argmin(dist, axis=1).astype(np.uint8) + 1
    return idx_map


def cluster_multipal_tiles(
    mpal_entries: List[Dict[str, object]], rgba_cache: Dict[str, np.ndarray],
) -> Tuple[Dict[int, Tuple[str, List[int]]], Dict[str, Tuple[np.ndarray, List[int]]]]:
    tile_records: List[Tuple[str, int, int, np.ndarray, np.ndarray]] = []
    feats: List[np.ndarray] = []

    for entry in mpal_entries:
        name = str(entry["name"])
        rgba = rgba_cache[name]
        rgb_raw, alpha = rgba[:, :, :3], rgba[:, :, 3]
        is_mag = (rgb_raw[:, :, 0] == 255) & (rgb_raw[:, :, 1] == 0) & (rgb_raw[:, :, 2] == 255) & (alpha == 0)
        fg = (alpha >= 128) & (~is_mag)
        dith = apply_bayer_dither_rgb(rgb_raw, fg=fg, strength=3)
        h, w, _ = rgba.shape
        for s in range(w // 16):
            for t in range(h // 16):
                sr = dith[t * 16:(t + 1) * 16, s * 16:(s + 1) * 16]
                sf = fg[t * 16:(t + 1) * 16, s * 16:(s + 1) * 16]
                if sf.any():
                    px = sr[sf].astype(np.float32)
                    feat = np.concatenate([np.percentile(px, 25, axis=0), np.percentile(px, 50, axis=0), np.percentile(px, 75, axis=0)])
                else:
                    feat = np.zeros(9, dtype=np.float32)
                tile_records.append((name, s, t, sr, sf))
                feats.append(feat)

    feat_mat = np.vstack(feats) if feats else np.zeros((1, 9), dtype=np.float32)
    n_tiles = feat_mat.shape[0]
    k = min(MPAL_CLUSTER_COUNT, max(1, n_tiles))
    rng = np.random.default_rng(19970520)

    centers = np.empty((k, feat_mat.shape[1]), dtype=np.float32)
    centers[0] = feat_mat[0]
    min_d2 = np.sum((feat_mat - centers[0]) ** 2, axis=1)
    for ci in range(1, k):
        centers[ci] = feat_mat[int(np.argmax(min_d2))]
        min_d2 = np.minimum(min_d2, np.sum((feat_mat - centers[ci]) ** 2, axis=1))

    labels = np.zeros(n_tiles, dtype=np.int32)
    for _ in range(10):
        d2 = np.sum(feat_mat ** 2, axis=1, keepdims=True) - 2.0 * (feat_mat @ centers.T) + np.sum(centers ** 2, axis=1)[None, :]
        labels = np.argmin(d2, axis=1)
        for ci in range(k):
            mem = feat_mat[labels == ci]
            centers[ci] = mem.mean(axis=0) if mem.shape[0] > 0 else feat_mat[int(rng.integers(0, n_tiles))]

    cluster_pals_24 = np.zeros((k, 15, 3), dtype=np.int32)
    pal_slots_out: Dict[int, Tuple[str, List[int]]] = {}
    for ci in range(k):
        pix = [tile_records[ti][3][tile_records[ti][4]] for ti in np.where(labels == ci)[0] if tile_records[ti][4].any()]
        pal_arr, ng_words = extract_15_ng_colors(np.concatenate(pix, axis=0) if pix else np.zeros((0, 3), dtype=np.uint8))
        cluster_pals_24[ci] = pal_arr
        pal_slots_out[MPAL_FIRST_SLOT + ci] = (f"mpal_cluster_{ci:03d}", ng_words)

    d2_f = np.sum(feat_mat ** 2, axis=1, keepdims=True) - 2.0 * (feat_mat @ centers.T) + np.sum(centers ** 2, axis=1)[None, :]
    top_cands = np.argsort(d2_f, axis=1)[:, : min(6, k)]

    grids: Dict[str, Tuple[np.ndarray, List[List[int]]]] = {
        str(e["name"]): (
            np.zeros(rgba_cache[str(e["name"])].shape[:2], dtype=np.uint8),
            [[MPAL_FIRST_SLOT] * (rgba_cache[str(e["name"])].shape[0] // 16) for _ in range(rgba_cache[str(e["name"])].shape[1] // 16)],
        )
        for e in mpal_entries
    }
    for ti, (name, s, t, sr, sf) in enumerate(tile_records):
        idx_canvas, slot_grid = grids[name]
        if not sf.any():
            continue
        pts = sr[sf].astype(np.int32)
        best_ci, best_err = int(top_cands[ti, 0]), 1 << 60
        for ci_cand in top_cands[ti]:
            diff = pts[:, None, :] - cluster_pals_24[int(ci_cand)][None, :, :]
            err = int(np.min(2 * (diff[:, :, 0] ** 2) + 4 * (diff[:, :, 1] ** 2) + 3 * (diff[:, :, 2] ** 2), axis=1).sum())
            if err < best_err:
                best_err, best_ci = err, int(ci_cand)
        idx_canvas[t * 16:(t + 1) * 16, s * 16:(s + 1) * 16] = map_pixels_to_pal(sr, sf, cluster_pals_24[best_ci])
        slot_grid[s][t] = MPAL_FIRST_SLOT + best_ci

    return pal_slots_out, {
        n: (c, [sg[s][t] for s in range(len(sg)) for t in range(len(sg[0]))])
        for n, (c, sg) in grids.items()
    }


def encode_crom_tile(tile_16x16: np.ndarray) -> Tuple[bytes, bytes]:
    flat = tile_16x16.reshape(256)
    crom1, crom2, pos = bytearray(64), bytearray(64), 0
    for block_start in (8, 136, 0, 128):
        off = block_start
        for _ in range(8):
            bp0 = bp1 = bp2 = bp3 = 0
            for x in range(8):
                col = int(flat[off]) & 0x0F
                bp0 |= ((col >> 0) & 1) << x
                bp1 |= ((col >> 1) & 1) << x
                bp2 |= ((col >> 2) & 1) << x
                bp3 |= ((col >> 3) & 1) << x
                off += 1
            crom1[pos], crom1[pos + 1] = bp0, bp1
            crom2[pos], crom2[pos + 1] = bp2, bp3
            pos += 2
            off += 8
    return bytes(crom1), bytes(crom2)


def emit_c_files(
    header_path: str, source_path: str, assets_meta: List[Dict[str, object]],
    palettes_ng: List[Tuple[str, int, List[int]]], tile_pal_table: List[int],
) -> None:
    os.makedirs(os.path.dirname(os.path.abspath(header_path)), exist_ok=True)
    os.makedirs(os.path.dirname(os.path.abspath(source_path)), exist_ok=True)

    lines_h = [
        "/* Auto-generated by tools/quantize_crom.py — DO NOT EDIT */",
        "#ifndef HUNTER_CROM_ASSETS_H",
        "#define HUNTER_CROM_ASSETS_H",
        '#include "neogeo_hw.h"',
        "#define CROM_USER_TILE_BASE 256u",
        "#define PAL_HIT_FLASH_WHITE 14u",
        "#define PAL_HERO_MUD_DUTCH  17u",
        "#define PAL_HERO_MUD_BLAIN  19u",
        "#define PAL_HERO_MUD_BILLY  21u",
        "#define PAL_HERO_MUD_DILLON 23u",
        "#define PAL_HERO_MUD_ANNA   25u",
        f"#define CROM_MPAL_FIRST_SLOT {MPAL_FIRST_SLOT}u",
        "typedef struct __attribute__((aligned(16))) { u16 base_tile, tile_pal_offset, logical_w, logical_h; u8 palette_slot, hw_strips, hw_tiles_tall, has_tile_pals; } crom_asset_t;",
        "typedef struct { u16 slot; u16 colors[16]; } crom_palette_entry_t;",
        f"#define CROM_PALETTE_COUNT   {len(palettes_ng)}u",
        f"#define CROM_ASSET_COUNT     {len(assets_meta)}u",
        f"#define CROM_TILE_PAL_COUNT  {max(1, len(tile_pal_table))}u",
        "extern const crom_palette_entry_t g_crom_palettes[CROM_PALETTE_COUNT];",
        "extern const crom_asset_t g_crom_assets[CROM_ASSET_COUNT];",
        "extern const u8 g_crom_tile_pals[CROM_TILE_PAL_COUNT];",
    ]
    lines_h.append("enum {")
    for i in range(0, len(assets_meta), 6):
        row = " ".join(f"CROM_ID_{str(m['name']).upper()} = {i + k}u," for k, m in enumerate(assets_meta[i:i + 6]))
        lines_h.append(f"    {row}")
    lines_h.extend(["};", "#endif /* HUNTER_CROM_ASSETS_H */\n"])
    with open(header_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines_h))

    lines_c = ['/* Auto-generated by tools/quantize_crom.py */', '#include "crom_assets.h"',
               "const crom_palette_entry_t g_crom_palettes[CROM_PALETTE_COUNT] = {"]
    for i in range(0, len(palettes_ng), 4):
        row = " ".join(
            f"{{{s}u,{{{','.join(f'0x{w:04x}u' for w in ws)}}}}},"
            for _g, s, ws in palettes_ng[i:i + 4]
        )
        lines_c.append(f"    {row}")
    lines_c.extend(["};", "const u8 g_crom_tile_pals[CROM_TILE_PAL_COUNT] = {"])
    tp_vals = tile_pal_table if tile_pal_table else [16]
    for i in range(0, len(tp_vals), 64):
        lines_c.append("    " + ",".join(f"{v}u" for v in tp_vals[i:i + 64]) + ",")
    lines_c.extend(["};", "const crom_asset_t g_crom_assets[CROM_ASSET_COUNT] = {"])
    for i in range(0, len(assets_meta), 6):
        row = " ".join(
            f"{{{m['base_tile']}u,{m['tile_pal_offset']}u,{m['logical_w']}u,{m['logical_h']}u,{m['palette_slot']}u,{m['hw_strips']}u,{m['hw_tiles_tall']}u,{m['has_tile_pals']}u}},"
            for m in assets_meta[i:i + 6]
        )
        lines_c.append(f"    {row}")
    lines_c.append("};\n")
    with open(source_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines_c))


def main() -> None:
    parser = argparse.ArgumentParser(description="Multi-Palette RGB555 + Bayer 2x2 Neo Geo CROM Quantizer.")
    parser.add_argument("--manifest", required=True)
    parser.add_argument("--c1", required=True)
    parser.add_argument("--c2", required=True)
    parser.add_argument("--out-header", required=True)
    parser.add_argument("--out-source", required=True)
    parser.add_argument("--preview", default="")
    parser.add_argument("--assets-dir", default="assets_raw")
    parser.add_argument("--out-map-header", default="build/generated/continuous_maps.h")
    parser.add_argument("--out-map-source", default="build/generated/continuous_maps.c")
    parser.add_argument("--base-tile", type=int, default=256)
    parser.add_argument("--crom-size", type=lambda x: int(x, 0), default=0x100000)
    args = parser.parse_args()

    with open(args.manifest, "r", encoding="utf-8") as f:
        manifest: List[Dict[str, object]] = json.load(f)

    rgba_cache = {str(e["name"]): np.array(Image.open(str(e["file"])).convert("RGBA"), dtype=np.uint8) for e in manifest}
    single_groups: Dict[str, List[Dict[str, object]]] = {}
    mpal_entries: List[Dict[str, object]] = []
    for entry in manifest:
        if bool(entry.get("multi_pal", False)):
            mpal_entries.append(entry)
        else:
            single_groups.setdefault(str(entry["group"]), []).append(entry)

    used_slots: Dict[int, Tuple[str, List[int]]] = {}
    indexed_single: Dict[str, Tuple[int, np.ndarray]] = {}
    next_dyn = 73
    for gname, items in single_groups.items():
        if "palette_slot" in items[0] and items[0]["palette_slot"] is not None:
            slot = int(items[0]["palette_slot"])  # type: ignore[arg-type]
        elif gname in FIXED_GROUP_SLOT:
            slot = FIXED_GROUP_SLOT[gname]
        else:
            while next_dyn in used_slots or next_dyn >= MPAL_FIRST_SLOT:
                next_dyn += 1
            slot, next_dyn = next_dyn, next_dyn + 1

        pix_list, dith_list = [], []
        for it in items:
            rgba = rgba_cache[str(it["name"])]
            rgb, alpha = rgba[:, :, :3], rgba[:, :, 3]
            fg = (alpha >= 128) & (~((rgb[:, :, 0] == 255) & (rgb[:, :, 1] == 0) & (rgb[:, :, 2] == 255) & (alpha == 0)))
            dith = apply_bayer_dither_rgb(rgb, fg=fg, strength=2)
            dith_list.append((dith, fg))
            if fg.any():
                pix_list.append(dith[fg])
        pal15, ng_words = extract_15_ng_colors(np.concatenate(pix_list, axis=0) if pix_list else np.zeros((0, 3), dtype=np.uint8))
        used_slots[slot] = (gname, ng_words)
        for it, (dith, fg) in zip(items, dith_list):
            indexed_single[str(it["name"])] = (slot, map_pixels_to_pal(dith, fg, pal15))

    for norm_slot, mud_slot, mud_name, keep_red in HERO_MUD_DERIVE:
        if norm_slot in used_slots:
            used_slots[mud_slot] = (mud_name, derive_mud_palette_ng(used_slots[norm_slot][1], keep_red_bandana=keep_red))

    mpal_slots, indexed_mpal = cluster_multipal_tiles(mpal_entries, rgba_cache)
    used_slots.update(mpal_slots)

    c1_buf, c2_buf = bytearray(args.base_tile * 64), bytearray(args.base_tile * 64)
    cur_tile, tile_pal_table, assets_meta = args.base_tile, [], []
    for entry in manifest:
        name = str(entry["name"])
        if bool(entry.get("multi_pal", False)):
            idx_img, t_slots = indexed_mpal[name]
            tp_off, pal_slot, has_tp = len(tile_pal_table), (t_slots[0] if t_slots else MPAL_FIRST_SLOT), 1
            tile_pal_table.extend(t_slots)
        else:
            pal_slot, idx_img = indexed_single[name]
            tp_off, has_tp = 0, 0
        lh, lw = idx_img.shape
        hw_strips, hw_tiles_tall, base_tile = lw // 16, lh // 16, cur_tile
        for s in range(hw_strips):
            for t in range(hw_tiles_tall):
                b1, b2 = encode_crom_tile(idx_img[t * 16:(t + 1) * 16, s * 16:(s + 1) * 16])
                c1_buf.extend(b1); c2_buf.extend(b2); cur_tile += 1
        assets_meta.append({
            "name": name, "base_tile": base_tile, "tile_pal_offset": tp_off, "palette_slot": pal_slot,
            "logical_w": lw, "logical_h": lh, "hw_strips": hw_strips, "hw_tiles_tall": hw_tiles_tall, "has_tile_pals": has_tp,
        })

    cmap_bundle = build_all_continuous_maps(args.assets_dir)
    for gname, slot, words in cmap_bundle["palettes"]:  # type: ignore[union-attr]
        used_slots[int(slot)] = (str(gname), list(words))
    cmap_base_tile = cur_tile
    for blk in cmap_bundle["uniq_tiles"]:  # type: ignore[union-attr]
        b1, b2 = encode_crom_tile(blk)
        c1_buf.extend(b1); c2_buf.extend(b2); cur_tile += 1
    emit_continuous_maps_c(args.out_map_header, args.out_map_source, cmap_base_tile, cmap_bundle)

    if len(c1_buf) > args.crom_size:
        raise RuntimeError(f"C-ROM overflow: {len(c1_buf)} > {args.crom_size}")
    c1_buf.extend(b"\x00" * (args.crom_size - len(c1_buf)))
    c2_buf.extend(b"\x00" * (args.crom_size - len(c2_buf)))
    os.makedirs(os.path.dirname(os.path.abspath(args.c1)), exist_ok=True)
    with open(args.c1, "wb") as f:
        f.write(c1_buf)
    with open(args.c2, "wb") as f:
        f.write(c2_buf)

    palettes_ng = [(gname, slot, words) for slot, (gname, words) in sorted(used_slots.items())]
    emit_c_files(args.out_header, args.out_source, assets_meta, palettes_ng, tile_pal_table)
    print(f"[quantize_crom] Packed {cur_tile - args.base_tile} 16x16 tiles across {len(palettes_ng)} RGB555 palettes (Bayer 2x2)")


if __name__ == "__main__":
    main()
