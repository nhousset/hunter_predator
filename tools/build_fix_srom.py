#!/usr/bin/env python3
"""build_fix_srom.py — SNK Shaded Metallic 8x8 FIX Font, Opaque Viewport Bezel & Dungeon Map S-ROM.

HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
Bank 0 (0x000..0x0FF): Transparent UI glyphs, French accents (0x80..0x88), Pause Map (0x90..0xA9),
  Opaque Olive-Steel Cockpit Bezel (0xB0..0xBF), 8x16 Big Timer Digits (0xC0..0xDB), Opaque Bars (0xE0..0xEE).
Bank 1 (0x100..0x188): Opaque-on-Olive-Steel HUD glyphs (0 sprite cost, masks 304x152 60 FPS viewport).
"""

from __future__ import annotations

import argparse
import os
from typing import Dict, List, Tuple
import numpy as np
from PIL import Image

FONT_5X5: Dict[str, List[str]] = {
    " ": [".....", ".....", ".....", ".....", "....."], "!": ["..#..", "..#..", "..#..", ".....", "..#.."],
    '"': [".#.#.", ".#.#.", ".....", ".....", "....."], "#": [".#.#.", "#####", ".#.#.", "#####", ".#.#."],
    "$": [".####", "#.#..", ".###.", "..#.#", "####."], "%": ["##..#", "...#.", "..#..", ".#...", "#..##"],
    "&": [".##..", "#..#.", ".###.", "#..#.", ".##.#"], "'": ["..#..", ".#...", ".....", ".....", "....."],
    "(": ["...#.", "..#..", "..#..", "..#..", "...#."], ")": [".#...", "..#..", "..#..", "..#..", ".#..."],
    "*": [".#.#.", "..#..", "#####", "..#..", ".#.#."], "+": ["..#..", "..#..", "#####", "..#..", "..#.."],
    ",": [".....", ".....", ".....", "..#..", ".#..."], "-": [".....", ".....", "#####", ".....", "....."],
    ".": [".....", ".....", ".....", "..##.", "..##."], "/": ["....#", "...#.", "..#..", ".#...", "#...."],
    "0": [".###.", "#..##", "#.#.#", "##..#", ".###."], "1": ["..#..", ".##..", "..#..", "..#..", ".###."],
    "2": ["####.", "....#", ".###.", "#....", "#####"], "3": ["####.", "....#", ".###.", "....#", "####."],
    "4": ["#..#.", "#..#.", "#####", "...#.", "...#."], "5": ["#####", "#....", "####.", "....#", "####."],
    "6": [".###.", "#....", "####.", "#...#", ".###."], "7": ["#####", "....#", "...#.", "..#..", "..#.."],
    "8": [".###.", "#...#", ".###.", "#...#", ".###."], "9": [".###.", "#...#", ".####", "....#", ".###."],
    ":": [".....", "..##.", ".....", "..##.", "....."], ";": [".....", "..##.", ".....", "..#..", ".#..."],
    "<": ["...#.", "..#..", ".#...", "..#..", "...#."], "=": [".....", "#####", ".....", "#####", "....."],
    ">": [".#...", "..#..", "...#.", "..#..", ".#..."], "?": ["####.", "....#", "..##.", ".....", "..#.."],
    "@": [".###.", "#.###", "#.###", "#....", ".###."], "A": [".###.", "#...#", "#####", "#...#", "#...#"],
    "B": ["####.", "#...#", "####.", "#...#", "####."], "C": [".####", "#....", "#....", "#....", ".####"],
    "D": ["####.", "#...#", "#...#", "#...#", "####."], "E": ["#####", "#....", "####.", "#....", "#####"],
    "F": ["#####", "#....", "####.", "#....", "#...."], "G": [".####", "#....", "#.###", "#...#", ".####"],
    "H": ["#...#", "#...#", "#####", "#...#", "#...#"], "I": [".###.", "..#..", "..#..", "..#..", ".###."],
    "J": ["..###", "...#.", "...#.", "#..#.", ".##.."], "K": ["#..#.", "#.#..", "##...", "#.#..", "#..#."],
    "L": ["#....", "#....", "#....", "#....", "#####"], "M": ["#...#", "##.##", "#.#.#", "#...#", "#...#"],
    "N": ["#...#", "##..#", "#.#.#", "#..##", "#...#"], "O": [".###.", "#...#", "#...#", "#...#", ".###."],
    "P": ["####.", "#...#", "####.", "#....", "#...."], "Q": [".###.", "#...#", "#.#.#", "#..#.", ".##.#"],
    "R": ["####.", "#...#", "####.", "#.#..", "#..#."], "S": [".####", "#....", ".###.", "....#", "####."],
    "T": ["#####", "..#..", "..#..", "..#..", "..#.."], "U": ["#...#", "#...#", "#...#", "#...#", ".###."],
    "V": ["#...#", "#...#", "#...#", ".#.#.", "..#.."], "W": ["#...#", "#...#", "#.#.#", "##.##", "#...#"],
    "X": ["#...#", ".#.#.", "..#..", ".#.#.", "#...#"], "Y": ["#...#", ".#.#.", "..#..", "..#..", "..#.."],
    "Z": ["#####", "...#.", "..#..", ".#...", "#####"], "[": [".###.", ".#...", ".#...", ".#...", ".###."],
    "\\": ["#....", ".#...", "..#..", "...#.", "....#"], "]": [".###.", "...#.", "...#.", "...#.", ".###."],
    "^": ["..#..", ".#.#.", ".....", ".....", "....."], "_": [".....", ".....", ".....", ".....", "#####"],
    "`": [".#...", "..#..", ".....", ".....", "....."], "{": ["..##.", ".#...", "##...", ".#...", "..##."],
    "|": ["..#..", "..#..", "..#..", "..#..", "..#.."], "}": [".##..", "...#.", "...##", "...#.", ".##.."],
    "~": [".....", ".##.#", "#..##", ".....", "....."],
}

ACCENTED_6X5: Dict[int, List[str]] = {
    0x80: [".##..", ".###.", "#...#", "#####", "#...#", "#...#"],
    0x81: [".####", "#....", "#....", ".####", "..#..", ".##.."],
    0x82: [".##..", "#####", "#....", "####.", "#....", "#####"],
    0x83: ["..##.", "#####", "#....", "####.", "#....", "#####"],
    0x84: [".#.#.", "#####", "#....", "####.", "#....", "#####"],
    0x85: [".#.#.", ".###.", "..#..", "..#..", "..#..", ".###."],
    0x86: [".#.#.", ".###.", "#...#", "#...#", "#...#", ".###."],
    0x87: [".#.#.", "#...#", "#...#", "#...#", "#...#", ".###."],
    0x88: [".#.#.", ".###.", "#...#", "#####", "#...#", "#...#"],
}

# Big 6x10 arcade glyphs centered inside 8x16 (y=2..11 across top tile 0xC0+i & bottom tile 0xD0+i)
BIG_6X10: Dict[int, List[str]] = {
    0: [".####.", "##..##", "##..##", "##..##", "##..##", "##..##", "##..##", "##..##", "##..##", ".####."],
    1: ["..##..", ".###..", "..##..", "..##..", "..##..", "..##..", "..##..", "..##..", "..##..", ".####."],
    2: [".####.", "##..##", "....##", "....##", "..###.", ".##...", "##....", "##....", "##..##", "######"],
    3: [".####.", "##..##", "....##", "....##", "..###.", "....##", "....##", "....##", "##..##", ".####."],
    4: ["...##.", "..###.", ".####.", "##.##.", "##.##.", "######", "...##.", "...##.", "...##.", "...##."],
    5: ["######", "##....", "##....", "#####.", "....##", "....##", "....##", "....##", "##..##", ".####."],
    6: [".####.", "##..##", "##....", "#####.", "##..##", "##..##", "##..##", "##..##", "##..##", ".####."],
    7: ["######", "##..##", "....##", "...##.", "...##.", "..##..", "..##..", "..##..", "..##..", "..##.."],
    8: [".####.", "##..##", "##..##", "##..##", ".####.", "##..##", "##..##", "##..##", "##..##", ".####."],
    9: [".####.", "##..##", "##..##", "##..##", "##..##", ".#####", "....##", "....##", "##..##", ".####."],
    10: ["......", "..##..", "..##..", "......", "......", "......", "..##..", "..##..", "......", "......"],  # :
    11: ["....##", "....##", "...##.", "...##.", "..##..", "..##..", ".##...", ".##...", "##....", "##...."],  # /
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
    # Opaque Olive-Steel Cockpit Bezel Tiles (0xB0..0xBF, colors 8..F = olive steel & rivets, 1 = black)
    0xB0: ["AAAAAAAA", "BBBBBBBB", "AAAAAAAA", "AAAAAAAA", "AAAAAAAA", "BBBBBBBB", "AAAAAAAA", "AAAAAAAA"],  # FILL
    0xB1: ["11111111", "CCCCCCCC", "AAAAAAAA", "BBBBBBBB", "AAAAAAAA", "AAAAAAAA", "AAAAAAAA", "BBBBBBBB"],  # TOP_H
    0xB2: ["11111111", "1CCCCCCC", "1CAAD8AA", "1CAA89AA", "1CAAAAAA", "1CBBBBBB", "1CAAAAAA", "1CAAAAAA"],  # TOP_TL
    0xB3: ["11111111", "CCCCCCC1", "AAD8AAC1", "AA89AAC1", "AAAAAAC1", "BBBBBB91", "AAAAAA91", "AAAAAA91"],  # TOP_TR
    0xB4: ["AAAAAAAA", "BBBBBBBB", "AAAAAAAA", "99999999", "88888888", "CCCCCCCC", "99999999", "11111111"],  # TOP_BOT
    0xB5: ["1CAAB981", "1CAAB981", "1CAAB981", "1CAAB981", "1CAAB981", "1CAAB981", "1CAAB981", "1CAAB981"],  # SIDE_L
    0xB6: ["189BAAC1", "189BAAC1", "189BAAC1", "189BAAC1", "189BAAC1", "189BAAC1", "189BAAC1", "189BAAC1"],  # SIDE_R
    0xB7: ["11111111", "CCCCCCCC", "AAAAAAAA", "88888888", "CCCCCCCC", "AAAAAAAA", "BBBBBBBB", "AAAAAAAA"],  # BOT_TOP
    0xB8: ["AAAAAAAA", "BBBBBBBB", "AAAAAAAA", "AAAAAAAA", "AAAAAAAA", "99999999", "88888888", "11111111"],  # BOT_H
    0xB9: ["1CAAAAAA", "1CBBBBBB", "1CAAAAAA", "1CAAD8AA", "1CAA89AA", "1C999999", "18888888", "11111111"],  # BOT_BL
    0xBA: ["AAAAAA91", "BBBBBB91", "AAAAAA91", "AAD8AA91", "AA89AA91", "99999991", "88888881", "11111111"],  # BOT_BR
    0xBB: ["1CAAD8AA", "1CAA89AA", "1CAAAAAA", "1C999999", "1C888888", "1CCCCCCC", "1CAAB999", "1CAAB911"],  # JOINT_TL
    0xBC: ["AAD8AA91", "AA89AA91", "AAAAAA91", "99999991", "88888891", "CCCCCC91", "999BAAC1", "119BAAC1"],  # JOINT_TR
    0xBD: ["119BAAC1", "1CCCCCAA", "1CAAAAAA", "1C888888", "1CCCCCCC", "1CAAD8AA", "1CAA89AA", "1CAAAAAA"],  # JOINT_BL
    0xBE: ["11111111", "CCCCCCCC", "99999999", "11111111", "00000000", "00000000", "00000000", "00000000"],  # PORT_TOP
    0xBF: ["00000000", "00000000", "00000000", "00000000", "11111111", "CCCCCCCC", "99999999", "11111111"],  # PORT_BOT
}


def _olive_bg(y: int) -> int:
    return 11 if (y in (1, 5)) else 10


def render_map_quadrant_tile(mask4: int) -> np.ndarray:
    tile = np.zeros((8, 8), dtype=np.uint8)
    quads = [(mask4 & 1) != 0, (mask4 & 2) != 0, (mask4 & 4) != 0, (mask4 & 8) != 0]
    for qy in range(2):
        for qx in range(2):
            walk, y0, x0 = quads[qy * 2 + qx], qy * 4, qx * 4
            for dy in range(4):
                for dx in range(4):
                    if walk:
                        tile[y0 + dy, x0 + dx] = 4 if (dy == 0 or dx == 0) else (2 if dy == 3 else 3)
                    else:
                        tile[y0 + dy, x0 + dx] = 7 if dy == 0 else (5 if dy == 3 else (6 if ((dx + dy) & 1) == 0 else 5))
    for y in range(8):
        for x in range(8):
            if tile[y, x] in (5, 6, 7):
                if (y + 1 < 8 and tile[y + 1, x] in (2, 3, 4)) or (x + 1 < 8 and tile[y, x + 1] in (2, 3, 4)):
                    tile[y, x] = 1
    return tile


def render_map_special_tile(code: int) -> np.ndarray:
    t = np.ones((8, 8), dtype=np.uint8)
    if code == 0xA0:
        t[:, 0] = 2; t[:, 7] = 2
    elif code == 0xA1:
        t[:, 0:3] = 3; t[::2, 2] = 6; t[:, 3] = 5
    elif code == 0xA2:
        t[:, 4] = 5; t[::2, 5] = 6; t[:, 5:8] = 3
    elif code == 0xA3:
        t[1, :] = 9; t[6, :] = 9; t[2:6, :] = 8; t[2:6, 1::2] = 9
    elif code == 0xA4:
        t[1, :] = 11; t[6, :] = 11; t[2:6, :] = 10; t[2:6, 1::2] = 11
    elif code == 0xA5:
        t[:, :] = 3; t[1:7, 1:7] = 12; t[2:5, 2:6] = 13
    elif code == 0xA6:
        for y, r in enumerate(("33111133", "31FFFF13", "1FF11FF1", "1F1FF1F1", "1F1FF1F1", "1FF11FF1", "31FFFF13", "33111133")):
            t[y, :] = [int(ch, 16) for ch in r]
    elif code == 0xA7:
        for y, r in enumerate(("33311333", "331EE133", "31EFFE13", "1EFFFFE1", "1EFFFFE1", "31EFFE13", "331EE133", "33311333")):
            t[y, :] = [int(ch, 16) for ch in r]
    elif code == 0xA8:
        for y, r in enumerate(("31111113", "18888881", "18B18B11", "18888881", "31898913", "31818113", "33111133", "33333333")):
            t[y, :] = [int(ch, 16) for ch in r]
    elif code == 0xA9:
        for y, r in enumerate(("31111113", "1AAAAAA1", "1AFAAFA1", "1AFFFFA1", "1AFFFFA1", "1AFAAFA1", "1AAAAAA1", "31111113")):
            t[y, :] = [int(ch, 16) for ch in r]
    return t


def render_shaded_glyph(rows: List[str], y_start: int = 1, opaque_olive: bool = False) -> np.ndarray:
    tile = np.zeros((8, 8), dtype=np.uint8)
    if opaque_olive:
        for y in range(8):
            tile[y, :] = _olive_bg(y)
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
                        if 0 <= ny < 8 and 0 <= nx < 8 and not fg[ny, nx]:
                            tile[ny, nx] = 1
    ys = np.where(fg)[0]
    y_min, y_max = int(ys.min()), max(int(ys.min()) + 1, int(ys.max()))
    span = max(1, y_max - y_min)
    for y in range(8):
        for x in range(8):
            if fg[y, x]:
                tile[y, x] = 3 + min(4, ((y - y_min) * 4 + (span // 2)) // span)
    return tile


def render_big_8x16_pair(glyph_idx: int) -> Tuple[np.ndarray, np.ndarray]:
    canvas = np.zeros((16, 8), dtype=np.uint8)
    for y in range(16):
        canvas[y, :] = _olive_bg(y & 7)
    fg = np.zeros((16, 8), dtype=bool)
    for ry, row in enumerate(BIG_6X10[glyph_idx]):
        for rx, ch in enumerate(row[:6]):
            if ch == "#":
                fg[3 + ry, 1 + rx] = True
    for y in range(16):
        for x in range(8):
            if fg[y, x]:
                for dy in (-1, 0, 1):
                    for dx in (-1, 0, 1):
                        ny, nx = y + dy, x + dx
                        if 0 <= ny < 16 and 0 <= nx < 8 and not fg[ny, nx]:
                            canvas[ny, nx] = 1
    for y in range(16):
        for x in range(8):
            if fg[y, x]:
                canvas[y, x] = 3 + min(4, max(0, ((y - 3) * 4 + 4) // 9))
    return canvas[:8, :].copy(), canvas[8:, :].copy()


def render_opaque_bar_8x8(quarters_0_4: int) -> np.ndarray:
    t = np.zeros((8, 8), dtype=np.uint8)
    for y in range(8):
        t[y, :] = _olive_bg(y)
    t[0, :] = 1; t[6, :] = 1; t[7, :] = 12
    t[1:6, :] = 14
    t[1:6, 3] = 15; t[1:6, 7] = 15
    fill_cols = (0, 2, 4, 6, 8)[min(4, max(0, quarters_0_4))]
    for x in range(fill_cols):
        if x not in (3, 7) or quarters_0_4 == 4:
            if x == 7:
                t[1:6, x] = 1
            else:
                for y, shade in ((1, 3), (2, 4), (3, 5), (4, 6), (5, 7)):
                    t[y, x] = shade
    return t


def render_chunky_bar_8x16(quarters_0_4: int) -> Tuple[np.ndarray, np.ndarray]:
    c = np.zeros((16, 8), dtype=np.uint8)
    for y in range(16):
        c[y, :] = _olive_bg(y & 7)
    c[2, :] = 9; c[3, :] = 1; c[12, :] = 1; c[13, :] = 12
    c[4:12, :] = 14
    c[4:12, 3] = 15; c[4:12, 7] = 15
    fill_cols = (0, 2, 4, 6, 8)[min(4, max(0, quarters_0_4))]
    for x in range(fill_cols):
        if x in (3, 7):
            c[4:12, x] = 1
        else:
            for y in range(4, 12):
                c[y, x] = 3 + min(4, (y - 4) * 4 // 7)
    return c[:8, :].copy(), c[8:, :].copy()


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

    big_pairs = {k: render_big_8x16_pair(k) for k in BIG_6X10}
    chunky_pairs = {q: render_chunky_bar_8x16(q) for q in range(5)}

    tiles: List[np.ndarray] = []
    for code in range(512):
        low = code & 0xFF
        is_bank1 = code >= 256
        if not is_bank1:
            if low == 255:
                t = np.zeros((8, 8), dtype=np.uint8)
            elif low in CUSTOM_TILES_8X8:
                t = render_custom_tile(CUSTOM_TILES_8X8[low])
            elif low in ACCENTED_6X5:
                t = render_shaded_glyph(ACCENTED_6X5[low], y_start=0)
            elif 0x90 <= low <= 0x9F:
                t = render_map_quadrant_tile(low - 0x90)
            elif 0xA0 <= low <= 0xA9:
                t = render_map_special_tile(low)
            elif 0xC0 <= low <= 0xCB:
                t = big_pairs[low - 0xC0][0]
            elif 0xD0 <= low <= 0xDB:
                t = big_pairs[low - 0xD0][1]
            elif 0xE0 <= low <= 0xE4:
                t = render_opaque_bar_8x8(low - 0xE0)
            elif 0xE5 <= low <= 0xE9:
                t = chunky_pairs[low - 0xE5][0]
            elif 0xEA <= low <= 0xEE:
                t = chunky_pairs[low - 0xEA][1]
            elif 32 <= low <= 126:
                ch = chr(low)
                rows = FONT_5X5.get(ch.upper() if ("a" <= ch <= "z") else ch)
                t = render_shaded_glyph(rows, y_start=1) if rows is not None else np.zeros((8, 8), dtype=np.uint8)
            else:
                t = np.zeros((8, 8), dtype=np.uint8)
        else:
            if low in ACCENTED_6X5:
                t = render_shaded_glyph(ACCENTED_6X5[low], y_start=0, opaque_olive=True)
            elif 32 <= low <= 126:
                ch = chr(low)
                rows = FONT_5X5.get(ch.upper() if ("a" <= ch <= "z") else ch)
                t = render_shaded_glyph(rows, y_start=1, opaque_olive=True) if rows is not None else render_custom_tile(CUSTOM_TILES_8X8[0xB0])
            else:
                t = render_custom_tile(CUSTOM_TILES_8X8[0xB0])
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
        sheet = np.zeros((32 * 8, 16 * 8), dtype=np.uint8)
        for idx in range(512):
            r, c = divmod(idx, 16)
            sheet[r * 8:(r + 1) * 8, c * 8:(c + 1) * 8] = tiles[idx]
        im = Image.fromarray(sheet, mode="P")
        pal = [
            24, 32, 24, 10, 12, 14, 36, 40, 48, 255, 255, 245,
            255, 232, 132, 240, 188, 64, 196, 132, 36, 142, 84, 20,
            22, 34, 20, 38, 52, 34, 68, 84, 52, 62, 78, 48,
            102, 118, 84, 138, 154, 120, 20, 22, 18, 48, 54, 36,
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
    print(f"[build_fix_srom] Generated {num_tiles} shaded metallic + bezel + map FIX tiles -> {args.output} ({total_bytes} B)")


if __name__ == "__main__":
    main()
