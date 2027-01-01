#!/usr/bin/env python3
"""build_continuous_maps.py — Continuous Shock-Troopers Neo Geo Map Slicer, 4-Pal Quantizer & Collision Builder."""

from __future__ import annotations
import argparse, os
from collections import deque
from typing import Dict, List, Tuple
import numpy as np
from PIL import Image, ImageEnhance

from asset_utils import apply_bayer_dither_rgb, neogeo16_to_rgb24, resolve_raw_asset, rgb24_to_neogeo16

COLL_GROUND = 0
COLL_VOID = 1
COLL_WALL = 2
COLL_SURF_MUD = 4

BIOME_SPECS: Tuple[Tuple[int, str, int, int, int], ...] = (
    (1, "hd_map_base_biome1", 40, 60, 240),
    (2, "hd_map_base_biome2", 48, 64, 244),
    (3, "hd_map_base_biome3", 40, 60, 248),
)


def _quantize_biome_4pals(
    rgb: np.ndarray, tw: int, th: int, base_pal_slot: int
) -> Tuple[List[Tuple[str, int, List[int]]], np.ndarray, np.ndarray]:
    """Quantize continuous (th*16, tw*16, 3) image into 4 dedicated 15-color opaque RGB555 palettes."""
    fg = np.ones((th * 16, tw * 16), dtype=bool)
    dith = apply_bayer_dither_rgb(rgb, fg=fg, strength=2)
    tiles_rgb = dith.reshape(th, 16, tw, 16, 3).transpose(0, 2, 1, 3, 4).reshape(th * tw, 256, 3)

    feats = np.vstack([
        np.concatenate([np.percentile(t, 20, axis=0), np.percentile(t, 50, axis=0), np.percentile(t, 80, axis=0)])
        for t in tiles_rgb
    ]).astype(np.float32)

    centers = np.empty((4, 9), dtype=np.float32)
    centers[0] = feats[0]
    min_d2 = np.sum((feats - centers[0]) ** 2, axis=1)
    for k in range(1, 4):
        centers[k] = feats[int(np.argmax(min_d2))]
        min_d2 = np.minimum(min_d2, np.sum((feats - centers[k]) ** 2, axis=1))
    labels = np.zeros(th * tw, dtype=np.int32)
    for _ in range(12):
        d2 = np.sum((feats[:, None, :] - centers[None, :, :]) ** 2, axis=2)
        labels = np.argmin(d2, axis=1)
        for k in range(4):
            if np.any(labels == k):
                centers[k] = feats[labels == k].mean(axis=0)

    pals_24 = np.zeros((4, 15, 3), dtype=np.int32)
    pals_ng: List[List[int]] = [[0x8000] * 16 for _ in range(4)]
    for k in range(4):
        px = tiles_rgb[labels == k].reshape(-1, 3)
        if px.shape[0] == 0:
            px = tiles_rgb.reshape(-1, 3)
        sub = px[:: max(1, px.shape[0] // 24576)]
        q = Image.fromarray(sub.reshape(1, -1, 3), "RGB").quantize(
            colors=15, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE
        )
        rp = q.getpalette() or []
        paired: List[Tuple[Tuple[int, int, int], int]] = []
        for idx in np.unique(np.asarray(q, dtype=np.uint8))[:15]:
            w16 = rgb24_to_neogeo16(rp[int(idx) * 3], rp[int(idx) * 3 + 1], rp[int(idx) * 3 + 2])
            paired.append((neogeo16_to_rgb24(w16), w16))
        while len(paired) < 15:
            paired.append(((12, 12, 12), rgb24_to_neogeo16(12, 12, 12)))
        paired.sort(key=lambda cw: 299 * cw[0][0] + 587 * cw[0][1] + 114 * cw[0][2])
        pals_24[k] = np.array([p[0] for p in paired[:15]], dtype=np.int32)
        pals_ng[k] = [0x8000] + [p[1] for p in paired[:15]]

    # 3 rounds of border-weighted perceptual Lloyd refinement for 0 seam across 16x16 edges
    w_pix = np.ones((16, 16), dtype=np.int32)
    w_pix[0, :] = w_pix[-1, :] = w_pix[:, 0] = w_pix[:, -1] = 4
    w_flat = w_pix.reshape(1, 256)
    best_p = np.zeros(th * tw, dtype=np.uint8)
    best_idx = np.ones((th * tw, 256), dtype=np.uint8)

    for _ in range(3):
        best_err = np.full(th * tw, 1 << 60, dtype=np.int64)
        for k in range(4):
            diff = tiles_rgb.astype(np.int32)[:, :, None, :] - pals_24[k][None, None, :, :]
            dist = 2 * (diff[:, :, :, 0] ** 2) + 4 * (diff[:, :, :, 1] ** 2) + 3 * (diff[:, :, :, 2] ** 2)
            idx = np.argmin(dist, axis=2)
            err = (np.min(dist, axis=2) * w_flat).sum(axis=1)
            m = err < best_err
            best_err[m] = err[m]
            best_p[m] = k
            best_idx[m] = idx[m].astype(np.uint8) + 1
        for k in range(4):
            tsel = best_p == k
            if not np.any(tsel):
                continue
            sr, si = tiles_rgb[tsel], best_idx[tsel]
            new_words = [0x8000]
            for c in range(1, 16):
                mc = si == c
                if np.any(mc):
                    avg = sr[mc].mean(axis=0)
                    w16 = rgb24_to_neogeo16(int(round(avg[0])), int(round(avg[1])), int(round(avg[2])))
                else:
                    w16 = pals_ng[k][c]
                pals_24[k, c - 1] = neogeo16_to_rgb24(w16)
                new_words.append(w16)
            pals_ng[k] = new_words

    assert int(best_idx.min()) >= 1 and int(best_idx.max()) <= 15, "Map tiles must be 100% opaque (1..15)!"
    pal_entries = [
        (f"cmap_b{base_pal_slot}_{k}", base_pal_slot + k, pals_ng[k]) for k in range(4)
    ]
    pal_grid = (best_p.reshape(th, tw) + base_pal_slot).astype(np.uint8)
    idx_tiles = best_idx.reshape(th, tw, 16, 16)
    return pal_entries, idx_tiles, pal_grid


def build_biome1_colmap() -> np.ndarray:
    """Biome 1 (40x60 = 640x960): Stratified cliffs, deep chasm + 2 oblique wooden bridges, North Tunnel."""
    col = np.full((60, 40), COLL_WALL, dtype=np.uint8)
    for ty in range(60):
        for tx in range(40):
            # South sandy trail & lower canyon basin (ty = 36..58)
            if 44 <= ty <= 58 and 11 <= tx <= 28:
                col[ty, tx] = COLL_GROUND
            elif 39 <= ty <= 43 and 7 <= tx <= 27:
                col[ty, tx] = COLL_GROUND
            elif 35 <= ty <= 38 and 6 <= tx <= 23:
                col[ty, tx] = COLL_GROUND
            # North-central plateau above the 2 suspension bridges (ty = 17..26)
            elif 17 <= ty <= 24 and 11 <= tx <= 30:
                col[ty, tx] = COLL_GROUND
            elif 25 <= ty <= 26 and 16 <= tx <= 32:
                col[ty, tx] = COLL_GROUND
            # Rocky stone staircase (ty = 13..16) -> upper terrace (ty = 9..12) -> North Arched Tunnel (ty = 5..9)
            elif 13 <= ty <= 16 and 16 <= tx <= 25:
                col[ty, tx] = COLL_GROUND
            elif 9 <= ty <= 12 and 19 <= tx <= 29:
                col[ty, tx] = COLL_GROUND
            elif 5 <= ty <= 8 and 23 <= tx <= 28:
                col[ty, tx] = COLL_GROUND

    # Central dark chasm (ty = 25..39): COLL_VOID everywhere across the ravine!
    for ty in range(25, 40):
        for tx in range(3, 36):
            top_edge = 25 if tx < 19 else (26 if tx < 25 else 28)
            bot_edge = 34 if tx < 14 else (36 if tx < 23 else 39)
            if top_edge <= ty <= bot_edge:
                col[ty, tx] = COLL_VOID

    # Carve ONLY the 2 oblique wooden suspension bridge corridors across the chasm!
    # Bridge 1 (Left oblique): (tx=9.5, ty=35) -> (tx=17.8, ty=25)
    for ty in range(24, 37):
        cx1 = 17.8 - (ty - 25.0) * 0.83
        for tx in range(40):
            if abs(tx - cx1) <= 1.75:
                col[ty, tx] = COLL_GROUND
    # Bridge 2 (Right oblique): (tx=20.5, ty=38) -> (tx=27.8, ty=27)
    for ty in range(26, 40):
        cx2 = 27.8 - (ty - 27.0) * 0.66
        for tx in range(40):
            if abs(tx - cx2) <= 1.75:
                col[ty, tx] = COLL_GROUND
    return col


def build_biome2_colmap() -> np.ndarray:
    """Biome 2 (48x64 = 768x1024): Jungle trees, turquoise river + 2 wooden bridges, 3 esplanades, North Gate."""
    col = np.full((64, 48), COLL_WALL, dtype=np.uint8)
    for ty in range(64):
        for tx in range(48):
            # South entry & forking cobblestone roads toward the 2 river bridges (ty = 46..62)
            if 56 <= ty <= 62 and 17 <= tx <= 29:
                col[ty, tx] = COLL_GROUND
            elif 49 <= ty <= 55 and 8 <= tx <= 39:
                col[ty, tx] = COLL_GROUND
            elif 45 <= ty <= 48 and 8 <= tx <= 39:
                col[ty, tx] = COLL_GROUND
            # Village central roads + 3 large cleared dirt esplanades (Left, Right, Upper-Center)
            elif 32 <= ty <= 39 and 8 <= tx <= 39:
                col[ty, tx] = COLL_GROUND
            elif 20 <= ty <= 31 and 4 <= tx <= 43:
                col[ty, tx] = COLL_GROUND
            elif 11 <= ty <= 19 and 12 <= tx <= 35:
                col[ty, tx] = COLL_GROUND
            # Fortified North Wooden/Stone Gate corridor (X ~ 43.8%..56.2%, Y ~ 7.8%..15.6%)
            elif 5 <= ty <= 10 and 21 <= tx <= 26:
                col[ty, tx] = COLL_GROUND

    # Continuous Turquoise River channel (Y ~ 61%..75%): COLL_VOID across the entire river!
    for tx in range(48):
        rc = 41.2 if tx < 16 else (41.2 + (tx - 16) * 0.26)
        r_top, r_bot = int(round(rc - 2.3)), int(round(rc + 2.6))
        for ty in range(max(0, r_top), min(64, r_bot + 1)):
            col[ty, tx] = COLL_VOID
        if r_top - 1 >= 0 and col[r_top - 1, tx] == COLL_GROUND:
            col[r_top - 1, tx] |= COLL_SURF_MUD

    # Re-open ONLY the 2 Wooden Bridges over the turquoise river!
    # Left Wooden Bridge: tx = 10..15 (X = 20.8%..33.3%), ty = 37..46
    col[37:47, 10:16] = COLL_GROUND
    # Right Wooden Bridge: tx = 32..38 (X = 66.7%..81.2%), ty = 41..50
    col[41:51, 32:39] = COLL_GROUND
    return col


def build_biome3_colmap() -> np.ndarray:
    """Biome 3 (40x60 = 640x960): Slab trail, ruined courtyard, stone stairs, circular arena & Stone Head."""
    col = np.full((60, 40), COLL_WALL, dtype=np.uint8)
    for ty in range(60):
        for tx in range(40):
            # South broken stone slab & roots jungle trail (ty = 41..58)
            if 41 <= ty <= 58 and 13 <= tx <= 26:
                col[ty, tx] = COLL_GROUND
            # Ruined courtyard pillared entry (ty = 39..40) & wide inner courtyard (ty = 32..38)
            elif 39 <= ty <= 40 and 15 <= tx <= 24:
                col[ty, tx] = COLL_GROUND
            elif 32 <= ty <= 38 and 7 <= tx <= 32:
                col[ty, tx] = COLL_GROUND
            # Central Grand Stone Staircase between stone balustrades (ty = 24..31, tx = 15..24)
            elif 24 <= ty <= 31 and 15 <= tx <= 24:
                col[ty, tx] = COLL_GROUND

    # Grand Circular Engraved Stone Arena (ty = 11..24) in front of the solid North Monumental Stone Head (ty <= 10)
    for ty in range(11, 25):
        for tx in range(6, 34):
            nx = (tx - 19.5) / 13.2
            ny = (ty - 17.5) / 7.2
            if (nx * nx + ny * ny) <= 1.0:
                col[ty, tx] = COLL_GROUND
    return col


def _verify_bfs(col: np.ndarray, start: Tuple[int, int], goals: List[Tuple[int, int]], label: str) -> None:
    h, w = col.shape
    sx, sy = start
    assert (col[sy, sx] & 3) == COLL_GROUND, f"{label}: spawn {start} blocked ({col[sy, sx]})!"
    vis = np.zeros((h, w), dtype=bool)
    q: deque[Tuple[int, int]] = deque([(sx, sy)])
    vis[sy, sx] = True
    while q:
        x, y = q.popleft()
        for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            nx, ny = x + dx, y + dy
            if 0 <= nx < w and 0 <= ny < h and not vis[ny, nx] and (col[ny, nx] & 3) == COLL_GROUND:
                vis[ny, nx] = True
                q.append((nx, ny))
    for gx, gy in goals:
        assert vis[gy, gx], f"{label}: goal {(gx, gy)} unreachable from {start}!"


def build_all_continuous_maps(assets_dir: str, preview_dir: str = "") -> Dict[str, object]:
    """Slice, quantize (4x15 opaque colors/biome), deduplicate (exact + H-Flip) & verify all 3 maps."""
    col_builders = {1: build_biome1_colmap, 2: build_biome2_colmap, 3: build_biome3_colmap}
    bfs_checks = {
        1: ((19, 56), [(13, 30), (24, 32), (20, 15), (25, 7)]),
        2: ((23, 60), [(12, 42), (35, 45), (10, 26), (36, 27), (23, 15), (23, 6)]),
        3: ((20, 56), [(20, 35), (20, 28), (20, 17), (10, 17), (29, 17)]),
    }

    uniq_dict: Dict[bytes, int] = {}
    uniq_tiles: List[np.ndarray] = []
    all_palettes: List[Tuple[str, int, List[int]]] = []
    biomes_out: Dict[int, Dict[str, np.ndarray]] = {}
    raw_total = 0

    for b_id, raw_stem, tw, th, base_pal in BIOME_SPECS:
        src_im = Image.open(resolve_raw_asset(assets_dir, raw_stem)).convert("RGB")
        src_im = ImageEnhance.Contrast(src_im).enhance(1.04).resize((tw * 16, th * 16), Image.Resampling.LANCZOS)
        rgb = np.array(src_im, dtype=np.uint8)

        pal_entries, idx_tiles, pal_grid = _quantize_biome_4pals(rgb, tw, th, base_pal)
        all_palettes.extend(pal_entries)

        tmap_local = np.zeros((th, tw), dtype=np.uint16)
        tmap_hflip = np.zeros((th, tw), dtype=np.uint8)
        raw_total += th * tw

        for ty in range(th):
            for tx in range(tw):
                blk = idx_tiles[ty, tx]
                k0 = blk.tobytes()
                if k0 in uniq_dict:
                    tmap_local[ty, tx] = uniq_dict[k0]
                    tmap_hflip[ty, tx] = 0
                else:
                    k1 = np.ascontiguousarray(blk[:, ::-1]).tobytes()
                    if k1 in uniq_dict:
                        tmap_local[ty, tx] = uniq_dict[k1]
                        tmap_hflip[ty, tx] = 1
                    else:
                        uid = len(uniq_tiles)
                        uniq_dict[k0] = uid
                        uniq_tiles.append(blk.copy())
                        tmap_local[ty, tx] = uid
                        tmap_hflip[ty, tx] = 0

        col_grid = col_builders[b_id]()
        _verify_bfs(col_grid, bfs_checks[b_id][0], bfs_checks[b_id][1], f"Biome{b_id}")
        biomes_out[b_id] = {
            "local_id": tmap_local,
            "hflip": tmap_hflip,
            "palmap": pal_grid,
            "colmap": col_grid,
        }

        if preview_dir:
            os.makedirs(preview_dir, exist_ok=True)
            pal_lut = {slot: np.array([neogeo16_to_rgb24(w) for w in words], dtype=np.uint8) for _, slot, words in pal_entries}
            rec = np.zeros((th * 16, tw * 16, 3), dtype=np.uint8)
            for ty in range(th):
                for tx in range(tw):
                    blk = uniq_tiles[int(tmap_local[ty, tx])]
                    if tmap_hflip[ty, tx]:
                        blk = blk[:, ::-1]
                    rec[ty * 16:(ty + 1) * 16, tx * 16:(tx + 1) * 16] = pal_lut[int(pal_grid[ty, tx])][blk]
            Image.fromarray(rec, "RGB").save(os.path.join(preview_dir, f"cmap_preview_b{b_id}.png"))

    print(
        f"[build_continuous_maps] Sliced 3 continuous maps ({raw_total} cells -> {len(uniq_tiles)} unique 16x16 tiles, "
        f"12 dedicated RGB555 palettes 240..251, 100% BFS-verified)"
    )
    return {"palettes": all_palettes, "uniq_tiles": uniq_tiles, "biomes": biomes_out}


def emit_continuous_maps_c(
    header_path: str, source_path: str, crom_base_tile: int, bundle: Dict[str, object]
) -> None:
    """Emit build/generated/continuous_maps.h and continuous_maps.c (strictly <= 400 lines each)."""
    biomes: Dict[int, Dict[str, np.ndarray]] = bundle["biomes"]  # type: ignore[assignment]
    os.makedirs(os.path.dirname(os.path.abspath(header_path)), exist_ok=True)

    h_lines = [
        "/* Auto-generated by tools/build_continuous_maps.py — DO NOT EDIT */",
        "#ifndef HUNTER_CONTINUOUS_MAPS_H",
        "#define HUNTER_CONTINUOUS_MAPS_H",
        '#include "neogeo_hw.h"',
        "#define BIOME1_MAP_W    40u",
        "#define BIOME1_MAP_H    60u",
        "#define BIOME2_MAP_W    48u",
        "#define BIOME2_MAP_H    64u",
        "#define BIOME3_MAP_W    40u",
        "#define BIOME3_MAP_H    60u",
        "#define CMAP_HFLIP_BIT  0x8000u",
        "#define CMAP_TILE_MASK  0x7FFFu",
        "extern const u16 g_biome1_tilemap[BIOME1_MAP_H][BIOME1_MAP_W];",
        "extern const u8  g_biome1_palmap[BIOME1_MAP_H][BIOME1_MAP_W];",
        "extern const u8  g_biome1_colmap[BIOME1_MAP_H][BIOME1_MAP_W];",
        "extern const u16 g_biome2_tilemap[BIOME2_MAP_H][BIOME2_MAP_W];",
        "extern const u8  g_biome2_palmap[BIOME2_MAP_H][BIOME2_MAP_W];",
        "extern const u8  g_biome2_colmap[BIOME2_MAP_H][BIOME2_MAP_W];",
        "extern const u16 g_biome3_tilemap[BIOME3_MAP_H][BIOME3_MAP_W];",
        "extern const u8  g_biome3_palmap[BIOME3_MAP_H][BIOME3_MAP_W];",
        "extern const u8  g_biome3_colmap[BIOME3_MAP_H][BIOME3_MAP_W];",
        "#endif /* HUNTER_CONTINUOUS_MAPS_H */\n",
    ]
    with open(header_path, "w", encoding="utf-8") as f:
        f.write("\n".join(h_lines))

    c_lines = ['/* Auto-generated by tools/build_continuous_maps.py */', '#include "continuous_maps.h"']
    for b_id, _, tw, th, _ in BIOME_SPECS:
        bm = biomes[b_id]
        tmap = (bm["local_id"].astype(np.uint32) + crom_base_tile) | (bm["hflip"].astype(np.uint32) << 15)
        for aname, ctype, arr in (
            (f"g_biome{b_id}_tilemap", "u16", tmap),
            (f"g_biome{b_id}_palmap", "u8", bm["palmap"]),
            (f"g_biome{b_id}_colmap", "u8", bm["colmap"]),
        ):
            c_lines.append(f"const {ctype} {aname}[{th}][{tw}] = {{")
            for r in range(0, th, 4):
                rows_txt = ",".join("{" + ",".join(f"{int(v)}u" for v in arr[rr]) + "}" for rr in range(r, min(th, r + 4)))
                c_lines.append(f"    {rows_txt},")
            c_lines.append("};")
    c_lines.append("")
    assert len(c_lines) <= 400, f"continuous_maps.c line count {len(c_lines)} > 400!"
    with open(source_path, "w", encoding="utf-8") as f:
        f.write("\n".join(c_lines))


def main() -> None:
    ap = argparse.ArgumentParser(description="Slice & quantize the 3 continuous Shock-Troopers Neo Geo maps.")
    ap.add_argument("--assets-dir", default="assets_raw")
    ap.add_argument("--preview-dir", default="build/generated")
    ap.add_argument("--out-header", default="build/generated/continuous_maps.h")
    ap.add_argument("--out-source", default="build/generated/continuous_maps.c")
    ap.add_argument("--base-tile", type=int, default=8192)
    args = ap.parse_args()
    bundle = build_all_continuous_maps(args.assets_dir, args.preview_dir)
    emit_continuous_maps_c(args.out_header, args.out_source, args.base_tile, bundle)


if __name__ == "__main__":
    main()
