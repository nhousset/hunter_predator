#!/usr/bin/env python3
"""render_previews.py — Hardware-Accurate LSPC2 VRAM Dump Preview Renderer (HUNTER.SPR + HUNTER.FIX)."""

from __future__ import annotations

import argparse, json, re
from pathlib import Path
from typing import Dict, List, Tuple
import numpy as np
from PIL import Image

from asset_utils import neogeo16_to_rgb24

SCREEN_W, SCREEN_H = 320, 224
MAX_HW_SPRITES, MAX_SCANLINE_SPRITES = 379, 95

FIX_PALETTES_NG: List[List[int]] = [
    [0x8000, 0x8000, 0x8223, 0x0FFF, 0x0EEF, 0x0CCD, 0x09AB, 0x0678, 0x0FFF, 0x0CCD, 0x09AB, 0x0678, 0x0456, 0x0234, 0x0EEF, 0x0FFF],
    [0x8000, 0x8000, 0x8131, 0x0DFF, 0x08FA, 0x04E6, 0x02B4, 0x0172, 0x08FA, 0x04E6, 0x02B4, 0x0172, 0x0051, 0x0DFF, 0x08FA, 0x04E6],
    [0x8000, 0x8000, 0x8311, 0x0FFD, 0x0FA8, 0x0F53, 0x0C22, 0x0811, 0x0FA8, 0x0F53, 0x0C22, 0x0811, 0x0500, 0x0FFD, 0x0FA8, 0x0F53],
    [0x8000, 0x8000, 0x8320, 0x0FFE, 0x0FE9, 0x0FC4, 0x0D92, 0x0951, 0x0FE9, 0x0FC4, 0x0D92, 0x0951, 0x0630, 0x0FFE, 0x0FE9, 0x0FC4],
    [0x8000, 0x8000, 0x8123, 0x0EFF, 0x0BFD, 0x07CD, 0x049B, 0x0268, 0x0BFD, 0x07CD, 0x049B, 0x0268, 0x0146, 0x0EFF, 0x0BFD, 0x07CD],
    [0x8000, 0x8000, 0x8111, 0x0BBB, 0x0999, 0x0777, 0x0555, 0x0333, 0x0999, 0x0777, 0x0555, 0x0333, 0x0222, 0x0BBB, 0x0999, 0x0777],
    [0x8000, 0x8000, 0x8023, 0x0EFF, 0x06FF, 0x02DF, 0x01AE, 0x007A, 0x06FF, 0x02DF, 0x01AE, 0x007A, 0x0046, 0x0EFF, 0x06FF, 0x02DF],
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
        self.spr_bytes = (disc_dir / "HUNTER.SPR").read_bytes()
        self.fix_bytes = (disc_dir / "HUNTER.FIX").read_bytes()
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
        if code not in self._fix_cache:
            t, base = np.zeros((8, 8), dtype=np.uint8), (code & 0xFF) * 32
            for pair_i, (xa, xb) in enumerate(((4, 5), (6, 7), (0, 1), (2, 3))):
                for y in range(8):
                    b = self.fix_bytes[base + pair_i * 8 + y]
                    t[y, xa], t[y, xb] = b & 0x0F, (b >> 4) & 0x0F
            self._fix_cache[code] = t
        return self._fix_cache[code]


class Lspc2Canvas:
    def __init__(self, hw: NeoCdHardwareBanks, backdrop_ng: int = 0xE121) -> None:
        self.hw = hw
        self.fb = np.full((SCREEN_H, SCREEN_W, 3), neogeo16_to_rgb24(backdrop_ng), dtype=np.uint8)
        self.fix_grid = np.full((28, 40), 0xFF, dtype=np.uint8)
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
            self.fix_grid[ty, tx], self.fix_pal[ty, tx] = code & 0xFF, pal & 0x0F

    def puts(self, tx: int, ty: int, pal: int, text: str, on_black: bool = False) -> None:
        for i, ch in enumerate(text):
            if tx + i < 40:
                if ch == " ":
                    self.put_fix(tx + i, ty, 0, 0x17 if on_black else 0xFF)
                else:
                    code = FR_GLYPH_MAP.get(ch, ord(ch.upper()) if "a" <= ch <= "z" else ord(ch))
                    self.put_fix(tx + i, ty, pal, code if code < 256 else ord("?"))

    def puts_center(self, ty: int, pal: int, text: str) -> None:
        self.puts(max(0, (40 - len(text)) // 2), ty, pal, text)

    def draw_bar(self, tx: int, ty: int, width_tiles: int, pal: int, pct: int) -> None:
        rem = (pct * width_tiles * 4) // 100
        for i in range(width_tiles):
            self.put_fix(tx + i, ty, pal, 0x08 + min(4, max(0, rem - i * 4)))

    def draw_clean_hud(self, hero_port: str, timer_str: str, skulls: int, tier_pct: int,
                       rescued: int, req: int, score_str: str, tags_str: str,
                       rack_levels: List[int]) -> None:
        rack_names = [
            "hud_rack_machete", "hud_rack_rifle", "hud_rack_fire",
            "hud_rack_plasma", "hud_rack_knives", "hud_rack_mortar",
        ]
        for ty in (0, 1, 2):
            for tx in range(5, 40):
                self.put_fix(tx, ty, 0, 0x17)
        for ty in (26, 27):
            for tx in range(40):
                self.put_fix(tx, ty, 0, 0x17)
        self.draw_asset(hero_port, 4, 2)
        self.puts(5, 0, 1, "DUTCH ", on_black=True)
        self.puts(5, 1, 4, "PV", on_black=True); self.draw_bar(7, 1, 5, 1, 90); self.puts(12, 1, 0, "090", on_black=True)
        self.puts(5, 2, 6, "OTAGES ", on_black=True)
        self.put_fix(12, 2, 6, ord(str(rescued))); self.put_fix(13, 2, 0, ord("/")); self.put_fix(14, 2, 3, ord(str(req)))

        for i in range(6):
            lv = rack_levels[i] if i < len(rack_levels) else 0
            self.draw_asset(rack_names[i], 4 + i * 16, 24)
            self.put_fix(1 + i * 2, 5, (1 if lv >= 5 else 3) if lv > 0 else 5, ord(str(lv)) if lv > 0 else ord("-"))

        self.puts(17, 0, 0, timer_str, on_black=True); self.puts(23, 0, 3, "B2", on_black=True)
        self.puts(16, 1, 3, "PAL", on_black=True); self.draw_bar(19, 1, 7, 3, tier_pct)
        for s in range(5):
            self.put_fix(19 + s, 2, 2 if s < skulls else 5, 0x0E)

        n_act = sum(1 for lv in rack_levels if lv > 0)
        self.puts(28, 0, 4, "SCR", on_black=True); self.puts(32, 0, 3, score_str, on_black=True)
        self.put_fix(28, 1, 2, 0x0E); self.puts(29, 1, 0, "024", on_black=True)
        self.put_fix(33, 1, 3, 0x15); self.puts(35, 1, 3, tags_str, on_black=True)
        self.puts(28, 2, 4, "BONUS", on_black=True); self.puts(34, 2, 3, f"{n_act:02d}", on_black=True); self.puts(36, 2, 4, "/12", on_black=True)

        self.puts(1, 26, 4, "THM", on_black=True); self.draw_bar(5, 26, 7, 3, 35)
        self.puts(25, 26, 3, "[A/B]ROULADE", on_black=True)
        self.puts(25, 27, 5, "[START] CARTE", on_black=True)

    def save(self, out_path: Path, scene_label: str) -> Dict[str, int]:
        for ty in range(28):
            for tx in range(40):
                code = int(self.fix_grid[ty, tx])
                if code != 0xFF:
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
    """Render the exact 32x12 S-ROM Tactical Dungeon Map (tx=4..35, ty=6..17, pal=15) as src/ui_pause_upg.c."""
    walk = np.zeros((24, 64), dtype=bool)
    for ry in (4, 10, 16, 20):
        walk[ry:ry + 3, 2:31] = True
        walk[ry:ry + 3, 34:62] = True
    for cx in (4, 11, 19, 27, 36, 44, 52, 59):
        walk[2:22, cx:cx + 3] = True
    for ax, ay in ((3, 13), (10, 3), (18, 14), (42, 3), (48, 14)):
        walk[ay:ay + 7, ax:ax + 8] = True
    walk[10:13, 28:37] = True

    for mr in range(12):
        for mc in range(32):
            if mc == 16:
                code = 0xA3 if mr == 5 else 0xA0
            else:
                q0, q1 = bool(walk[mr * 2, mc * 2]), bool(walk[mr * 2, mc * 2 + 1])
                q2, q3 = bool(walk[mr * 2 + 1, mc * 2]), bool(walk[mr * 2 + 1, mc * 2 + 1])
                q = (1 if q0 else 0) | (2 if q1 else 0) | (4 if q2 else 0) | (8 if q3 else 0)
                code = 0xA5 if (q == 15 and (mc, mr) in ((5, 8), (11, 9), (26, 8))) else (0x90 + q)
            cv.put_fix(4 + mc, 6 + mr, 15, code)

    for hc, hr in ((6, 3), (12, 8), (14, 2)):
        cv.put_fix(4 + hc, 6 + hr, 15, 0xA7)
    cv.put_fix(4 + 9, 6 + 6, 15, 0xA6)
    cv.put_fix(4 + 23, 6 + 3, 15, 0xA8)
    cv.put_fix(4 + 26, 6 + 9, 15, 0xA9)


def render_all_previews(hw: NeoCdHardwareBanks, out_dir: Path) -> Dict[str, Dict[str, int]]:
    stats: Dict[str, Dict[str, int]] = {}

    # 1a. Boot Screen 1: Bellevue Studio pure #000000 + bellevue-studio.fr URL sprite
    c = Lspc2Canvas(hw, backdrop_ng=0x0000)
    c.draw_slices("ui_bellevue", 5, 0, 0); c.draw_asset("logo_bellevue_url", 88, 192)
    stats["preview_1_bellevue_with_url.png"] = c.save(out_dir / "preview_1_bellevue_with_url.png", "BellevueWithUrl")
    stats["preview_splash_bellevue.png"] = c.save(out_dir / "preview_splash_bellevue.png", "SplashBellevue")

    # 1b. Boot Screen 2: Le Bunker — Un jeu de Nicolas Duplessier
    c = Lspc2Canvas(hw, backdrop_ng=0x0000)
    c.draw_slices("ui_bunker", 5, 0, 0)
    stats["preview_2_le_bunker.png"] = c.save(out_dir / "preview_2_le_bunker.png", "LeBunker")

    # 2. START Tactical Pause Screen: Grande Carte Tactique + Collected Medallions
    c = Lspc2Canvas(hw, backdrop_ng=0x8000)
    c.draw_slices("ui_pause_map", 5, 0, 0)
    c.draw_asset("dutch_port", 22, 12)
    c.puts(10, 2, 3, "CARTE TACTIQUE DU DONJON")
    c.puts(10, 4, 6, "OTAGES:"); c.put_fix(17, 4, 6, ord("2")); c.put_fix(18, 4, 0, ord("/")); c.put_fix(19, 4, 3, ord("5"))
    c.puts(21, 4, 2, "PONT:FERMÉ"); c.puts(34, 4, 3, "0038")
    build_pause_dungeon_map(c)
    c.puts(3, 19, 4, "BONUS:"); c.puts(9, 19, 3, "06"); c.puts(11, 19, 0, "/12 "); c.puts(15, 19, 3, "FUSIL AUTO")
    for idx, (uid, lv) in enumerate(((0, 4), (1, 3), (10, 3), (2, 3), (9, 2))):
        c.draw_asset(f"upg_sm_{uid}", 24 + idx * 40, 160)
        c.puts(3 + idx * 5, 24, 1 if idx == 0 else 0, f">LV{lv}" if idx == 0 else f" LV{lv}")
    for idx in range(5, 7):
        c.puts(3 + idx * 5, 24, 5, " -- ")
    c.puts_center(26, 4, "[START] REPRENDRE   [B] GRILLE 12 BONUS")
    stats["preview_pause_map_upgrades.png"] = c.save(out_dir / "preview_pause_map_upgrades.png", "PauseMapUpgrades")

    # 3. Textured Jungle Arena Floor, Palm-Delimited Border Walls, Hostage Bridge & Clear Combat Center
    c = Lspc2Canvas(hw, backdrop_ng=0x6542)
    for x in (0, 64, 128):
        c.draw_asset("cliff_top_64", x, 16)
        c.draw_asset("floor_verge_0", x, 80)
        c.draw_asset("floor_dirt_0" if x != 64 else "floor_grass_0", x, 144)
        c.draw_asset("floor_dirt_1", x, 208)
    for y in (16, 80, 144, 208):
        c.draw_asset("rav_left_64", 192, y); c.draw_asset("rav_right_64", 256, y)
    for px_palm, pvar in ((8, 0), (56, 2), (104, 1), (152, 3)):
        c.draw_asset(f"palm_intact_{pvar}", px_palm, 8)
    c.draw_asset("ground_tuft_32", 44, 162); c.draw_asset("ground_pebble_16", 148, 126)
    c.draw_asset("mud_patch_32", 24, 174); c.draw_asset("bridge_susp_ov", 208, 98); c.draw_asset("barricade_locked", 196, 98)
    c.draw_asset("prop_crate_0", 16, 86); c.draw_asset("hostage_tied_0", 48, 86); c.draw_asset("cage_intact", 48, 86)
    c.draw_asset("fx_shadow_oval", 112, 145); c.draw_asset("fx_shadow_oval", 156, 177)
    c.draw_asset("d8_dutch_se_1", 104, 108); c.draw_asset("fx_tracer_2", 148, 132)
    c.draw_asset("d8_nonla_e_2", 148, 140, hflip=True); c.draw_asset("fx_laser_dot", 132, 124)
    c.draw_asset("dogtag_silver_0", 88, 136); c.draw_asset("dogtag_silver_1", 136, 162); c.draw_asset("dogtag_gold", 164, 118)
    c.draw_asset("radar_frame", 252, 158); c.draw_asset("radar_pip_br_red", 281, 177); c.draw_asset("radar_ping_0", 274, 178)
    c.draw_clean_hud("dutch_port", "07:45", 2, 55, 2, 5, "0094200", "0024", [1, 2, 0, 1, 0, 0])
    c.puts(14, 3, 2, "   OTAGES 2/5 !       ")
    stats["preview_clean_gameplay_radar.png"] = c.save(out_dir / "preview_clean_gameplay_radar.png", "CleanGameplayRadar")

    # 4. Open Textured Jungle Arena Horde, Border Palms, Bouncing Dog-Tags & 6-Weapon Arsenal (<95/scanline)
    horde = [
        ("d8_nonla_s_1",   38,  48, False), ("viet_reg_0",     84,  44, False), ("d8_pred_s_2",   132,  42, False),
        ("d8_nonla_se_1", 184,  44, True),  ("viet_reg_1",    230,  46, True),  ("d8_nonla_e_1",   34,  78, False),
        ("hound_1",        68,  84, False), ("d8_nonla_se_2", 224,  74, True),  ("viet_rpg",      252,  80, True),
        ("d8_nonla_e_3",   36, 108, False), ("d8_pred_e_2",   220, 104, True),  ("d8_nonla_e_4",  254, 108, True),
        ("d8_nonla_e_0",   34, 138, False), ("hound_2",       212, 138, True),  ("d8_nonla_se_3", 248, 134, True),
        ("d8_pred_e_4",    42, 162, False), ("villager_2",    194, 158, True),  ("viet_gren",     228, 156, True),
        ("d8_nonla_n_2",   56, 178, False), ("hound_0",       112, 182, False), ("d8_pred_n_1",   156, 174, False),
        ("d8_nonla_n_0",  196, 176, True),
    ]
    c = Lspc2Canvas(hw, backdrop_ng=0x6542)
    floor_grid = (("floor_verge_0", "floor_dirt_0", "floor_grass_0", "floor_dirt_1", "floor_verge_0"),
                  ("floor_verge_0", "floor_grass_0", "floor_dirt_0", "floor_dirt_0", "floor_verge_0"),
                  ("floor_verge_0", "floor_dirt_1", "floor_dirt_0", "floor_grass_0", "floor_verge_0"),
                  ("floor_verge_0", "floor_verge_0", "floor_dirt_1", "floor_dirt_0", "floor_verge_0"))
    for ry, row_t in enumerate(floor_grid):
        for cx_i, tname in enumerate(row_t):
            c.draw_asset(tname, cx_i * 64, ry * 64)
    for py_b, pvar in ((28, 0), (84, 2), (140, 1)):
        c.draw_asset(f"palm_intact_{pvar}", -12, py_b)
        c.draw_asset(f"palm_intact_{(pvar + 1) & 3}", 284, py_b, hflip=True)
    c.draw_asset("prop_crate_0", 24, 34); c.draw_asset("wpn_mortar_ret", 232, 108)
    for _, ex, ey, _ in horde[:14]:
        c.draw_asset("fx_shadow_oval", ex + 8, ey + 37)
    c.draw_asset("fx_shadow_oval", 142, 135)
    for ename, ex, ey, hf in sorted(horde, key=lambda it: it[2]):
        c.draw_asset(ename, ex, ey, hflip=hf)
    c.draw_asset("c4_loot_pack", 88, 142); c.draw_asset("c4_armed_4", 74, 100)
    c.draw_asset("d8_dutch_e_3", 134, 98)
    c.draw_asset("wpn_slash_l", 86, 96); c.draw_asset("wpn_slash_r", 168, 98)
    c.draw_asset("orb_knife_0", 154, 78); c.draw_asset("orb_knife_1", 118, 128)
    c.draw_asset("fx_tracer_2", 192, 108); c.draw_asset("wpn_fireball_orb", 206, 74)
    c.draw_asset("wpn_plasma_bolt", 104, 72); c.draw_asset("fx_laser_dot", 96, 122); c.draw_asset("fx_fireball", 174, 136)
    c.draw_asset("c4_expl_1", 204, 40)
    c.draw_asset("dogtag_magnet", 118, 112); c.draw_asset("dogtag_silver_0", 82, 72); c.draw_asset("dogtag_silver_1", 184, 120); c.draw_asset("dogtag_gold", 234, 88)
    c.draw_asset("radar_frame", 252, 158); c.draw_asset("radar_pip_br_grn", 281, 177); c.draw_asset("radar_ping_0", 276, 180)
    c.draw_clean_hud("dutch_port", "04:12", 5, 88, 5, 5, "0468500", "0142", [4, 5, 3, 4, 3, 2])
    c.puts(14, 3, 3, "  BOMBE C4 AMORCÉE !  ")
    stats["preview_survivor_horde_bombs.png"] = c.save(out_dir / "preview_survivor_horde_bombs.png", "SurvivorHordeBombs")
    stats["preview_bullet_heaven.png"] = c.save(out_dir / "preview_bullet_heaven.png", "BulletHeaven")

    # 5. Real-Time 60 FPS Animated "COMMENT JOUER" Screen (howto_anim.c at peak action t=135)
    c = Lspc2Canvas(hw, backdrop_ng=0x8000)
    for idx in range(5):
        c.draw_asset(f"ui_controls_{idx}", idx * 64, 0)
    c.draw_asset("fx_shadow_oval", 44, 119); c.draw_asset("d8_dutch_ne_2", 36, 82)
    c.draw_asset("fx_tracer_1", 66, 96); c.draw_asset("fx_tracer_2", 76, 88); c.draw_asset("spark_0", 84, 81); c.draw_asset("htp_joy_2", 36, 136)
    c.draw_asset("fx_shadow_oval", 148, 119); c.draw_asset("d8_dutch_roll_2", 140, 82); c.draw_asset("fx_fireball", 152, 98)
    c.draw_asset("htp_btn_a_2", 128, 142); c.draw_asset("htp_btn_b_0", 164, 142)
    c.draw_asset("fx_shadow_oval", 228, 119); c.draw_asset("d8_dutch_e_3", 220, 82); c.draw_asset("c4_armed_4", 262, 106); c.draw_asset("htp_badge_1", 239, 142)
    c.draw_asset("htp_btn_start_1", 132, 197)
    stats["preview_howto_animated.png"] = c.save(out_dir / "preview_howto_animated.png", "HowToAnimated")

    # 6. Repaired Animated 5-Medallion Bonus Wheel ("ROULETTE PALIER PREDATOR !") — Zero FIX Black Occlusion!
    c = Lspc2Canvas(hw, backdrop_ng=0x8000)
    for idx in range(5):
        c.draw_asset(f"ui_hq_{idx}", idx * 64, 0)
    c.draw_asset("dutch_port", 24, 15)
    c.puts(34, 4, 3, "0142"); c.puts(10, 2, 3, "ROULETTE PALIER"); c.puts(10, 4, 2, "MENACE :")
    for sk in range(5):
        c.put_fix(19 + sk, 4, 2 if sk < 3 else 5, 0x0E)
    c.puts_center(8, 3, "ROULETTE PALIER PREDATOR !")
    for uid, cx_m, is_center in ((10, 48, False), (1, 104, False), (11, 160, True), (7, 216, False), (8, 272, False)):
        c.draw_asset(f"upg_icon_{uid}" if is_center else f"upg_sm_{uid}", cx_m - (24 if is_center else 16), 88 if is_center else 96)
    c.draw_asset("roul_frame_3", 128, 80); c.draw_asset("hud_arr_s_green", 152, 68)
    c.puts_center(19, 1, "AIMANT PERMANENT")
    c.puts_center(20, 3, "AIMANT LARGE & XP CHASSE +25%")
    c.puts(7, 22, 1, "BONUS REMPORTE : NIVEAU "); c.puts(31, 22, 3, "2"); c.puts(32, 22, 0, "/5")
    c.puts_center(25, 1, "[A / B / START] REPRENDRE COMBAT")
    stats["preview_roulette_predator.png"] = c.save(out_dir / "preview_roulette_predator.png", "RoulettePredator")

    # 7. Sober v2 Title Screen: PREDATOR (top Y=24) + HUNTER (below Y=88) + APPUYEZ SUR START (Y=178)
    c = Lspc2Canvas(hw, backdrop_ng=0x0000)
    c.draw_slices("ui_title_bg", 5, 0, 0)
    c.draw_asset("logo_predator", 32, 24); c.draw_asset("logo_hunter", 80, 88); c.draw_asset("logo_start_on", 88, 178)
    stats["preview_3_title_predator_hunter.png"] = c.save(out_dir / "preview_3_title_predator_hunter.png", "TitlePredatorHunter")

    # 8. Clean Select Commando: Mobile Golden Cursor on BILLY (col 3), ZERO yellow on Dutch, 4 Live Heroes
    c = Lspc2Canvas(hw, backdrop_ng=0x0000)
    c.draw_slices("ui_select", 5, 0, 0)
    for cx_h, h_spr, hf in ((46, "d8_blain_s_0", False), (122, "d8_dutch_se_0", False), (197, "d8_dillon_s_1", False), (273, "d8_billy_e_1", False)):
        c.draw_asset("fx_shadow_oval", cx_h - 16, 149); c.draw_asset(h_spr, cx_h - 24, 112, hflip=hf)
    c.draw_asset("spark_0", 283, 125)
    c.draw_asset("sel_rail_h", 250, 44); c.draw_asset("sel_rail_h", 250, 198)
    c.draw_asset("sel_rail_v", 236, 60); c.draw_asset("sel_rail_v", 295, 60, hflip=True)
    c.draw_asset("sel_corner_tl", 236, 44); c.draw_asset("sel_corner_tr", 295, 44)
    c.draw_asset("sel_corner_bl", 236, 186); c.draw_asset("sel_corner_br", 295, 186)
    c.puts(3, 26, 3, "OTAGES : "); c.put_fix(12, 26, 6, ord("9")); c.puts(16, 26, 0, "PV : "); c.puts(21, 26, 1, "060")
    stats["preview_4_select_billy_animated.png"] = c.save(out_dir / "preview_4_select_billy_animated.png", "SelectBillyAnimated")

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
        print(f"[render-previews] {name}: {st['sprites']}/379 sprites, peak {st['peak_scanline']}/95 per scanline")


if __name__ == "__main__":
    main()
