#!/usr/bin/env python3
"""build_screens_audio.py — 4:3 Horizontal Screens, How-To-Play Overlays & YM2610 ADPCM-A SFX."""

import argparse, json, math, os, shutil, struct, subprocess, tempfile, wave
from typing import Callable, Dict, List, Tuple
import numpy as np
from PIL import Image, ImageEnhance

SAMPLE_RATE = 18500

# Exact Yamaha YM2610 ADPCM-A 49-step table & nibble adjustment table
ADPCMA_STEPS = [
    16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66,
    73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
    337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552,
]
ADPCMA_ADJ = [-1, -1, -1, -1, 2, 5, 7, 9]


def encode_ym2610_adpcma(pcm16: np.ndarray) -> bytearray:
    """Pure-Python bit-accurate Yamaha YM2610 ADPCM-A encoder (12-bit predictor, high nibble first)."""
    pred = 0
    step_idx = 0
    nibbles: List[int] = []
    for s in pcm16.tolist():
        val12 = max(-2048, min(2047, int(s) >> 4))
        diff = val12 - pred
        nib = 8 if diff < 0 else 0
        if nib:
            diff = -diff
        step = ADPCMA_STEPS[step_idx]
        if diff >= step:
            nib |= 4
            diff -= step
        if diff >= (step >> 1):
            nib |= 2
            diff -= (step >> 1)
        if diff >= (step >> 2):
            nib |= 1
        delta = ((2 * (nib & 7) + 1) * step) >> 3
        pred = max(-2048, min(2047, pred - delta if (nib & 8) else pred + delta))
        step_idx = max(0, min(48, step_idx + ADPCMA_ADJ[nib & 7]))
        nibbles.append(nib)
    if len(nibbles) & 1:
        nibbles.append(0x08)
    out = bytearray(len(nibbles) >> 1)
    for i in range(0, len(nibbles), 2):
        out[i >> 1] = ((nibbles[i] & 0x0F) << 4) | (nibbles[i + 1] & 0x0F)
    return out


def to_safe_rgba(rgb_im: Image.Image) -> Image.Image:
    arr = np.array(rgb_im.convert("RGBA"), dtype=np.uint8)
    mag = (arr[:, :, 0] == 255) & (arr[:, :, 1] == 0) & (arr[:, :, 2] == 255)
    arr[mag, 2] = 254
    arr[:, :, 3] = 255
    return Image.fromarray(arr, mode="RGBA")


def crop_resize_rgb(img: Image.Image, box: Tuple[int, int, int, int], w: int, h: int, contrast: float = 1.12) -> Image.Image:
    sub = img.crop(box).convert("RGB")
    if contrast != 1.0:
        sub = ImageEnhance.Contrast(sub).enhance(contrast)
    mid = sub.resize((w * 2, h * 2), Image.Resampling.BILINEAR)
    return to_safe_rgba(mid.resize((w, h), Image.Resampling.NEAREST))


def save_panel_slices(
    panel_rgba: Image.Image, out_dir: str, prefix: str,
    slice_widths: List[int], pal_slots: List[int],
) -> List[Dict[str, object]]:
    entries: List[Dict[str, object]] = []
    x_off = 0
    h = panel_rgba.height
    for idx, (sw, pslot) in enumerate(zip(slice_widths, pal_slots)):
        part = panel_rgba.crop((x_off, 0, x_off + sw, h))
        x_off += sw
        name = f"{prefix}_{idx}"
        fpath = os.path.join(out_dir, f"{name}.png")
        part.save(fpath)
        entries.append({
            "name": name, "file": fpath,
            "group": f"grp_{prefix}_{pslot}", "palette_slot": pslot,
            "logical_w": sw, "logical_h": h,
        })
    return entries


def save_single_overlay(rgba: Image.Image, out_dir: str, name: str, group: str, pal_slot: int) -> Dict[str, object]:
    fpath = os.path.join(out_dir, f"{name}.png")
    rgba.save(fpath)
    return {
        "name": name, "file": fpath, "group": group,
        "palette_slot": pal_slot, "logical_w": rgba.width, "logical_h": rgba.height,
    }


def build_howtoplay_overlays(htp_320: Image.Image, out_dir: str) -> List[Dict[str, object]]:
    """Extract Metal Slug animated Stick (4 directions), Pressed Buttons A/B/C (+2px) & Blink Prompt."""
    arr = np.array(htp_320.convert("RGB"), dtype=np.uint8)
    out: List[Dict[str, object]] = []

    # 1. Stick box (48x32 at screen x=24, y=126, strictly below STICK red header): tilt red ball in 4 directions
    st_base = arr[126:158, 24:72].copy()
    r, g, b = st_base[:, :, 0].astype(np.int16), st_base[:, :, 1].astype(np.int16), st_base[:, :, 2].astype(np.int16)
    yy, xx = np.mgrid[0:32, 0:48]
    red_knob = (yy <= 16) & ((r > g + 35) | ((yy <= 14) & (r < 65) & (g < 65) & (b < 65) & ((xx - 23) ** 2 + (yy - 6) ** 2 <= 95)))
    bg_white = np.median(st_base[2:12, 0:4], axis=(0, 1)).astype(np.uint8)

    tilts = [
        ("htp_stick_left",  -4,  0, (slice(18, 28), slice( 3, 13))),
        ("htp_stick_up",     0, -2, (slice(12, 19), slice(18, 29))),
        ("htp_stick_right",  4,  0, (slice(18, 28), slice(34, 45))),
        ("htp_stick_down",   0,  3, (slice(26, 32), slice(18, 29))),
    ]
    for tname, dx, dy, arrow_box in tilts:
        frame = st_base.copy()
        frame[red_knob] = bg_white
        ay, ax = arrow_box
        sub_a = frame[ay, ax]
        dark_a = sub_a.mean(axis=2) < 175
        sub_a[dark_a] = [235, 38, 24]
        frame[ay, ax] = sub_a
        for py, px in zip(*np.where(red_knob)):
            ny, nx = py + dy, px + dx
            if 0 <= ny < 32 and 0 <= nx < 48:
                frame[ny, nx] = st_base[py, px]
        out.append(save_single_overlay(to_safe_rgba(Image.fromarray(frame, "RGB")), out_dir, tname, "grp_htp_stick_ov", 181))

    # 2. Pressed Buttons A (Red, x=84), B (Yellow, x=140), C (Green, x=196) at y=120 (48x32), shifted +2px down
    btn_specs = [
        ("a",  84,  80, 135, 182, 185, (255, 212,  52), lambda rr, gg, bb: (rr > 105) & (gg < 90)),
        ("b", 140, 136, 192, 183, 186, (255, 232,  64), lambda rr, gg, bb: (rr > 110) & (gg > 95) & (bb < 110)),
        ("c", 196, 192, 248, 184, 187, (148, 255,  96), lambda rr, gg, bb: (gg > 100) & (rr < 105)),
    ]
    for tag, bx, cx0, cx1, btn_slot, hi_slot, glow_bg, cap_fn in btn_specs:
        cell = arr[120:152, bx : bx + 48].copy()
        cr, cg, cb = cell[:, :, 0].astype(np.int16), cell[:, :, 1].astype(np.int16), cell[:, :, 2].astype(np.int16)
        byy, bxx = np.mgrid[0:32, 0:48]
        in_oval = (((bxx - 24) ** 2) / 420.0 + ((byy - 16) ** 2) / 210.0) <= 1.0
        letter_glyph = in_oval & (byy >= 4) & (byy <= 23) & (cr < 70) & (cg < 70) & (cb < 70)
        cap_mask = in_oval & (cap_fn(cr, cg, cb) | letter_glyph)
        bg_cell = np.median(cell[0:3, 0:4], axis=(0, 1)).astype(np.uint8)
        pressed = cell.copy()
        pressed[cap_mask & (byy < 7)] = bg_cell
        for py, px in zip(*np.where(cap_mask)):
            ny = py + 2
            if ny < 30:
                col = cell[py, px].astype(np.int16)
                pressed[ny, px] = np.clip(col + 22, 0, 255).astype(np.uint8)
        out.append(save_single_overlay(to_safe_rgba(Image.fromarray(pressed, "RGB")), out_dir, f"htp_btn_{tag}_down", f"grp_htp_btn_{tag}", btn_slot))

        # High-contrast Metal Slug illuminated COMBAT (y=93..115) & DANS LA BOUE (y=180..203) cell overlays (64x32)
        sx0 = (cx0 // 16) * 16
        for part_name, py0, y_in0, y_in1 in ((f"htp_hi_{tag}_top", 88, 93, 115), (f"htp_hi_{tag}_bot", 176, 180, 203)):
            rgba_hi = np.zeros((32, 64, 4), dtype=np.uint8)
            rgba_hi[:, :, 0] = 255
            rgba_hi[:, :, 2] = 255
            for yy_abs in range(y_in0, y_in1):
                for xx_abs in range(cx0 + 1, min(cx1, sx0 + 64)):
                    px_rgb = arr[yy_abs, xx_abs].astype(np.int16)
                    is_border = yy_abs in (y_in0, y_in1 - 1) or xx_abs in (cx0 + 1, cx1 - 1)
                    if is_border:
                        hi_rgb = np.array([255, 255, 240], dtype=np.uint8)
                    elif px_rgb.mean() < 92:
                        hi_rgb = np.array([16, 12, 8], dtype=np.uint8)
                    else:
                        hi_rgb = np.array(glow_bg, dtype=np.uint8)
                    rgba_hi[yy_abs - py0, xx_abs - sx0, :3] = hi_rgb
                    rgba_hi[yy_abs - py0, xx_abs - sx0, 3] = 255
            out.append(save_single_overlay(Image.fromarray(rgba_hi, "RGBA"), out_dir, part_name, f"grp_htp_hi_{tag}", hi_slot))

    # 3. Blinking golden prompt "APPUYEZ SUR A OU START" extracted from howtoplay_screen.jpg (x=64..256, y=208..224 -> 192x16)
    prompt_crop = to_safe_rgba(Image.fromarray(arr[208:224, 64:256].copy(), "RGB"))
    out.append(save_single_overlay(prompt_crop, out_dir, "htp_prompt_fr", "grp_htp_prompt", 180))
    return out


def build_screen_manifest(assets_dir: str, norm_dir: str, base_manifest: str, out_manifest: str) -> None:
    with open(base_manifest, "r", encoding="utf-8") as f:
        manifest: List[Dict[str, object]] = json.load(f)

    # 1. Native 4:3 Horizontal Title Screen (320x208 = Top 320x112 + Bottom 320x96)
    title_raw = Image.open(os.path.join(assets_dir, "title_screen.jpeg")).convert("RGB")
    t_arr = np.array(title_raw, dtype=np.uint8)
    # Clean legacy top-left cartridge badge & English bottom prompt using adjacent dark foliage/water
    t_arr[24:175, 32:295] = t_arr[24:175, 305:568]
    t_arr[478:532, 290:862] = np.clip(t_arr[478:532, 290:862].astype(np.int16) // 4, 0, 255).astype(np.uint8)
    t_arr[748:852, 40:1112] = t_arr[644:748, 40:1112]
    title_clean = Image.fromarray(t_arr, mode="RGB")

    title_top = crop_resize_rgb(title_clean, (0, 0, 1152, 468), 320, 112, contrast=1.14)
    title_bot = crop_resize_rgb(title_clean, (0, 468, 1152, 840), 320, 96, contrast=1.12)
    manifest.extend(save_panel_slices(title_top, norm_dir, "ui_title_top", [64, 64, 64, 64, 64], [160, 160, 161, 161, 160]))
    manifest.extend(save_panel_slices(title_bot, norm_dir, "ui_title_bot", [64, 64, 64, 64, 64], [162, 162, 163, 163, 163]))

    # 2. Full 320x224 How-To-Play Screen (howtoplay_screen.jpg) + Metal Slug Overlays
    htp_im = Image.open(os.path.join(assets_dir, "howtoplay_screen.jpg")).convert("RGB")
    htp_320 = htp_im.resize((640, 448), Image.Resampling.BILINEAR).resize((320, 224), Image.Resampling.NEAREST)
    overlays = build_howtoplay_overlays(htp_320, norm_dir)

    # Mask center prompt area (x=72..244, y=208..216) on base footer so blinking prompt toggles cleanly!
    htp_base_arr = np.array(htp_320, dtype=np.uint8)
    htp_base_arr[208:217, 72:245] = [18, 18, 4]
    htp_base = to_safe_rgba(Image.fromarray(htp_base_arr, mode="RGB"))

    htp_top = htp_base.crop((0, 0, 320, 80))
    htp_mid = htp_base.crop((0, 80, 320, 224))
    # Top 320x80 across palettes 170..172; Bottom panel 320x144 split per column (Stick=175, A=176, B=177, C=178, D=179)!
    manifest.extend(save_panel_slices(htp_top, norm_dir, "ui_htp_top", [96, 128, 96], [170, 171, 172]))
    manifest.extend(save_panel_slices(htp_mid, norm_dir, "ui_htp_col", [80, 64, 48, 64, 64], [175, 176, 177, 178, 179]))
    manifest.extend(overlays)

    # 3. Five 256x112 Widescreen Cutscene Vignettes (4 slices x 64x112, palettes 164..168)
    cut_sheet = Image.open(os.path.join(assets_dir, "cutscenes.jpeg"))
    end_sheet = Image.open(os.path.join(assets_dir, "end_screen.jpeg"))
    cigar_im = Image.open(os.path.join(assets_dir, "cutscene_cigar.jpeg"))
    squad_im = Image.open(os.path.join(assets_dir, "cutscene_squad.jpeg"))

    vig_brief = crop_resize_rgb(cut_sheet, (44, 108, 548, 286), 256, 112, contrast=1.14)
    vig_chop  = crop_resize_rgb(end_sheet, (44, 512, 548, 720), 256, 112, contrast=1.14)
    vig_nuke  = crop_resize_rgb(end_sheet, (44, 146, 548, 356), 256, 112, contrast=1.16)
    vig_true  = crop_resize_rgb(cigar_im,  (80,  20, 1264, 680), 256, 112, contrast=1.12)
    vig_squad = crop_resize_rgb(squad_im,  (40,  20, 1304, 700), 256, 112, contrast=1.12)

    manifest.extend(save_panel_slices(vig_brief, norm_dir, "ui_cut_brief", [64, 64, 64, 64], [164, 164, 164, 164]))
    manifest.extend(save_panel_slices(vig_chop,  norm_dir, "ui_cut_chop",  [64, 64, 64, 64], [165, 165, 165, 165]))
    manifest.extend(save_panel_slices(vig_nuke,  norm_dir, "ui_cut_nuke",  [64, 64, 64, 64], [166, 166, 166, 166]))
    manifest.extend(save_panel_slices(vig_true,  norm_dir, "ui_cut_true",  [64, 64, 64, 64], [167, 167, 167, 167]))
    manifest.extend(save_panel_slices(vig_squad, norm_dir, "ui_cut_squad", [64, 64, 64, 64], [168, 168, 168, 168]))

    with open(out_manifest, "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)
    print(f"[build_screens_audio] Wrote {len(manifest)} CROM entries -> {out_manifest}")


def _noise(n: int, seed: int) -> np.ndarray:
    return np.random.default_rng(seed).uniform(-1.0, 1.0, size=n)


def sfx_shot_m16() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.11)
    t = np.linspace(0.0, 0.11, n, endpoint=False)
    return np.clip((0.65 * _noise(n, 101) * np.exp(-t * 55.0) + 0.55 * np.sin(2.0 * math.pi * (240.0 * np.exp(-t * 22.0)) * t)) * np.exp(-t * 42.0), -1.0, 1.0)


def sfx_shot_heavy() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.16)
    t = np.linspace(0.0, 0.16, n, endpoint=False)
    burst = 0.5 + 0.5 * np.sign(np.sin(2.0 * math.pi * 38.0 * t))
    return np.clip((0.6 * _noise(n, 202) + 0.5 * np.sin(2.0 * math.pi * 135.0 * t)) * np.exp(-t * 20.0) * (0.4 + 0.6 * burst), -1.0, 1.0)


def sfx_predator_click() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.42)
    out = np.zeros(n, dtype=np.float64)
    for k, ct in enumerate([0.00, 0.045, 0.088, 0.135, 0.185, 0.242, 0.305, 0.365]):
        i0 = int(ct * SAMPLE_RATE)
        clen = min(int(0.028 * SAMPLE_RATE), n - i0)
        if clen > 0:
            tt = np.linspace(0.0, clen / SAMPLE_RATE, clen, endpoint=False)
            f0 = 1350.0 - k * 55.0
            wc = np.sin(2.0 * math.pi * f0 * tt) + 0.5 * np.sin(2.0 * math.pi * (f0 * 0.48) * tt)
            out[i0 : i0 + clen] += (0.75 * wc + 0.30 * _noise(clen, 300 + k)) * np.exp(-tt * 155.0)
    return np.clip(out, -1.0, 1.0)


def sfx_laser_lock() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.18)
    t = np.linspace(0.0, 0.18, n, endpoint=False)
    gate = np.where((t < 0.075) | ((t >= 0.095) & (t < 0.175)), 1.0, 0.0)
    tone = np.sign(np.sin(2.0 * math.pi * 2350.0 * t)) * 0.55 + np.sin(2.0 * math.pi * 1175.0 * t) * 0.35
    return np.clip(tone * gate * np.exp(-t * 4.5), -1.0, 1.0)


def sfx_mud_switch() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.24)
    t = np.linspace(0.0, 0.24, n, endpoint=False)
    squelch = np.convolve(_noise(n, 404), np.ones(9) / 9.0, mode="same")
    env = np.sin(math.pi * np.minimum(t / 0.24, 1.0)) * np.exp(-t * 6.5)
    return np.clip((0.75 * squelch + 0.55 * np.sin(2.0 * math.pi * (110.0 + 340.0 * t) * t)) * env * 1.3, -1.0, 1.0)


def sfx_log_explode() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.48)
    t = np.linspace(0.0, 0.48, n, endpoint=False)
    rumble = np.convolve(_noise(n, 505), np.ones(14) / 14.0, mode="same") * 1.8
    return np.clip((0.65 * rumble + 0.65 * np.sin(2.0 * math.pi * (95.0 * np.exp(-t * 5.0) + 32.0) * t)) * np.exp(-t * 6.2), -1.0, 1.0)


def sfx_chopper_siren() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.44)
    t = np.linspace(0.0, 0.44, n, endpoint=False)
    phase = np.cumsum(680.0 + 460.0 * np.sin(2.0 * math.pi * 4.5 * t)) / SAMPLE_RATE
    siren = 0.6 * np.sign(np.sin(2.0 * math.pi * phase)) + 0.3 * np.sin(4.0 * math.pi * phase)
    rotor = (0.5 + 0.5 * np.sin(2.0 * math.pi * 19.0 * t)) * _noise(n, 606) * 0.25
    return np.clip((siren * 0.72 + rotor) * np.exp(-t * 1.4), -1.0, 1.0)


def sfx_ui_blip() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.09)
    t = np.linspace(0.0, 0.09, n, endpoint=False)
    phase = np.cumsum(np.where(t < 0.045, 880.0, 1320.0)) / SAMPLE_RATE
    return np.clip(np.sign(np.sin(2.0 * math.pi * phase)) * 0.65 * np.exp(-t * 18.0), -1.0, 1.0)


SFX_SPECS: List[Tuple[str, int, Callable[[], np.ndarray]]] = [
    ("SHOT_M16", 0, sfx_shot_m16), ("SHOT_HEAVY", 0, sfx_shot_heavy),
    ("PREDATOR_CLICK", 1, sfx_predator_click), ("LASER_LOCK", 2, sfx_laser_lock),
    ("MUD_SWITCH", 3, sfx_mud_switch), ("LOG_EXPLODE", 4, sfx_log_explode),
    ("CHOPPER_SIREN", 5, sfx_chopper_siren), ("UI_BLIP", 3, sfx_ui_blip),
]


def build_vrom_and_inc(adpcmtool: str, vrom_out: str, inc_out: str, vrom_size: int) -> None:
    vrom = bytearray()
    inc_lines = [";;; Auto-generated YM2610 ADPCM-A sample table", ""]
    has_ext_tool = bool(adpcmtool and (os.path.isfile(adpcmtool) or shutil.which(adpcmtool)))

    with tempfile.TemporaryDirectory() as tmpd:
        for name, ch, fn in SFX_SPECS:
            pcm16 = np.clip(fn() * 30000.0, -32767, 32767).astype(np.int16)
            if has_ext_tool:
                wav_path = os.path.join(tmpd, f"{name}.wav")
                adp_path = os.path.join(tmpd, f"{name}.adpcma")
                with wave.open(wav_path, "wb") as wf:
                    wf.setnchannels(1)
                    wf.setsampwidth(2)
                    wf.setframerate(SAMPLE_RATE)
                    wf.writeframes(struct.pack(f"<{len(pcm16)}h", *pcm16.tolist()))
                subprocess.run([adpcmtool, "-a", "-e", "-o", adp_path, wav_path], check=True)
                raw = bytearray(open(adp_path, "rb").read())
            else:
                raw = encode_ym2610_adpcma(pcm16)

            rem = len(raw) & 0xFF
            if rem != 0:
                raw.extend(b"\x80" * (256 - rem))
            if len(raw) < 256:
                raw.extend(b"\x80" * 256)

            start_page = len(vrom) >> 8
            vrom.extend(raw)
            stop_page = (len(vrom) >> 8) - 1
            inc_lines.extend([
                f"        .equ SFX_{name}_CH,        {ch}",
                f"        .equ SFX_{name}_BIT,       {1 << ch}",
                f"        .equ SFX_{name}_START_LSB, 0x{start_page & 0xFF:02x}",
                f"        .equ SFX_{name}_START_MSB, 0x{(start_page >> 8) & 0xFF:02x}",
                f"        .equ SFX_{name}_STOP_LSB,  0x{stop_page & 0xFF:02x}",
                f"        .equ SFX_{name}_STOP_MSB,  0x{(stop_page >> 8) & 0xFF:02x}",
                "",
            ])

    if len(vrom) > vrom_size:
        raise ValueError(f"ADPCM-A data ({len(vrom)} B) exceeds PCM bank ({vrom_size} B)")
    used_bytes = len(vrom)
    vrom.extend(b"\x80" * (vrom_size - used_bytes))
    os.makedirs(os.path.dirname(vrom_out), exist_ok=True)
    os.makedirs(os.path.dirname(inc_out), exist_ok=True)
    with open(vrom_out, "wb") as f:
        f.write(vrom)
    with open(inc_out, "w", encoding="utf-8") as f:
        f.write("\n".join(inc_lines))
    print(f"[build_screens_audio] Packed {len(SFX_SPECS)} ADPCM-A SFX ({used_bytes} B) -> {vrom_out}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Build 4:3 screens, How-To-Play overlays & YM2610 PCM.")
    parser.add_argument("--assets-dir", default="assets_raw")
    parser.add_argument("--norm-dir", required=True)
    parser.add_argument("--base-manifest", required=True)
    parser.add_argument("--out-manifest", required=True)
    parser.add_argument("--adpcmtool", default="/usr/bin/adpcmtool.py")
    parser.add_argument("--vrom-out", required=True)
    parser.add_argument("--inc-out", required=True)
    parser.add_argument("--vrom-size", type=lambda x: int(x, 0), default=0x080000)
    args = parser.parse_args()

    os.makedirs(args.norm_dir, exist_ok=True)
    build_screen_manifest(args.assets_dir, args.norm_dir, args.base_manifest, args.out_manifest)
    build_vrom_and_inc(args.adpcmtool, args.vrom_out, args.inc_out, args.vrom_size)


if __name__ == "__main__":
    main()
