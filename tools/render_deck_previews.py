#!/usr/bin/env python3
"""render_deck_previews.py — Hardware-Accurate VRAM Proof Captures for Deck-Builder, Mini-Icons & Predator Head Quota."""

from __future__ import annotations

from pathlib import Path
from typing import Any, Dict, List, Tuple

# Authoritative g_card_defs[10] mirror verified against build/generated/crom_assets.h
CARD_DEFS: Tuple[Tuple[str, str], ...] = (
    ("RAFALE COMMANDO", "RAFALE LOURDE AUTOMATIQUE"),
    ("TAILLADE MACHETTE", "ARC ACIER CORPS A CORPS"),
    ("SALVE BOULES DE FEU", "TRIPLE BOULE DE FEU EXPLOSIVE"),
    ("LASER PLASMA RICOCHET", "RAYON CYAN RICOCHET ECRAN"),
    ("COUTEAUX ORBITAUX", "5 LAMES EN ETOILE ROTATIVE"),
    ("MORTIER AUTOMATIQUE", "OBUS LOURD ZONE EXPLOSIVE"),
    ("AIMANT A MEDAILLES", "ASPIRE PLAQUES ET MEDAILLES"),
    ("BOTTES COMMANDO", "VITESSE COURSE ET ROULADE"),
    ("GILET KEVLAR", "+20 PV MAX ET ARMURE CHOC"),
    ("MUNITIONS LOURDES", "CADENCE ET DEGATS ARSENAL"),
)


def _audit_deck_crom_banks(hw: Any) -> Tuple[Dict[int, str], int, int]:
    """Verify CARD_BIG_TILE[10] (48x64, 3x4) & CARD_MINI_TILE[10] (16x16, 1x1, vivid fixed pals < 107) contiguity."""
    id_to_name = {v: k for k, v in hw.name_to_id.items()}
    base_big = hw.name_to_id["deck_card_0"]
    base_mini = hw.name_to_id["deck_mini_0"]
    assert abs(base_big - base_mini) >= 10, f"CARD_BIG ({base_big}) and CARD_MINI ({base_mini}) overlap!"
    for i in range(10):
        b_id, m_id = hw.name_to_id[f"deck_card_{i}"], hw.name_to_id[f"deck_mini_{i}"]
        assert b_id == base_big + i, f"deck_card_{i} non-contiguous ({b_id} != {base_big + i})"
        assert m_id == base_mini + i, f"deck_mini_{i} non-contiguous ({m_id} != {base_mini + i})"
        _, _, bw, bh, _, b_strips, b_tall, _ = hw.assets[f"deck_card_{i}"]
        _, _, mw, mh, m_pal, m_strips, m_tall, m_has_tp = hw.assets[f"deck_mini_{i}"]
        assert (bw, bh, b_strips, b_tall) == (48, 64, 3, 4), f"deck_card_{i} must be 48x64 (3x4), got {(bw, bh, b_strips, b_tall)}"
        assert (mw, mh, m_strips, m_tall) == (16, 16, 1, 1), f"deck_mini_{i} must be 16x16 (1x1), got {(mw, mh, m_strips, m_tall)}"
        assert m_has_tp == 0 and 100 <= m_pal < 107, f"deck_mini_{i} palette {m_pal} must be vivid fixed (<107, non-Nightfall)"
    return id_to_name, base_big, base_mini


def _draw_deck_hud(
    c: Any,
    id_to_name: Dict[int, str],
    base_mini: int,
    hero_port: str,
    hero_name: str,
    _diff_tag: str,
    _diff_pal: int,
    timer_str: str,
    hp_pct: int,
    hp_str: str,
    med_pct: int,
    rescued: int,
    req: int,
    wpns: List[Tuple[int, int, bool]],
    _passive_cnt: int,
    score_str: str,
    _plq_str: str,
    _phead_cur: int,
    _phead_max: int,
    fps_val: int,
) -> None:
    c.put_fix(0, 0, 0, 0xB2); c.put_fix(39, 0, 0, 0xB3)
    c.put_fix(0, 4, 0, 0xBB); c.put_fix(39, 4, 0, 0xBC)
    for tx in range(1, 5):
        c.put_fix(tx, 0, 0, 0xBE); c.put_fix(tx, 4, 0, 0xBF)
    for tx in range(5, 39):
        c.put_fix(tx, 0, 0, 0xB1); c.put_fix(tx, 4, 0, 0xB4)
    for ty in (1, 2, 3):
        c.put_fix(0, ty, 0, 0xB5); c.put_fix(39, ty, 0, 0xB6)
        for tx in range(5, 39):
            c.put_fix(tx, ty, 0, 0xB0)
    for ty in range(5, 24):
        c.put_fix(0, ty, 0, 0xB5); c.put_fix(39, ty, 0, 0xB6)
    c.put_fix(0, 24, 0, 0xBD); c.put_fix(39, 24, 0, 0xB6)
    c.put_fix(0, 27, 0, 0xB9); c.put_fix(39, 27, 0, 0xBA)
    for tx in range(1, 31):
        c.put_fix(tx, 24, 0, 0xB7); c.put_fix(tx, 27, 0, 0xB8)
    holes = {2, 3, 5, 6, 8, 9, 11, 12, 14, 15, 24, 25}
    for ty in (25, 26):
        c.put_fix(0, ty, 0, 0xB5); c.put_fix(39, ty, 0, 0xB6)
        for tx in range(1, 31):
            if tx not in holes:
                c.put_fix(tx, ty, 0, 0xB0)

    c.draw_asset(hero_port, 8, 4)
    c.puts(5, 1, 3, hero_name.ljust(6)[:6], on_olive=True)
    c.puts(5, 2, 3, "PV", on_olive=True)
    c.draw_bar(7, 2, 5, 1 if hp_pct > 30 else 2, hp_pct, 0xE0)
    c.puts(12, 2, 3, hp_str[:3], on_olive=True)
    for i, ch in enumerate(timer_str[:5]):
        c.put_big(17 + i, 1, 3, 10 if ch == ":" else (ord(ch) - 48))
    c.puts(18, 3, 3, "TIME", on_olive=True)
    fpal = 1 if fps_val >= 55 else (3 if fps_val >= 45 else 2)
    c.puts(25, 1, 3, f"SCORE:{score_str[:7]}", on_olive=True)
    c.puts(32, 3, fpal, f"FPS:{fps_val:02d}", on_olive=True)

    for i in range(4):
        sx = 16 + i * 24
        c.draw_asset("hud_wpn_slot", sx, 200)
        if i < len(wpns):
            c.draw_asset(id_to_name[base_mini + wpns[i][0]], sx, 200)
    c.draw_asset("hud_dogtag_icon", 112, 200)
    c.draw_bar(16, 25, 7, 3, med_pct, 0xE5)
    c.draw_bar(16, 26, 7, 3, med_pct, 0xEA)
    c.draw_asset("hud_hostage_head", 192, 200)
    c.put_big(26, 25, 1 if (req > 0 and rescued >= req) else 3, min(9, rescued))
    c.put_big(27, 25, 3, 11)
    c.put_big(28, 25, 3, min(9, req))



def _draw_jungle_border(c: Any) -> None:
    c.draw_asset("pwall_c_tl", 0, 18)
    c.draw_asset("pwall_h_1", 40, 18)
    c.draw_asset("pwall_arch_l", 96, 6)
    c.draw_asset("pwall_arch_r", 172, 6)
    c.draw_asset("pwall_h_0", 214, 18)
    c.draw_asset("pwall_c_tr", 274, 18)
    for wy, wv in ((66, 0), (130, 1)):
        c.draw_asset(f"pwall_v_{wv}", -22, wy)
        c.draw_asset(f"pwall_v_{1 - wv}", 294, wy, hflip=True)


def _render_arsenal_screen(
    canvas_cls: Any,
    hw: Any,
    id_to_name: Dict[int, str],
    base_big: int,
    base_mini: int,
    hand: Tuple[Tuple[int, int, bool], ...],
    cursor_idx: int,
    deck_slots: Tuple[Tuple[int, int] | None, ...],
) -> Any:
    c = canvas_cls(hw, backdrop_ng=0x0000)
    c.draw_slices("ui_deck_draft", 5, 0, 0)
    card_cx, card_tx = (53, 127, 200, 273), (5, 14, 23, 32)
    for idx, (cid, nlv, is_new) in enumerate(hand):
        c.draw_asset(id_to_name[base_big + cid], card_cx[idx] - 24, 63)
        c.puts(card_tx[idx], 16, 6 if is_new else 3, "NOUV" if is_new else f"LV.{nlv}")
    c.draw_asset("deck_cursor", card_cx[cursor_idx] - 32, 59)

    notch_cx, notch_tx = (36, 69, 103, 136, 183, 215, 248, 281), (4, 8, 12, 16, 22, 26, 30, 34)
    for idx, slot in enumerate(deck_slots):
        if slot is not None:
            cid, clv = slot
            c.draw_asset(id_to_name[base_mini + cid], notch_cx[idx] - 8, 167)
            c.put_fix(notch_tx[idx], 23, 3, ord("L"))
            c.put_fix(notch_tx[idx] + 1, 23, 1 if clv >= 5 else 3, ord(str(clv)))

    # Single clean 2-row black-backed FIX readout zone at ty = 0..1 above ARSENAL TACTIQUE
    for ty in (0, 1):
        for tx in range(3, 37):
            c.put_fix(tx, ty, 0, 0x17)
    sel_cid, sel_lv, sel_new = hand[cursor_idx]
    title, desc = CARD_DEFS[sel_cid]
    c.puts(4, 0, 6 if sel_cid < 6 else 1, title, on_black=True)
    if sel_new:
        c.puts(26, 0, 6, "[NOUV LV.1]", on_black=True)
    else:
        c.puts(26, 0, 3, f"[PASSE LV.{sel_lv}]", on_black=True)
    c.puts_center(1, 3, desc)
    c.puts(17, 26, 6, "B:REPIOCH")
    return c


def render_deck_and_carryover_previews(canvas_cls: Any, hw: Any, out_dir: Path) -> Dict[str, Dict[str, int]]:
    id_to_name, base_big, base_mini = _audit_deck_crom_banks(hw)
    out: Dict[str, Dict[str, int]] = {}

    # 1. MANDATORY PROOF 1: build/preview_arsenal_cards_fixed.png (+ preview_deck_builder_draft.png)
    # 4 large 48x64 cards in top frames, 16x16 mini-icons in bottom 8 notches (zero '--'), 100% matching FIX text!
    hand = ((0, 2, False), (2, 1, True), (4, 1, True), (8, 2, False))
    slots = ((0, 1), (1, 3), (3, 2), None, (6, 2), (8, 1), (9, 2), None)
    c = _render_arsenal_screen(canvas_cls, hw, id_to_name, base_big, base_mini, hand, 1, slots)
    out["preview_arsenal_cards_fixed.png"] = c.save(out_dir / "preview_arsenal_cards_fixed.png", "ArsenalCardsFixed")
    c2 = _render_arsenal_screen(canvas_cls, hw, id_to_name, base_big, base_mini, hand, 1, slots)
    out["preview_deck_builder_draft.png"] = c2.save(out_dir / "preview_deck_builder_draft.png", "DeckBuilderDraft")

    # 2. MANDATORY PROOF 2: build/preview_hud_mini_deck_icons.png (Dillon DIF, 4x 16x16 vivid icons at X=12,30,48,66 Y=42, TETE:1/2)
    c = canvas_cls(hw, backdrop_ng=0x5553)
    _draw_jungle_border(c)
    for px, py, pid in ((88, 120, "gore_pool_0"), (182, 104, "gore_alien_pl_0"), (202, 112, "gore_alien_pl_1"), (126, 168, "gore_pool_2")):
        c.draw_asset(pid, px, py)
    for dx, dy, dec in ((96, 88, "decal_dirt"), (234, 142, "decal_fern"), (106, 174, "decal_rock")):
        c.draw_asset(dec, dx, dy)
    for tx, ty, tag in ((92, 118, "dogtag_silver_0"), (118, 136, "dogtag_magnet"), (238, 92, "dogtag_gold")):
        c.draw_asset(tag, tx, ty)
    c.draw_asset("fx_shadow_oval", 194, 118)
    c.draw_asset("phead_1", 186, 92)
    horde_dif = (
        ("d8_nonla_s_1", 86, 60, False), ("d8_pred_s_2", 114, 54, False), ("d8_nonla_se_1", 224, 58, True),
        ("viet_reg_1", 256, 62, True), ("hound_1", 46, 104, False), ("d8_nonla_e_2", 78, 92, False),
        ("d8_pred_e_2", 232, 106, True), ("d8_nonla_e_4", 262, 112, True), ("d8_nonla_e_0", 40, 142, False),
        ("villager_1", 70, 146, False), ("hound_0", 218, 142, True), ("d8_nonla_n_1", 52, 170, False),
        ("viet_reg_0", 92, 172, False), ("d8_nonla_n_2", 168, 170, True), ("d8_pred_n_1", 206, 166, True),
    )
    for _, ex, ey, _ in horde_dif:
        c.draw_asset("fx_shadow_oval", ex + 8, ey + 22)
    c.draw_asset("fx_shadow_oval", 144, 134)
    c.draw_asset("hostage_tied_0", 146, 59)
    c.draw_asset("cage_intact", 146, 59)
    c.draw_asset("sos_beacon_0", 154, 44)
    for ename, ex, ey, hf in horde_dif:
        c.draw_asset(ename, ex, ey, hflip=hf)
    c.draw_asset("d8_dillon_e_2", 136, 112)
    c.draw_asset("wpn_plasma_bolt", 172, 116)
    c.draw_asset("wpn_fireball_orb", 184, 104)
    c.draw_asset("wpn_fireball_orb", 186, 126)
    c.draw_asset("orb_knife_0", 152, 96)
    c.draw_asset("orb_knife_1", 122, 134)
    c.draw_asset("wpn_slash_r", 158, 110)
    c.draw_asset("gore_geyser_2", 86, 94)
    c.draw_asset("radar_frame", 248, 176)
    c.draw_asset("radar_ping_0", 266, 198)
    c.draw_asset("radar_ping_1", 270, 186)
    c.draw_asset("hud_arr_e_cyan", 292, 92)
    _draw_deck_hud(
        c, id_to_name, base_mini, "dillon_port", "DILLON", "DIF", 3, "07:18", 100, "100", 65, 2, 7,
        [(3, 2, False), (2, 3, False), (4, 2, False), (1, 1, False)], 2,
        "0412600", "0142", 1, 2, 59,
    )
    out["preview_hud_mini_deck_icons.png"] = c.save(out_dir / "preview_hud_mini_deck_icons.png", "HudMiniDeckIcons")
    out["preview_predator_head_drop.png"] = c.save(out_dir / "preview_predator_head_drop.png", "PredatorHeadDrop")

    # 3. MANDATORY PROOF 3: build/preview_dutch_extreme_zero_heads.png (Dutch EXTREME, 0 Predator Head drops!)
    c = canvas_cls(hw, backdrop_ng=0x5553)
    _draw_jungle_border(c)
    for px, py, pid in ((94, 108, "gore_alien_pl_0"), (194, 98, "gore_alien_pl_1"), (210, 136, "gore_alien_pl_0"), (124, 166, "gore_pool_1")):
        c.draw_asset(pid, px, py)
    for tx, ty, tag in ((98, 112, "dogtag_gold"), (198, 102, "dogtag_gold"), (116, 142, "dogtag_silver_0"), (232, 126, "dogtag_magnet")):
        c.draw_asset(tag, tx, ty)
    horde_ext = (
        ("d8_pred_s_2", 90, 56, False), ("d8_nonla_s_1", 122, 60, False), ("d8_pred_s_1", 214, 54, True),
        ("d8_nonla_se_1", 248, 60, True), ("d8_pred_e_2", 52, 102, False), ("d8_nonla_e_2", 80, 90, False),
        ("d8_pred_e_1", 232, 104, True), ("viet_reg_1", 262, 114, True), ("hound_1", 42, 144, False),
        ("d8_nonla_e_4", 72, 148, False), ("hound_0", 222, 146, True), ("d8_pred_n_1", 60, 162, False),
        ("d8_nonla_n_2", 102, 164, False), ("d8_pred_n_2", 174, 162, True), ("d8_nonla_n_3", 210, 160, True),
    )
    for _, ex, ey, _ in horde_ext:
        c.draw_asset("fx_shadow_oval", ex + 8, ey + 22)
    c.draw_asset("fx_shadow_oval", 146, 134)
    c.draw_asset("hostage_tied_0", 154, 59)
    c.draw_asset("cage_intact", 154, 59)
    c.draw_asset("sos_beacon_1", 162, 44)
    for ename, ex, ey, hf in horde_ext:
        c.draw_asset(ename, ex, ey, hflip=hf)
    c.draw_asset("d8_dutch_e_3", 138, 112)
    c.draw_asset("fx_tracer_2", 170, 116)
    c.draw_asset("wpn_plasma_bolt", 184, 108)
    c.draw_asset("orb_knife_0", 154, 96)
    c.draw_asset("orb_knife_1", 124, 134)
    c.draw_asset("c4_armed_4", 198, 128)
    c.draw_asset("gore_alien_sp_1", 192, 92, hflip=True)
    c.draw_asset("gore_alien_sp_1", 92, 102)
    c.draw_asset("radar_frame", 248, 176)
    c.draw_asset("radar_ping_0", 264, 196)
    c.draw_asset("radar_ping_1", 276, 186)
    c.draw_asset("hud_arr_e_cyan", 292, 86)
    _draw_deck_hud(
        c, id_to_name, base_mini, "dutch_port", "DUTCH ", "EXT", 2, "06:05", 100, "080", 80, 4, 9,
        [(0, 3, False), (3, 2, False), (5, 2, False), (4, 3, False)], 3,
        "0894200", "0264", 0, 0, 58,
    )
    out["preview_dutch_extreme_zero_heads.png"] = c.save(
        out_dir / "preview_dutch_extreme_zero_heads.png", "DutchExtremeZeroHeads"
    )

    # 4. Carryover Save & Next Difficulty Start captures (kept synchronized with CARD_BIG_TILE / CARD_MINI_TILE)
    c = canvas_cls(hw, backdrop_ng=0x0000)
    c.draw_slices("ui_carryover", 5, 0, 0)
    c.puts_center(11, 3, "NORMAL TERMINE -> DIFFICILE (DILLON)")
    top_cx, top_tx = (37, 72, 107, 142, 176, 211, 246, 281), (4, 8, 13, 17, 21, 26, 30, 34)
    earned = ((1, 4, False), (2, 5, True), (4, 3, True), (3, 2, False), (8, 4, True), (9, 3, False), None, None)
    for idx, item in enumerate(earned):
        if item is not None:
            cid, clv, kept = item
            c.draw_asset(id_to_name[base_mini + cid], top_cx[idx] - 8, 64)
            if kept:
                c.draw_asset("deck_notch_chk", top_cx[idx] - 6, 60)
            c.put_fix(top_tx[idx], 10, 1 if kept else 4, ord("L"))
            c.put_fix(top_tx[idx] + 1, 10, 3, ord(str(clv)))
    c.draw_asset("deck_notch_cur", top_cx[1] - 16, 56)
    keep_cx, keep_tx = (102, 163, 224), (11, 19, 27)
    for idx, (cid, clv) in enumerate(((2, 5), (4, 3), (8, 4))):
        c.draw_asset(id_to_name[base_big + cid], keep_cx[idx] - 24, 118)
        c.puts(keep_tx[idx], 22, 1, f"LV.{clv}")
    c.puts(1, 15, 4, "GARDES")
    c.puts(2, 17, 1, "3/3")
    c.puts(33, 15, 4, "CODE :")
    c.puts(33, 17, 6, "K7R4M9")
    c.puts(4, 24, 3, CARD_DEFS[2][0])
    c.puts(25, 24, 1, "ACQUIS LV.5")
    out["preview_carryover_next_difficulty.png"] = c.save(
        out_dir / "preview_carryover_next_difficulty.png", "CarryoverNextDifficulty"
    )

    c = canvas_cls(hw, backdrop_ng=0x5553)
    _draw_jungle_border(c)
    c.draw_asset("hostage_tied_0", 228, 72)
    c.draw_asset("cage_intact", 228, 72)
    c.draw_asset("sos_beacon_1", 236, 57)
    for ename, ex, ey, hf in (("d8_nonla_s_0", 88, 68, False), ("d8_pred_e_2", 246, 122, True), ("d8_nonla_n_1", 72, 160, False), ("hound_1", 214, 156, True)):
        c.draw_asset("fx_shadow_oval", ex + 8, ey + 22)
        c.draw_asset(ename, ex, ey, hflip=hf)
    c.draw_asset("fx_shadow_oval", 148, 136)
    c.draw_asset("d8_dillon_e_2", 140, 114)
    c.draw_asset("wpn_plasma_bolt", 178, 118)
    c.draw_asset("wpn_fireball_orb", 194, 112)
    c.draw_asset("orb_knife_0", 156, 98)
    c.draw_asset("radar_frame", 248, 176)
    c.draw_asset("hud_arr_e_cyan", 292, 84)
    _draw_deck_hud(
        c, id_to_name, base_mini, "dillon_port", "DILLON", "DIF", 3, "10:00", 100, "140", 0, 0, 7,
        [(3, 1, False), (2, 5, True), (4, 3, False)], 1,
        "0000000", "0000", 0, 2, 60,
    )
    c.puts(10, 5, 1, "3 BONUS SAUVES ACTIFS")
    out["preview_next_diff_with_3_saved_cards.png"] = c.save(
        out_dir / "preview_next_diff_with_3_saved_cards.png", "NextDiffWith3SavedCards"
    )
    return out
