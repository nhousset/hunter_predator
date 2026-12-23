#!/usr/bin/env python3
"""build_fix_srom.py — SNK Arcade Shaded Metallic Vertical-Gradient 8x8 FIX Font & HUD Builder.

HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
Each 8x8 FIX glyph fits cleanly in rows 1..6 with a 1px pitch-black outer outline (color 1)
on all 8 neighbors (zero vertical overlap across consecutive rows) and a 5-stop vertical
metallic bevel gradient across colors 3..7.
"""

from __future__ import annotations

import argparse
import os
from typing import Dict, List, Tuple
import numpy as np
from PIL import Image

# Crisp 5x5 core strokes placed at y=1..5, x=1..5 so 1px black outline fits in 0..6 (row 7 free!)
FONT_5X5: Dict[str, List[str]] = {
    " ": [".....", ".....", ".....", ".....", "....."],
    "!": ["..#..", "..#..", "..#..", ".....", "..#.."],
    '"': [".#.#.", ".#.#.", ".....", ".....", "....."],
    "#": [".#.#.", "#####", ".#.#.", "#####", ".#.#."],
    "$": [".####", "#.#..", ".###.", "..#.#", "####."],
    "%": ["##..#", "...#.", "..#..", ".#...", "#..##"],
    "&": [".##..", "#..#.", ".###.", "#..#.", ".##.#"],
    "'": ["..#..", ".#...", ".....", ".....", "....."],
    "(": ["...#.", "..#..", "..#..", "..#..", "...#."],
    ")": [".#...", "..#..", "..#..", "..#..", ".#..."],
    "*": [".#.#.", "..#..", "#####", "..#..", ".#.#."],
    "+": ["..#..", "..#..", "#####", "..#..", "..#.."],
    ",": [".....", ".....", ".....", "..#..", ".#..."],
    "-": [".....", ".....", "#####", ".....", "....."],
    ".": [".....", ".....", ".....", "..##.", "..##."],
    "/": ["....#", "...#.", "..#..", ".#...", "#...."],
    "0": [".###.", "#..##", "#.#.#", "##..#", ".###."],
    "1": ["..#..", ".##..", "..#..", "..#..", ".###."],
    "2": ["####.", "....#", ".###.", "#....", "#####"],
    "3": ["####.", "....#", ".###.", "....#", "####."],
    "4": ["#..#.", "#..#.", "#####", "...#.", "...#."],
    "5": ["#####", "#....", "####.", "....#", "####."],
    "6": [".###.", "#....", "####.", "#...#", ".###."],
    "7": ["#####", "....#", "...#.", "..#..", "..#.."],
    "8": [".###.", "#...#", ".###.", "#...#", ".###."],
    "9": [".###.", "#...#", ".####", "....#", ".###."],
    ":": [".....", "..##.", ".....", "..##.", "....."],
    ";": [".....", "..##.", ".....", "..#..", ".#..."],
    "<": ["...#.", "..#..", ".#...", "..#..", "...#."],
    "=": [".....", "#####", ".....", "#####", "....."],
    ">": [".#...", "..#..", "...#.", "..#..", ".#..."],
    "?": ["####.", "....#", "..##.", ".....", "..#.."],
    "@": [".###.", "#.###", "#.###", "#....", ".###."],
    "A": [".###.", "#...#", "#####", "#...#", "#...#"],
    "B": ["####.", "#...#", "####.", "#...#", "####."],
    "C": [".####", "#....", "#....", "#....", ".####"],
    "D": ["####.", "#...#", "#...#", "#...#", "####."],
    "E": ["#####", "#....", "####.", "#....", "#####"],
    "F": ["#####", "#....", "####.", "#....", "#...."],
    "G": [".####", "#....", "#.###", "#...#", ".####"],
    "H": ["#...#", "#...#", "#####", "#...#", "#...#"],
    "I": [".###.", "..#..", "..#..", "..#..", ".###."],
    "J": ["..###", "...#.", "...#.", "#..#.", ".##.."],
    "K": ["#..#.", "#.#..", "##...", "#.#..", "#..#."],
    "L": ["#....", "#....", "#....", "#....", "#####"],
    "M": ["#...#", "##.##", "#.#.#", "#...#", "#...#"],
    "N": ["#...#", "##..#", "#.#.#", "#..##", "#...#"],
    "O": [".###.", "#...#", "#...#", "#...#", ".###."],
    "P": ["####.", "#...#", "####.", "#....", "#...."],
    "Q": [".###.", "#...#", "#.#.#", "#..#.", ".##.#"],
    "R": ["####.", "#...#", "####.", "#.#..", "#..#."],
    "S": [".####", "#....", ".###.", "....#", "####."],
    "T": ["#####", "..#..", "..#..", "..#..", "..#.."],
    "U": ["#...#", "#...#", "#...#", "#...#", ".###."],
    "V": ["#...#", "#...#", "#...#", ".#.#.", "..#.."],
    "W": ["#...#", "#...#", "#.#.#", "##.##", "#...#"],
    "X": ["#...#", ".#.#.", "..#..", ".#.#.", "#...#"],
    "Y": ["#...#", ".#.#.", "..#..", "..#..", "..#.."],
    "Z": ["#####", "...#.", "..#..", ".#...", "#####"],
    "[": [".###.", ".#...", ".#...", ".#...", ".###."],
    "\\": ["#....", ".#...", "..#..", "...#.", "....#"],
    "]": [".###.", "...#.", "...#.", "...#.", ".###."],
    "^": ["..#..", ".#.#.", ".....", ".....", "....."],
    "_": [".....", ".....", ".....", ".....", "#####"],
    "`": [".#...", "..#..", ".....", ".....", "....."],
    "{": ["..##.", ".#...", "##...", ".#...", "..##."],
    "|": ["..#..", "..#..", "..#..", "..#..", "..#.."],
    "}": [".##..", "...#.", "...##", "...#.", ".##.."],
    "~": [".....", ".##.#", "#..##", ".....", "....."],
}

# French accented uppercase glyphs (6 rows tall inside 8x8, 1px black outline, zero overlap)
ACCENTED_6X5: Dict[int, List[str]] = {
    0x80: [".##..", ".###.", "#...#", "#####", "#...#", "#...#"],  # À
    0x81: [".####", "#....", "#....", ".####", "..#..", ".##.."],  # Ç
    0x82: [".##..", "#####", "#....", "####.", "#....", "#####"],  # È
    0x83: ["..##.", "#####", "#....", "####.", "#....", "#####"],  # É
    0x84: [".#.#.", "#####", "#....", "####.", "#....", "#####"],  # Ê
    0x85: [".#.#.", ".###.", "..#..", "..#..", "..#..", ".###."],  # Î
    0x86: [".#.#.", ".###.", "#...#", "#...#", "#...#", ".###."],  # Ô
    0x87: [".#.#.", "#...#", "#...#", "#...#", "#...#", ".###."],  # Û
    0x88: [".#.#.", ".###.", "#...#", "#####", "#...#", "#...#"],  # Â
}

# Custom 8x8 HUD & UI tiles using palette indices:
# 0=transparent, 1=black outline, 2=dark bevel, 3=top specular, 4=bright, 5=mid, 6=deep, 7=bottom
CUSTOM_TILES_8X8: Dict[int, List[str]] = {
    0x01: ["00000000", "01111111", "01333333", "01355555", "01351111", "01351000", "01351000", "01351000"],
    0x02: ["00000000", "11111110", "33333310", "55555310", "11115310", "00015310", "00015310", "00015310"],
    0x03: ["01351000", "01351000", "01351000", "01351111", "01355555", "01666666", "01111111", "00000000"],
    0x04: ["00015310", "00015310", "00015310", "11115310", "55555310", "66666610", "11111110", "00000000"],
    0x05: ["00000000", "11111111", "33333333", "55555555", "11111111", "00000000", "00000000", "00000000"],
    0x06: ["01351000", "01351000", "01351000", "01351000", "01351000", "01351000", "01351000", "01351000"],
    # Segmented metallic arcade progress bar tiles (0%, 25%, 50%, 75%, 100%)
    0x08: ["11111111", "12222221", "12000021", "12000021", "12000021", "12222221", "11111111", "00000000"],
    0x09: ["11111111", "13422221", "14500021", "15600021", "16700021", "17722221", "11111111", "00000000"],
    0x0A: ["11111111", "13332221", "14440021", "15550021", "16660021", "17772221", "11111111", "00000000"],
    0x0B: ["11111111", "13333421", "14444521", "15555621", "16666721", "17777721", "11111111", "00000000"],
    0x0C: ["11111111", "13333341", "14444451", "15555561", "16666671", "17777771", "11111111", "00000000"],
    # Star ★ (0x0D) & Threat Skull (0x0E)
    0x0D: ["00011000", "00134100", "11344311", "13455431", "01455410", "01566510", "15100151", "01000010"],
    0x0E: ["01111110", "13344331", "14144141", "14455441", "01511510", "01655610", "00111100", "00000000"],
    # Directional arrows (UP, DOWN, LEFT, RIGHT)
    0x10: ["00011000", "00134100", "01344510", "13455461", "00155100", "00166100", "00011000", "00000000"],
    0x11: ["00011000", "00133100", "00144100", "13455431", "01455610", "00167100", "00011000", "00000000"],
    0x12: ["00011000", "00134100", "01345511", "13455661", "01566711", "00167100", "00011000", "00000000"],
    0x13: ["00011000", "00134100", "11344510", "14455631", "11566710", "00167100", "00011000", "00000000"],
    # Tri-laser (0x14), Dog-tag (0x15), Solid backing plate (0x16)
    0x14: ["00133100", "00011000", "00000000", "01100110", "13411341", "15611561", "01100110", "00000000"],
    0x15: ["00011000", "00134100", "01344510", "01414510", "01555610", "01666710", "00111100", "00000000"],
    0x16: ["11111111", "12222221", "12222221", "12222221", "12222221", "12222221", "11111111", "00000000"],
    0x17: ["11111111", "11111111", "11111111", "11111111", "11111111", "11111111", "11111111", "11111111"],
    0x18: ["22222222", "22222222", "22222222", "22222222", "22222222", "22222222", "22222222", "22222222"],
}


def render_shaded_glyph(rows: List[str], y_start: int = 1) -> np.ndarray:
    """Render a 5-wide glyph with 1px black 8-neighbor outline (1) & 5-stop vertical gradient (3..7)."""
    tile = np.zeros((8, 8), dtype=np.uint8)
    fg = np.zeros((8, 8), dtype=bool)
    for ry, row in enumerate(rows):
        yy = y_start + ry
        if 0 <= yy < 7:
            for rx, ch in enumerate(row[:5]):
                if ch == "#":
                    fg[yy, rx + 1] = True

    if not fg.any():
        return tile

    # 1px pitch-black outline (color 1) on all 8 neighbors + drop-shadow accent (color 2) at (+1,+1)
    for y in range(8):
        for x in range(8):
            if fg[y, x]:
                for dy in (-1, 0, 1):
                    for dx in (-1, 0, 1):
                        ny, nx = y + dy, x + dx
                        if 0 <= ny < 8 and 0 <= nx < 8 and not fg[ny, nx]:
                            if tile[ny, nx] == 0:
                                tile[ny, nx] = 1

    # 5-stop SNK vertical metallic gradient inside stroke (colors 3, 4, 5, 6, 7)
    ys = np.where(fg)[0]
    y_min, y_max = int(ys.min()), max(int(ys.min()) + 1, int(ys.max()))
    span = max(1, y_max - y_min)
    for y in range(8):
        for x in range(8):
            if fg[y, x]:
                grad = min(4, ((y - y_min) * 4 + (span // 2)) // span)
                tile[y, x] = 3 + grad
    return tile


def render_custom_tile(rows: List[str]) -> np.ndarray:
    tile = np.zeros((8, 8), dtype=np.uint8)
    for y, r in enumerate(rows[:8]):
        for x, ch in enumerate(r[:8]):
            tile[y, x] = int(ch) & 0x0F
    return tile


def encode_srom_tile(tile_8x8: np.ndarray) -> bytes:
    """Encode upright 8x8 uint8 (0..15) array into 32-byte Neo Geo S-ROM format."""
    out = bytearray(32)
    idx = 0
    for xa, xb in ((4, 5), (6, 7), (0, 1), (2, 3)):
        for y in range(8):
            pa = int(tile_8x8[y, xa]) & 0x0F
            pb = int(tile_8x8[y, xb]) & 0x0F
            out[idx] = (pb << 4) | pa
            idx += 1
    return bytes(out)


def build_srom(output_s1: str, preview_png: str, rom_size: int) -> Tuple[int, int]:
    if rom_size < 16384 or (rom_size & (rom_size - 1)) != 0:
        raise ValueError(f"S-ROM size must be a power of two >= 16384, got {rom_size}")

    tiles: List[np.ndarray] = []
    for code in range(256):
        if code == 255:
            t = np.zeros((8, 8), dtype=np.uint8)
        elif code in CUSTOM_TILES_8X8:
            t = render_custom_tile(CUSTOM_TILES_8X8[code])
        elif code in ACCENTED_6X5:
            t = render_shaded_glyph(ACCENTED_6X5[code], y_start=0)
        elif 32 <= code <= 126:
            ch = chr(code)
            upper = ch.upper() if ("a" <= ch <= "z") else ch
            rows = FONT_5X5.get(upper)
            t = render_shaded_glyph(rows, y_start=1) if rows is not None else np.zeros((8, 8), dtype=np.uint8)
        else:
            t = np.zeros((8, 8), dtype=np.uint8)
        tiles.append(t)

    srom_buf = bytearray()
    for t in tiles:
        srom_buf.extend(encode_srom_tile(t))
    if len(srom_buf) < rom_size:
        srom_buf.extend(b"\x00" * (rom_size - len(srom_buf)))

    os.makedirs(os.path.dirname(os.path.abspath(output_s1)), exist_ok=True)
    with open(output_s1, "wb") as f:
        f.write(srom_buf)

    if preview_png:
        os.makedirs(os.path.dirname(os.path.abspath(preview_png)), exist_ok=True)
        sheet = np.zeros((16 * 8, 16 * 8), dtype=np.uint8)
        for idx in range(256):
            r, c = divmod(idx, 16)
            sheet[r * 8 : (r + 1) * 8, c * 8 : (c + 1) * 8] = tiles[idx]
        im = Image.fromarray(sheet, mode="P")
        pal = [
            24, 32, 24,      # 0: dark bg preview
            10, 12, 14,      # 1: 1px black outline
            36, 40, 48,      # 2: dark inner bevel
            255, 255, 245,   # 3: top specular highlight
            255, 232, 132,   # 4: upper gold
            240, 188, 64,    # 5: mid gold
            196, 132, 36,    # 6: lower bronze
            142, 84, 20,     # 7: bottom deep bevel
        ] + [0, 0, 0] * 248
        im.putpalette(pal)
        im.save(preview_png)

    return len(tiles), len(srom_buf)


def main() -> None:
    parser = argparse.ArgumentParser(description="Build shaded SNK metallic 40x28 Neo Geo FIX S-ROM.")
    parser.add_argument("-o", "--output", required=True)
    parser.add_argument("--preview", default="")
    parser.add_argument("--size", type=lambda x: int(x, 0), default=0x20000)
    args = parser.parse_args()
    num_tiles, total_bytes = build_srom(args.output, args.preview, args.size)
    print(f"[build_fix_srom] Generated {num_tiles} shaded metallic 8x8 FIX tiles -> {args.output} ({total_bytes} B)")


if __name__ == "__main__":
    main()
