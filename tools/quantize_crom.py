#!/usr/bin/env python3
"""
quantize_crom.py — Jalon 1/2 (HUNTER PREDATOR / SNK Neo Geo CDZ / NGDevKit)
Quantizes 16x16-multiple RGBA PNGs to 15 colors + index 0 (#FF00FF), pre-rotates
90 deg for TATE (224x320 -> 320x224), packs C-ROMs (.c1/.c2) and emits C tables.
Palette ranges: 0..15 HUD, 16..31 Squad, 32..63 Enemies, 64..127 Biomes, 128..159 FX.
"""

import argparse
import json
import os
from typing import Dict, List, Tuple

import numpy as np
from PIL import Image


# Canonical palette slot assignments respecting .antigravityrules section 1
GROUP_PALETTE_SLOT: Dict[str, int] = {
    "dutch_normal": 16, "dutch_mud": 17, "blain_normal": 18, "blain_mud": 19,
    "billy_normal": 20, "billy_mud": 21, "dillon_normal": 22, "dillon_mud": 23,
    "anna_normal": 24,  "anna_mud": 25,
    "guerrilla": 32,    "predator": 33,  "hound": 35, "predator_cloak": 36,
    "elder_p1": 37,     "elder_p2": 38,
    "biome_jungle": 64, "biome_mud": 65, "biome_water": 66, "biome_dirt": 67, "biome_rock": 68,
    "props_warm": 70,   "trap_punji": 71,"trap_log": 72,    "poi_props": 73,  "poi_chopper": 74,
    "fx_weapons": 128,  "fx_loot": 129,  "fx_laser": 130,   "fx_plasma": 131, "fx_blood": 132,
}


def rgb24_to_neogeo15(rgb: Tuple[int, int, int]) -> int:
    """
    Convert 24-bit RGB tuple to Neo Geo 16-bit palette word:
      bit 15     : Dark bit
      bit 14..12 : R0, G0, B0 (LSBs of 5-bit channels)
      bit 11..8  : R4..R1
      bit 7..4   : G4..G1
      bit 3..0   : B4..B1
    Matches NGDevKit paltool.py packing bit-for-bit.
    """
    r, g, b = (int(c) >> 2 for c in rgb)  # 6-bit per channel
    darkbit = 1 if (((r & 1) + (g & 1) + (b & 1)) == 0) else 0
    r, g, b = r >> 1, g >> 1, b >> 1     # 5-bit per channel
    lsb = ((r & 1) << 2) | ((g & 1) << 1) | (b & 1)
    r4, g4, b4 = r >> 1, g >> 1, b >> 1  # 4-bit MSBs
    return (darkbit << 15) | (lsb << 12) | (r4 << 8) | (g4 << 4) | b4


def quantize_group_15colors(
    images_rgba: List[np.ndarray],
) -> Tuple[List[Tuple[int, int, int]], List[np.ndarray]]:
    """
    Quantize a group of RGBA images to at most 15 opaque colors (indices 1..15)
    with index 0 strictly reserved for transparency (alpha < 128 or #FF00FF).
    Uses deterministic Median-Cut + luminance sorting + exact nearest-color LUT
    in NumPy.
    """
    opaque_pixels_list: List[np.ndarray] = []
    masks: List[np.ndarray] = []

    for rgba in images_rgba:
        rgb = rgba[:, :, :3]
        alpha = rgba[:, :, 3]
        is_magenta = (rgb[:, :, 0] == 255) & (rgb[:, :, 1] == 0) & (rgb[:, :, 2] == 255) & (alpha == 0)
        fg = (alpha >= 128) & (~is_magenta)
        masks.append(fg)
        if fg.any():
            opaque_pixels_list.append(rgb[fg])

    if not opaque_pixels_list:
        palette_rgb = [(255, 0, 255)] + [(0, 0, 0)] * 15
        indexed_imgs = [np.zeros(rgba.shape[:2], dtype=np.uint8) for rgba in images_rgba]
        return palette_rgb, indexed_imgs

    all_opaque = np.concatenate(opaque_pixels_list, axis=0)

    # Pack opaque pixels into synthetic strip for Pillow MEDIANCUT to <= 15 colors
    n_px = all_opaque.shape[0]
    strip = Image.fromarray(all_opaque.reshape(1, n_px, 3), mode="RGB")
    q_strip = strip.quantize(colors=15, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    raw_pal = q_strip.getpalette() or []
    used_indices = [int(v) for v in np.unique(np.asarray(q_strip, dtype=np.uint8))]

    extracted_colors: List[Tuple[int, int, int]] = []
    for idx in used_indices[:15]:
        r = raw_pal[idx * 3 + 0]
        g = raw_pal[idx * 3 + 1]
        b = raw_pal[idx * 3 + 2]
        if (r, g, b) == (255, 0, 255):
            b = 254  # Prevent collision with transparent key #FF00FF
        extracted_colors.append((r, g, b))

    # Sort opaque colors by perceptual luminance (dark -> bright) for clean palette layout
    extracted_colors.sort(key=lambda c: 299 * c[0] + 587 * c[1] + 114 * c[2])

    while len(extracted_colors) < 15:
        extracted_colors.append((0, 0, 0))

    palette_rgb: List[Tuple[int, int, int]] = [(255, 0, 255)] + extracted_colors[:15]
    pal_arr = np.array(extracted_colors[:15], dtype=np.int32)  # shape (15, 3)

    # Map every opaque pixel in the group to nearest quantized color (indices 1..15)
    indexed_imgs: List[np.ndarray] = []
    for rgba, fg in zip(images_rgba, masks):
        h, w, _ = rgba.shape
        idx_map = np.zeros((h, w), dtype=np.uint8)
        if fg.any():
            pts = rgba[:, :, :3][fg].astype(np.int32)  # (N, 3)
            diffs = pts[:, None, :] - pal_arr[None, :, :]
            dists = (diffs * diffs).sum(axis=2)
            nearest = np.argmin(dists, axis=1).astype(np.uint8) + 1
            idx_map[fg] = nearest
        indexed_imgs.append(idx_map)

    return palette_rgb, indexed_imgs


def rotate_indexed_for_tate(idx_img: np.ndarray, rotation: str) -> np.ndarray:
    """
    Pre-rotate an upright WxH logical sprite/tile into HxW Neo Geo hardware space:
      - 'cw'  (90 deg clockwise, default): upright on standard 90-CCW TATE cabinet.
      - 'ccw' (90 deg counter-clockwise): upright on 90-CW TATE cabinet.
      - 'none': unrotated.
    """
    if rotation == "cw":
        return np.rot90(idx_img, k=-1)
    if rotation == "ccw":
        return np.rot90(idx_img, k=1)
    return idx_img.copy()


def encode_crom_tile(tile_16x16: np.ndarray) -> Tuple[bytes, bytes]:
    """
    Encode a 16x16 uint8 (0..15) array into Neo Geo C-ROM planar pair (64B c1, 64B c2).
    Four 8x8 quadrants in hardware order: top-right (8), bottom-right (136),
    top-left (0), bottom-left (128). Matches NGDevKit tiletool.py bit-for-bit.
    """
    flat = tile_16x16.reshape(256)
    crom1 = bytearray(64)
    crom2 = bytearray(64)
    pos = 0

    for block_start in (8, 136, 0, 128):
        off = block_start
        for _y in range(8):
            bp0 = 0
            bp1 = 0
            bp2 = 0
            bp3 = 0
            for x in range(8):
                col = int(flat[off]) & 0x0F
                bp0 |= ((col >> 0) & 1) << x
                bp1 |= ((col >> 1) & 1) << x
                bp2 |= ((col >> 2) & 1) << x
                bp3 |= ((col >> 3) & 1) << x
                off += 1
            crom1[pos] = bp0
            crom1[pos + 1] = bp1
            crom2[pos] = bp2
            crom2[pos + 1] = bp3
            pos += 2
            off += 8

    return bytes(crom1), bytes(crom2)


def emit_c_files(
    header_path: str,
    source_path: str,
    assets_meta: List[Dict[str, object]],
    palettes_ng: List[Tuple[str, int, List[int]]],
) -> None:
    os.makedirs(os.path.dirname(os.path.abspath(header_path)), exist_ok=True)
    os.makedirs(os.path.dirname(os.path.abspath(source_path)), exist_ok=True)

    lines_h: List[str] = [
        "/* Auto-generated by tools/quantize_crom.py — DO NOT EDIT */",
        "#ifndef HUNTER_CROM_ASSETS_H",
        "#define HUNTER_CROM_ASSETS_H",
        "",
        "#include <ngdevkit/types.h>",
        "",
        "#define CROM_USER_TILE_BASE 256u",
        "",
    ]

    for gname, slot, _words in palettes_ng:
        macro = f"PAL_{gname.upper()}"
        lines_h.append(f"#define {macro:24s} {slot}u")
    lines_h.append("")

    for meta in assets_meta:
        uname = str(meta["name"]).upper()
        lines_h.append(f"#define ASSET_{uname}_TILE      {meta['base_tile']}u")
        lines_h.append(f"#define ASSET_{uname}_PAL       {meta['palette_slot']}u")
        lines_h.append(f"#define ASSET_{uname}_LOG_W     {meta['logical_w']}u")
        lines_h.append(f"#define ASSET_{uname}_LOG_H     {meta['logical_h']}u")
        lines_h.append(f"#define ASSET_{uname}_HW_STRIPS {meta['hw_strips']}u")
        lines_h.append(f"#define ASSET_{uname}_HW_TILES  {meta['hw_tiles_tall']}u")
        lines_h.append("")

    lines_h.extend(
        [
            "typedef struct {",
            "    u16 base_tile;",
            "    u8  palette_slot;",
            "    u8  logical_w;",
            "    u8  logical_h;",
            "    u8  hw_strips;",
            "    u8  hw_tiles_tall;",
            "    u8  reserved;",
            "} crom_asset_t;",
            "",
            "typedef struct {",
            "    u16 slot;",
            "    u16 colors[16];",
            "} crom_palette_entry_t;",
            "",
            f"#define CROM_PALETTE_COUNT {len(palettes_ng)}u",
            f"#define CROM_ASSET_COUNT   {len(assets_meta)}u",
            "",
            "extern const crom_palette_entry_t g_crom_palettes[CROM_PALETTE_COUNT];",
            "extern const crom_asset_t g_crom_assets[CROM_ASSET_COUNT];",
            "",
        ]
    )

    for idx, meta in enumerate(assets_meta):
        uname = str(meta["name"]).upper()
        lines_h.append(f"#define CROM_ID_{uname:16s} {idx}u")

    lines_h.extend(["", "#endif /* HUNTER_CROM_ASSETS_H */", ""])
    with open(header_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines_h))

    lines_c: List[str] = [
        "/* Auto-generated by tools/quantize_crom.py — DO NOT EDIT */",
        '#include "crom_assets.h"',
        "",
        "const crom_palette_entry_t g_crom_palettes[CROM_PALETTE_COUNT] = {",
    ]
    for gname, slot, words in palettes_ng:
        hex_words = ", ".join(f"0x{w:04x}u" for w in words)
        lines_c.append(f"    /* {gname} (slot {slot}) */")
        lines_c.append(f"    {{ {slot}u, {{ {hex_words} }} }},")
    lines_c.append("};")
    lines_c.append("")

    lines_c.append("const crom_asset_t g_crom_assets[CROM_ASSET_COUNT] = {")
    for meta in assets_meta:
        lines_c.append(
            f"    /* {meta['name']} */ "
            f"{{ {meta['base_tile']}u, {meta['palette_slot']}u, "
            f"{meta['logical_w']}u, {meta['logical_h']}u, "
            f"{meta['hw_strips']}u, {meta['hw_tiles_tall']}u, 0u }},"
        )
    lines_c.append("};")
    lines_c.append("")

    with open(source_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines_c))


def main() -> None:
    parser = argparse.ArgumentParser(description="Quantize 15+1 Neo Geo sprites/tiles and pack TATE C-ROMs.")
    parser.add_argument("--manifest", required=True, help="Input JSON manifest from normalize_ai_sheet.py")
    parser.add_argument("--c1", required=True, help="Output C-ROM 1 path (.c1)")
    parser.add_argument("--c2", required=True, help="Output C-ROM 2 path (.c2)")
    parser.add_argument("--out-header", required=True, help="Generated C header path")
    parser.add_argument("--out-source", required=True, help="Generated C source path")
    parser.add_argument("--preview", default="", help="Optional quantized PNG preview path")
    parser.add_argument("--rotation", choices=("cw", "ccw", "none"), default="cw", help="TATE pre-rotation")
    parser.add_argument("--base-tile", type=int, default=256, help="First CROM tile index (default 256)")
    parser.add_argument("--crom-size", type=lambda x: int(x, 0), default=0x100000, help="Bytes per C-ROM")
    args = parser.parse_args()

    if (args.crom_size & (args.crom_size - 1)) != 0:
        raise ValueError(f"C-ROM size must be a power of 2, got {args.crom_size}")

    with open(args.manifest, "r", encoding="utf-8") as f:
        manifest: List[Dict[str, object]] = json.load(f)

    groups: Dict[str, List[Dict[str, object]]] = {}
    for entry in manifest:
        groups.setdefault(str(entry["group"]), []).append(entry)

    next_auto_slot = 18
    palettes_ng: List[Tuple[str, int, List[int]]] = []
    indexed_by_name: Dict[str, Tuple[int, List[Tuple[int, int, int]], np.ndarray]] = {}

    for gname, items in groups.items():
        slot = int(items[0]["palette_slot"]) if "palette_slot" in items[0] else GROUP_PALETTE_SLOT.get(gname, next_auto_slot)
        if gname not in GROUP_PALETTE_SLOT and "palette_slot" not in items[0]:
            next_auto_slot += 1

        rgba_list = [np.array(Image.open(str(it["file"])).convert("RGBA"), dtype=np.uint8) for it in items]
        pal_rgb, idx_imgs = quantize_group_15colors(rgba_list)

        # Index 0 in Neo Geo palette RAM is hardware transparent (0x8000)
        ng_words = [0x8000] + [rgb24_to_neogeo15(c) for c in pal_rgb[1:16]]
        palettes_ng.append((gname, slot, ng_words))

        for it, idx_im in zip(items, idx_imgs):
            indexed_by_name[str(it["name"])] = (slot, pal_rgb, idx_im)

    # Reserve tiles 0..(base_tile - 1) as blank transparent 16x16 tiles (64 bytes each in c1 & c2)
    c1_buf = bytearray(args.base_tile * 64)
    c2_buf = bytearray(args.base_tile * 64)
    cur_tile = args.base_tile

    assets_meta: List[Dict[str, object]] = []
    preview_thumbs: List[Image.Image] = []

    for entry in manifest:
        name = str(entry["name"])
        slot, pal_rgb, idx_logical = indexed_by_name[name]
        lh, lw = idx_logical.shape
        if (lw % 16) != 0 or (lh % 16) != 0:
            raise ValueError(f"Asset {name} ({lw}x{lh}) is not a multiple of 16x16")

        idx_hw = rotate_indexed_for_tate(idx_logical, args.rotation)
        hw_h_px, hw_w_px = idx_hw.shape
        hw_strips = hw_w_px // 16
        hw_tiles_tall = hw_h_px // 16

        base_tile = cur_tile
        # Slice column-major (strip-by-strip, top-to-bottom within each strip)
        # so Neo Geo vertical sprite strip `s` reads sequential tiles!
        for s in range(hw_strips):
            for t in range(hw_tiles_tall):
                tile_16 = idx_hw[t * 16 : (t + 1) * 16, s * 16 : (s + 1) * 16]
                b1, b2 = encode_crom_tile(tile_16)
                c1_buf.extend(b1)
                c2_buf.extend(b2)
                cur_tile += 1

        assets_meta.append({
            "name": name, "base_tile": base_tile, "palette_slot": slot,
            "logical_w": lw, "logical_h": lh, "hw_strips": hw_strips, "hw_tiles_tall": hw_tiles_tall,
        })

        # Render RGB preview of quantized logical upright asset
        rgb_vis = np.zeros((lh, lw, 3), dtype=np.uint8)
        for p_idx, col in enumerate(pal_rgb):
            mask = idx_logical == p_idx
            rgb_vis[mask] = (24, 28, 34) if p_idx == 0 else col
        preview_thumbs.append(Image.fromarray(rgb_vis, mode="RGB"))

        print(
            f"[quantize_crom] {name:14s}: logical={lw}x{lh} -> TATE({args.rotation}) "
            f"strips={hw_strips}x{hw_tiles_tall} tiles=[{base_tile}..{cur_tile - 1}] pal={slot}"
        )

    if len(c1_buf) > args.crom_size:
        raise RuntimeError(f"C-ROM overflow: {len(c1_buf)} > {args.crom_size}")

    # Pad sprite bitplane banks to target power-of-two capacity
    c1_buf.extend(b"\x00" * (args.crom_size - len(c1_buf)))
    c2_buf.extend(b"\x00" * (args.crom_size - len(c2_buf)))

    os.makedirs(os.path.dirname(os.path.abspath(args.c1)), exist_ok=True)
    os.makedirs(os.path.dirname(os.path.abspath(args.c2)), exist_ok=True)
    with open(args.c1, "wb") as f:
        f.write(c1_buf)
    with open(args.c2, "wb") as f:
        f.write(c2_buf)

    emit_c_files(args.out_header, args.out_source, assets_meta, palettes_ng)

    if args.preview and preview_thumbs:
        os.makedirs(os.path.dirname(os.path.abspath(args.preview)), exist_ok=True)
        pad = 4
        total_w = sum(im.width + pad for im in preview_thumbs) + pad
        max_h = max(im.height for im in preview_thumbs) + pad * 2
        canvas = Image.new("RGB", (total_w, max_h), (17, 19, 22))
        cx = pad
        for im in preview_thumbs:
            canvas.paste(im, (cx, pad))
            cx += im.width + pad
        canvas = canvas.resize((canvas.width * 4, canvas.height * 4), Image.Resampling.NEAREST)
        canvas.save(args.preview)

    print(
        f"[quantize_crom] Packed {cur_tile - args.base_tile} 16x16 tiles "
        f"({len(palettes_ng)} palettes) -> {args.c1}, {args.c2} ({args.crom_size} bytes each)"
    )


if __name__ == "__main__":
    main()
