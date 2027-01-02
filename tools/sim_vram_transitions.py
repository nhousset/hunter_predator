#!/usr/bin/env python3
"""sim_vram_transitions.py — Stateful LSPC2 Hardware VRAM Simulator (21x16 Continuous BG + Props + Audit)."""

from __future__ import annotations
import re
from pathlib import Path
from typing import Any, Dict, List, Set, Tuple
import numpy as np
from PIL import Image
from asset_utils import neogeo16_to_rgb24
SCREEN_W, SCREEN_H, SHADOW_SLOTS = 320, 224, 384
FR_MAP = {"À": 0x80, "Ç": 0x81, "È": 0x82, "É": 0x83, "Ê": 0x84, "Î": 0x85, "Ô": 0x86, "Û": 0x87, "Â": 0x88}
_CMAP_CACHE: Dict[str, Dict[int, Tuple[np.ndarray, np.ndarray]]] = {}


def load_compiled_cmaps(crom_source: Path) -> Dict[int, Tuple[np.ndarray, np.ndarray]]:
    key = str(crom_source.parent)
    if key not in _CMAP_CACHE:
        txt = (crom_source.parent / "continuous_maps.c").read_text(encoding="utf-8")
        out: Dict[int, Tuple[np.ndarray, np.ndarray]] = {}
        for b_id, (tw, th) in ((1, (40, 60)), (2, (48, 64)), (3, (40, 60))):
            tm_blk = txt.split(f"g_biome{b_id}_tilemap[{th}][{tw}] = {{")[1].split("};")[0]
            pm_blk = txt.split(f"g_biome{b_id}_palmap[{th}][{tw}] = {{")[1].split("};")[0]
            tm = np.array([int(m.group(1)) for m in re.finditer(r"(\d+)u", tm_blk)], dtype=np.uint16).reshape(th, tw)
            pm = np.array([int(m.group(1)) for m in re.finditer(r"(\d+)u", pm_blk)], dtype=np.uint8).reshape(th, tw)
            out[b_id] = (tm, pm)
        _CMAP_CACHE[key] = out
    return _CMAP_CACHE[key]


class StatefulLspc2Simulator:
    """Exact mirror of src/bg_scroll.c [1..21] + src/video.c [22..360] + src/fix_hud.c persistent VRAM."""
    def __init__(self, hw: Any, fix_pals_ng: List[List[int]]) -> None:
        self.hw, self.fix_pals_ng, self.cmaps = hw, fix_pals_ng, load_compiled_cmaps(hw.crom_source)
        self.scb1_tile, self.scb1_attr = np.zeros((SHADOW_SLOTS, 32), dtype=np.uint16), np.zeros((SHADOW_SLOTS, 32), dtype=np.uint16)
        self.scb2, self.scb3, self.scb4 = (np.zeros(SHADOW_SLOTS, dtype=np.uint16) for _ in range(3))
        self.vram_fix, self.fix_shadow = np.full((28, 40), 0x00FF, dtype=np.uint16), np.full((28, 40), 0xFFFF, dtype=np.uint16)
        self.pal_backdrop_0fff, self.bg_enabled, self.biome_backdrop, self.nightfall, self.bg_scb1_rewrites = 0x0000, 0, 0x2C85, False, 0
        self.sh_scb3, self.sh_scb4 = [0] * SHADOW_SLOTS, [0] * SHADOW_SLOTS
        self.sh_tile, self.sh_attr, self.sh_tall = [0] * SHADOW_SLOTS, [0] * SHADOW_SLOTS, [0] * SHADOW_SLOTS
        self.pr_tile, self.pr_attr, self.pr_tall = [0xFFFF] * SHADOW_SLOTS, [0xFFFF] * SHADOW_SLOTS, [0xFF] * SHADOW_SLOTS
        self.pr_scb3, self.pr_scb4 = [0] * SHADOW_SLOTS, [0] * SHADOW_SLOTS
        self.purge_all_sprites_and_cache()

    def set_biome_backdrop(self, ng_word: int, nightfall: bool = False) -> None:
        self.biome_backdrop, self.nightfall = ng_word & 0xFFFF, nightfall

    def set_bg_enabled(self, enabled: int) -> None:
        self.hud_vp = False
        if self.bg_enabled != enabled:
            self.bg_enabled = enabled
            self.fg_first = self.fg_cur = 247 if enabled else 76

    def purge_all_sprites_and_cache(self) -> None:
        self.bg_scb1_shadow, self.bg_cached_tall = np.zeros((21, 32), dtype=np.uint16), [0] * 21
        self.bg_scb3_sh, self.bg_scb4_sh, self.bg_pr_scb3, self.bg_pr_scb4 = [0] * 21, [0] * 21, [0] * 21, [0] * 21
        self.bg_cached_tx, self.bg_cached_ty0 = [-1] * 21, [-1] * 21
        self.bg_dirty, self.bg_scb2_ready, self.bg_staged = [False] * 21, [False] * 21, False
        self.puddle_high = self.prev_puddle_high = self.enemy_high = self.prev_enemy_high = self.hud_used = self.prev_hud_used = 0
        self.decor_cur = self.prev_decor_cur = 22
        self.ground_cur, self.loot_cur, self.shadow_cur, self.prop_cur = 92, 111, 135, 167
        self.prev_ground_cur, self.prev_loot_cur, self.prev_shadow_cur, self.prev_prop_cur = 92, 111, 135, 167
        self.fg_first = self.fg_cur = self.prev_fg_first = self.prev_fg_cur = 247 if self.bg_enabled else 76
        for s in range(SHADOW_SLOTS):
            self.sh_scb3[s] = self.sh_scb4[s] = self.sh_tile[s] = self.sh_attr[s] = self.sh_tall[s] = self.pr_scb3[s] = self.pr_scb4[s] = 0
            self.pr_tile[s], self.pr_attr[s], self.pr_tall[s] = 0xFFFF, 0xFFFF, 0xFF
        self.scb2[:], self.scb3[:], self.scb4[:] = 0x0FFF, 0x0000, 0x0000
        self.vram_fix[:, :], self.fix_shadow[:, :] = 0x00FF, 0xFFFF
        self.pal_backdrop_0fff = self.biome_backdrop if self.bg_enabled else 0x0000

    def begin_frame(self) -> None:
        self.bg_staged = False
        for s in range(76, (self.puddle_high + 1) if self.puddle_high else 76): self.sh_scb3[s] = 0
        for s in range(187, (self.enemy_high + 1) if self.enemy_high else 187): self.sh_scb3[s] = 0
        self.fg_first = 247 if self.bg_enabled else 76
        if self.fg_first != self.prev_fg_first:
            for s in range(self.prev_fg_first, self.prev_fg_cur): self.sh_scb3[s] = 0
        self.puddle_high = self.enemy_high = self.hud_used = 0
        self.decor_cur, self.ground_cur, self.loot_cur, self.shadow_cur, self.prop_cur, self.fg_cur = 22, 92, 111, 135, 167, self.fg_first

    def stage_continuous_bg(self, biome_id: int, cam_x: int, cam_y: int, hud_crop: bool = False) -> None:
        """Exact mirror of bg_scroll_stage() in src/bg_scroll.c (20x11 cropped in play, 21x16 in cutscene)."""
        self.hud_vp = hud_crop
        tmap, pmap = self.cmaps[biome_id]
        map_h, map_w = tmap.shape
        cam_x = max(0, min(map_w * 16 - SCREEN_W, cam_x))
        cam_y = max(0, min(map_h * 16 - (192 if hud_crop else SCREEN_H), cam_y))
        if hud_crop:
            wy0 = cam_y + 40
            tx0, ty0, sy, tall, sx_max = (cam_x + 8) >> 4, wy0 >> 4, 40 - (wy0 & 15), 11, 312
        else:
            tx0, ty0, sy, tall, sx_max = cam_x >> 4, cam_y >> 4, -(cam_y & 15), 16, SCREEN_W
        scb3_val = (((496 - sy) & 0x1FF) << 7) | tall
        seen = [False] * 21
        for i in range(21):
            tx = tx0 + i
            if tx >= map_w:
                break
            sx = (tx << 4) - cam_x
            if sx >= sx_max:
                break
            c = tx % 21
            seen[c] = True
            self.bg_scb3_sh[c], self.bg_scb4_sh[c] = scb3_val, (sx & 0x1FF) << 7
            if self.bg_cached_tx[c] != tx or self.bg_cached_ty0[c] != ty0 or self.bg_cached_tall[c] != tall:
                for t in range(tall):
                    ty = min(map_h - 1, ty0 + t)
                    raw, pal = int(tmap[ty, tx]), int(pmap[ty, tx])
                    self.bg_scb1_shadow[c, t * 2], self.bg_scb1_shadow[c, t * 2 + 1] = raw & 0x7FFF, (pal << 8) | (raw >> 15)
                self.bg_cached_tx[c], self.bg_cached_ty0[c], self.bg_cached_tall[c], self.bg_dirty[c] = tx, ty0, tall, True
        for c in range(21):
            if not seen[c]:
                self.bg_scb3_sh[c] = 0
        self.bg_staged = True

    def _stage_exact(self, base_slot: int, name: str, sx: int, sy: int, hflip: bool = False, is_hud: bool = False) -> int:
        bt, tp_off, lw, lh, pslot, strips, tall, has_tp = self.hw.assets[name]
        clip = (not is_hud) and getattr(self, "hud_vp", False)
        x0, x1, y0, y1 = (8, 312, 40, 192) if clip else (0, SCREEN_W, 0, SCREEN_H)
        if sx + lw <= x0 or sx >= x1 or sy + lh <= y0 or sy >= y1:
            return 0
        fb, col_off = (1 if hflip else 0), ((strips - 1) * tall if hflip else 0)
        for s in range(strips):
            sl = base_slot + s
            self.sh_tile[sl], self.sh_tall[sl] = bt + col_off, tall
            self.sh_attr[sl] = (0x8000 | (((tp_off + col_off) & 0x3FFF) << 1) | fb) if has_tp else ((pslot << 8) | fb)
            self.sh_scb3[sl] = ((((496 - sy) & 0x1FF) << 7) | (tall & 0x3F)) if s == 0 else (1 << 6)
            self.sh_scb4[sl] = ((sx & 0x1FF) << 7) if s == 0 else 0
            col_off = (col_off - tall) if hflip else (col_off + tall)
        return strips

    def stage_decor(self, name: str, sx: int, sy: int, hflip: bool = False) -> None:
        strips = self.hw.assets[name][5]
        if self.decor_cur + strips - 1 <= 75:
            self.decor_cur += self._stage_exact(self.decor_cur, name, sx, sy, hflip)

    def stage_puddle(self, idx: int, name: str, sx: int, sy: int) -> None:
        slot = 76 + (idx & 15)
        if self._stage_exact(slot, name, sx, sy) > 0 and slot > self.puddle_high:
            self.puddle_high = slot

    def stage_band(self, band: str, name: str, sx: int, sy: int, hflip: bool = False) -> None:
        strips = self.hw.assets[name][5]
        limits = {"decor": ("decor_cur", 75), "ground": ("ground_cur", 110), "loot": ("loot_cur", 134),
                  "shadow": ("shadow_cur", 166), "prop": ("prop_cur", 186), "fg": ("fg_cur", 299)}
        attr_name, max_s = limits[band]
        cur = getattr(self, attr_name)
        if cur + strips - 1 > max_s and band != "decor":
            attr_name, cur = "fg_cur", self.fg_cur
        if cur + strips - 1 <= (max_s if attr_name != "fg_cur" else 299):
            st = self._stage_exact(cur, name, sx, sy, hflip)
            if st > 0:
                setattr(self, attr_name, cur + st)

    def stage_enemy(self, idx: int, name: str, sx: int, sy: int, hflip: bool = False) -> None:
        strips = self.hw.assets[name][5]
        if idx < 20 and strips <= 3:
            base = 187 + idx * 3
            st = self._stage_exact(base, name, sx, sy, hflip)
            if st > 0 and (base + st - 1) > self.enemy_high:
                self.enemy_high = base + st - 1
        else:
            self.stage_band("fg", name, sx, sy, hflip)

    def stage_hud(self, name: str, sx: int, sy: int, hflip: bool = False) -> None:
        self.hud_used += self._stage_exact(300 + self.hud_used, name, sx, sy, hflip, is_hud=True)

    def put_fix(self, tx: int, ty: int, pal: int, code: int) -> None:
        if 0 <= tx < 40 and 0 <= ty < 28:
            val = ((pal & 0x0F) << 12) | (code & 0x0FFF)
            if int(self.fix_shadow[ty, tx]) != val:
                self.fix_shadow[ty, tx] = self.vram_fix[ty, tx] = val

    def puts(self, tx: int, ty: int, pal: int, text: str, on_black: bool = False, on_olive: bool = False) -> None:
        for i, ch in enumerate(text):
            if tx + i < 40:
                if ch == " ":
                    self.put_fix(tx + i, ty, 0, 0xB0 if on_olive else (0x17 if on_black else 0xFF))
                else:
                    gl = FR_MAP.get(ch, ord(ch.upper()) if "a" <= ch <= "z" else ord(ch))
                    self.put_fix(tx + i, ty, pal, (0x100 | gl) if on_olive else gl)

    def draw_bar(self, tx: int, ty: int, w: int, pal: int, pct: int, base: int = 0x08) -> None:
        rem = (pct * w * 4) // 100
        for i in range(w):
            self.put_fix(tx + i, ty, pal, base + min(4, max(0, rem - i * 4)))

    def _commit_bg_vblank(self) -> None:
        if not self.bg_enabled or not self.bg_staged:
            for c in range(21):
                if self.bg_pr_scb3[c] != 0:
                    self.bg_pr_scb3[c] = self.scb3[1 + c] = 0
            return
        for c in range(21):
            sl, scb3 = 1 + c, self.bg_scb3_sh[c]
            if scb3 == 0:
                if self.bg_pr_scb3[c] != 0:
                    self.bg_pr_scb3[c] = self.scb3[sl] = 0
                continue
            if self.bg_dirty[c]:
                tall = self.bg_cached_tall[c] or 16
                self.scb1_tile[sl, :tall], self.scb1_attr[sl, :tall] = self.bg_scb1_shadow[c, 0:tall * 2:2], self.bg_scb1_shadow[c, 1:tall * 2:2]
                if not self.bg_scb2_ready[c]:
                    self.scb2[sl], self.bg_scb2_ready[c] = 0x0FFF, True
                self.bg_dirty[c], self.bg_scb1_rewrites = False, self.bg_scb1_rewrites + 1
            if self.bg_pr_scb3[c] != scb3:
                self.bg_pr_scb3[c] = self.scb3[sl] = scb3
            if self.bg_pr_scb4[c] != self.bg_scb4_sh[c]:
                self.bg_pr_scb4[c] = self.scb4[sl] = self.bg_scb4_sh[c]

    def _commit_part(self, first_s: int, cur_max: int, prev_max: int) -> None:
        for s in range(first_s, cur_max + 1):
            scb3 = self.sh_scb3[s]
            if scb3 == 0:
                if self.pr_scb3[s] != 0:
                    self.pr_scb3[s] = self.scb3[s] = 0
                continue
            tile, attr, scb4, tall = self.sh_tile[s], self.sh_attr[s], self.sh_scb4[s], self.sh_tall[s]
            if self.pr_tile[s] != tile or self.pr_attr[s] != attr or self.pr_tall[s] != tall:
                self.pr_tile[s], self.pr_attr[s], self.pr_tall[s] = tile, attr, tall
                if (attr & 0x8000) == 0:
                    for t in range(tall):
                        self.scb1_tile[s, t], self.scb1_attr[s, t] = tile + t, attr
                else:
                    tp_base, fb = (attr >> 1) & 0x3FFF, attr & 1
                    for t in range(tall):
                        self.scb1_tile[s, t], self.scb1_attr[s, t] = tile + t, (self.hw.tile_pals[tp_base + t] << 8) | fb
                self.scb2[s] = 0x0FFF
            if self.pr_scb3[s] != scb3:
                self.pr_scb3[s] = self.scb3[s] = scb3
            if self.pr_scb4[s] != scb4:
                self.pr_scb4[s] = self.scb4[s] = scb4
        for s in range(max(first_s, cur_max + 1), prev_max + 1):
            if self.pr_scb3[s] != 0:
                self.pr_scb3[s] = self.scb3[s] = 0

    def present_vblank(self) -> None:
        self.bg_scb1_rewrites = 0
        self._commit_bg_vblank()
        for fs, cm, pm in ((22, self.decor_cur - 1, self.prev_decor_cur - 1), (92, self.ground_cur - 1, self.prev_ground_cur - 1),
                           (111, self.loot_cur - 1, self.prev_loot_cur - 1), (135, self.shadow_cur - 1, self.prev_shadow_cur - 1),
                           (167, self.prop_cur - 1, self.prev_prop_cur - 1)):
            self._commit_part(fs, cm, pm)
        if self.puddle_high or self.prev_puddle_high:
            self._commit_part(76, self.puddle_high, self.prev_puddle_high)
        if self.enemy_high or self.prev_enemy_high:
            self._commit_part(187, self.enemy_high, self.prev_enemy_high)
        self._commit_part(self.fg_first, self.fg_cur - 1, (self.prev_fg_cur - 1) if self.fg_first == self.prev_fg_first else (self.fg_first - 1))
        if self.fg_first != self.prev_fg_first:
            for s in range(self.prev_fg_first, self.prev_fg_cur):
                if self.sh_scb3[s] == 0 and self.pr_scb3[s] != 0:
                    self.pr_scb3[s] = self.scb3[s] = 0
        self._commit_part(300, 300 + self.hud_used - 1, 300 + self.prev_hud_used - 1)
        self.pal_backdrop_0fff = self.biome_backdrop if self.bg_enabled else 0x0000
        self.prev_decor_cur, self.prev_puddle_high, self.prev_enemy_high = self.decor_cur, self.puddle_high, self.enemy_high
        self.prev_ground_cur, self.prev_loot_cur, self.prev_shadow_cur, self.prev_prop_cur = self.ground_cur, self.loot_cur, self.shadow_cur, self.prop_cur
        self.prev_fg_first, self.prev_fg_cur, self.prev_hud_used = self.fg_first, self.fg_cur, self.hud_used

    def active_vram_tiles(self) -> Set[int]:
        live, cur_h = set(), 0
        for s in range(1, 381):
            w3 = int(self.scb3[s])
            tall = cur_h if (w3 & 0x40) != 0 else (w3 & 0x3F)
            if (w3 & 0x40) == 0:
                cur_h = tall
            for t in range(tall):
                live.add(int(self.scb1_tile[s, t]))
        return live

    def asset_tile_set(self, prefixes: Tuple[str, ...]) -> Set[int]:
        return {t for name, (bt, _, _, _, _, strips, tall, _) in self.hw.assets.items() if name.startswith(prefixes) for t in range(bt, bt + strips * tall)}

    def biome_tile_set(self, biome_id: int) -> Set[int]:
        return {int(v & 0x7FFF) for v in self.cmaps[biome_id][0].reshape(-1)}

    def rasterize_hardware_vram(self, out_path: Path) -> Dict[str, int]:
        fb = np.full((SCREEN_H, SCREEN_W, 3), neogeo16_to_rgb24(self.pal_backdrop_0fff), dtype=np.uint8)
        hw_spr, scanlines, cur_sx, cur_sy, cur_h = 0, np.zeros(SCREEN_H, dtype=np.int32), 0, 0, 0
        for s in range(1, 381):
            w3 = int(self.scb3[s])
            if (w3 & 0x40) != 0:
                if cur_h == 0:
                    continue
                cur_sx, tall = (cur_sx + 16) & 0x1FF, cur_h
            else:
                tall = cur_h = w3 & 0x3F
                if tall == 0:
                    continue
                raw_y, raw_x = (496 - ((w3 >> 7) & 0x1FF)) & 0x1FF, (int(self.scb4[s]) >> 7) & 0x1FF
                cur_sy, cur_sx = (raw_y - 512 if raw_y >= 384 else raw_y), (raw_x - 512 if raw_x >= 384 else raw_x)
            hw_spr += 1
            scanlines[max(0, cur_sy) : min(SCREEN_H, cur_sy + tall * 16)] += 1
            for t in range(tall):
                t_idx, attr = int(self.scb1_tile[s, t]), int(self.scb1_attr[s, t])
                pix = self.hw.decode_spr_tile(t_idx)[:, ::-1] if (attr & 1) else self.hw.decode_spr_tile(t_idx)
                pslot = (attr >> 8) & 0xFF
                pal = self.hw.pal_rgb.get(pslot, self.hw.pal_rgb[0])
                if self.nightfall and (pslot >= 118 or pslot == 79):
                    pal = ((pal.astype(np.uint16) * 13) >> 4).astype(np.uint8)
                sy_t = cur_sy + t * 16
                for ty in range(16):
                    if 0 <= sy_t + ty < SCREEN_H:
                        for tx in range(16):
                            c = int(pix[ty, tx])
                            if c != 0 and 0 <= cur_sx + tx < SCREEN_W:
                                fb[sy_t + ty, cur_sx + tx] = pal[c]
        for ty in range(28):
            for tx in range(40):
                fw = int(self.vram_fix[ty, tx])
                if (fw & 0x0FFF) != 0x0FF:
                    tile, pal = self.hw.decode_fix_tile(fw & 0x0FFF), self.hw.pal_rgb[(fw >> 12) & 0x0F]
                    for py in range(8):
                        for px in range(8):
                            if int(tile[py, px]) != 0:
                                fb[ty * 8 + py, tx * 8 + px] = pal[int(tile[py, px])]
        peak_sl = int(scanlines.max())
        assert hw_spr <= 299 and peak_sl <= 79, f"{out_path.name} LSPC2 budget overflow: {hw_spr} spr, {peak_sl}/sl"
        out_path.parent.mkdir(parents=True, exist_ok=True)
        Image.fromarray(fb, mode="RGB").save(out_path)
        return {"sprites": hw_spr, "peak_scanline": peak_sl}


def stage_modern_hud(sim: StatefulLspc2Simulator, port: str, hero: str, timer_s: str, hp_pct: int, hp_s: str,
                     med_pct: int, resc: int, req: int, wpns: List[int], score_s: str, fps_v: int) -> None:
    for tx, ty, cd in ((0, 0, 0xB2), (39, 0, 0xB3), (0, 4, 0xBB), (39, 4, 0xBC), (0, 24, 0xBD), (39, 24, 0xB6), (0, 27, 0xB9), (39, 27, 0xBA)):
        sim.put_fix(tx, ty, 0, cd)
    for tx in range(1, 5): sim.put_fix(tx, 0, 0, 0xBE); sim.put_fix(tx, 4, 0, 0xBF)
    for tx in range(5, 39): sim.put_fix(tx, 0, 0, 0xB1); sim.put_fix(tx, 4, 0, 0xB4)
    for ty in range(1, 24):
        sim.put_fix(0, ty, 0, 0xB5); sim.put_fix(39, ty, 0, 0xB6)
        if ty <= 3:
            for tx in range(5, 39): sim.put_fix(tx, ty, 0, 0xB0)
    for tx in range(1, 31): sim.put_fix(tx, 24, 0, 0xB7); sim.put_fix(tx, 27, 0, 0xB8)
    holes = {2, 3, 5, 6, 8, 9, 11, 12, 14, 15, 24, 25}
    for ty in (25, 26):
        sim.put_fix(0, ty, 0, 0xB5); sim.put_fix(39, ty, 0, 0xB6)
        for tx in range(1, 31):
            if tx not in holes: sim.put_fix(tx, ty, 0, 0xB0)
    sim.stage_hud(port, 8, 4); sim.puts(5, 1, 3, hero, on_olive=True)
    sim.puts(5, 2, 3, "PV", on_olive=True); sim.draw_bar(7, 2, 5, 1, hp_pct, 0xE0); sim.puts(12, 2, 3, hp_s, on_olive=True)
    for i, ch in enumerate(timer_s[:5]):
        idx = 10 if ch == ":" else (ord(ch) - 48)
        sim.put_fix(17 + i, 1, 3, 0xC0 + idx); sim.put_fix(17 + i, 2, 3, 0xD0 + idx)
    sim.puts(18, 3, 3, "TIME", on_olive=True); sim.puts(25, 1, 3, f"SCORE:{score_s[:7]}", on_olive=True)
    sim.puts(32, 3, 1 if fps_v >= 55 else 3, f"FPS:{fps_v:02d}", on_olive=True)
    for i in range(4):
        sim.stage_hud("hud_wpn_slot", 16 + i * 24, 200)
        if i < len(wpns) and wpns[i] >= 0: sim.stage_hud(f"deck_mini_{wpns[i]}", 16 + i * 24, 200)
    sim.stage_hud("hud_dogtag_icon", 112, 200); sim.draw_bar(16, 25, 7, 3, med_pct, 0xE5); sim.draw_bar(16, 26, 7, 3, med_pct, 0xEA)
    sim.stage_hud("hud_hostage_head", 192, 200); sim.stage_hud("radar_frame", 248, 176)
    for i, (pal, idx) in enumerate(((1 if (req > 0 and resc >= req) else 3, min(9, resc)), (3, 11), (3, min(9, req)))):
        sim.put_fix(26 + i, 25, pal, 0xC0 + idx); sim.put_fix(26 + i, 26, pal, 0xD0 + idx)


def _stage_gameplay_combat(sim: StatefulLspc2Simulator, post_roulette: bool) -> None:
    sim.begin_frame(); sim.stage_continuous_bg(2, 64, 320, hud_crop=True)
    for dn, dx, dy, hf in (("z2_hut_porch", 16, 16, False), ("z2_palisade_h", 96, 32, False), ("z2_hut_tin", 160, 40, False), ("z2_fence_h", 96, 120, False)):
        sim.stage_decor(dn, dx, dy, hf)
    for idx, (pn, px, py) in enumerate((("gore_pool_big", 74, 140), ("gore_pool_0", 142, 118), ("gore_alien_pl_0", 206, 124))):
        sim.stage_puddle(idx, pn, px, py)
    if not post_roulette: sim.stage_band("prop", "cage_broken", 254, 152)
    for tn, tx, ty in (("dogtag_silver_0", 76, 138), ("dogtag_gold", 208, 122), ("c4_loot_pack", 118, 166)): sim.stage_band("loot", tn, tx, ty)
    horde = [("en_sold_run_1", 62, 84, False), ("en_off_cmd_1", 104, 82, False), ("en_sold_run_3", 214, 86, True), ("en_mach_chg_2", 52, 142, False),
             ("pr_hunt_run_2", 226, 134, True), ("en_hvy_wlk_1", 258, 142, True), ("en_guer_run_4", 84, 158, False), ("en_sold_run_2", 196, 158, True)]
    for _, ex, ey, _ in horde: sim.stage_band("shadow", "fx_shadow_oval", ex + 8, ey + 26)
    sim.stage_band("shadow", "fx_shadow_oval", 140, 152)
    for pn, px, py in (("hostage_tied_0", 96, 82), ("cage_intact", 96, 82), ("sos_beacon_0", 104, 67)): sim.stage_band("prop", pn, px, py)
    for idx, (en, ex, ey, hf) in enumerate(horde): sim.stage_enemy(idx, en, ex, ey, hf)
    for fn, fx, fy in (("st_dutch_fire_1", 132, 114), ("gore_geyser_2", 194, 114), ("fx_tracer_2", 176, 134), ("wpn_fireball_orb", 194, 104), ("orb_knife_0", 148, 114), ("c4_armed_4", 108, 128)):
        sim.stage_band("fg", fn, fx, fy)
    stage_modern_hud(sim, "dutch_port", "DUTCH ", "05:42", 95, "060", 54, 4, 9, [0, 1, 2, 3], "0684200", 60); sim.present_vblank()


def run_multistate_transition_audit(hw: Any, fix_pals: List[List[int]], out_dir: Path) -> Dict[str, int]:
    sim = StatefulLspc2Simulator(hw, fix_pals); sim.set_biome_backdrop(0x4442)
    howto_tiles = sim.asset_tile_set(("ui_hostage_howto_", "hth_cage_", "hth_beacon_", "hth_lock_", "hth_wreck_"))
    roul_tiles = sim.asset_tile_set(("ui_hq_", "roul_frame_", "upg_icon_", "upg_sm_"))
    cage_broken_tiles = sim.asset_tile_set(("cage_broken", "gore_pool_")) | sim.biome_tile_set(2)
    sim.set_bg_enabled(0); sim.purge_all_sprites_and_cache(); sim.begin_frame()
    for i in range(5): sim.stage_band("fg", f"ui_hostage_howto_{i}", i * 64, 0)
    for hn, hx, hy in (("sos_beacon_0", 44, 82), ("hth_beacon_wave", 62, 81), ("hth_cage_closed", 36, 95), ("hth_cage_sparks", 152, 102), ("hth_lock_open", 180, 96), ("hth_medkit", 228, 85)):
        sim.stage_band("fg", hn, hx, hy)
    sim.present_vblank(); sim.set_bg_enabled(1); sim.purge_all_sprites_and_cache(); _stage_gameplay_combat(sim, post_roulette=False)
    assert not (sim.active_vram_tiles() & howto_tiles), "Ghost HOWTO_HOSTAGES tiles leaked into STATE_PLAYING!"
    for cycle in range(2):
        sim.set_bg_enabled(0); sim.purge_all_sprites_and_cache(); sim.begin_frame()
        for i in range(5): sim.stage_band("fg", f"ui_hq_{i}", i * 64, 0)
        sim.stage_band("fg", "dutch_port", 24, 15)
        for i, cx in enumerate((48, 104, 160, 216, 272)): sim.stage_band("fg", f"upg_icon_{i}" if i == 2 else f"upg_sm_{i}", cx - (24 if i == 2 else 16), 88 if i == 2 else 96)
        sim.stage_band("fg", "roul_frame_2", 128, 80); sim.stage_band("fg", "hud_arr_s_green", 152, 68)
        sim.puts(10, 2, 3, "ROULETTE PALIER"); sim.puts(6, 8, 3, "ROULETTE PALIER PREDATOR !"); sim.puts(7, 22, 1, "BONUS REMPORTE : NIVEAU 5/5"); sim.present_vblank()
        assert not (sim.active_vram_tiles() & cage_broken_tiles), f"Ghost map/gameplay tiles leaked into ROULETTE #{cycle+1}!"
        sim.set_bg_enabled(1); sim.purge_all_sprites_and_cache(); _stage_gameplay_combat(sim, post_roulette=True)
        live = sim.active_vram_tiles()
        assert not (live & howto_tiles) and not (live & roul_tiles), f"Ghost UI tiles after ROULETTE #{cycle+1}!"
        for row_chk in (8, 19, 20, 22): assert all((int(sim.vram_fix[row_chk, tx]) & 0x0FFF) == 0x0FF for tx in range(1, 39)), f"Ghost FIX text on row {row_chk}"
    return sim.rasterize_hardware_vram(out_dir / "preview_post_roulette_clean.png")
