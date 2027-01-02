#!/usr/bin/env python3
"""render_previews.py — Hardware-Accurate LSPC2 VRAM Dump Preview Renderer (HUNTER.SPR + HUNTER.FIX)."""

from __future__ import annotations

import argparse, json, re
from pathlib import Path
from typing import Dict, List, Tuple
import numpy as np
from PIL import Image

from asset_utils import neogeo16_to_rgb24
from render_biomes_vram import render_biome_campaign_vram_previews
from render_deck_previews import render_deck_and_carryover_previews
from sim_vram_transitions import run_multistate_transition_audit

SCREEN_W, SCREEN_H = 320, 224
MAX_HW_SPRITES, MAX_SCANLINE_SPRITES = 299, 79

FIX_PALETTES_NG: List[List[int]] = [
    [0x8000, 0x8000, 0x8223, 0x0FFF, 0x0EEF, 0x0CCD, 0x09AB, 0x0678, 0x8121, 0x8232, 0x0453, 0x8453, 0x0675, 0x0897, 0x8111, 0x0332],
    [0x8000, 0x8000, 0x8131, 0x0DFF, 0x08FA, 0x04E6, 0x02B4, 0x0172, 0x8121, 0x8232, 0x0453, 0x8453, 0x0675, 0x0897, 0x8111, 0x0332],
    [0x8000, 0x8000, 0x8311, 0x0FFD, 0x0FA8, 0x0F53, 0x0C22, 0x0811, 0x8121, 0x8232, 0x0453, 0x8453, 0x0675, 0x0897, 0x8111, 0x0332],
    [0x8000, 0x8000, 0x8320, 0x0FFE, 0x0FE9, 0x0FC4, 0x0D92, 0x0951, 0x8121, 0x8232, 0x0453, 0x8453, 0x0675, 0x0897, 0x8111, 0x0332],
    [0x8000, 0x8000, 0x8123, 0x0EFF, 0x0BFD, 0x07CD, 0x049B, 0x0268, 0x8121, 0x8232, 0x0453, 0x8453, 0x0675, 0x0897, 0x8111, 0x0332],
    [0x8000, 0x8000, 0x8111, 0x0BBB, 0x0999, 0x0777, 0x0555, 0x0333, 0x8121, 0x8232, 0x0453, 0x8453, 0x0675, 0x0897, 0x8111, 0x0332],
    [0x8000, 0x8000, 0x8023, 0x0EFF, 0x06FF, 0x02DF, 0x01AE, 0x007A, 0x8121, 0x8232, 0x0453, 0x8453, 0x0675, 0x0897, 0x8111, 0x0332],
    [0x8000, 0x8000, 0x8310, 0x0FFE, 0x0FB6, 0x0F82, 0x0C51, 0x0830, 0x0FB6, 0x0F82, 0x0C51, 0x0830, 0x0520, 0x0FFE, 0x0FB6, 0x0F82],
    [0x8000, 0x8000, 0x8213, 0x0FEF, 0x0E9F, 0x0B5E, 0x082B, 0x0518, 0x0E9F, 0x0B5E, 0x082B, 0x0518, 0x0305, 0x0FEF, 0x0E9F, 0x0B5E],
    [0x8000, 0x8000, 0x8121, 0x0DFD, 0x09FA, 0x05E6, 0x03B4, 0x0172, 0x09FA, 0x05E6, 0x03B4, 0x0172, 0x0041, 0x0DFD, 0x09FA, 0x05E6],
    [0x8000, 0x8000, 0x8222, 0x0FFF, 0x0DDD, 0x0BBB, 0x0888, 0x0555, 0x0DDD, 0x0BBB, 0x0888, 0x0555, 0x0333, 0x0FFF, 0x0DDD, 0x0BBB],
    [0x8000, 0x8000, 0x8311, 0x0FFE, 0x0FA8, 0x0F64, 0x0D32, 0x0911, 0x0FA8, 0x0F64, 0x0D32, 0x0911, 0x0600, 0x0FFE, 0x0FA8, 0x0F64],
    [0x8000, 0x8000, 0x8113, 0x0EFF, 0x09BF, 0x058F, 0x035C, 0x0138, 0x09BF, 0x058F, 0x035C, 0x0138, 0x0025, 0x0EFF, 0x09BF, 0x058F],
    [0x8000, 0x8000, 0x8221, 0x0FFE, 0x0DF9, 0x0AD5, 0x07A2, 0x0471, 0x0DF9, 0x0AD5, 0x07A2, 0x0471, 0x0240, 0x0FFE, 0x0DF9, 0x0AD5],
    [0x8000, 0x8000, 0x8122, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF],
    [0x8000, 0x8000, 0x8010, 0xC131, 0x0252, 0x8332, 0x0554, 0x0776, 0x0F22, 0x0911, 0x04F5, 0x0FE3, 0x8321, 0x0279, 0x05FF, 0x0FFF],
]

FR_GLYPH_MAP = {"À": 0x80, "Ç": 0x81, "È": 0x82, "É": 0x83, "Ê": 0x84, "Î": 0x85, "Ô": 0x86, "Û": 0x87, "Â": 0x88}


class NeoCdHardwareBanks:
    def __init__(self, disc_dir: Path, crom_header: Path, crom_source: Path) -> None:
        self.crom_source, self.spr_bytes, self.fix_bytes = crom_source, (disc_dir / "HUNTER.SPR").read_bytes(), (disc_dir / "HUNTER.FIX").read_bytes()
        self.pal_rgb: Dict[int, np.ndarray] = {
            idx: np.array([neogeo16_to_rgb24(w) for w in words], dtype=np.uint8)
            for idx, words in enumerate(FIX_PALETTES_NG)
        }
        self.pal_rgb[14] = np.array(
            [neogeo16_to_rgb24(0x8000), neogeo16_to_rgb24(0x8111)] + [neogeo16_to_rgb24(0x7FFF)] * 14, dtype=np.uint8
        )

        h_txt, c_txt = crom_header.read_text(encoding="utf-8"), crom_source.read_text(encoding="utf-8")
        self.name_to_id = {m.group(1).lower(): int(m.group(2)) for m in re.finditer(r"CROM_ID_([A-Z0-9_]+)\s*(?:=|\s)\s*(\d+)u", h_txt)}
        id_to_name = {v: k for k, v in self.name_to_id.items()}

        for pm in re.finditer(r"\{(\d+)u,\{([^}]+)\}\}", c_txt.split("g_crom_palettes")[1].split("};")[0]):
            words = [int(x.strip().rstrip("u"), 16) for x in pm.group(2).split(",")]
            self.pal_rgb[int(pm.group(1))] = np.array([neogeo16_to_rgb24(w) for w in words], dtype=np.uint8)

        self.tile_pals = [int(m.group(1)) for m in re.finditer(r"(\d+)u", c_txt.split("g_crom_tile_pals")[1].split("};")[0])]
        self.assets: Dict[str, Tuple[int, int, int, int, int, int, int, int]] = {}
        for idx, am in enumerate(re.finditer(r"\{(\d+)u,(\d+)u,(\d+)u,(\d+)u,(\d+)u,(\d+)u,(\d+)u,(\d+)u\}", c_txt.split("g_crom_assets")[1].split("};")[0])):
            self.assets[id_to_name[idx]] = tuple(int(am.group(i)) for i in range(1, 9))  # type: ignore[assignment]
        self._spr_cache: Dict[int, np.ndarray] = {}
        self._fix_cache: Dict[int, np.ndarray] = {}

    def decode_spr_tile(self, tile_idx: int) -> np.ndarray:
        if tile_idx not in self._spr_cache:
            t, base, row_idx = np.zeros((16, 16), dtype=np.uint8), tile_idx * 128, 0
            for bx, by in ((8, 0), (8, 8), (0, 0), (0, 8)):
                for dy in range(8):
                    b0, b1, b2, b3 = self.spr_bytes[base + row_idx * 4 : base + row_idx * 4 + 4]
                    for dx in range(8):
                        t[by + dy, bx + dx] = ((b1 >> dx) & 1) | (((b0 >> dx) & 1) << 1) | (((b3 >> dx) & 1) << 2) | (((b2 >> dx) & 1) << 3)
                    row_idx += 1
            self._spr_cache[tile_idx] = t
        return self._spr_cache[tile_idx]

    def decode_fix_tile(self, code: int) -> np.ndarray:
        code &= 0x0FFF
        if code not in self._fix_cache:
            t, base = np.zeros((8, 8), dtype=np.uint8), code * 32
            for pair_i, (xa, xb) in enumerate(((4, 5), (6, 7), (0, 1), (2, 3))):
                for y in range(8):
                    b = self.fix_bytes[base + pair_i * 8 + y]
                    t[y, xa], t[y, xb] = b & 0x0F, (b >> 4) & 0x0F
            self._fix_cache[code] = t
        return self._fix_cache[code]


class Lspc2Canvas:
    def __init__(self, hw: NeoCdHardwareBanks, backdrop_ng: int = 0x5553) -> None:
        self.hw = hw
        self.fb = np.full((SCREEN_H, SCREEN_W, 3), neogeo16_to_rgb24(backdrop_ng), dtype=np.uint8)
        self.fix_grid = np.full((28, 40), 0x00FF, dtype=np.uint16)
        self.fix_pal = np.zeros((28, 40), dtype=np.uint8)
        self.hw_sprites = 0
        self.scanlines = np.zeros(SCREEN_H, dtype=np.int32)

    def _blit_spr_tile(self, tile_idx: int, pal_slot: int, sx: int, sy: int, hflip: bool = False) -> None:
        pix = self.hw.decode_spr_tile(tile_idx)[:, ::-1] if hflip else self.hw.decode_spr_tile(tile_idx)
        pal = self.hw.pal_rgb.get(pal_slot, self.hw.pal_rgb[0])
        for ty in range(16):
            dy = sy + ty
            if 0 <= dy < SCREEN_H:
                for tx in range(16):
                    c = int(pix[ty, tx])
                    if c != 0 and 0 <= sx + tx < SCREEN_W:
                        self.fb[dy, sx + tx] = pal[c]

    def draw_asset(self, name: str, sx: int, sy: int, pal_override: int = 0, hflip: bool = False) -> None:
        bt, tp_off, lw, lh, pslot, strips, tall, has_tp = self.hw.assets[name]
        if sx + lw <= 0 or sx >= SCREEN_W or sy + lh <= 0 or sy >= SCREEN_H:
            return
        self.hw_sprites += strips
        self.scanlines[max(0, sy) : min(SCREEN_H, sy + lh)] += strips
        for s in range(strips):
            col_off = ((strips - 1 - s) if hflip else s) * tall
            for t in range(tall):
                slot = pal_override if pal_override != 0 else (self.hw.tile_pals[tp_off + col_off + t] if has_tp else pslot)
                self._blit_spr_tile(bt + col_off + t, slot, sx + s * 16, sy + t * 16, hflip=hflip)

    def draw_slices(self, prefix: str, count: int, sx: int, sy: int, width_step: int = 64) -> None:
        x = sx
        for i in range(count):
            name = f"{prefix}_{i}"
            self.draw_asset(name, x, sy)
            x += self.hw.assets[name][2] if width_step == 0 else width_step

    def put_fix(self, tx: int, ty: int, pal: int, code: int) -> None:
        if 0 <= tx < 40 and 0 <= ty < 28:
            self.fix_grid[ty, tx], self.fix_pal[ty, tx] = code & 0x0FFF, pal & 0x0F

    def puts(self, tx: int, ty: int, pal: int, text: str, on_black: bool = False, on_olive: bool = False) -> None:
        for i, ch in enumerate(text):
            if tx + i < 40:
                if ch == " ":
                    self.put_fix(tx + i, ty, 0, 0xB0 if on_olive else (0x17 if on_black else 0xFF))
                else:
                    code = FR_GLYPH_MAP.get(ch, ord(ch.upper()) if "a" <= ch <= "z" else ord(ch))
                    self.put_fix(tx + i, ty, pal, ((0x100 | code) if on_olive else code) if code < 256 else ord("?"))

    def puts_center(self, ty: int, pal: int, text: str) -> None:
        self.puts(max(0, (40 - len(text)) // 2), ty, pal, text)

    def draw_bar(self, tx: int, ty: int, width_tiles: int, pal: int, pct: int, base: int = 0x08) -> None:
        rem = (pct * width_tiles * 4) // 100
        for i in range(width_tiles):
            self.put_fix(tx + i, ty, pal, base + min(4, max(0, rem - i * 4)))

    def put_big(self, tx: int, ty: int, pal: int, idx: int) -> None:
        self.put_fix(tx, ty, pal, 0xC0 + idx); self.put_fix(tx, ty + 1, pal, 0xD0 + idx)

    def draw_clean_hud(self, hero_port: str, timer_str: str, _skulls: int, tier_pct: int,
                       rescued: int, req: int, score_str: str, _tags_str: str,
                       rack_levels: List[int], fps_val: int = 60) -> None:
        self.put_fix(0, 0, 0, 0xB2); self.put_fix(39, 0, 0, 0xB3)
        self.put_fix(0, 4, 0, 0xBB); self.put_fix(39, 4, 0, 0xBC)
        for tx in range(1, 5):
            self.put_fix(tx, 0, 0, 0xBE); self.put_fix(tx, 4, 0, 0xBF)
        for tx in range(5, 39):
            self.put_fix(tx, 0, 0, 0xB1); self.put_fix(tx, 4, 0, 0xB4)
        for ty in (1, 2, 3):
            self.put_fix(0, ty, 0, 0xB5); self.put_fix(39, ty, 0, 0xB6)
            for tx in range(5, 39):
                self.put_fix(tx, ty, 0, 0xB0)
        for ty in range(5, 24):
            self.put_fix(0, ty, 0, 0xB5); self.put_fix(39, ty, 0, 0xB6)
        self.put_fix(0, 24, 0, 0xBD); self.put_fix(39, 24, 0, 0xB6)
        self.put_fix(0, 27, 0, 0xB9); self.put_fix(39, 27, 0, 0xBA)
        for tx in range(1, 31):
            self.put_fix(tx, 24, 0, 0xB7); self.put_fix(tx, 27, 0, 0xB8)
        holes = {2, 3, 5, 6, 8, 9, 11, 12, 14, 15, 24, 25}
        for ty in (25, 26):
            self.put_fix(0, ty, 0, 0xB5); self.put_fix(39, ty, 0, 0xB6)
            for tx in range(1, 31):
                if tx not in holes:
                    self.put_fix(tx, ty, 0, 0xB0)
        self.draw_asset(hero_port, 8, 4)
        self.puts(5, 1, 3, "DUTCH ", on_olive=True)
        self.puts(5, 2, 3, "PV", on_olive=True); self.draw_bar(7, 2, 5, 1, 90, 0xE0); self.puts(12, 2, 3, "090", on_olive=True)
        for i, ch in enumerate(timer_str[:5]):
            self.put_big(17 + i, 1, 3, 10 if ch == ":" else (ord(ch) - 48))
        self.puts(18, 3, 3, "TIME", on_olive=True)
        fpal = 1 if fps_val >= 55 else (3 if fps_val >= 45 else 2)
        self.puts(25, 1, 3, f"SCORE:{score_str[:7]}", on_olive=True)
        self.puts(32, 3, fpal, f"FPS:{fps_val:02d}", on_olive=True)
        for i in range(4):
            self.draw_asset("hud_wpn_slot", 16 + i * 24, 200)
            if i < len(rack_levels) and rack_levels[i] > 0:
                self.draw_asset(f"deck_mini_{i}", 16 + i * 24, 200)
        self.draw_asset("hud_dogtag_icon", 112, 200)
        self.draw_bar(16, 25, 7, 3, tier_pct, 0xE5); self.draw_bar(16, 26, 7, 3, tier_pct, 0xEA)
        self.draw_asset("hud_hostage_head", 192, 200)
        self.put_big(26, 25, 1 if (req > 0 and rescued >= req) else 3, min(9, rescued))
        self.put_big(27, 25, 3, 11); self.put_big(28, 25, 3, min(9, req))

    def save(self, out_path: Path, scene_label: str) -> Dict[str, int]:
        for ty in range(28):
            for tx in range(40):
                code = int(self.fix_grid[ty, tx])
                if code != 0x0FF:
                    tile, pal = self.hw.decode_fix_tile(code), self.hw.pal_rgb[int(self.fix_pal[ty, tx])]
                    for py in range(8):
                        for px in range(8):
                            if int(tile[py, px]) != 0:
                                self.fb[ty * 8 + py, tx * 8 + px] = pal[int(tile[py, px])]
        peak_sl = int(self.scanlines.max())
        if self.hw_sprites > MAX_HW_SPRITES or peak_sl > MAX_SCANLINE_SPRITES:
            raise AssertionError(f"{scene_label} exceeded LSPC2 budget: {self.hw_sprites} spr, {peak_sl}/scanline")
        out_path.parent.mkdir(parents=True, exist_ok=True)
        Image.fromarray(self.fb, mode="RGB").save(out_path)
        return {"sprites": self.hw_sprites, "peak_scanline": peak_sl}


def build_pause_dungeon_map(cv: Lspc2Canvas) -> None:
    """Render the 32x12 Tactical Map of the 6 wide open glades (3072x2048) as src/ui_pause_upg.c."""
    walk = np.zeros((24, 64), dtype=bool)
    for gx0, gx1 in ((2, 18), (22, 37)):
        for gy0, gy1 in ((2, 9), (12, 21)):
            walk[gy0:gy1, gx0:gx1] = True
    walk[2:9, 43:61] = True; walk[12:21, 43:61] = True
    walk[4:7, 17:23] = True; walk[15:18, 17:23] = True
    walk[8:13, 8:12] = True; walk[8:13, 27:31] = True; walk[8:13, 50:54] = True
    walk[15:18, 36:44] = True

    for mr in range(12):
        for mc in range(32):
            if mc == 19:
                code = 0xA3 if mr == 8 else 0xA0
            else:
                q0, q1 = bool(walk[mr * 2, mc * 2]), bool(walk[mr * 2, mc * 2 + 1])
                q2, q3 = bool(walk[mr * 2 + 1, mc * 2]), bool(walk[mr * 2 + 1, mc * 2 + 1])
                q = (1 if q0 else 0) | (2 if q1 else 0) | (4 if q2 else 0) | (8 if q3 else 0)
                code = 0xA5 if (q == 15 and (mc, mr) in ((4, 7), (14, 9), (26, 8))) else (0x90 + q)
            cv.put_fix(4 + mc, 6 + mr, 15, code)

    for hc, hr in ((5, 3), (14, 2), (15, 8)):
        cv.put_fix(4 + hc, 6 + hr, 15, 0xA7)
    cv.put_fix(4 + 8, 6 + 7, 15, 0xA6)
    cv.put_fix(4 + 26, 6 + 3, 15, 0xA8)
    cv.put_fix(4 + 26, 6 + 9, 15, 0xA9)


def render_crimson_gore_arena(hw: NeoCdHardwareBanks, out_dir: Path) -> Dict[str, Dict[str, int]]:
    """60.0 FPS Pure Melee Horde: 36+ Enemies, Geysers/Puddles, SOS Cage, Auto-Weapons, ZERO Red Bullets/Arrows."""
    c = Lspc2Canvas(hw, backdrop_ng=0x5553)
    c.draw_asset("pwall_c_tl", 0, 18); c.draw_asset("pwall_h_1", 40, 18); c.draw_asset("pwall_arch_l", 96, 6)
    c.draw_asset("pwall_arch_r", 172, 6); c.draw_asset("pwall_h_0", 214, 18); c.draw_asset("pwall_c_tr", 274, 18)
    for wy, wv in ((66, 0), (130, 1)):
        c.draw_asset(f"pwall_v_{wv}", -22, wy); c.draw_asset(f"pwall_v_{1 - wv}", 294, wy, hflip=True)

    for pname, px, py in (("gore_pool_big", 74, 110), ("gore_pool_0", 122, 88), ("gore_pool_1", 202, 120),
                          ("gore_pool_2", 146, 168), ("gore_pool_big", 240, 88), ("gore_pool_0", 84, 170),
                          ("gore_alien_pl_0", 176, 94), ("gore_pool_1", 108, 134), ("gore_alien_pl_1", 156, 152)):
        c.draw_asset(pname, px, py)

    for dname, dx, dy in (("decal_dirt", 48, 86), ("decal_fern", 176, 82), ("decal_rock", 92, 168), ("decal_leaf", 222, 146)):
        c.draw_asset(dname, dx, dy)
    for tname, tx, ty in (("dogtag_silver_0", 76, 108), ("dogtag_gold", 178, 92), ("dogtag_silver_0", 204, 118),
                          ("dogtag_magnet", 138, 132), ("dogtag_silver_0", 242, 86), ("dogtag_silver_0", 86, 168)):
        c.draw_asset(tname, tx, ty)

    horde = [
        ("d8_nonla_s_1", 30, 52, False), ("viet_reg_0", 62, 54, False), ("d8_pred_s_2", 88, 48, False), ("d8_nonla_s_2", 114, 42, False),
        ("d8_nonla_se_1", 168, 50, True), ("viet_reg_1", 204, 52, True), ("d8_nonla_se_2", 258, 54, True), ("d8_nonla_e_1", 26, 78, False),
        ("hound_1", 52, 82, False), ("d8_nonla_s_0", 92, 76, False), ("d8_nonla_se_3", 214, 76, True), ("viet_reg_0", 244, 78, True),
        ("d8_nonla_e_2", 268, 82, True), ("d8_nonla_e_3", 24, 106, False), ("villager_1", 50, 110, False), ("d8_pred_e_2", 216, 104, True),
        ("d8_nonla_e_4", 246, 108, True), ("viet_reg_1", 270, 112, True), ("hound_2", 96, 106, False), ("d8_nonla_e_0", 28, 134, False),
        ("d8_nonla_se_0", 58, 138, False), ("d8_pred_e_4", 88, 136, False), ("hound_0", 186, 136, True), ("d8_nonla_e_5", 222, 138, True),
        ("villager_2", 256, 136, True), ("d8_nonla_n_1", 32, 160, False), ("viet_reg_0", 64, 162, False), ("d8_nonla_n_3", 112, 160, False),
        ("d8_pred_n_1", 162, 158, True), ("d8_nonla_n_2", 196, 162, True), ("viet_reg_1", 228, 160, True), ("d8_nonla_n_0", 44, 182, False),
        ("hound_1", 84, 184, False), ("d8_nonla_n_2", 126, 182, False), ("d8_nonla_n_1", 174, 182, True), ("viet_reg_0", 210, 180, True),
    ]
    for _, ex, ey, _ in horde:
        c.draw_asset("fx_shadow_oval", ex + 8, ey + 22)
    c.draw_asset("fx_shadow_oval", 140, 132); c.draw_asset("c4_loot_pack", 108, 146); c.draw_asset("c4_armed_4", 98, 98)

    c.draw_asset("prop_crate_0", 26, 58); c.draw_asset("hostage_tied_0", 136, 62); c.draw_asset("cage_intact", 136, 62); c.draw_asset("sos_beacon_0", 144, 47)
    for ename, ex, ey, hf in horde:
        c.draw_asset(ename, ex, ey, hflip=hf)

    c.draw_asset("d8_dutch_e_3", 132, 110)

    c.draw_asset("gore_geyser_1", 66, 86); c.draw_asset("gore_geyser_2", 194, 94); c.draw_asset("gore_geyser_3", 232, 64)
    c.draw_asset("gore_spray_1", 86, 96); c.draw_asset("gore_spray_2", 218, 108, hflip=True); c.draw_asset("gore_alien_sp_1", 174, 82, hflip=True)
    c.draw_asset("wpn_slash_l", 92, 108); c.draw_asset("wpn_slash_r", 156, 110); c.draw_asset("orb_knife_0", 148, 94); c.draw_asset("orb_knife_1", 120, 138)
    c.draw_asset("fx_tracer_2", 176, 118); c.draw_asset("wpn_fireball_orb", 194, 84); c.draw_asset("wpn_plasma_bolt", 108, 82)
    c.draw_asset("wpn_mortar_shell", 226, 102); c.draw_asset("wpn_mortar_blast", 218, 122); c.draw_asset("c4_expl_1", 212, 134)

    c.draw_asset("radar_frame", 248, 176); c.draw_asset("radar_ping_0", 264, 200)
    c.draw_asset("radar_pip_br_red", 283, 200); c.draw_asset("radar_ping_1", 270, 188)
    c.draw_asset("hud_arr_e_cyan", 292, 96)
    c.draw_clean_hud("dutch_port", "06:18", 4, 82, 3, 9, "0542800", "0148", [4, 5, 3, 4, 3, 2], fps_val=60)
    c.puts(10, 5, 3, "  BOMBE C4 AMORCÉE !  ")

    st_main = c.save(out_dir / "preview_no_red_bullets_60fps.png", "NoRedBullets60FPS")
    Image.open(out_dir / "preview_no_red_bullets_60fps.png").save(out_dir / "preview_60fps_clean_combat.png")
    return {"preview_no_red_bullets_60fps.png": st_main, "preview_60fps_clean_combat.png": st_main}


def render_all_previews(hw: NeoCdHardwareBanks, out_dir: Path) -> Dict[str, Dict[str, int]]:
    stats: Dict[str, Dict[str, int]] = {}

    # 1. Boot Screens: Bellevue Studio + URL & EN COLLABORATION AVEC LE BUNKER + YouTube URL
    c = Lspc2Canvas(hw, backdrop_ng=0x0000)
    c.draw_slices("ui_bellevue", 5, 0, 0); c.draw_asset("logo_bellevue_url", 88, 192)
    stats["preview_1_bellevue_with_url.png"] = c.save(out_dir / "preview_1_bellevue_with_url.png", "BellevueWithUrl")

    c = Lspc2Canvas(hw, backdrop_ng=0x0000)
    c.draw_slices("ui_bunker", 5, 0, 0); c.draw_asset("logo_bunker_url", 32, 162)
    stats["preview_splash_2_bunker_collab_url.png"] = c.save(out_dir / "preview_splash_2_bunker_collab_url.png", "Splash2BunkerUrl")

    # 2. Title Screen (zero red laser reticle)
    c = Lspc2Canvas(hw, backdrop_ng=0x0000)
    c.draw_slices("ui_title_bg", 5, 0, 0)
    c.draw_asset("logo_predator", 32, 24); c.draw_asset("logo_hunter", 80, 88); c.draw_asset("logo_start_on", 88, 178)
    stats["preview_3_title_predator_hunter.png"] = c.save(out_dir / "preview_3_title_predator_hunter.png", "TitlePredatorHunter")

    # 3. Commando Selection: Mobile Yellow Cursor on Col 4 EXTRÊME - DUTCH, 4x 48x48 Photos + 4x 32x48 HD Sprites
    c = Lspc2Canvas(hw, backdrop_ng=0x0000)
    c.draw_slices("ui_select", 5, 0, 0)
    cols = ((0, 48, "st_blain_idle_0", False), (1, 124, "st_billy_idle_1", False),
            (2, 200, "st_dillon_idle_0", False), (3, 277, "st_dutch_run_2", False))
    for idx, cx_h, h_spr, hf in cols:
        c.draw_asset(f"sel_photo_lit_{idx}" if idx == 3 else f"sel_photo_dim_{idx}", cx_h - 24, 85)
        lw, lh = hw.assets[h_spr][2], hw.assets[h_spr][3]
        c.draw_asset("fx_shadow_oval", cx_h - 8, 170)
        c.draw_asset(h_spr, cx_h - (lw >> 1), 178 - (46 if lh >= 48 else 30), hflip=hf)
    c.draw_asset("spark_0", 282, 152)
    c.draw_asset("sel_rail_h", 253, 42); c.draw_asset("sel_rail_h", 253, 200)
    c.draw_asset("sel_rail_v", 239, 58); c.draw_asset("sel_rail_v", 300, 58, hflip=True)
    c.draw_asset("sel_corner_tl", 239, 42); c.draw_asset("sel_corner_tr", 300, 42)
    c.draw_asset("sel_corner_bl", 239, 188); c.draw_asset("sel_corner_br", 300, 188)
    c.puts(3, 26, 3, "OTAGES : "); c.put_fix(12, 26, 6, ord("9")); c.puts(16, 26, 0, "PV : "); c.puts(21, 26, 1, "060")
    stats["preview_select_dutch_extreme_photos.png"] = c.save(out_dir / "preview_select_dutch_extreme_photos.png", "SelectDutchExtremePhotos")

    # 4. Tutorial 1 ("COMMENT JOUER") & Tutorial 2 ("OBJECTIF : SAUVER LES OTAGES")
    c = Lspc2Canvas(hw, backdrop_ng=0x8000)
    c.draw_slices("ui_controls", 5, 0, 0)
    c.draw_asset("fx_shadow_oval", 52, 120); c.draw_asset("st_dutch_run_1", 44, 82)
    c.draw_asset("fx_tracer_1", 66, 102); c.draw_asset("fx_tracer_2", 76, 94); c.draw_asset("spark_0", 84, 86); c.draw_asset("htp_joy_2", 36, 136)
    c.draw_asset("fx_shadow_oval", 156, 120); c.draw_asset("st_dutch_roll_1", 140, 82); c.draw_asset("fx_fireball", 152, 102)
    c.draw_asset("htp_btn_a_2", 128, 142); c.draw_asset("htp_btn_b_0", 164, 142)
    c.draw_asset("fx_shadow_oval", 236, 120); c.draw_asset("st_dutch_run_3", 228, 82); c.draw_asset("c4_armed_4", 270, 114); c.draw_asset("htp_badge_1", 239, 142)
    c.draw_asset("htp_btn_start_1", 132, 197)
    stats["preview_howto_animated.png"] = c.save(out_dir / "preview_howto_animated.png", "HowToAnimated")

    c = Lspc2Canvas(hw, backdrop_ng=0x8000)
    c.draw_slices("ui_hostage_howto", 5, 0, 0)
    c.draw_asset("sos_beacon_0", 44, 82); c.draw_asset("hth_beacon_wave", 62, 81); c.draw_asset("hth_cage_closed", 36, 95)
    c.draw_asset("radar_frame", 28, 139); c.draw_asset("radar_ping_0", 41, 160); c.draw_asset("radar_ping_1", 69, 155); c.draw_asset("radar_hostage_on", 74, 150)
    c.draw_asset("fx_shadow_oval", 125, 138); c.draw_asset("st_dutch_fire_1", 117, 100); c.draw_asset("spark_0", 143, 120)
    c.draw_asset("fx_tracer_1", 148, 122); c.draw_asset("hth_cage_sparks", 152, 102); c.draw_asset("hth_lock_open", 180, 96)
    c.draw_asset("hth_medkit", 228, 85); c.draw_asset("hth_dogtag", 274, 84)
    c.draw_asset("fx_shadow_oval", 252, 132); c.draw_asset("hth_pow_salute", 244, 108)
    c.draw_asset("hth_gold_key", 226, 147); c.draw_asset("hth_gold_star", 253, 154); c.draw_asset("hth_bridge_open", 266, 147)
    stats["preview_howto_hostages_animated.png"] = c.save(out_dir / "preview_howto_hostages_animated.png", "HowToHostagesAnimated")

    # 5. Clean 60 FPS Combat Arena + Post-Roulette Multi-State VRAM Audit + Tactical Pause Map + 4 Mandatory Biome VRAM Dumps
    stats.update(render_crimson_gore_arena(hw, out_dir))
    stats["preview_post_roulette_clean.png"] = run_multistate_transition_audit(hw, FIX_PALETTES_NG, out_dir)

    c = Lspc2Canvas(hw, backdrop_ng=0x8000)
    c.draw_slices("ui_pause_map", 5, 0, 0); c.draw_asset("dutch_port", 22, 12)
    c.puts(9, 2, 3, "CARTE TACTIQUE & DECK 4+4")
    c.puts(9, 4, 6, "OTG:4/9"); c.puts(17, 4, 1, "TET:00"); c.puts(24, 4, 3, "EXTREME"); c.puts(32, 4, 3, "PLQ0192")
    build_pause_dungeon_map(c)
    c.puts(3, 19, 4, "DECK 6/8:"); c.puts(13, 19, 3, "RAFALE COMMANDO  LV.5")
    for idx, (cid, lv) in enumerate(((0, 5), (1, 4), (3, 3), (2, 4), (6, 3), (8, 2))):
        c.draw_asset(f"deck_mini_{cid}", (24, 58, 92, 126, 174, 208)[idx], 164)
        c.puts((3, 7, 11, 15, 21, 26)[idx], 23, 1 if lv >= 5 else 3, f"L{lv}")
    c.draw_asset("deck_notch_cur", 16, 156)
    c.puts_center(26, 4, "[START] REPRENDRE   [B] CARTES DECK 4+4")
    stats["preview_pause_map_upgrades.png"] = c.save(out_dir / "preview_pause_map_upgrades.png", "PauseMapUpgrades")
    stats.update(render_deck_and_carryover_previews(Lspc2Canvas, hw, out_dir))
    stats.update(render_biome_campaign_vram_previews(hw, FIX_PALETTES_NG, out_dir))

    (out_dir / "preview_stats.json").write_text(json.dumps(stats, indent=2), encoding="utf-8")
    return stats


def main() -> None:
    ap = argparse.ArgumentParser(description="Render hardware-accurate Neo Geo quantized 320x224 VRAM dumps.")
    ap.add_argument("--disc-dir", type=Path, default=Path("build/neocd/disc"))
    ap.add_argument("--crom-source", type=Path, default=Path("build/generated/crom_assets.c"))
    ap.add_argument("--out-dir", type=Path, default=Path("build"))
    args = ap.parse_args()

    hw = NeoCdHardwareBanks(args.disc_dir, args.crom_source.with_suffix(".h"), args.crom_source)
    for name, st in render_all_previews(hw, args.out_dir).items():
        print(f"[render-previews] {name}: {st['sprites']}/299 sprites, peak {st['peak_scanline']}/79 per scanline")


if __name__ == "__main__":
    main()
