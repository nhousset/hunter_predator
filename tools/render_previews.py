#!/usr/bin/env python3
"""render_previews.py — Hardware-Accurate LSPC2 Quantized Preview Renderer (HUNTER.SPR + HUNTER.FIX).

Decodes compiled Neo Geo CD disc banks (HUNTER.SPR 4bpp tiles, HUNTER.FIX 8x8 shaded S-ROM, and
RGB555+Dark palettes from crom_assets.c) to render 8 authentic 320x224 screenshots in build/preview_*.png,
while asserting strict LSPC2 hardware budgets (< 380 sprites total, < 96 sprites/scanline).
"""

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
    [0x8000, 0x8000, 0x8223, 0x0FFF, 0x0EEF, 0x0CCD, 0x09AB, 0x0678, 0, 0, 0, 0, 0, 0, 0, 0],
    [0x8000, 0x8000, 0x8131, 0x0DFF, 0x08FA, 0x04E6, 0x02B4, 0x0172, 0, 0, 0, 0, 0, 0, 0, 0],
    [0x8000, 0x8000, 0x8311, 0x0FFD, 0x0FA8, 0x0F53, 0x0C22, 0x0811, 0, 0, 0, 0, 0, 0, 0, 0],
    [0x8000, 0x8000, 0x8320, 0x0FFE, 0x0FE9, 0x0FC4, 0x0D92, 0x0951, 0, 0, 0, 0, 0, 0, 0, 0],
    [0x8000, 0x8000, 0x8123, 0x0EFF, 0x0BFD, 0x07CD, 0x049B, 0x0268, 0, 0, 0, 0, 0, 0, 0, 0],
    [0x8000, 0x8000, 0x8111, 0x0BBB, 0x0999, 0x0777, 0x0555, 0x0333, 0, 0, 0, 0, 0, 0, 0, 0],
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
        self.pal_rgb[14] = np.array([neogeo16_to_rgb24(0x8000)] + [neogeo16_to_rgb24(0x7FFF)] * 15, dtype=np.uint8)

        h_txt, c_txt = crom_header.read_text(encoding="utf-8"), crom_source.read_text(encoding="utf-8")
        self.name_to_id = {m.group(1).lower(): int(m.group(2)) for m in re.finditer(r"#define\s+CROM_ID_([A-Z0-9_]+)\s+(\d+)u", h_txt)}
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
    def __init__(self, hw: NeoCdHardwareBanks, backdrop_ng: int = 0x8010) -> None:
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

    def draw_bg_tilemap(self, grid_names: List[List[str]]) -> None:
        self.hw_sprites += 21
        self.scanlines[:] += 21
        for c in range(21):
            for r in range(15):
                bt, tp_off, _lw, _lh, pslot, _hs, _ht, has_tp = self.hw.assets[grid_names[r][c]]
                self._blit_spr_tile(bt, self.hw.tile_pals[tp_off] if has_tp else pslot, c * 16, r * 16)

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

    def puts(self, tx: int, ty: int, pal: int, text: str) -> None:
        for i, ch in enumerate(text):
            if tx + i < 40:
                code = FR_GLYPH_MAP.get(ch, ord(ch.upper()) if "a" <= ch <= "z" else ord(ch))
                self.put_fix(tx + i, ty, pal, code if code < 256 else ord("?"))

    def puts_center(self, ty: int, pal: int, text: str) -> None:
        self.puts(max(0, (40 - len(text)) // 2), ty, pal, text)

    def draw_box(self, tx: int, ty: int, w: int, h: int, pal: int, clear_inside: bool = False) -> None:
        self.put_fix(tx, ty, pal, 0x01); self.put_fix(tx + w - 1, ty, pal, 0x02)
        self.put_fix(tx, ty + h - 1, pal, 0x03); self.put_fix(tx + w - 1, ty + h - 1, pal, 0x04)
        for x in range(tx + 1, tx + w - 1):
            self.put_fix(x, ty, pal, 0x05); self.put_fix(x, ty + h - 1, pal, 0x05)
        for y in range(ty + 1, ty + h - 1):
            self.put_fix(tx, y, pal, 0x06); self.put_fix(tx + w - 1, y, pal, 0x06)
            if clear_inside:
                for x in range(tx + 1, tx + w - 1):
                    self.put_fix(x, y, pal, 0x20)

    def draw_bar(self, tx: int, ty: int, width_tiles: int, pal: int, pct: int) -> None:
        rem = (pct * width_tiles * 4) // 100
        for i in range(width_tiles):
            self.put_fix(tx + i, ty, pal, 0x08 + min(4, max(0, rem - i * 4)))

    def draw_tactical_hud(self, hero_port: str, timer_str: str, skulls: int, tier_pct: int,
                          in_cover: bool, score_str: str = "0148500", rack: str = "S3G2C1") -> None:
        self.draw_asset(hero_port, 8, 8)
        for i, b in enumerate(("hud_badge_star", "hud_badge_ok", "hud_badge_mud", "hud_badge_ok", "hud_badge_hurt")):
            self.draw_asset(b, 42 + i * 14, 24)
        self.puts(6, 1, 1, "DUTCH"); self.draw_bar(12, 1, 5, 1, 85); self.puts(18, 1, 3, timer_str)
        self.puts(24, 1, 4, "PAL"); self.draw_bar(27, 1, 4, 3, tier_pct)
        for s in range(5):
            self.put_fix(33 + s, 1, 2 if s < skulls else 5, 0x0E)
        self.puts(18, 2, 0, score_str); self.puts(26, 2, 3, "X4")
        self.put_fix(29, 2, 3, 0x15); self.puts(30, 2, 3, "18"); self.puts(33, 2, 4, rack)
        self.puts(1, 26, 1 if in_cover else 2, "COUVERT" if in_cover else "THERM")
        self.draw_bar(9, 26, 5, 1 if in_cover else 2, 20 if in_cover else 65)
        self.puts(27, 26, 4, "[C]SURCH"); self.draw_bar(35, 26, 4, 3, 100)

    def save(self, out_path: Path, scene_label: str) -> Dict[str, int]:
        for ty in range(28):
            for tx in range(40):
                code = int(self.fix_grid[ty, tx])
                if code not in (0xFF, 0x20):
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


def build_bridge_grid() -> List[List[str]]:
    return [[
        ("mt_cliff_top" if r == 2 else ("mt_cliff_mos" if (r + c) % 3 == 0 else "mt_cliff_mid")) if (r <= 1 or (r == 2 and c not in range(8, 13)))
        else ("mt_br_susp" if 7 <= r <= 9 else ("mt_rav_left" if c == 8 else ("mt_rav_right" if c == 12 else "mt_rav_abyss"))) if 8 <= c <= 12
        else ("mt_dirt_0" if (r + c) % 5 == 0 else f"mt_jungle_{(r * 3 + c) & 3}")
        for c in range(21)
    ] for r in range(15)]


def build_arena_grid() -> List[List[str]]:
    return [[
        ("mt_cliff_top" if r == 0 else "mt_cliff_mid") if (r == 0 or c in (0, 20))
        else ("mt_mud_0" if (r + c) & 1 == 0 else "mt_mud_1") if (8 <= r <= 11 and 4 <= c <= 8)
        else ("mt_water_0" if (r + c) & 1 == 0 else "mt_water_1") if (4 <= r <= 5 and 13 <= c <= 18)
        else ("mt_dirt_2" if (r * 5 + c) % 6 == 0 else f"mt_jungle_{(r + c * 2) & 3}")
        for c in range(21)
    ] for r in range(15)]


def render_all_previews(hw: NeoCdHardwareBanks, out_dir: Path) -> Dict[str, Dict[str, int]]:
    stats: Dict[str, Dict[str, int]] = {}

    def draw_list(cv: Lspc2Canvas, items: List[Tuple[str, int, int, bool]]) -> None:
        for name, x, y, hf in items:
            cv.draw_asset(name, x, y, hflip=hf)

    def draw_opaque_hud_banners(cv: Lspc2Canvas) -> None:
        for ty in (0, 1, 2, 26, 27):
            for tx in range(40):
                cv.put_fix(tx, ty, 0, 0x17)

    # 1. Splash Bellevue Studio & Le Bunker (hd_splash_studios)
    c = Lspc2Canvas(hw, backdrop_ng=0x8000)
    c.draw_slices("ui_splash", 5, 0, 0)
    stats["preview_1_splash_bellevue.png"] = c.save(out_dir / "preview_1_splash_bellevue.png", "SplashBellevue")

    # 2. Animated Title Screen (hd_title_bg_clean + HUNTER + PREDATOR + Plasma Slash + Delayed START)
    c = Lspc2Canvas(hw, backdrop_ng=0x8000)
    c.draw_slices("ui_title_bg", 5, 0, 0)
    draw_list(c, [
        ("logo_hunter", 80, 12, False), ("logo_predator", 32, 44, False),
        ("logo_slash_1", 128, 44, False), ("logo_start_on", 80, 180, False),
    ])
    c.puts(1, 0, 4, "RECORD:"); c.puts(8, 0, 3, "0284900")
    c.puts(26, 0, 1, "PLAQUES:"); c.puts(34, 0, 3, "0042")
    stats["preview_2_title_anim.png"] = c.save(out_dir / "preview_2_title_anim.png", "TitleAnim")

    # 3. Commando Select & Hostage Quota (hd_select_commando)
    c = Lspc2Canvas(hw, backdrop_ng=0x8000)
    c.draw_slices("ui_select", 5, 0, 0)
    c.draw_box(11, 5, 9, 19, 3, clear_inside=False)
    c.puts(6, 25, 3, "OTAGES:5   PV:100")
    stats["preview_3_select_hostages.png"] = c.save(out_dir / "preview_3_select_hostages.png", "SelectHostages")

    # 4. Mission Goal Briefing (hd_mission_goal)
    c = Lspc2Canvas(hw, backdrop_ng=0x8000)
    c.draw_slices("ui_mission_goal", 5, 0, 0)
    c.puts_center(25, 3, "[ START : LANCER LA MISSION ]")
    stats["preview_4_mission_goal.png"] = c.save(out_dir / "preview_4_mission_goal.png", "MissionGoal")

    # 5. Solid Backdrop Floor (#1E2B18), 64x64 Cliffs, Opaque HUD Y=2..29, 56x36 Radar & Hostages
    c = Lspc2Canvas(hw, backdrop_ng=0xE121)
    draw_list(c, [
        ("cliff_top_64", 0, 0, False), ("cliff_top_64", 64, 0, False), ("cliff_vine_64", 256, 0, False),
        ("rav_left_64", 192, 64, False), ("rav_right_64", 256, 64, False),
        ("ground_tuft_32", 48, 128, False), ("mud_patch_32", 120, 144, False),
        ("bridge_susp_ov", 184, 96, False), ("barricade_locked", 176, 96, False),
        ("hostage_tied_0", 72, 100, False), ("cage_intact", 64, 96, False),
        ("palm_dither", 128, 72, False), ("dutch_shoot_1", 104, 120, False),
        ("radar_frame", 254, 158, False), ("radar_ping_0", 268, 174, False),
        ("radar_ping_1", 282, 168, False), ("radar_ping_1", 294, 180, False),
        ("hud_arr_e_cyan", 298, 112, False),
    ])
    draw_opaque_hud_banners(c)
    c.draw_tactical_hud("dutch_port", "02:34", 2, 65, False)
    c.puts(5, 2, 4, "OTAG:2/5")
    c.puts_center(3, 2, "OTAGES 2/5 !")
    stats["preview_5_solid_floor_hud_radar.png"] = c.save(out_dir / "preview_5_solid_floor_hud_radar.png", "SolidFloorHudRadar")

    # 6. Bullet-Heaven Cumulative Mega-Shots, Dog-Tag Rain & Vietnam Waves
    c = Lspc2Canvas(hw, backdrop_ng=0xE121)
    draw_list(c, [
        ("ground_tuft_32", 32, 96, False), ("water_patch_32", 200, 144, False),
        ("palm_stump_0", 64, 80, False), ("dutch_shoot_1", 92, 112, False),
        ("orb_knife_0", 126, 116, False), ("orb_drone", 64, 116, False),
        ("mega_fan5", 132, 108, False), ("mega_crescent", 176, 100, False),
        ("mega_flames2", 148, 136, False), ("mega_rockets3", 160, 72, False),
        ("viet_reg_0", 224, 100, True), ("viet_rpg", 248, 132, True),
        ("villager_1", 204, 152, False), ("predator_shoot1", 260, 84, True),
        ("dogtag_silver_0", 184, 128, False), ("dogtag_bronze", 210, 118, False),
        ("dogtag_gold", 238, 108, False), ("dogtag_magnet", 144, 124, False),
        ("shockwave_0", 216, 104, False), ("radar_frame", 254, 158, False),
    ])
    draw_opaque_hud_banners(c)
    c.draw_tactical_hud("dutch_port", "01:42", 4, 88, False, score_str="0284900", rack="S5G4C3")
    c.puts(5, 2, 4, "OTAG:5/5")
    stats["preview_6_bullet_heaven_dogtags.png"] = c.save(out_dir / "preview_6_bullet_heaven_dogtags.png", "BulletHeavenDogtags")

    (out_dir / "preview_stats.json").write_text(json.dumps(stats, indent=2), encoding="utf-8")
    return stats


def main() -> None:
    ap = argparse.ArgumentParser(description="Render 8 real Neo Geo quantized 320x224 preview PNGs.")
    ap.add_argument("--disc-dir", type=Path, default=Path("build/neocd/disc"))
    ap.add_argument("--crom-source", type=Path, default=Path("build/generated/crom_assets.c"))
    ap.add_argument("--out-dir", type=Path, default=Path("build"))
    args = ap.parse_args()

    hw = NeoCdHardwareBanks(args.disc_dir, args.crom_source.with_suffix(".h"), args.crom_source)
    for name, st in render_all_previews(hw, args.out_dir).items():
        print(f"[render-previews] {name}: {st['sprites']}/379 sprites, peak {st['peak_scanline']}/95 per scanline")


if __name__ == "__main__":
    main()
