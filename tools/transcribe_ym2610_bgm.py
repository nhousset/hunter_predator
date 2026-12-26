#!/usr/bin/env python3
"""transcribe_ym2610_bgm.py — Transcribe 7 MP3 tracks into native Neo Geo YM2610 Z80 data.

Analyzes music_raw/02_menu.mp3 .. 08_roulette.mp3 (22.05 kHz mono via ffmpeg) and emits
build/generated/ym2610_bgm_data.inc for sound/z80_driver.s:
  - 10 custom 4-operator YM2610 FM arcade patches (26 B each)
  - 4 FM 4-op voices + 2 SSG voices + 2 dedicated ADPCM-A percussion channels (Ch 4 & Ch 5)
  - Exact per-song YM2610 Timer B hardware tempo (6 sub-ticks per 16th-note step)
"""

from __future__ import annotations

import argparse
from pathlib import Path
import subprocess
from typing import List, Tuple
import numpy as np

SR, HOP = 22050, 256
NOTE_NAMES = ("C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B")

# (role_id, filename, target_steps, (patch_fm1, patch_fm2, patch_fm3, patch_fm4), (bpm_lo, bpm_hi))
SONG_SPECS: List[Tuple[int, str, int, Tuple[int, int, int, int], Tuple[float, float]]] = [
    (1, "02_menu.mp3",     320, (0, 3, 8, 7), (120.0, 172.0)),
    (2, "03_jungle.mp3",   320, (1, 4, 7, 8), (88.0,  135.0)),
    (3, "04_night.mp3",    384, (2, 5, 8, 7), (110.0, 160.0)),
    (4, "05_boss.mp3",     384, (0, 6, 3, 8), (130.0, 175.0)),
    (5, "06_victory.mp3",  320, (1, 3, 9, 7), (98.0,  145.0)),
    (6, "07_pause.mp3",    256, (1, 9, 7, 9), (96.0,  142.0)),
    (7, "08_roulette.mp3", 160, (0, 3, 6, 8), (125.0, 172.0)),
]

# 26-byte 4-op YM2610 FM patches (Op1, Op3, Op2, Op4 order for $30..$80, then $B0 FB/ALG, $B4 L/R/PMS)
FM_PATCHES: List[Tuple[str, List[int]]] = [
    ("0: Slap Synth Bass (ALG 2)",     [0x02,0x01,0x03,0x01, 0x1B,0x1E,0x24,0x0A, 0x5F,0x5F,0x5F,0x5F, 0x11,0x0F,0x14,0x0A, 0x05,0x04,0x06,0x02, 0x3A,0x3A,0x4A,0x2A, 0x32,0xC0]),
    ("1: Jungle Sub Bass (ALG 0)",     [0x01,0x01,0x02,0x01, 0x24,0x1D,0x22,0x09, 0x5F,0x5E,0x5F,0x5E, 0x12,0x0E,0x10,0x08, 0x04,0x03,0x04,0x02, 0x38,0x28,0x38,0x29, 0x28,0xC0]),
    ("2: Predator Dark Bass (ALG 2)",  [0x12,0x02,0x31,0x01, 0x17,0x1A,0x20,0x0A, 0x5F,0x5F,0x5F,0x5F, 0x0E,0x0C,0x11,0x08, 0x04,0x04,0x05,0x02, 0x2A,0x2A,0x3A,0x2A, 0x3A,0xC0]),
    ("3: Heroic SNK Brass (ALG 4)",    [0x11,0x61,0x11,0x51, 0x16,0x18,0x10,0x0E, 0x5C,0x5B,0x5D,0x5D, 0x09,0x0A,0x06,0x06, 0x02,0x02,0x01,0x01, 0x28,0x28,0x18,0x18, 0x2C,0xC2]),
    ("4: Jungle Marimba/Flute (ALG 4)",[0x04,0x02,0x01,0x01, 0x19,0x1F,0x0F,0x10, 0x5F,0x5A,0x5F,0x5C, 0x16,0x0B,0x0D,0x07, 0x08,0x03,0x05,0x02, 0x4A,0x28,0x39,0x29, 0x24,0xC2]),
    ("5: Night Sci-Fi Lead (ALG 3)",   [0x22,0x51,0x11,0x01, 0x1A,0x17,0x16,0x0B, 0x5E,0x5D,0x5E,0x5E, 0x0B,0x09,0x0A,0x06, 0x03,0x02,0x03,0x01, 0x28,0x28,0x28,0x19, 0x33,0xC3]),
    ("6: Overdriven FM Guitar (ALG 1)",[0x12,0x01,0x53,0x01, 0x14,0x12,0x19,0x0B, 0x5F,0x5F,0x5F,0x5F, 0x0A,0x08,0x0C,0x06, 0x02,0x02,0x03,0x01, 0x19,0x19,0x29,0x19, 0x39,0xC2]),
    ("7: Warm Stereo Strings (ALG 4)", [0x11,0x61,0x21,0x51, 0x1E,0x1F,0x16,0x15, 0x55,0x54,0x56,0x55, 0x06,0x06,0x04,0x04, 0x01,0x01,0x01,0x01, 0x16,0x16,0x16,0x16, 0x1C,0xC2]),
    ("8: Rhythmic Clav Stab (ALG 5)",  [0x03,0x12,0x51,0x01, 0x16,0x19,0x17,0x15, 0x5F,0x5F,0x5F,0x5F, 0x10,0x0E,0x0D,0x0C, 0x05,0x04,0x04,0x03, 0x39,0x39,0x29,0x29, 0x2D,0xC0]),
    ("9: Crystal FM E.Piano (ALG 4)",  [0x07,0x01,0x11,0x51, 0x1D,0x20,0x14,0x12, 0x5F,0x5E,0x5F,0x5E, 0x14,0x0B,0x0E,0x09, 0x06,0x03,0x04,0x02, 0x49,0x28,0x38,0x28, 0x14,0xC1]),
]


def decode_mp3_mono(path: Path) -> np.ndarray:
    raw = subprocess.check_output(["ffmpeg", "-v", "error", "-i", str(path), "-ac", "1", "-ar", str(SR), "-f", "s16le", "-"])
    pcm = np.frombuffer(raw, dtype=np.int16).astype(np.float32) / 32768.0
    return pcm / max(float(np.max(np.abs(pcm))) if len(pcm) else 1.0, 1e-4)


def detect_bpm_and_phase(pcm: np.ndarray, bpm_lo: float, bpm_hi: float) -> Tuple[float, float]:
    win = np.hanning(1024).astype(np.float32)
    nf = max(1, (len(pcm) - 1024) // HOP)
    mag = np.abs(np.fft.rfft(pcm[np.arange(1024)[None, :] + np.arange(nf)[:, None] * HOP] * win[None, :], axis=1))
    freqs = np.fft.rfftfreq(1024, 1.0 / SR)
    fl = np.maximum(0.0, np.diff(np.sum(mag[:, (freqs >= 40.0) & (freqs <= 160.0)], axis=1), prepend=0.0))
    fh = np.maximum(0.0, np.diff(np.sum(mag[:, (freqs > 160.0) & (freqs <= 4500.0)], axis=1), prepend=0.0))
    env = (fl / (np.mean(fl) + 1e-5)) + 0.7 * (fh / (np.mean(fh) + 1e-5))
    env = np.maximum(0.0, env - np.convolve(env, np.ones(32) / 32.0, mode="same"))

    fps = SR / float(HOP)
    ac_n = min(len(env), int(fps * 45.0))
    seg = env[:ac_n]
    best_bpm, best_sc = 0.5 * (bpm_lo + bpm_hi), -1.0
    for cand in np.linspace(bpm_lo, bpm_hi, 105):
        li = int(round(fps * 60.0 / cand))
        if 4 <= li < ac_n // 3:
            sc = float(np.dot(seg[:-li], seg[li:])) / (ac_n - li)
            if 2 * li < ac_n:
                sc += 0.55 * float(np.dot(seg[: -2 * li], seg[2 * li :])) / (ac_n - 2 * li)
            if sc > best_sc:
                best_sc, best_bpm = sc, float(cand)

    bf = fps * 60.0 / best_bpm
    best_ph, best_psc = 0.0, -1.0
    for p in range(max(8, int(round(bf)))):
        beats = np.round(p + np.arange(0, min(128, int((len(env) - p - 2) / bf))) * bf).astype(int)
        beats = beats[beats < len(env)]
        psc = float(np.sum(env[beats])) if len(beats) else 0.0
        if psc > best_psc:
            best_psc, best_ph = psc, p * (HOP / float(SR))
    return best_bpm, best_ph


def pick_best_window(pcm: np.ndarray, phase_s: float, step_s: float, n_steps: int) -> float:
    bar_s, total_s, span_s = step_s * 16.0, len(pcm) / float(SR), n_steps * step_s
    if phase_s + span_s + 0.25 >= total_s:
        return max(0.0, min(phase_s, max(0.0, total_s - span_s - 0.05)))
    best_t0, best_e, k = phase_s, -1.0, 0
    while phase_s + k * bar_s + span_s + 0.25 < total_s:
        t0 = phase_s + k * bar_s
        chunk = pcm[int(t0 * SR) : int((t0 + span_s) * SR) : 8]
        sc = float(np.sqrt(np.mean(chunk * chunk))) + 0.8 * float(np.std(np.abs(chunk)))
        if sc > best_e:
            best_e, best_t0 = sc, t0
        k += 2
    return best_t0


def build_harmonic_templates(n_fft: int) -> Tuple[np.ndarray, np.ndarray]:
    freqs = np.fft.rfftfreq(n_fft, 1.0 / SR)
    df = SR / float(n_fft)
    tmpl = np.zeros((72, len(freqs)), dtype=np.float32)
    for idx in range(72):
        midi = idx + 24
        f0 = 440.0 * (2.0 ** ((midi - 69) / 12.0))
        weights = (1.0, 0.72, 0.45, 0.25) if midi < 52 else (1.0, 0.50, 0.25)
        for h_i, w in enumerate(weights, start=1):
            bi = int(round((f0 * h_i) / df))
            if 1 <= bi < len(freqs) - 1:
                tmpl[idx, bi - 1 : bi + 2] += w * np.array([0.35, 1.0, 0.35], dtype=np.float32)
    return tmpl, freqs


def choose_scale_and_chords(sal: np.ndarray) -> Tuple[int, np.ndarray, List[Tuple[int, int, int]]]:
    chroma = np.array([float(np.sum(sal[:, pc::12])) for pc in range(12)], dtype=np.float64)
    chroma /= max(float(np.max(chroma)), 1e-6)
    pats = ((0, 2, 3, 5, 7, 8, 10), (0, 2, 3, 5, 7, 9, 10), (0, 2, 4, 5, 7, 9, 11), (0, 2, 3, 5, 7, 8, 11))
    best_root, best_mask, best_sc = 0, np.ones(12, dtype=np.float32), -1.0
    for root in range(12):
        for pat in pats:
            pcs = [(root + d) % 12 for d in pat]
            sc = sum(chroma[p] for p in pcs) + 0.32 * chroma[root] + 0.15 * chroma[(root + 7) % 12]
            if sc > best_sc:
                best_sc, best_root = sc, root
                m = np.full(12, 0.42, dtype=np.float32)
                for p in pcs:
                    m[p] = 1.0
                m[root], m[(root + 7) % 12] = 1.12, 1.06
                best_mask = m

    triads = [(r, (r + t) % 12, (r + 7) % 12, float(best_mask[r] + 0.85 * best_mask[(r + t) % 12] + 0.9 * best_mask[(r + 7) % 12]) / 2.75) for r in range(12) for t in (3, 4)]
    n_steps = sal.shape[0]
    chords: List[Tuple[int, int, int]] = []
    for hb in range(0, n_steps, 8):
        blk = sal[hb : min(n_steps, hb + 8), 12:60]
        lch = [float(np.sum(blk[:, pc::12])) for pc in range(12)]
        p1, p2, p3, _ = max(triads, key=lambda tr: (1.15 * lch[tr[0]] + 0.90 * lch[tr[1]] + 0.95 * lch[tr[2]]) * tr[3])
        chords.extend([(p1, p2, p3)] * min(8, n_steps - hb))
    return best_root, best_mask, chords


def transcribe_song(pcm: np.ndarray, target_steps: int, bpm_range: Tuple[float, float]) -> Tuple[int, float, int, List[Tuple[int, int, int, int, int, int, int]]]:
    raw_bpm, phase_s = detect_bpm_and_phase(pcm, bpm_range[0], bpm_range[1])
    ticks = max(18, min(140, int(round((60.0 / (raw_bpm * 24.0)) / 0.000288))))
    clkb, exact_bpm = 256 - ticks, 60.0 / (ticks * 0.000288 * 24.0)
    step_s = 60.0 / (exact_bpm * 4.0)

    n_steps = target_steps
    while n_steps > 64 and n_steps * step_s > (len(pcm) / float(SR)) - 0.2:
        n_steps -= 32
    t0 = pick_best_window(pcm, phase_s, step_s, n_steps)

    n_fft = 4096
    win = np.hanning(n_fft).astype(np.float32)
    tmpl, freqs = build_harmonic_templates(n_fft)
    step_samp = max(256, int(round(step_s * SR)))
    n_sh = min(1024, step_samp // 2)
    w_sh = np.hanning(n_sh).astype(np.float32)
    f_sh = np.fft.rfftfreq(n_sh, 1.0 / SR)
    m_sub, m_tom = (f_sh >= 38.0) & (f_sh <= 145.0), (f_sh > 145.0) & (f_sh <= 295.0)
    m_snr, m_hat = (f_sh >= 250.0) & (f_sh <= 2800.0), (f_sh >= 4600.0) & (f_sh <= 10200.0)

    sal = np.zeros((n_steps, 72), dtype=np.float32)
    e_sub, e_tom, e_snr, e_hat, e_tail = [np.zeros(n_steps, dtype=np.float32) for _ in range(5)]
    e_arp, e_bass, e_lead = [np.zeros(n_steps, dtype=np.float32) for _ in range(3)]

    for s in range(n_steps):
        c0 = int(round((t0 + s * step_s) * SR))
        p0 = max(0, min(len(pcm) - n_fft, c0 + step_samp // 3 - n_fft // 2))
        spec = np.abs(np.fft.rfft(pcm[p0 : p0 + n_fft] * win)).astype(np.float32)
        sal[s] = tmpl @ spec
        e_bass[s] = float(np.sum(spec[(freqs >= 45.0) & (freqs <= 260.0)]))
        e_lead[s] = float(np.sum(spec[(freqs >= 240.0) & (freqs <= 2400.0)]))
        e_arp[s] = float(np.sum(spec[(freqs >= 900.0) & (freqs <= 5200.0)]))
        a0 = max(0, min(len(pcm) - n_sh, c0))
        b0 = max(0, min(len(pcm) - n_sh, c0 + step_samp // 2))
        sp_a = np.abs(np.fft.rfft(pcm[a0 : a0 + n_sh] * w_sh)).astype(np.float32)
        sp_b = np.abs(np.fft.rfft(pcm[b0 : b0 + n_sh] * w_sh)).astype(np.float32)
        e_sub[s], e_tom[s] = float(np.sum(sp_a[m_sub])), float(np.sum(sp_a[m_tom]))
        e_snr[s], e_hat[s], e_tail[s] = float(np.sum(sp_a[m_snr])), float(np.sum(sp_a[m_hat])), float(np.sum(sp_b[m_hat]))

    root_pc, scale_w, chords = choose_scale_and_chords(sal)
    for idx in range(72):
        sal[:, idx] *= scale_w[idx % 12]

    d_sub = np.maximum(0.0, e_sub - 0.62 * np.roll(e_sub, 1))
    d_tom = np.maximum(0.0, e_tom - 0.68 * np.roll(e_tom, 1))
    d_snr = np.maximum(0.0, e_snr - 0.65 * np.roll(e_snr, 1))
    d_hat = np.maximum(0.0, e_hat - 0.55 * np.roll(e_hat, 1))
    th_k, th_t, th_s, th_h = float(np.percentile(d_sub, 66)), float(np.percentile(d_tom, 84)), float(np.percentile(d_snr, 74)), float(np.percentile(d_hat, 48))
    th_b, th_l, th_a = float(np.percentile(e_bass, 18)), float(np.percentile(e_lead, 22)), float(np.percentile(e_arp, 30))

    steps_out: List[Tuple[int, int, int, int, int, int, int]] = []
    pb, pl, pc_prev, ph, lh, ch = -1, -1, -1, -1, 0, 0

    for s in range(n_steps):
        cr, ct, cf = chords[s]
        cpcs = {cr, ct, cf}

        bs = sal[s, 4:30].copy()
        for k in range(len(bs)):
            pc = (k + 4) % 12
            bs[k] *= 1.32 if pc == cr else (1.15 if pc in cpcs else 1.0)
        bi = int(np.argmax(bs)) + 4
        b_on = (s % 4 == 0) or (d_sub[s] > th_k * 0.85) or (bi != pb and e_bass[s] > th_b * 1.3)
        if e_bass[s] < th_b:
            fm1, pb = 0x00, -1
        elif not b_on and bi == pb:
            fm1 = 0x7F
        else:
            fm1 = (bi + 1) | (0x80 if ((s % 2 == 1) or d_sub[(s + 1) % n_steps] > th_k) else 0x00)
            pb = bi

        ls = sal[s, 33:63].copy()
        for k in range(len(ls)):
            ik = k + 33
            if pb >= 0 and (ik % 12) == (pb % 12):
                ls[k] *= 0.88
            if (ik % 12) in cpcs:
                ls[k] *= 1.14
            if pl >= 0:
                ls[k] *= 0.78 if abs(ik - pl) > 9 else (1.08 if abs(ik - pl) <= 4 else 1.0)
        li = int(np.argmax(ls)) + 33
        lf = e_lead[s] > 1.16 * e_lead[(s - 1) % n_steps]
        if e_lead[s] < th_l:
            fm2, pl, lh = 0x00, -1, 0
        elif li == pl and not lf and lh < 6 and (s % 16 != 0):
            fm2, lh = 0x7F, lh + 1
        else:
            stac = 0x80 if (e_lead[(s + 1) % n_steps] < th_l * 1.05 or (s % 2 == 1 and lf)) else 0x00
            fm2, pl, lh = (li + 1) | stac, li, 1

        cs = sal[s, 24:52].copy()
        for k in range(len(cs)):
            ik = k + 24
            if pl >= 0 and (ik % 12) == (pl % 12):
                cs[k] *= 0.35
            if (ik % 12) in cpcs:
                cs[k] *= 1.20
        ci = int(np.argmax(cs)) + 24
        if e_lead[s] < th_l * 1.05:
            fm3, pc_prev, ch = 0x00, -1, 0
        elif ((s % 2 == 1 and pc_prev >= 0) or ci == pc_prev) and ch < 4:
            fm3, ch = 0x7F, ch + 1
        else:
            fm3, pc_prev, ch = ci + 1, ci, 1

        hpc = ct if (pl < 0 or (pl % 12) != ct) else cf
        hi = 24 + hpc + (12 if hpc < 5 else 0)
        if s % 8 == 0:
            fm4, ph = hi + 1, hi
        elif s % 4 == 2 and d_snr[s] > th_s:
            fm4 = (hi + 1) | 0x80
        elif ph == hi and (s % 8) < 6:
            fm4 = 0x7F
        else:
            fm4 = 0x00

        if e_arp[s] >= th_a or (s % 4 == 0):
            p_lo = ct if (s & 1) else cr
            aa = 36 + p_lo + (12 if p_lo < 4 else 0)
            ab = 36 + cf + (12 if cf <= cr else 0)
            ssg1 = min(72, aa + 1)
            ssg2 = min(72, ab + 1) if (s % 2 == 0) else 0x00
        else:
            ssg1, ssg2 = 0x00, 0x00

        low_d = 1 if (d_sub[s] >= th_k or (s % 16 == 0 and e_sub[s] > th_k * 0.6)) else (2 if (d_tom[s] >= th_t and e_tom[s] > e_sub[s] * 0.85) else 0)
        if s % 64 == 0 and (d_hat[s] >= th_h * 0.8 or d_snr[s] >= th_s * 0.8):
            high_d = 4
        elif d_snr[s] >= th_s and (s % 4 == 2 or d_snr[s] >= th_s * 1.30):
            high_d = 1
        elif d_hat[s] >= th_h:
            high_d = 3 if (e_tail[s] > e_hat[s] * 0.78 and s % 2 == 1) else 2
        else:
            high_d = 0
        steps_out.append((fm1, fm2, fm3, fm4, ssg1, ssg2, (low_d & 0x0F) | ((high_d & 0x0F) << 4)))

    return clkb, exact_bpm, root_pc, steps_out


def emit_tables(lines: List[str]) -> None:
    msb_v, lsb_v, ssg_l, ssg_h = [0], [0], [0], [0]
    for idx in range(1, 73):
        midi = idx + 23
        freq = 440.0 * (2.0 ** ((midi - 69) / 12.0))
        blk = max(0, min(7, (midi - 24) // 12))
        fnum = max(1, min(2047, int(round(freq * 144.0 * (2.0 ** (20 - blk)) / 8_000_000.0))))
        msb_v.append(((blk & 7) << 3) | ((fnum >> 8) & 7))
        lsb_v.append(fnum & 0xFF)
        tp = max(16, min(4095, int(round(125_000.0 / freq))))
        ssg_l.append(tp & 0xFF)
        ssg_h.append((tp >> 8) & 0x0F)

    for label, arr in (("fm_fnum_msb", msb_v), ("fm_fnum_lsb", lsb_v), ("ssg_per_lsb", ssg_l), ("ssg_per_msb", ssg_h)):
        lines.append(f"{label}:")
        for i in range(0, len(arr), 16):
            lines.append("        .db " + ",".join(f"0x{v:02X}" for v in arr[i : i + 16]))
    lines.append("\nfm_patch_table:")
    for desc, pbytes in FM_PATCHES:
        if len(pbytes) != 26:
            raise AssertionError(f"Patch {desc} has {len(pbytes)} B != 26")
        lines.append(f"        ; {desc}")
        lines.append("        .db " + ",".join(f"0x{b:02X}" for b in pbytes[:16]))
        lines.append("        .db " + ",".join(f"0x{b:02X}" for b in pbytes[16:]))
    lines.append("")


def main() -> None:
    ap = argparse.ArgumentParser(description="Transcribe 7 MP3s into native YM2610 Z80 assembly data.")
    ap.add_argument("--music-dir", type=Path, default=Path("music_raw"))
    ap.add_argument("--out-inc", type=Path, required=True)
    args = ap.parse_args()

    lines: List[str] = [";;; Auto-generated YM2610 Native BGM Data (7 transcribed MP3 themes)", ""]
    emit_tables(lines)
    headers, blocks, total_bytes = ["bgm_song_table:"], [], 0

    for role_id, fname, target_steps, patches, bpm_rng in SONG_SPECS:
        pcm = decode_mp3_mono(args.music_dir / fname)
        clkb, exact_bpm, root_pc, steps = transcribe_song(pcm, target_steps, bpm_rng)
        n_steps = len(steps)
        total_bytes += n_steps * 7
        act_fm2 = sum(1 for st in steps if st[1] not in (0, 0x7F))
        act_drm = sum(1 for st in steps if st[6] != 0)
        if act_fm2 < 16 or act_drm < 16:
            raise AssertionError(f"{fname}: sparse transcription (fm2={act_fm2}, drums={act_drm})")
        lbl = f"bgm_track_{role_id}_data"
        p1, p2, p3, p4 = patches
        headers.append(f"        .db 0x{clkb:02X}, 0x{n_steps & 0xFF:02X}, 0x{(n_steps >> 8) & 0xFF:02X}, {p1}, {p2}, {p3}, {p4}, 0x00")
        headers.append(f"        .dw {lbl}")
        blocks.append(f";;; Role {role_id}: {fname} ({exact_bpm:.1f} BPM, Key {NOTE_NAMES[root_pc]}, {n_steps} steps)")
        blocks.append(f"{lbl}:")
        blocks.extend("        .db " + ",".join(f"0x{b:02X}" for b in st) for st in steps)
        blocks.append("")
        print(f"[ym2610-bgm] Track {role_id} ({fname:15s}): {exact_bpm:5.1f} BPM (CLKB=0x{clkb:02X}), Key={NOTE_NAMES[root_pc]:2s}, {n_steps:3d} steps ({n_steps * 7:4d} B)")

    if total_bytes > 24576:
        raise ValueError(f"YM2610 BGM data ({total_bytes} B) exceeds 24 KiB Z80 RAM budget")
    lines.extend(headers + [""] + blocks)
    args.out_inc.parent.mkdir(parents=True, exist_ok=True)
    args.out_inc.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"[ym2610-bgm] Wrote {args.out_inc} ({total_bytes} B across {len(SONG_SPECS)} YM2610 songs)")


if __name__ == "__main__":
    main()
