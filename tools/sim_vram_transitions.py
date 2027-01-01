#!/usr/bin/env python3
"""sim_vram_transitions.py — Stateful LSPC2 Hardware VRAM Multi-State Transition Simulator & Auditor."""

from __future__ import annotations
from pathlib import Path
from typing import Dict, List, Set, Tuple
import numpy as np
from PIL import Image
from asset_utils import neogeo16_to_rgb24

SCREEN_W, SCREEN_H, SHADOW_SLOTS = 320, 224, 384
FR_MAP = {"À": 0x80, "Ç": 0x81, "È": 0x82, "É": 0x83, "Ê": 0x84, "Î": 0x85, "Ô": 0x86, "Û": 0x87, "Â": 0x88}


class StatefulLspc2Simulator:
    """Exact mirror of src/video.c + src/fix_hud.c persistent VRAM & differential SCB1/FIX caches."""
    def __init__(self, hw: object, fix_pals_ng: List[List[int]]) -> None:
        self.hw, self.fix_pals_ng = hw, fix_pals_ng
        self.scb1_tile = np.zeros((SHADOW_SLOTS, 32), dtype=np.uint16)
        self.scb1_attr = np.zeros((SHADOW_SLOTS, 32), dtype=np.uint16)
        self.scb2, self.scb3, self.scb4 = (np.zeros(SHADOW_SLOTS, dtype=np.uint16) for _ in range(3))
        self.vram_fix = np.full((28, 40), 0x00FF, dtype=np.uint16)
        self.fix_shadow = np.full((28, 40), 0xFFFF, dtype=np.uint16)
        self.pal_backdrop_0fff, self.bg_enabled, self.biome_backdrop = 0x0000, 0, 0x2C85
        self.bg_scb1_rewrites = 0
        self.sh_scb3, self.sh_scb4 = [0] * SHADOW_SLOTS, [0] * SHADOW_SLOTS
        self.sh_tile, self.sh_attr, self.sh_tall = [0] * SHADOW_SLOTS, [0] * SHADOW_SLOTS, [0] * SHADOW_SLOTS
        self.pr_tile, self.pr_attr, self.pr_tall = [0xFFFF] * SHADOW_SLOTS, [0xFFFF] * SHADOW_SLOTS, [0xFF] * SHADOW_SLOTS
        self.pr_scb3, self.pr_scb4 = [0] * SHADOW_SLOTS, [0] * SHADOW_SLOTS
        self.purge_all_sprites_and_cache()

    def set_biome_backdrop(self, ng_word: int) -> None:
        self.biome_backdrop = ng_word & 0xFFFF

    def set_bg_enabled(self, enabled: int) -> None:
        if self.bg_enabled != enabled:
            self.bg_enabled = enabled
            self.fg_first = self.fg_cur = 247 if enabled else 81

    def purge_all_sprites_and_cache(self) -> None:
        """Exact mirror of video_purge_all_sprites_and_cache() + fix_hud_purge_vblank() in VBlank."""
        self.fixed_high = self.prev_fixed_high = self.puddle_high = self.prev_puddle_high = 0
        self.enemy_high = self.prev_enemy_high = 0
        self.ground_cur = self.prev_ground_cur = 97
        self.loot_cur = self.prev_loot_cur = 111
        self.shadow_cur = self.prev_shadow_cur = 135
        self.prop_cur = self.prev_prop_cur = 167
        self.fg_first = 247 if self.bg_enabled else 81
        self.fg_cur = self.prev_fg_first = self.prev_fg_cur = self.fg_first
        self.hud_used = self.prev_hud_used = 0
        for s in range(SHADOW_SLOTS):
            self.sh_scb3[s] = self.sh_scb4[s] = self.sh_tile[s] = self.sh_attr[s] = self.sh_tall[s] = 0
            self.pr_tile[s], self.pr_attr[s], self.pr_tall[s] = 0xFFFF, 0xFFFF, 0xFF
            self.pr_scb3[s] = self.pr_scb4[s] = 0
        self.scb2[:], self.scb3[:], self.scb4[:] = 0x0FFF, 0x0000, 0x0000
        self.vram_fix[:, :], self.fix_shadow[:, :] = 0x00FF, 0xFFFF
        self.pal_backdrop_0fff = self.biome_backdrop if self.bg_enabled else 0x0000

    def begin_frame(self) -> None:
        for s in range(1, self.fixed_high + 1):
            self.sh_scb3[s] = 0
        for s in range(81, (self.puddle_high + 1) if self.puddle_high else 81):
            self.sh_scb3[s] = 0
        for s in range(187, (self.enemy_high + 1) if self.enemy_high else 187):
            self.sh_scb3[s] = 0
        self.fg_first = 247 if self.bg_enabled else 81
        if self.fg_first != self.prev_fg_first:
            for s in range(self.prev_fg_first, self.prev_fg_cur):
                self.sh_scb3[s] = 0
        self.fixed_high = self.puddle_high = self.enemy_high = self.hud_used = 0
        self.ground_cur, self.loot_cur, self.shadow_cur, self.prop_cur, self.fg_cur = 97, 111, 135, 167, self.fg_first

    def _stage_exact(self, base_slot: int, name: str, sx: int, sy: int, hflip: bool = False) -> int:
        bt, tp_off, lw, lh, pslot, strips, tall, has_tp = self.hw.assets[name]  # type: ignore[attr-defined]
        if sx + lw <= 0 or sx >= SCREEN_W or sy + lh <= 0 or sy >= SCREEN_H:
            return 0
        fb = 1 if hflip else 0
        col_off = (strips - 1) * tall if hflip else 0
        for s in range(strips):
            sl = base_slot + s
            self.sh_tile[sl] = bt + col_off
            self.sh_tall[sl] = tall
            if not has_tp:
                self.sh_attr[sl] = (pslot << 8) | fb
            else:
                self.sh_attr[sl] = 0x8000 | (((tp_off + col_off) & 0x3FFF) << 1) | fb
            self.sh_scb3[sl] = ((((496 - sy) & 0x1FF) << 7) | (tall & 0x3F)) if s == 0 else (1 << 6)
            self.sh_scb4[sl] = ((sx & 0x1FF) << 7) if s == 0 else 0
            col_off = (col_off - tall) if hflip else (col_off + tall)
        return strips

    def stage_wall(self, bkt: int, name: str, sx: int, sy: int, hflip: bool = False) -> None:
        if 0 <= bkt < 20:
            base = 1 + bkt * 4
            st = self._stage_exact(base, name, sx, sy, hflip)
            if st > 0 and (base + st - 1) > self.fixed_high:
                self.fixed_high = base + st - 1

    def stage_puddle(self, idx: int, name: str, sx: int, sy: int) -> None:
        slot = 81 + (idx & 15)
        if self._stage_exact(slot, name, sx, sy) > 0 and slot > self.puddle_high:
            self.puddle_high = slot

    def stage_band(self, band: str, name: str, sx: int, sy: int, hflip: bool = False) -> None:
        strips = self.hw.assets[name][5]  # type: ignore[attr-defined]
        limits = {"ground": ("ground_cur", 110), "loot": ("loot_cur", 134), "shadow": ("shadow_cur", 166),
                  "prop": ("prop_cur", 186), "fg": ("fg_cur", 299)}
        attr_name, max_s = limits[band]
        cur = getattr(self, attr_name)
        if cur + strips - 1 > max_s:
            attr_name, cur = "fg_cur", self.fg_cur
        st = self._stage_exact(cur, name, sx, sy, hflip)
        if st > 0:
            setattr(self, attr_name, cur + st)

    def stage_enemy(self, idx: int, name: str, sx: int, sy: int, hflip: bool = False) -> None:
        strips = self.hw.assets[name][5]  # type: ignore[attr-defined]
        if idx < 20 and strips <= 3:
            base = 187 + idx * 3
            st = self._stage_exact(base, name, sx, sy, hflip)
            if st > 0 and (base + st - 1) > self.enemy_high:
                self.enemy_high = base + st - 1
        else:
            self.stage_band("fg", name, sx, sy, hflip)

    def stage_hud(self, name: str, sx: int, sy: int, hflip: bool = False) -> None:
        st = self._stage_exact(300 + self.hud_used, name, sx, sy, hflip)
        self.hud_used += st

    def put_fix(self, tx: int, ty: int, pal: int, code: int) -> None:
        if 0 <= tx < 40 and 0 <= ty < 28:
            val = ((pal & 0x0F) << 12) | (code & 0xFF)
            if int(self.fix_shadow[ty, tx]) != val:
                self.fix_shadow[ty, tx] = val
                self.vram_fix[ty, tx] = val

    def puts(self, tx: int, ty: int, pal: int, text: str, on_black: bool = False) -> None:
        for i, ch in enumerate(text):
            if tx + i < 40:
                if ch == " ":
                    self.put_fix(tx + i, ty, 0, 0x17 if on_black else 0xFF)
                else:
                    self.put_fix(tx + i, ty, pal, FR_MAP.get(ch, ord(ch.upper()) if "a" <= ch <= "z" else ord(ch)))

    def draw_bar(self, tx: int, ty: int, w: int, pal: int, pct: int) -> None:
        rem = (pct * w * 4) // 100
        for i in range(w):
            self.put_fix(tx + i, ty, pal, 0x08 + min(4, max(0, rem - i * 4)))

    def _commit_part(self, first_s: int, cur_max: int, prev_max: int) -> None:
        for s in range(first_s, cur_max + 1):
            scb3 = self.sh_scb3[s]
            if scb3 == 0:
                if self.pr_scb3[s] != 0:
                    self.pr_scb3[s] = 0
                    self.scb3[s] = 0
                continue
            tile, attr, scb4, tall = self.sh_tile[s], self.sh_attr[s], self.sh_scb4[s], self.sh_tall[s]
            if self.pr_tile[s] != tile or self.pr_attr[s] != attr or self.pr_tall[s] != tall:
                if s <= 80:
                    self.bg_scb1_rewrites += 1
                self.pr_tile[s], self.pr_attr[s], self.pr_tall[s] = tile, attr, tall
                if (attr & 0x8000) == 0:
                    for t in range(tall):
                        self.scb1_tile[s, t], self.scb1_attr[s, t] = tile + t, attr
                else:
                    tp_base, fb = (attr >> 1) & 0x3FFF, attr & 1
                    for t in range(tall):
                        self.scb1_tile[s, t] = tile + t
                        self.scb1_attr[s, t] = (self.hw.tile_pals[tp_base + t] << 8) | fb  # type: ignore[attr-defined]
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
        if self.fixed_high or self.prev_fixed_high:
            self._commit_part(1, self.fixed_high, self.prev_fixed_high)
        if self.puddle_high or self.prev_puddle_high:
            self._commit_part(81, self.puddle_high, self.prev_puddle_high)
        self._commit_part(97, self.ground_cur - 1, self.prev_ground_cur - 1)
        self._commit_part(111, self.loot_cur - 1, self.prev_loot_cur - 1)
        self._commit_part(135, self.shadow_cur - 1, self.prev_shadow_cur - 1)
        self._commit_part(167, self.prop_cur - 1, self.prev_prop_cur - 1)
        if self.enemy_high or self.prev_enemy_high:
            self._commit_part(187, self.enemy_high, self.prev_enemy_high)
        p_fg = (self.prev_fg_cur - 1) if self.fg_first == self.prev_fg_first else (self.fg_first - 1)
        self._commit_part(self.fg_first, self.fg_cur - 1, p_fg)
        if self.fg_first != self.prev_fg_first:
            for s in range(self.prev_fg_first, self.prev_fg_cur):
                if self.sh_scb3[s] == 0 and self.pr_scb3[s] != 0:
                    self.pr_scb3[s] = self.scb3[s] = 0
        self._commit_part(300, 300 + self.hud_used - 1, 300 + self.prev_hud_used - 1)
        self.pal_backdrop_0fff = self.biome_backdrop if self.bg_enabled else 0x0000
        self.prev_fixed_high, self.prev_puddle_high = self.fixed_high, self.puddle_high
        self.prev_enemy_high = self.enemy_high
        self.prev_ground_cur, self.prev_loot_cur = self.ground_cur, self.loot_cur
        self.prev_shadow_cur, self.prev_prop_cur = self.shadow_cur, self.prop_cur
        self.prev_fg_first, self.prev_fg_cur, self.prev_hud_used = self.fg_first, self.fg_cur, self.hud_used

    def active_vram_tiles(self) -> Set[int]:
        live: Set[int] = set()
        cur_h = 0
        for s in range(1, 381):
            w3 = int(self.scb3[s])
            if (w3 & 0x40) != 0:
                tall = cur_h
            else:
                tall = w3 & 0x3F
                cur_h = tall
            for t in range(tall):
                live.add(int(self.scb1_tile[s, t]))
        return live

    def asset_tile_set(self, prefixes: Tuple[str, ...]) -> Set[int]:
        out: Set[int] = set()
        for name, (bt, _, _, _, _, strips, tall, _) in self.hw.assets.items():  # type: ignore[attr-defined]
            if name.startswith(prefixes):
                out.update(range(bt, bt + strips * tall))
        return out

    def rasterize_hardware_vram(self, out_path: Path) -> Dict[str, int]:
        fb = np.full((SCREEN_H, SCREEN_W, 3), neogeo16_to_rgb24(self.pal_backdrop_0fff), dtype=np.uint8)
        hw_spr, scanlines = 0, np.zeros(SCREEN_H, dtype=np.int32)
        cur_sx, cur_sy, cur_h = 0, 0, 0
        for s in range(1, 381):
            w3 = int(self.scb3[s])
            if (w3 & 0x40) != 0:
                if cur_h == 0:
                    continue
                cur_sx = (cur_sx + 16) & 0x1FF
                tall = cur_h
            else:
                tall = w3 & 0x3F
                cur_h = tall
                if tall == 0:
                    continue
                raw_y = (496 - ((w3 >> 7) & 0x1FF)) & 0x1FF
                cur_sy = raw_y - 512 if raw_y >= 384 else raw_y
                raw_x = (int(self.scb4[s]) >> 7) & 0x1FF
                cur_sx = raw_x - 512 if raw_x >= 384 else raw_x
            hw_spr += 1
            scanlines[max(0, cur_sy) : min(SCREEN_H, cur_sy + tall * 16)] += 1
            for t in range(tall):
                t_idx, attr = int(self.scb1_tile[s, t]), int(self.scb1_attr[s, t])
                pix = self.hw.decode_spr_tile(t_idx)[:, ::-1] if (attr & 1) else self.hw.decode_spr_tile(t_idx)  # type: ignore[attr-defined]
                pal = self.hw.pal_rgb.get((attr >> 8) & 0xFF, self.hw.pal_rgb[0])  # type: ignore[attr-defined]
                sy_t = cur_sy + t * 16
                for ty in range(16):
                    dy = sy_t + ty
                    if 0 <= dy < SCREEN_H:
                        for tx in range(16):
                            c = int(pix[ty, tx])
                            if c != 0 and 0 <= cur_sx + tx < SCREEN_W:
                                fb[dy, cur_sx + tx] = pal[c]

        for ty in range(28):
            for tx in range(40):
                fw = int(self.vram_fix[ty, tx])
                code, pal_i = fw & 0xFF, (fw >> 12) & 0x0F
                if code != 0xFF:
                    tile = self.hw.decode_fix_tile(code)  # type: ignore[attr-defined]
                    pal = self.hw.pal_rgb[pal_i]  # type: ignore[attr-defined]
                    for py in range(8):
                        for px in range(8):
                            if int(tile[py, px]) != 0:
                                fb[ty * 8 + py, tx * 8 + px] = pal[int(tile[py, px])]

        peak_sl = int(scanlines.max())
        assert hw_spr <= 299 and peak_sl <= 79, f"PostRoulette LSPC2 budget overflow: {hw_spr} spr, {peak_sl}/sl"
        out_path.parent.mkdir(parents=True, exist_ok=True)
        Image.fromarray(fb, mode="RGB").save(out_path)
        return {"sprites": hw_spr, "peak_scanline": peak_sl}


def _stage_gameplay_combat(sim: StatefulLspc2Simulator, post_roulette: bool) -> None:
    sim.begin_frame()
    walls = [("pwall_c_tl", 0, 18, False), ("pwall_h_1", 40, 18, False), ("pwall_arch_l", 96, 6, False),
             ("pwall_arch_r", 172, 6, False), ("pwall_h_0", 214, 18, False), ("pwall_c_tr", 274, 18, False),
             ("pwall_v_0", -22, 66, False), ("pwall_v_1", 294, 66, True), ("pwall_v_1", -22, 130, False), ("pwall_v_0", 294, 130, True)]
    for bkt, (wn, wx, wy, hf) in enumerate(walls):
        sim.stage_wall(bkt, wn, wx, wy, hf)
    for idx, (pn, px, py) in enumerate((("gore_pool_big", 74, 110), ("gore_pool_0", 122, 88), ("gore_pool_1", 202, 120),
                                        ("gore_pool_2", 146, 168), ("gore_pool_big", 240, 88), ("gore_alien_pl_0", 176, 94))):
        sim.stage_puddle(idx, pn, px, py)
    for dn, dx, dy in (("decal_dirt", 48, 86), ("decal_fern", 176, 82), ("decal_rock", 92, 168), ("decal_leaf", 222, 146)):
        sim.stage_band("ground", dn, dx, dy)
    if not post_roulette:
        sim.stage_band("prop", "cage_broken", 254, 162)
    for tn, tx, ty in (("dogtag_silver_0", 76, 108), ("dogtag_gold", 178, 92), ("dogtag_magnet", 138, 132), ("c4_loot_pack", 108, 146)):
        sim.stage_band("loot", tn, tx, ty)

    horde = [
        ("d8_nonla_s_1", 30, 52, False), ("viet_reg_0", 62, 54, False), ("d8_pred_s_2", 88, 48, False), ("d8_nonla_s_2", 114, 42, False),
        ("d8_nonla_se_1", 168, 50, True), ("viet_reg_1", 204, 52, True), ("d8_nonla_se_2", 258, 54, True), ("d8_nonla_e_1", 26, 78, False),
        ("hound_1", 52, 82, False), ("d8_nonla_s_0", 92, 76, False), ("d8_nonla_se_3", 214, 76, True), ("viet_reg_0", 244, 78, True),
        ("d8_nonla_e_2", 268, 82, True), ("d8_nonla_e_3", 24, 106, False), ("villager_1", 50, 110, False), ("d8_pred_e_2", 216, 104, True),
        ("d8_nonla_e_4", 246, 108, True), ("viet_reg_1", 270, 112, True), ("hound_2", 96, 106, False), ("d8_nonla_e_0", 28, 134, False),
        ("d8_nonla_se_0", 58, 138, False), ("d8_pred_e_4", 88, 136, False), ("hound_0", 186, 136, True), ("d8_nonla_e_5", 222, 138, True),
        ("d8_nonla_n_1", 32, 160, False), ("viet_reg_0", 64, 162, False), ("d8_nonla_n_3", 112, 160, False), ("d8_pred_n_1", 162, 158, True),
        ("d8_nonla_n_2", 196, 162, True), ("viet_reg_1", 228, 160, True), ("d8_nonla_n_0", 44, 182, False), ("hound_1", 84, 184, False),
    ]
    for _, ex, ey, _ in horde:
        sim.stage_band("shadow", "fx_shadow_oval", ex + 8, ey + 22)
    sim.stage_band("shadow", "fx_shadow_oval", 140, 132)
    sim.stage_band("prop", "prop_crate_0", 26, 58)
    sim.stage_band("prop", "hostage_tied_0", 136, 62); sim.stage_band("prop", "cage_intact", 136, 62); sim.stage_band("prop", "sos_beacon_0", 144, 47)
    for idx, (en, ex, ey, hf) in enumerate(horde):
        sim.stage_enemy(idx, en, ex, ey, hf)

    for fn, fx, fy in (("d8_dutch_e_3", 132, 110), ("gore_geyser_1", 66, 86), ("gore_geyser_2", 194, 94),
                       ("wpn_slash_l", 92, 108), ("wpn_slash_r", 156, 110), ("orb_knife_0", 148, 94), ("orb_knife_1", 120, 138),
                       ("fx_tracer_2", 176, 118), ("wpn_fireball_orb", 194, 84), ("wpn_plasma_bolt", 108, 82),
                       ("wpn_mortar_shell", 226, 102), ("c4_armed_4", 98, 98), ("c4_expl_1", 212, 134)):
        sim.stage_band("fg", fn, fx, fy)

    for ty in (0, 1, 2):
        for tx in range(5, 40):
            sim.put_fix(tx, ty, 0, 0x17)
    for ty in (26, 27):
        for tx in range(40):
            sim.put_fix(tx, ty, 0, 0x17)
    sim.stage_hud("dutch_port", 4, 2)
    for i, rn in enumerate(("hud_rack_machete", "hud_rack_rifle", "hud_rack_fire", "hud_rack_plasma", "hud_rack_knives", "hud_rack_mortar")):
        sim.stage_hud(rn, 4 + i * 16, 24)
        lv = [5, 5, 4, 4, 4, 3][i]
        sim.put_fix(1 + i * 2, 5, 1 if lv >= 5 else 3, ord(str(lv)))
    sim.stage_hud("radar_frame", 252, 158); sim.stage_hud("radar_ping_0", 268, 182)
    sim.stage_hud("radar_pip_br_red", 287, 182); sim.stage_hud("radar_ping_1", 274, 170); sim.stage_hud("hud_arr_e_cyan", 298, 96)
    sim.puts(5, 0, 1, "DUTCH ", True); sim.puts(12, 0, 0, "05:42", True); sim.puts(18, 0, 3, "B2", True)
    sim.puts(21, 0, 4, "SCR", True); sim.puts(24, 0, 3, "0684200", True); sim.puts(33, 0, 1, "FPS:60", True)
    sim.puts(5, 1, 4, "PV", True); sim.draw_bar(7, 1, 5, 1, 95); sim.puts(12, 1, 0, "095", True)
    sim.puts(16, 1, 3, "PAL", True); sim.draw_bar(19, 1, 7, 3, 18); sim.put_fix(27, 1, 2, 0x0E); sim.puts(28, 1, 0, "34", True); sim.puts(31, 1, 3, "PLQ:0192", True)
    sim.puts(5, 2, 6, "OTAGES ", True); sim.put_fix(12, 2, 6, ord("4")); sim.put_fix(13, 2, 0, ord("/")); sim.put_fix(14, 2, 3, ord("9"))
    for s in range(5):
        sim.put_fix(19 + s, 2, 2, 0x0E)
    sim.puts(28, 2, 4, "BONUS", True); sim.puts(34, 2, 3, "07", True); sim.puts(36, 2, 4, "/12", True)
    sim.puts(25, 26, 3, "[A/B]ROULADE", True); sim.puts(25, 27, 5, "[START] CARTE", True)
    sim.present_vblank()


def run_multistate_transition_audit(hw: object, fix_pals: List[List[int]], out_dir: Path) -> Dict[str, int]:
    sim = StatefulLspc2Simulator(hw, fix_pals)
    sim.set_biome_backdrop(0x4442)
    howto_tiles = sim.asset_tile_set(("ui_hostage_howto_", "hth_"))
    roul_tiles = sim.asset_tile_set(("ui_hq_", "roul_frame_", "upg_icon_", "upg_sm_"))
    cage_broken_tiles = sim.asset_tile_set(("cage_broken", "pwall_", "gore_pool_"))

    # 1. STATE_HOWTO_HOSTAGES
    sim.set_bg_enabled(0); sim.purge_all_sprites_and_cache(); sim.begin_frame()
    for i in range(5):
        sim.stage_band("fg", f"ui_hostage_howto_{i}", i * 64, 0)
    for hn, hx, hy in (("sos_beacon_0", 44, 82), ("hth_beacon_wave", 62, 81), ("hth_cage_closed", 36, 95),
                       ("hth_cage_sparks", 152, 102), ("hth_lock_open", 180, 96), ("hth_medkit", 228, 85),
                       ("hth_dogtag", 274, 84), ("hth_pow_salute", 244, 108), ("hth_gold_key", 226, 147),
                       ("hth_gold_star", 253, 154), ("hth_bridge_open", 266, 147)):
        sim.stage_band("fg", hn, hx, hy)
    sim.present_vblank()

    # 2. HOWTO_HOSTAGES -> STATE_PLAYING
    sim.set_bg_enabled(1); sim.purge_all_sprites_and_cache()
    _stage_gameplay_combat(sim, post_roulette=False)
    assert not (sim.active_vram_tiles() & howto_tiles), "Ghost HOWTO_HOSTAGES tiles leaked into STATE_PLAYING!"
    assert sim.pal_backdrop_0fff == 0x4442, f"Expected #4B4326 (0x4442) soil, got 0x{sim.pal_backdrop_0fff:04X}"

    # 3 & 4. Two full cycles of PLAYING -> STATE_ROULETTE -> STATE_PLAYING
    for cycle in range(2):
        sim.set_bg_enabled(0); sim.purge_all_sprites_and_cache(); sim.begin_frame()
        for i in range(5):
            sim.stage_band("fg", f"ui_hq_{i}", i * 64, 0)
        sim.stage_band("fg", "dutch_port", 24, 15)
        for i, cx in enumerate((48, 104, 160, 216, 272)):
            sim.stage_band("fg", f"upg_icon_{i}" if i == 2 else f"upg_sm_{i}", cx - (24 if i == 2 else 16), 88 if i == 2 else 96)
        sim.stage_band("fg", "roul_frame_2", 128, 80); sim.stage_band("fg", "hud_arr_s_green", 152, 68)
        sim.puts(10, 2, 3, "ROULETTE PALIER"); sim.puts(6, 8, 3, "ROULETTE PALIER PREDATOR !")
        sim.puts(7, 22, 1, "BONUS REMPORTE : NIVEAU 5/5")
        sim.present_vblank()
        assert not (sim.active_vram_tiles() & cage_broken_tiles), f"Ghost cage/gameplay tiles leaked into ROULETTE #{cycle+1}!"

        sim.set_bg_enabled(1); sim.purge_all_sprites_and_cache()
        _stage_gameplay_combat(sim, post_roulette=True)
        live = sim.active_vram_tiles()
        assert not (live & howto_tiles), f"Ghost HOWTO tiles after ROULETTE #{cycle+1}!"
        assert not (live & roul_tiles), f"Ghost ROULETTE medallions/frame leaked into PLAYING after ROULETTE #{cycle+1}!"
        assert sim.pal_backdrop_0fff == 0x4442, f"Expected 0x4442 soil, got 0x{sim.pal_backdrop_0fff:04X}"
        for row_chk in (8, 19, 20, 22, 25):
            assert all((int(sim.vram_fix[row_chk, tx]) & 0xFF) == 0xFF for tx in range(40)), f"Ghost FIX text on row {row_chk}"

    return sim.rasterize_hardware_vram(out_dir / "preview_post_roulette_clean.png")
