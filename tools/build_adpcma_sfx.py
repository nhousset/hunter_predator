#!/usr/bin/env python3
"""build_adpcma_sfx.py — Bit-accurate Yamaha YM2610 ADPCM-A SFX Synthesizer & Packer (HUNTER.PCM)."""

from __future__ import annotations

import math, os, shutil, struct, subprocess, tempfile, wave
from typing import Callable, List, Tuple
import numpy as np

SAMPLE_RATE = 18500

ADPCMA_STEPS = [
    16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66,
    73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
    337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552,
]
ADPCMA_ADJ = [-1, -1, -1, -1, 2, 5, 7, 9]


def encode_ym2610_adpcma(pcm16: np.ndarray) -> bytearray:
    pred, step_idx = 0, 0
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


def _noise(n: int, seed: int) -> np.ndarray:
    return np.random.default_rng(seed).uniform(-1.0, 1.0, size=n)


def sfx_shot_m16() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.10)
    t = np.linspace(0.0, 0.10, n, endpoint=False)
    return np.clip((0.68 * _noise(n, 101) * np.exp(-t * 58.0) + 0.58 * np.sin(2.0 * math.pi * (250.0 * np.exp(-t * 22.0)) * t)) * np.exp(-t * 42.0), -1.0, 1.0)


def sfx_shot_heavy() -> np.ndarray:
    n = int(SAMPLE_RATE * 0.15)
    t = np.linspace(0.0, 0.15, n, endpoint=False)
    burst = 0.5 + 0.5 * np.sign(np.sin(2.0 * math.pi * 40.0 * t))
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
    print(f"[build_adpcma_sfx] Packed {len(SFX_SPECS)} ADPCM-A SFX ({used_bytes} B) -> {vrom_out}")
