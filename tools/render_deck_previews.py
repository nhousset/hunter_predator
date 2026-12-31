#!/usr/bin/env python3
"""render_deck_previews.py — Render the 4 Hardware-Accurate VRAM Proof Captures for Deck-Builder & Carryover."""

from __future__ import annotations

from pathlib import Path
from typing import Any, Dict, List, Tuple


def _draw_deck_hud(
    c: Any,
    hero_port: str,
    hero_name: str,
    diff_tag: str,
    diff_pal: int,
    timer_str: str,
    hp_pct: int,
    hp_str: str,
    med_pct: int,
    rescued: int,
    req: int,
    wpns: List[Tuple[int, int, bool]],
    passives: List[Tuple[int, int]],
    score_str: str,
    plq_str: str,
    tete_str: str,
    fps_val: int,
) -> None:
    for ty in (0, 1, 2):
        for tx in range(5, 40):
            c.put_fix(tx, ty, 0, 0x17)
    for ty in (26, 27):
        for tx in range(40):
            c.put_fix(tx, ty, 0, 0x17)

    c.draw_asset(hero_port, 4, 2)
    c.puts(5, 0, 1, hero_name, on_black=True)
    c.puts(12, 0, diff_pal, diff_tag, on_black=True)
    c.puts(16, 0, 0, timer_str, on_black=True)
    c.puts(23, 0, 3, score_str, on_black=True)
    c.puts(32, 0, 1 if fps_val >= 55 else 3, f"FPS:{fps_val:02d}", on_black=True)

    c.puts(5, 1, 4, "PV", on_black=True)
    c.draw_bar(7, 1, 5, 1, hp_pct)
    c.puts(12, 1, 0, hp_str, on_black=True)
    c.puts(16, 1, 3, "MED", on_black=True)
    c.draw_bar(19, 1, 7, 3, med_pct)
    c.puts(29, 1, 3, "PLQ:", on_black=True)
    c.puts(33, 1, 3, plq_str, on_black=True)

    deck_cnt = len(wpns) + len(passives)
    c.puts(5, 2, 6, "OTAGES ", on_black=True)
    c.put_fix(12, 2, 6, ord(str(rescued)))
    c.put_fix(13, 2, 0, ord("/"))
    c.put_fix(14, 2, 3, ord(str(req)))
    c.puts(17, 2, 4, "DECK:", on_black=True)
    c.put_fix(22, 2, 3, ord(str(deck_cnt)))
    c.put_fix(23, 2, 0, ord("/"))
    c.put_fix(24, 2, 4, ord("8"))
    c.puts(29, 2, 1, "TETE:", on_black=True)
    c.puts(34, 2, 6, tete_str, on_black=True)

    c.puts(25, 26, 3, "[A/B]ROULADE", on_black=True)
    c.puts(25, 27, 5, "[START] DECK", on_black=True)

    for i in range(4):
        tx = 1 + i * 2
        if i < len(wpns):
            wid, wlv, syn = wpns[i]
            c.draw_asset(f"deck_mini_{wid}", 4 + i * 16, 34)
            c.put_fix(tx, 6, 1 if (syn or wlv >= 5) else 3, ord(str(wlv)))
        else:
            c.put_fix(tx, 6, 5, ord("-"))

    for i in range(4):
        tx = 9 + i * 2
        if i < len(passives):
            pid, plv = passives[i]
            c.draw_asset(f"deck_mini_{pid}", 68 + i * 16, 34)
            c.put_fix(tx, 6, 1 if plv >= 5 else 6, ord(str(plv)))


def render_deck_and_carryover_previews(canvas_cls: Any, hw: Any, out_dir: Path) -> Dict[str, Dict[str, int]]:
    out: Dict[str, Dict[str, int]] = {}

    # 1. preview_deck_builder_draft.png — ARSENAL TACTIQUE (4 cards choice via Medals + 8 bottom notches)
    c = canvas_cls(hw, backdrop_ng=0x0000)
    c.draw_slices("ui_deck_draft", 5, 0, 0)
    hand = ((0, 3, False), (3, 1, True), (7, 2, False), (8, 1, True))
    card_cx, card_tx = (53, 127, 200, 273), (5, 14, 23, 32)
    for idx, (cid, nlv, is_new) in enumerate(hand):
        c.draw_asset(f"deck_card_{cid}", card_cx[idx] - 24, 65)
        if is_new:
            c.puts(card_tx[idx], 16, 6, "NOUV")
        else:
            c.puts(card_tx[idx], 16, 3, f"LV.{nlv}")
    c.draw_asset("deck_cursor", card_cx[1] - 32, 60)

    notch_cx, notch_tx = (36, 69, 103, 136, 183, 215, 248, 281), (4, 8, 12, 16, 22, 26, 30, 34)
    deck_slots = ((0, 2), (1, 3), (4, 1), None, (6, 2), (7, 1), None, None)
    for idx, slot in enumerate(deck_slots):
        if slot is not None:
            cid, clv = slot
            c.draw_asset(f"deck_mini_{cid}", notch_cx[idx] - 8, 167)
            c.puts(notch_tx[idx], 23, 3, f"L{clv}")
        else:
            c.puts(notch_tx[idx], 23, 5, "--")

    c.puts(1, 0, 3, "CHOIX MEDAILLES :")
    c.puts(19, 0, 6, "LASER PLASMA    ")
    c.puts(36, 0, 3, "LV")
    c.put_fix(38, 0, 1, ord("1"))
    c.puts_center(24, 3, "RAYON CYAN RICOCHET SUR ECRAN")
    c.puts(17, 26, 6, "B:REPIOCH")
    out["preview_deck_builder_draft.png"] = c.save(out_dir / "preview_deck_builder_draft.png", "DeckBuilderDraft")

    # 2. preview_predator_head_drop.png — Luminescent Predator Head on ground in 58-60 FPS combat
    c = canvas_cls(hw, backdrop_ng=0x5553)
    c.draw_asset("pwall_c_tl", 0, 18)
    c.draw_asset("pwall_h_1", 40, 18)
    c.draw_asset("pwall_arch_l", 96, 6)
    c.draw_asset("pwall_arch_r", 172, 6)
    c.draw_asset("pwall_h_0", 214, 18)
    c.draw_asset("pwall_c_tr", 274, 18)
    for wy, wv in ((66, 0), (130, 1)):
        c.draw_asset(f"pwall_v_{wv}", -22, wy)
        c.draw_asset(f"pwall_v_{1 - wv}", 294, wy, hflip=True)
    for px, py, pid in ((86, 118, "gore_pool_0"), (178, 102, "gore_alien_pl_0"), (198, 110, "gore_alien_pl_1"), (122, 166, "gore_pool_2")):
        c.draw_asset(pid, px, py)
    for dx, dy, dec in ((54, 92, "decal_dirt"), (234, 142, "decal_fern"), (102, 174, "decal_rock")):
        c.draw_asset(dec, dx, dy)
    for tx, ty, tag in ((74, 114, "dogtag_silver_0"), (116, 134, "dogtag_magnet"), (238, 92, "dogtag_gold"), (166, 152, "dogtag_silver_0")):
        c.draw_asset(tag, tx, ty)

    # Luminescent Predator Head Trophy dropped by slain Predator (12s TTL, neon green aura)
    c.draw_asset("fx_shadow_oval", 190, 118)
    c.draw_asset("phead_1", 182, 92)
    c.draw_asset("gore_alien_sp_1", 174, 84, hflip=True)

    horde = (
        ("d8_nonla_s_1", 34, 58, False), ("viet_reg_0", 66, 60, False), ("d8_pred_s_2", 98, 54, False),
        ("d8_nonla_se_1", 224, 58, True), ("viet_reg_1", 256, 62, True), ("hound_1", 44, 96, False),
        ("d8_nonla_e_2", 74, 88, False), ("d8_pred_e_2", 232, 106, True), ("d8_nonla_e_4", 262, 112, True),
        ("d8_nonla_e_0", 36, 136, False), ("villager_1", 64, 142, False), ("hound_0", 218, 142, True),
        ("d8_nonla_n_1", 48, 168, False), ("viet_reg_0", 88, 172, False), ("d8_nonla_n_2", 168, 170, True),
        ("d8_pred_n_1", 206, 166, True), ("d8_nonla_n_3", 126, 178, False),
    )
    for _, ex, ey, _ in horde:
        c.draw_asset("fx_shadow_oval", ex + 8, ey + 22)
    c.draw_asset("fx_shadow_oval", 140, 134)
    c.draw_asset("hostage_tied_0", 142, 54)
    c.draw_asset("cage_intact", 142, 54)
    c.draw_asset("sos_beacon_0", 150, 39)
    for ename, ex, ey, hf in horde:
        c.draw_asset(ename, ex, ey, hflip=hf)
    c.draw_asset("d8_billy_e_2", 132, 112)
    c.draw_asset("wpn_slash_r", 154, 110)
    c.draw_asset("orb_knife_0", 148, 96)
    c.draw_asset("orb_knife_1", 118, 136)
    c.draw_asset("fx_tracer_2", 166, 118)
    c.draw_asset("gore_geyser_2", 82, 92)
    c.draw_asset("radar_frame", 252, 158)
    c.draw_asset("radar_ping_0", 270, 180)
    c.draw_asset("radar_ping_1", 274, 168)
    c.draw_asset("hud_arr_e_cyan", 298, 92)
    _draw_deck_hud(
        c, "billy_port", "BILLY ", "NOR", 6, "07:42", 100, "100", 65, 2, 5,
        [(1, 3, False), (0, 2, False), (4, 2, False)], [(6, 2), (7, 1)],
        "0328400", "0116", "02", 59,
    )
    out["preview_predator_head_drop.png"] = c.save(out_dir / "preview_predator_head_drop.png", "PredatorHeadDrop")

    # 3. preview_carryover_next_difficulty.png — DIFFICULTE SUIVANTE (earned top 8 -> 3 selected central cards)
    c = canvas_cls(hw, backdrop_ng=0x0000)
    c.draw_slices("ui_carryover", 5, 0, 0)
    c.puts_center(11, 3, "NORMAL TERMINE -> DIFFICILE (DILLON)")
    top_cx, top_tx = (37, 72, 107, 142, 176, 211, 246, 281), (4, 8, 13, 17, 21, 26, 30, 34)
    earned = ((1, 4, False), (2, 5, True), (4, 3, True), (3, 2, False), (8, 4, True), (9, 3, False), None, None)
    for idx, item in enumerate(earned):
        if item is not None:
            cid, clv, kept = item
            c.draw_asset(f"deck_mini_{cid}", top_cx[idx] - 8, 64)
            if kept:
                c.draw_asset("deck_notch_chk", top_cx[idx] - 6, 60)
            c.put_fix(top_tx[idx], 10, 1 if kept else 4, ord("L"))
            c.put_fix(top_tx[idx] + 1, 10, 3, ord(str(clv)))
        else:
            c.puts(top_tx[idx], 10, 5, "--")
    c.draw_asset("deck_notch_cur", top_cx[1] - 16, 56)

    keep_cx, keep_tx = (102, 163, 224), (11, 19, 27)
    for idx, (cid, clv) in enumerate(((2, 5), (4, 3), (8, 4))):
        c.draw_asset(f"deck_card_{cid}", keep_cx[idx] - 24, 118)
        c.puts(keep_tx[idx], 22, 1, f"LV.{clv}")
    c.puts(1, 15, 4, "GARDES")
    c.puts(2, 17, 1, "3/3")
    c.puts(33, 15, 4, "CODE :")
    c.puts(33, 17, 6, "K7R4M9")
    c.puts(6, 24, 3, "BOULES DE FEU   ")
    c.puts(24, 24, 1, "ACQUIS LV.5")
    out["preview_carryover_next_difficulty.png"] = c.save(
        out_dir / "preview_carryover_next_difficulty.png", "CarryoverNextDifficulty"
    )

    # 4. preview_next_diff_with_3_saved_cards.png — Start (10:00) of DIFFICILE (Dillon, 0/7) with 3 saved cards active!
    c = canvas_cls(hw, backdrop_ng=0x5553)
    c.draw_asset("pwall_c_tl", 0, 18)
    c.draw_asset("pwall_h_0", 40, 18)
    c.draw_asset("pwall_arch_l", 96, 6)
    c.draw_asset("pwall_arch_r", 172, 6)
    c.draw_asset("pwall_h_1", 214, 18)
    c.draw_asset("pwall_c_tr", 274, 18)
    for wy, wv in ((66, 0), (130, 1)):
        c.draw_asset(f"pwall_v_{wv}", -22, wy)
        c.draw_asset(f"pwall_v_{1 - wv}", 294, wy, hflip=True)
    for dx, dy, dec in ((64, 102, "decal_dirt"), (214, 96, "decal_leaf"), (108, 166, "decal_fern")):
        c.draw_asset(dec, dx, dy)
    c.draw_asset("hostage_tied_0", 228, 72)
    c.draw_asset("cage_intact", 228, 72)
    c.draw_asset("sos_beacon_1", 236, 57)

    opening_wave = (
        ("d8_nonla_s_0", 52, 68, False), ("viet_reg_1", 88, 62, False),
        ("d8_pred_e_2", 246, 122, True), ("d8_nonla_n_1", 72, 166, False),
        ("hound_1", 214, 162, True), ("d8_nonla_e_3", 38, 124, False),
    )
    for _, ex, ey, _ in opening_wave:
        c.draw_asset("fx_shadow_oval", ex + 8, ey + 22)
    c.draw_asset("fx_shadow_oval", 148, 136)
    for ename, ex, ey, hf in opening_wave:
        c.draw_asset(ename, ex, ey, hflip=hf)

    # Dillon at 10:00 firing signature Plasma + his 3 saved carryover bonuses (Fireball LV.5, Knives LV.3, Kevlar LV.4 -> 160 PV!)
    c.draw_asset("d8_dillon_e_2", 140, 114)
    c.draw_asset("wpn_plasma_bolt", 178, 118)
    c.draw_asset("wpn_fireball_orb", 192, 102)
    c.draw_asset("wpn_fireball_orb", 196, 118)
    c.draw_asset("wpn_fireball_orb", 192, 134)
    c.draw_asset("orb_knife_0", 156, 98)
    c.draw_asset("orb_knife_1", 128, 128)
    c.draw_asset("orb_knife_0", 162, 138)
    c.draw_asset("radar_frame", 252, 158)
    c.draw_asset("radar_ping_0", 268, 184)
    c.draw_asset("radar_ping_1", 282, 172)
    c.draw_asset("hud_arr_e_cyan", 298, 84)
    _draw_deck_hud(
        c, "dillon_port", "DILLON", "DIF", 3, "10:00", 100, "160", 0, 0, 7,
        [(3, 1, False), (2, 5, True), (4, 3, False)], [(8, 4)],
        "0000000", "0000", "00", 60,
    )
    c.puts(17, 3, 1, "3 BONUS SAUVES ACTIFS")
    out["preview_next_diff_with_3_saved_cards.png"] = c.save(
        out_dir / "preview_next_diff_with_3_saved_cards.png", "NextDiffWith3SavedCards"
    )
    return out
