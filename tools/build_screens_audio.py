#!/usr/bin/env python3
"""
build_screens_audio.py — Jalon 5 v1.0.0 (HUNTER PREDATOR / SNK Neo Geo CDZ / NGDevKit)
1) Extracts & cleans TATE Title Screen (224x208, 60 colors across 4 palettes) and
   4 Cutscene Vignettes (192x96 each) into 16x16-aligned CROM slices (manifest_jalon5.json).
2) Synthesizes 8 arcade signature SFX at 18500 Hz, encodes them to YM2610 ADPCM-A
   via NGDevKit adpcmtool.py, packs the 512 KiB V1 ROM, and emits vrom_sfx.inc.
"""

import argparse
import json
import math
import os
import struct
import subprocess
import tempfile
import wave
from typing import Callable, Dict, List, Tuple

import numpy as np
from PIL import Image, ImageEnhance

SAMPLE_RATE = 18500


def crop_resize_rgb(img: Image.Image, box: Tuple[int, int, int, int], w: int, h: int, contrast: float = 1.12) -> Image.Image:
    sub = img.crop(box).convert("RGB")
    if contrast != 1.0:
        sub = ImageEnhance.Contrast(sub).enhance(contrast)
    # Two-step crisp pixel downsample (bilinear anti-jpeg-block -> nearest 16x16 grid)
    mid = sub.resize((w * 2, h * 2), Image.Resampling.BILINEAR)
    out = mid.resize((w, h), Image.Resampling.NEAREST).convert("RGBA")
    arr = np.array(out, dtype=np.uint8)
    # Avoid accidental #FF00FF collision with Neo Geo transparent key
    mag = (arr[:, :, 0] == 255) & (arr[:, :, 1] == 0) & (arr[:, :, 2] == 255)
    arr[mag, 2] = 254
    arr[:, :, 3] = 255
    return Image.fromarray(arr, mode="RGBA")


def save_panel_slices(
    panel_rgba: Image.Image,
    out_dir: str,
    prefix: str,
    slice_widths: List[int],
    pal_slots: List[int],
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
            "name": name,
            "file": fpath,
            "group": f"grp_{prefix}_{pslot}",
            "palette_slot": pslot,
            "logical_w": sw,
            "logical_h": h,
        })
    return entries


def build_screen_manifest(assets_dir: str, norm_dir: str, base_manifest: str, out_manifest: str) -> None:
    with open(base_manifest, "r", encoding="utf-8") as f:
        manifest: List[Dict[str, object]] = json.load(f)

    # 1. TATE Title Screen (224x208 total = Top Logo 224x112 + Bottom Action 224x96)
    title_im = Image.open(os.path.join(assets_dir, "title_screen.jpeg"))
    # Top band: Stormy moon sky + metallic/blood-red HUNTER PREDATOR logo + subtitle
    title_top = crop_resize_rgb(title_im, (124, 28, 1028, 536), 224, 112, contrast=1.18)
    # Bottom band: Dutch, Dillon, Blain firing vs Predator + red lasers (above baked bottom text)
    title_bot = crop_resize_rgb(title_im, (36, 536, 1116, 760), 224, 96, contrast=1.15)

    manifest.extend(save_panel_slices(title_top, norm_dir, "ui_title_top", [64, 64, 64, 32], [160, 160, 160, 161]))
    manifest.extend(save_panel_slices(title_bot, norm_dir, "ui_title_bot", [64, 64, 64, 32], [162, 162, 163, 163]))

    # 2. Four 192x96 Cutscene Vignettes (3 slices x 64x96 each, palettes 164..167)
    cut_sheet = Image.open(os.path.join(assets_dir, "cutscenes.jpeg"))
    end_sheet = Image.open(os.path.join(assets_dir, "end_screen.jpeg"))
    cigar_im = Image.open(os.path.join(assets_dir, "cutscene_cigar.jpeg"))

    # Vignette 0: Huey Insertion Briefing (cutscenes.jpeg top-left panel, inside frame)
    vig_brief = crop_resize_rgb(cut_sheet, (44, 108, 548, 286), 192, 96, contrast=1.15)
    # Vignette 1: Chopper Escape Airborne over Crater (end_screen.jpeg bottom-left panel)
    vig_chop = crop_resize_rgb(end_sheet, (44, 512, 548, 720), 192, 96, contrast=1.15)
    # Vignette 2: Game Over / 00:00 Wrist-Nuke Jungle Blast (end_screen.jpeg top-left panel)
    vig_nuke = crop_resize_rgb(end_sheet, (44, 146, 548, 356), 192, 96, contrast=1.18)
    # Vignette 3: True S-Rank Ending — Dutch Cigar Victory Portrait (cutscene_cigar.jpeg)
    vig_true = crop_resize_rgb(cigar_im, (140, 20, 1204, 680), 192, 96, contrast=1.14)

    manifest.extend(save_panel_slices(vig_brief, norm_dir, "ui_cut_brief", [64, 64, 64], [164, 164, 164]))
    manifest.extend(save_panel_slices(vig_chop,  norm_dir, "ui_cut_chop",  [64, 64, 64], [165, 165, 165]))
    manifest.extend(save_panel_slices(vig_nuke,  norm_dir, "ui_cut_nuke",  [64, 64, 64], [166, 166, 166]))
    manifest.extend(save_panel_slices(vig_true,  norm_dir, "ui_cut_true",  [64, 64, 64], [167, 167, 167]))

    with open(out_manifest, "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)
    print(f"[build_screens_audio] Wrote {len(manifest)} CROM entries -> {out_manifest}")


# ---------------------------------------------------------------------------
# YM2610 ADPCM-A 18.5 kHz Arcade SFX Synthesizer
# ---------------------------------------------------------------------------

def _noise(n: int, seed: int) -> np.ndarray:
    rng = np.random.default_rng(seed)
    return rng.uniform(-1.0, 1.0, size=n)


def sfx_shot_m16() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.11)
    t = np.linspace(0.0, 0.11, n, endpoint=False)
    env = np.exp(-t * 42.0)
    punch = np.sin(2.0 * math.pi * (240.0 * np.exp(-t * 22.0)) * t)
    crack = _noise(n, 101) * np.exp(-t * 55.0)
    return np.clip((0.65 * crack + 0.55 * punch) * env, -1.0, 1.0)


def sfx_shot_heavy() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.16)
    t = np.linspace(0.0, 0.16, n, endpoint=False)
    burst = 0.5 + 0.5 * np.sign(np.sin(2.0 * math.pi * 38.0 * t))
    env = np.exp(-t * 20.0) * (0.4 + 0.6 * burst)
    boom = np.sin(2.0 * math.pi * 135.0 * t)
    grit = _noise(n, 202)
    return np.clip((0.6 * grit + 0.5 * boom) * env, -1.0, 1.0)


def sfx_predator_click() -> np.ndarray:
    # Iconic rapid guttural mandible clicking train
    n = int(SAMPLE_RATE * 0.42)
    out = np.zeros(n, dtype=np.float64)
    click_times = [0.00, 0.045, 0.088, 0.135, 0.185, 0.242, 0.305, 0.365]
    for k, ct in enumerate(click_times):
        i0 = int(ct * SAMPLE_RATE)
        clen = min(int(0.028 * SAMPLE_RATE), n - i0)
        if clen <= 0:
            continue
        tt = np.linspace(0.0, clen / SAMPLE_RATE, clen, endpoint=False)
        f0 = 1350.0 - k * 55.0
        env = np.exp(-tt * 155.0)
        wave_c = np.sin(2.0 * math.pi * f0 * tt) + 0.5 * np.sin(2.0 * math.pi * (f0 * 0.48) * tt)
        out[i0 : i0 + clen] += (0.75 * wave_c + 0.30 * _noise(clen, 300 + k)) * env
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
    sweep = np.sin(2.0 * math.pi * (110.0 + 340.0 * t) * t)
    squelch = np.convolve(_noise(n, 404), np.ones(9) / 9.0, mode="same")
    env = np.sin(math.pi * np.minimum(t / 0.24, 1.0)) * np.exp(-t * 6.5)
    return np.clip((0.75 * squelch + 0.55 * sweep) * env * 1.3, -1.0, 1.0)


def sfx_log_explode() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.48)
    t = np.linspace(0.0, 0.48, n, endpoint=False)
    sub_boom = np.sin(2.0 * math.pi * (95.0 * np.exp(-t * 5.0) + 32.0) * t)
    rumble = np.convolve(_noise(n, 505), np.ones(14) / 14.0, mode="same") * 1.8
    env = np.exp(-t * 6.2)
    return np.clip((0.65 * rumble + 0.65 * sub_boom) * env, -1.0, 1.0)


def sfx_chopper_siren() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.44)
    t = np.linspace(0.0, 0.44, n, endpoint=False)
    freq = 680.0 + 460.0 * np.sin(2.0 * math.pi * 4.5 * t)
    phase = np.cumsum(freq) / SAMPLE_RATE
    siren = 0.6 * np.sign(np.sin(2.0 * math.pi * phase)) + 0.3 * np.sin(4.0 * math.pi * phase)
    rotor = (0.5 + 0.5 * np.sin(2.0 * math.pi * 19.0 * t)) * _noise(n, 606) * 0.25
    return np.clip((siren * 0.72 + rotor) * np.exp(-t * 1.4), -1.0, 1.0)


def sfx_ui_blip() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.09)
    t = np.linspace(0.0, 0.09, n, endpoint=False)
    freq = np.where(t < 0.045, 880.0, 1320.0)
    phase = np.cumsum(freq) / SAMPLE_RATE
    sig = np.sign(np.sin(2.0 * math.pi * phase)) * 0.65
    return np.clip(sig * np.exp(-t * 18.0), -1.0, 1.0)


SFX_SPECS: List[Tuple[str, int, Callable[[], np.ndarray]]] = [
    ("SHOT_M16",       0, sfx_shot_m16),
    ("SHOT_HEAVY",     0, sfx_shot_heavy),
    ("PREDATOR_CLICK", 1, sfx_predator_click),
    ("LASER_LOCK",     2, sfx_laser_lock),
    ("MUD_SWITCH",     3, sfx_mud_switch),
    ("LOG_EXPLODE",    4, sfx_log_explode),
    ("CHOPPER_SIREN",  5, sfx_chopper_siren),
    ("UI_BLIP",        3, sfx_ui_blip),
]


def build_vrom_and_inc(adpcmtool: str, vrom_out: str, inc_out: str, vrom_size: int) -> None:
    vrom = bytearray()
    inc_lines = [
        ";;; Auto-generated by tools/build_screens_audio.py — V1 ADPCM-A sample table",
        "",
    ]

    with tempfile.TemporaryDirectory() as tmpd:
        for name, ch, fn in SFX_SPECS:
            samples = fn()
            pcm16 = np.clip(samples * 30000.0, -32767, 32767).astype(np.int16)
            wav_path = os.path.join(tmpd, f"{name}.wav")
            adp_path = os.path.join(tmpd, f"{name}.adpcma")

            with wave.open(wav_path, "wb") as wf:
                wf.setnchannels(1)
                wf.setsampwidth(2)
                wf.setframerate(SAMPLE_RATE)
                wf.writeframes(struct.pack(f"<{len(pcm16)}h", *pcm16.tolist()))

            subprocess.run([adpcmtool, "-a", "-e", "-o", adp_path, wav_path], check=True)
            raw = bytearray(open(adp_path, "rb").read())
            # Pad each ADPCM-A sample to an exact 256-byte V-ROM page with YM2610 silence (0x80)
            rem = len(raw) & 0xFF
            if rem != 0:
                raw.extend(b"\x80" * (256 - rem))
            if len(raw) < 256:
                raw.extend(b"\x80" * 256)

            start_page = len(vrom) >> 8
            vrom.extend(raw)
            stop_page = (len(vrom) >> 8) - 1

            inc_lines.append(f"        .equ SFX_{name}_CH,        {ch}")
            inc_lines.append(f"        .equ SFX_{name}_BIT,       {1 << ch}")
            inc_lines.append(f"        .equ SFX_{name}_START_LSB, 0x{start_page & 0xFF:02x}")
            inc_lines.append(f"        .equ SFX_{name}_START_MSB, 0x{(start_page >> 8) & 0xFF:02x}")
            inc_lines.append(f"        .equ SFX_{name}_STOP_LSB,  0x{stop_page & 0xFF:02x}")
            inc_lines.append(f"        .equ SFX_{name}_STOP_MSB,  0x{(stop_page >> 8) & 0xFF:02x}")
            inc_lines.append("")

    if len(vrom) > vrom_size:
        raise ValueError(f"ADPCM-A data ({len(vrom)} B) exceeds V1 size ({vrom_size} B)")

    used_bytes = len(vrom)
    vrom.extend(b"\x80" * (vrom_size - used_bytes))

    os.makedirs(os.path.dirname(vrom_out), exist_ok=True)
    os.makedirs(os.path.dirname(inc_out), exist_ok=True)
    with open(vrom_out, "wb") as f:
        f.write(vrom)
    with open(inc_out, "w", encoding="utf-8") as f:
        f.write("\n".join(inc_lines))
    print(f"[build_screens_audio] Packed {len(SFX_SPECS)} ADPCM-A SFX ({used_bytes} B / {vrom_size} B) -> {vrom_out}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Build Jalon 5 Title/Cutscenes manifest & YM2610 V1 ADPCM-A ROM.")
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
