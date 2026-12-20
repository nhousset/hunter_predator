#!/usr/bin/env python3
"""
build_rotated_srom.py — Jalon 0 (HUNTER PREDATOR / SNK Neo Geo CDZ / NGDevKit)

Generates a complete 8x8 Neo Geo FIX layer font & HUD tile S-ROM (.s1)
with every 8x8 tile pre-rotated by 90 degrees for TATE (224x320 vertical)
arcade display on a 320x224 horizontal LSPC2 framebuffer.

Palette convention for FIX HUD palettes (slots 0..15):
  Index 0 : Transparent (0x8000)
  Index 1 : Primary glyph foreground (bright)
  Index 2 : Drop shadow / outline (dark)
  Index 3 : Secondary / inner highlight or gauge fill
"""

import argparse
import os
from typing import Dict, List, Tuple

import numpy as np
from PIL import Image


# 7x7 crisp arcade bitmap glyphs (placed in top-left 7x7 of 8x8 cell, leaving
# 1px bottom/right for drop shadow at index 2).
FONT_5X7: Dict[str, List[str]] = {
    " ": [".....", ".....", ".....", ".....", ".....", ".....", "....."],
    "!": ["..#..", "..#..", "..#..", "..#..", "..#..", ".....", "..#.."],
    '"': [".#.#.", ".#.#.", ".#.#.", ".....", ".....", ".....", "....."],
    "#": [".#.#.", "#####", ".#.#.", ".#.#.", "#####", ".#.#.", "....."],
    "$": ["..#..", ".####", "#.#..", ".###.", "..#.#", "####.", "..#.."],
    "%": ["##..#", "##.#.", "..#..", ".#...", "#.##.", "#..##", "....."],
    "&": [".##..", "#..#.", ".##..", ".###.", "#..#.", "#..#.", ".##.#"],
    "'": ["..#..", "..#..", ".#...", ".....", ".....", ".....", "....."],
    "(": ["...#.", "..#..", ".#...", ".#...", ".#...", "..#..", "...#."],
    ")": [".#...", "..#..", "...#.", "...#.", "...#.", "..#..", ".#..."],
    "*": [".....", ".#.#.", "..#..", "#####", "..#..", ".#.#.", "....."],
    "+": [".....", "..#..", "..#..", "#####", "..#..", "..#..", "....."],
    ",": [".....", ".....", ".....", ".....", ".....", "..#..", ".#..."],
    "-": [".....", ".....", ".....", "#####", ".....", ".....", "....."],
    ".": [".....", ".....", ".....", ".....", ".....", "..##.", "..##."],
    "/": ["....#", "...#.", "...#.", "..#..", ".#...", ".#...", "#...."],
    "0": [".###.", "#...#", "#..##", "#.#.#", "##..#", "#...#", ".###."],
    "1": ["..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."],
    "2": [".###.", "#...#", "....#", "..##.", ".#...", "#....", "#####"],
    "3": ["####.", "....#", "...#.", "..##.", "....#", "#...#", ".###."],
    "4": ["...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#."],
    "5": ["#####", "#....", "####.", "....#", "....#", "#...#", ".###."],
    "6": [".###.", "#....", "####.", "#...#", "#...#", "#...#", ".###."],
    "7": ["#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..."],
    "8": [".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###."],
    "9": [".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.."],
    ":": [".....", "..##.", "..##.", ".....", "..##.", "..##.", "....."],
    ";": [".....", "..##.", "..##.", ".....", "..##.", "..#..", ".#..."],
    "<": ["...#.", "..#..", ".#...", "#....", ".#...", "..#..", "...#."],
    "=": [".....", ".....", "#####", ".....", "#####", ".....", "....."],
    ">": [".#...", "..#..", "...#.", "....#", "...#.", "..#..", ".#..."],
    "?": [".###.", "#...#", "....#", "..##.", "..#..", ".....", "..#.."],
    "@": [".###.", "#...#", "#.###", "#.#.#", "#.###", "#....", ".###."],
    "A": [".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"],
    "B": ["####.", "#...#", "#...#", "####.", "#...#", "#...#", "####."],
    "C": [".###.", "#...#", "#....", "#....", "#....", "#...#", ".###."],
    "D": ["####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####."],
    "E": ["#####", "#....", "#....", "####.", "#....", "#....", "#####"],
    "F": ["#####", "#....", "#....", "####.", "#....", "#....", "#...."],
    "G": [".###.", "#...#", "#....", "#.###", "#...#", "#...#", ".####"],
    "H": ["#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"],
    "I": [".###.", "..#..", "..#..", "..#..", "..#..", "..#..", ".###."],
    "J": ["..###", "...#.", "...#.", "...#.", "...#.", "#..#.", ".##.."],
    "K": ["#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#"],
    "L": ["#....", "#....", "#....", "#....", "#....", "#....", "#####"],
    "M": ["#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"],
    "N": ["#...#", "##..#", "##..#", "#.#.#", "#..##", "#..##", "#...#"],
    "O": [".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."],
    "P": ["####.", "#...#", "#...#", "####.", "#....", "#....", "#...."],
    "Q": [".###.", "#...#", "#...#", "#...#", "#.#.#", "#..#.", ".##.#"],
    "R": ["####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"],
    "S": [".####", "#....", "#....", ".###.", "....#", "....#", "####."],
    "T": ["#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."],
    "U": ["#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."],
    "V": ["#...#", "#...#", "#...#", "#...#", "#...#", ".#.#.", "..#.."],
    "W": ["#...#", "#...#", "#...#", "#.#.#", "#.#.#", "##.##", "#...#"],
    "X": ["#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#"],
    "Y": ["#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.."],
    "Z": ["#####", "....#", "...#.", "..#..", ".#...", "#....", "#####"],
    "[": [".###.", ".#...", ".#...", ".#...", ".#...", ".#...", ".###."],
    "\\": ["#....", ".#...", ".#...", "..#..", "...#.", "...#.", "....#"],
    "]": [".###.", "...#.", "...#.", "...#.", "...#.", "...#.", ".###."],
    "^": ["..#..", ".#.#.", "#...#", ".....", ".....", ".....", "....."],
    "_": [".....", ".....", ".....", ".....", ".....", ".....", "#####"],
    "`": [".#...", "..#..", ".....", ".....", ".....", ".....", "....."],
    "{": ["..##.", ".#...", ".#...", "#....", ".#...", ".#...", "..##."],
    "|": ["..#..", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."],
    "}": [".##..", "...#.", "...#.", "....#", "...#.", "...#.", ".##.."],
    "~": [".....", ".....", ".##.#", "#..##", ".....", ".....", "....."],
}


# Custom 8x8 HUD & arcade glyphs using explicit pixel indices 0..3:
#   0 = transparent, 1 = bright fg, 2 = dark outline/shadow, 3 = accent/fill
CUSTOM_TILES_8X8: Dict[int, List[str]] = {
    # 0x01..0x04: HUD box corners (TL, TR, BL, BR)
    0x01: ["00000000", "01111111", "01333333", "01322222", "01320000", "01320000", "01320000", "01320000"],
    0x02: ["00000000", "11111110", "33333310", "22222310", "00002310", "00002310", "00002310", "00002310"],
    0x03: ["01320000", "01320000", "01320000", "01320000", "01322222", "01333333", "01111111", "00222222"],
    0x04: ["00002310", "00002310", "00002310", "00002310", "22222310", "33333310", "11111110", "22222200"],
    # 0x05..0x06: Horizontal & vertical HUD borders
    0x05: ["00000000", "11111111", "33333333", "22222222", "00000000", "00000000", "00000000", "00000000"],
    0x06: ["01320000", "01320000", "01320000", "01320000", "01320000", "01320000", "01320000", "01320000"],
    # 0x08..0x0C: Gauge segments (empty, 25%, 50%, 75%, 100% full)
    0x08: ["11111111", "20000002", "20000002", "20000002", "20000002", "20000002", "11111111", "22222222"],
    0x09: ["11111111", "11000002", "13000002", "13000002", "13000002", "13000002", "11111111", "22222222"],
    0x0A: ["11111111", "11110002", "13330002", "13330002", "13330002", "13330002", "11111111", "22222222"],
    0x0B: ["11111111", "11111102", "13333302", "13333302", "13333302", "13333302", "11111111", "22222222"],
    0x0C: ["11111111", "11111112", "13333312", "13333312", "13333312", "13333312", "11111111", "22222222"],
    # 0x10..0x13: Directional POI / Stick arrows (UP, DOWN, LEFT, RIGHT)
    0x10: ["00010000", "00111200", "01131120", "11010112", "00012000", "00012000", "00012000", "00002000"],
    0x11: ["00012000", "00012000", "00012000", "11010110", "01131120", "00111200", "00012000", "00002000"],
    0x12: ["00010000", "00112000", "01100000", "11311110", "01122222", "00112000", "00012000", "00000000"],
    0x13: ["00010000", "00011200", "00001120", "11113112", "22221120", "00011200", "00012000", "00000000"],
    # 0x14..0x16: Tri-Laser, Dog Tag / Mud droplet, Solid block
    0x14: ["00011000", "00011200", "00000000", "00300300", "03000030", "11033011", "11200011", "02200022"],
    0x15: ["00010000", "00131000", "01331200", "13333120", "13133120", "13333120", "01111200", "00222000"],
    0x16: ["11111112", "13333312", "13333312", "13333312", "13333312", "13333312", "11111112", "22222222"],
}


def render_ascii_glyph(ch: str) -> np.ndarray:
    """Render an upright 8x8 tile (uint8 indices 0..3) with 1px drop shadow."""
    tile = np.zeros((8, 8), dtype=np.uint8)
    upper = ch.upper() if ("a" <= ch <= "z") else ch
    rows = FONT_5X7.get(upper)
    if rows is None:
        return tile

    # Bold 6px wide arcade stroke + bottom-right drop shadow (index 2)
    fg = np.zeros((8, 8), dtype=np.uint8)
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c == "#":
                fg[y, x + 1] = 1
                # Slight horizontal thickening on vertical stems for arcade legibility
                if x + 2 < 7 and row[min(x + 1, 4)] == ".":
                    pass

    # Drop shadow (shifted +1x, +1y and +0x, +1y)
    for y in range(7):
        for x in range(7):
            if fg[y, x] == 1:
                if y + 1 < 8 and fg[y + 1, x] == 0:
                    tile[y + 1, x] = 2
                if x + 1 < 8 and fg[y, x + 1] == 0:
                    tile[y, x + 1] = 2
                if y + 1 < 8 and x + 1 < 8 and fg[y + 1, x + 1] == 0:
                    tile[y + 1, x + 1] = 2

    # Foreground pixels (top 2 scanlines get highlight index 3 on uppercase/digits
    # if desired, or keep index 1 primary + index 3 top bevel)
    for y in range(7):
        for x in range(7):
            if fg[y, x] == 1:
                tile[y, x] = 3 if (y == 0 and ch != " ") else 1

    # Distinguish lowercase slightly by shifting down 1px if lowercase a..z
    if "a" <= ch <= "z":
        small = np.zeros((8, 8), dtype=np.uint8)
        small[1:8, :] = tile[0:7, :]
        return small

    return tile


def render_custom_tile(rows: List[str]) -> np.ndarray:
    tile = np.zeros((8, 8), dtype=np.uint8)
    for y, r in enumerate(rows[:8]):
        for x, ch in enumerate(r[:8]):
            tile[y, x] = int(ch) & 0x0F
    return tile


def rotate_tile_for_tate(tile: np.ndarray, rotation: str) -> np.ndarray:
    """
    Pre-rotate an upright 8x8 logical TATE tile for the horizontal 320x224
    Neo Geo FIX framebuffer.
      - 'cw'  (90 deg clockwise, default): upright when monitor is rotated 90 deg CCW (standard arcade TATE).
      - 'ccw' (90 deg counter-clockwise): upright when monitor is rotated 90 deg CW.
      - 'none': unrotated (YOKO debug).
    """
    if rotation == "cw":
        # (u, v) -> (xh = 7 - v, yh = u): numpy rot90 k=-1 (90 deg clockwise)
        return np.rot90(tile, k=-1)
    if rotation == "ccw":
        return np.rot90(tile, k=1)
    return tile.copy()


def encode_srom_tile(tile_8x8: np.ndarray) -> bytes:
    """
    Encode an 8x8 uint8 (0..15) array into 32-byte Neo Geo S-ROM format.
    Column pair order in S-ROM: (4, 5), (6, 7), (0, 1), (2, 3).
    Low nibble = left pixel (xa), high nibble = right pixel (xb).
    """
    out = bytearray(32)
    idx = 0
    for xa, xb in ((4, 5), (6, 7), (0, 1), (2, 3)):
        for y in range(8):
            pa = int(tile_8x8[y, xa]) & 0x0F
            pb = int(tile_8x8[y, xb]) & 0x0F
            out[idx] = (pb << 4) | pa
            idx += 1
    return bytes(out)


def build_srom(output_s1: str, preview_png: str, rotation: str, rom_size: int) -> Tuple[int, int]:
    """Build 512 S-ROM tiles (0..255 main font + HUD tiles, 255 empty transparent) and pad to rom_size."""
    if rom_size < 16384 or (rom_size & (rom_size - 1)) != 0:
        raise ValueError(f"S-ROM size must be a power of two >= 16384, got {rom_size}")

    tiles_logical: List[np.ndarray] = []
    tiles_hw: List[np.ndarray] = []

    for code in range(256):
        if code == 255:
            # SROM_EMPTY_TILE = 255 must always be 100% transparent
            logical = np.zeros((8, 8), dtype=np.uint8)
        elif code in CUSTOM_TILES_8X8:
            logical = render_custom_tile(CUSTOM_TILES_8X8[code])
        elif 32 <= code <= 126:
            logical = render_ascii_glyph(chr(code))
        else:
            logical = np.zeros((8, 8), dtype=np.uint8)

        hw = rotate_tile_for_tate(logical, rotation)
        tiles_logical.append(logical)
        tiles_hw.append(hw)

    # Encode S-ROM binary
    srom_buf = bytearray()
    for hw in tiles_hw:
        srom_buf.extend(encode_srom_tile(hw))

    if len(srom_buf) < rom_size:
        # Pad remaining S-ROM with transparent tiles (0x00 = pixel index 0)
        srom_buf.extend(b"\x00" * (rom_size - len(srom_buf)))

    os.makedirs(os.path.dirname(os.path.abspath(output_s1)), exist_ok=True)
    with open(output_s1, "wb") as f:
        f.write(srom_buf)

    # Save visual verification sheet (top half: logical upright, bottom half: 90-deg pre-rotated SROM)
    if preview_png:
        os.makedirs(os.path.dirname(os.path.abspath(preview_png)), exist_ok=True)
        cols = 16
        rows = 16
        sheet = np.zeros((rows * 8 * 2 + 8, cols * 8), dtype=np.uint8)
        for idx in range(256):
            r, c = divmod(idx, cols)
            sheet[r * 8 : (r + 1) * 8, c * 8 : (c + 1) * 8] = tiles_logical[idx]
            y_off = rows * 8 + 8
            sheet[y_off + r * 8 : y_off + (r + 1) * 8, c * 8 : (c + 1) * 8] = tiles_hw[idx]

        im = Image.fromarray(sheet, mode="P")
        pal = [
            17, 19, 22,      # 0: transparent preview bg
            235, 245, 235,   # 1: primary glyph
            20, 32, 24,      # 2: drop shadow
            255, 210, 80,    # 3: top bevel / accent
        ] + [0, 0, 0] * 252
        im.putpalette(pal)
        im.save(preview_png)

    return len(tiles_hw), len(srom_buf)


def main() -> None:
    parser = argparse.ArgumentParser(description="Build 90-deg pre-rotated Neo Geo S-ROM font & HUD tiles.")
    parser.add_argument("-o", "--output", required=True, help="Output S-ROM binary (.s1)")
    parser.add_argument("--preview", default="", help="Optional debug PNG preview path")
    parser.add_argument(
        "--rotation",
        choices=("cw", "ccw", "none"),
        default="cw",
        help="Glyph pre-rotation for TATE: 'cw' (default, for 90-CCW TATE cabinet), 'ccw', or 'none'",
    )
    parser.add_argument(
        "--size",
        type=lambda x: int(x, 0),
        default=0x20000,
        help="Padded S-ROM byte size (power of 2, default 0x20000 = 128 KiB)",
    )
    args = parser.parse_args()

    num_tiles, total_bytes = build_srom(args.output, args.preview, args.rotation, args.size)
    print(f"[build_rotated_srom] Generated {num_tiles} rotated ({args.rotation}) 8x8 FIX tiles -> {args.output} ({total_bytes} bytes)")


if __name__ == "__main__":
    main()
