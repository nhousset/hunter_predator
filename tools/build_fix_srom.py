#!/usr/bin/env python3
"""build_fix_srom.py — SNK Shaded Metallic 8x8 FIX Font, HUD & Tactical Dungeon Map S-ROM Builder.

HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
Includes 5-stop vertical metallic glyphs, French accents (0x80..0x88), HUD bars/icons (0x01..0x18),
and 22 opaque Tactical Dungeon Map tiles (0x90..0xA5) driven by HUD_PAL_MAP (palette 15).
"""

from __future__ import annotations

import argparse
import os
from typing import Dict, List, Tuple
import numpy as np
from PIL import Image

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

CUSTOM_TILES_8X8: Dict[int, List[str]] = {
    0x01: ["00000000", "01111111", "01333333", "01355555", "01351111", "01351000", "01351000", "01351000"],
    0x02: ["00000000", "11111110", "33333310", "55555310", "11115310", "00015310", "00015310", "00015310"],
    0x03: ["01351000", "01351000", "01351000", "01351111", "01355555", "01666666", "01111111", "00000000"],
    0x04: ["00015310", "00015310", "00015310", "11115310", "55555310", "66666610", "11111110", "00000000"],
    0x05: ["00000000", "11111111", "33333333", "55555555", "11111111", "00000000", "00000000", "00000000"],
    0x06: ["01351000", "01351000", "01351000", "01351000", "01351000", "01351000", "01351000", "01351000"],
    0x08: ["11111111", "12222221", "12000021", "12000021", "12000021", "12222221", "11111111", "00000000"],
    0x09: ["11111111", "13422221", "14500021", "15600021", "16700021", "17722221", "11111111", "00000000"],
    0x0A: ["11111111", "13332221", "14440021", "15550021", "16660021", "17772221", "11111111", "00000000"],
    0x0B: ["11111111", "13333421", "14444521", "15555621", "16666721", "17777721", "11111111", "00000000"],
    0x0C: ["11111111", "13333341", "14444451", "15555561", "16666671", "17777771", "11111111", "00000000"],
    0x0D: ["00011000", "00134100", "11344311", "13455431", "01455410", "01566510", "15100151", "01000010"],
    0x0E: ["01111110", "13344331", "14144141", "14455441", "01511510", "01655610", "00111100", "00000000"],
    0x10: ["00011000", "00134100", "01344510", "13455461", "00155100", "00166100", "00011000", "00000000"],
    0x11: ["00011000", "00133100", "00144100", "13455431", "01455610", "00167100", "00011000", "00000000"],
    0x12: ["00011000", "00134100", "01345511", "13455661", "01566711", "00167100", "00011000", "00000000"],
    0x13: ["00011000", "00134100", "11344510", "14455631", "11566710", "00167100", "00011000", "00000000"],
    0x14: ["00133100", "00011000", "00000000", "01100110", "13411341", "15611561", "01100110", "00000000"],
    0x15: ["00011000", "00134100", "01344510", "01414510", "01555610", "01666710", "00111100", "00000000"],
    0x16: ["11111111", "12222221", "12222221", "12222221", "12222221", "12222221", "11111111", "00000000"],
    0x17: ["11111111", "11111111", "11111111", "11111111", "11111111", "11111111", "11111111", "11111111"],
    0x18: ["22222222", "22222222", "22222222", "22222222", "22222222", "22222222", "22222222", "22222222"],
}


def render_map_quadrant_tile(mask4: int) -> np.ndarray:
    """0x90..0x9F: 2x2-quadrant tactical dungeon map tile for HUD_PAL_MAP (slot 15).

    bit0=TL, bit1=TR, bit2=BL, bit3=BR (1 = walkable dark radar green 3/4, 0 = mountain rock 5/6/7).
    """
    tile = np.zeros((8, 8), dtype=np.uint8)
    quads = [(mask4 & 1) != 0, (mask4 & 2) != 0, (mask4 & 4) != 0, (mask4 & 8) != 0]
    for qy in range(2):
        for qx in range(2):
            walk = quads[qy * 2 + qx]
            y0, x0 = qy * 4, qx * 4
            for dy in range(4):
                for dx in range(4):
                    if walk:
                        tile[y0 + dy, x0 + dx] = 4 if (dy == 0 or dx == 0) else (2 if dy == 3 else 3)
                    else:
                        tile[y0 + dy, x0 + dx] = 7 if dy == 0 else (5 if dy == 3 else (6 if ((dx + dy) & 1) == 0 else 5))
    # Crisp 1px cliff shadow border (color 1) between mountain and walkable quadrants
    for y in range(8):
        for x in range(8):
            if tile[y, x] in (5, 6, 7):
                if (y + 1 < 8 and tile[y + 1, x] in (2, 3, 4)) or (x + 1 < 8 and tile[y, x + 1] in (2, 3, 4)):
                    tile[y, x] = 1
    return tile


def render_map_special_tile(code: int) -> np.ndarray:
    """0xA0..0xA5: Abyssal Crevasse, Ravine Rims, Locked Red Bridge, Open Gold/Green Bridge & Pools."""
    t = np.ones((8, 8), dtype=np.uint8)  # color 1 = pitch-black abyss
    if code == 0xA0:  # Deep black crevasse
        t[:, 0] = 2; t[:, 7] = 2
    elif code == 0xA1:  # West ravine rim
        t[:, 0:3] = 3; t[::2, 2] = 6; t[:, 3] = 5
    elif code == 0xA2:  # East ravine rim
        t[:, 4] = 5; t[::2, 5] = 6; t[:, 5:8] = 3
    elif code == 0xA3:  # Ravine Bridge LOCKED (bright RED planks 8/9 across black abyss 1)
        t[1, :] = 9; t[6, :] = 9
        t[2:6, :] = 8; t[2:6, 1::2] = 9
    elif code == 0xA4:  # Ravine Bridge OPEN (bright GREEN/GOLD planks 10/11 across black abyss 1)
        t[1, :] = 11; t[6, :] = 11
        t[2:6, :] = 10; t[2:6, 1::2] = 11
    elif code == 0xA5:  # Walkable floor with mud/stream pool
        t[:, :] = 3; t[1:7, 1:7] = 12; t[2:5, 2:6] = 13
    elif code == 0xA6:  # Player blinking white tactical beacon on dark green floor
        for y, r in enumerate(("33111133", "31FFFF13", "1FF11FF1", "1F1FF1F1", "1F1FF1F1", "1FF11FF1", "31FFFF13", "33111133")):
            t[y, :] = [int(ch, 16) for ch in r]
    elif code == 0xA7:  # Hostage blinking cyan POW diamond beacon on dark green floor
        for y, r in enumerate(("33311333", "331EE133", "31EFFE13", "1EFFFFE1", "1EFFFFE1", "31EFFE13", "331EE133", "33311333")):
            t[y, :] = [int(ch, 16) for ch in r]
    elif code == 0xA8:  # Elder Predator Boss red skull marker on dark green floor
        for y, r in enumerate(("31111113", "18888881", "18B18B11", "18888881", "31898913", "31818113", "33111133", "33333333")):
            t[y, :] = [int(ch, 16) for ch in r]
    elif code == 0xA9:  # Helicopter LZ green [H] helipad marker on dark green floor
        for y, r in enumerate(("31111113", "1AAAAAA1", "1AFAAFA1", "1AFFFFA1", "1AFFFFA1", "1AFAAFA1", "1AAAAAA1", "31111113")):
            t[y, :] = [int(ch, 16) for ch in r]
    return t


def render_shaded_glyph(rows: List[str], y_start: int = 1) -> np.ndarray:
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
    for y in range(8):
        for x in range(8):
            if fg[y, x]:
                for dy in (-1, 0, 1):
                    for dx in (-1, 0, 1):
                        ny, nx = y + dy, x + dx
                        if 0 <= ny < 8 and 0 <= nx < 8 and not fg[ny, nx] and tile[ny, nx] == 0:
                            tile[ny, nx] = 1
    ys = np.where(fg)[0]
    y_min, y_max = int(ys.min()), max(int(ys.min()) + 1, int(ys.max()))
    span = max(1, y_max - y_min)
    for y in range(8):
        for x in range(8):
            if fg[y, x]:
                tile[y, x] = 3 + min(4, ((y - y_min) * 4 + (span // 2)) // span)
    return tile


def render_custom_tile(rows: List[str]) -> np.ndarray:
    tile = np.zeros((8, 8), dtype=np.uint8)
    for y, r in enumerate(rows[:8]):
        for x, ch in enumerate(r[:8]):
            tile[y, x] = int(ch, 16) & 0x0F
    return tile


def encode_srom_tile(tile_8x8: np.ndarray) -> bytes:
    out = bytearray(32)
    idx = 0
    for xa, xb in ((4, 5), (6, 7), (0, 1), (2, 3)):
        for y in range(8):
            out[idx] = ((int(tile_8x8[y, xb]) & 0x0F) << 4) | (int(tile_8x8[y, xa]) & 0x0F)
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
        elif 0x90 <= code <= 0x9F:
            t = render_map_quadrant_tile(code - 0x90)
        elif 0xA0 <= code <= 0xA9:
            t = render_map_special_tile(code)
        elif 32 <= code <= 126:
            ch = chr(code)
            rows = FONT_5X5.get(ch.upper() if ("a" <= ch <= "z") else ch)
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
            sheet[r * 8:(r + 1) * 8, c * 8:(c + 1) * 8] = tiles[idx]
        im = Image.fromarray(sheet, mode="P")
        pal = [
            24, 32, 24, 10, 12, 14, 36, 40, 48, 255, 255, 245,
            255, 232, 132, 240, 188, 64, 196, 132, 36, 142, 84, 20,
            240, 40, 40, 150, 20, 20, 64, 240, 80, 255, 230, 50,
            60, 42, 24, 40, 110, 150, 80, 255, 255, 255, 255, 255,
        ] + [0, 0, 0] * 240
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
    print(f"[build_fix_srom] Generated {num_tiles} shaded metallic + map FIX tiles -> {args.output} ({total_bytes} B)")


if __name__ == "__main__":
    main()
