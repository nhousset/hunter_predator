#!/usr/bin/env python3
"""Convert music_raw/ 7 audio tracks (02_menu..08_roulette) to Red Book CD-DA PCM for Neo Geo CD.

Dynamically maps all 7 gameplay/UI roles from music_raw/ (.wav, .mp3, .ogg, .flac):
  - TRACK 02 : 02_menu      (Titre, Comment Jouer, QG, Classement)
  - TRACK 03 : 03_jungle    (Exploration Donjon Jungle 10:00..05:00)
  - TRACK 04 : 04_night / 04_hunt (Traque Nocturne / Escalade Predator)
  - TRACK 05 : 05_boss      (Duel Elder Predator & Sprint Extraction Huey)
  - TRACK 06 : 06_victory   (Victoire Dutch au Cigare & Boucle +1)
  - TRACK 07 : 07_pause     (Pause Tactique START — AMELIORATIONS RECOLTEES)
  - TRACK 08 : 08_roulette  (Tirage au Sort / Roulette de Palier & Capsule Dorée)

If any of the 7 tracks is missing in music_raw/, synthesizes a clean 44.1 kHz stereo witness .wav
(>= 4.8s) for that missing slot so Mixed-Mode builds always contain all 7 CD-DA tracks.
"""

from __future__ import annotations

import argparse
import json
import math
from pathlib import Path
import shutil
import subprocess
import wave
import numpy as np

RAW_SECTOR_BYTES = 2352
SAMPLES_PER_SECTOR = 588
SAMPLE_RATE = 44100
MIN_SECTORS = 300
PREGAP_SECTORS = 150
AUDIO_EXTS = {".wav", ".mp3", ".ogg", ".flac"}

ROLE_SPECS = [
    ("MENU",     ("02_menu", "02_"),     110.00, (0, 3, 5, 7, 10, 7, 5, 3)),
    ("JUNGLE",   ("03_jungle", "03_"),   146.83, (0, 2, 3, 7, 8, 7, 3, 2)),
    ("HUNT",     ("04_hunt", "04_night", "04_"), 130.81, (0, 1, 5, 6, 8, 6, 5, 1)),
    ("BOSS",     ("05_boss", "05_"),     98.00,  (0, 3, 6, 7, 10, 9, 6, 3)),
    ("VICTORY",  ("06_victory", "06_"),  196.00, (0, 4, 7, 12, 11, 7, 4, 7)),
    ("PAUSE",    ("07_pause", "07_"),    164.81, (0, 3, 7, 10, 7, 3, 0, -2)),
    ("ROULETTE", ("08_roulette", "08_"), 220.00, (0, 4, 7, 11, 12, 16, 12, 7)),
]


def synthesize_witness_wav(out_wav: Path, root_hz: float, notes: tuple[int, ...]) -> Path:
    """Synthesize a clean 4.8s 44.1 kHz stereo witness .wav loop for a missing track."""
    out_wav.parent.mkdir(parents=True, exist_ok=True)
    n_frames = 360 * SAMPLES_PER_SECTOR
    t = np.arange(n_frames, dtype=np.float64) / SAMPLE_RATE
    step = ((t * (len(notes) / 4.8)).astype(np.int32)) % len(notes)
    freqs = root_hz * (2.0 ** (np.take(notes, step) / 12.0))
    phase = 2.0 * math.pi * np.cumsum(freqs) / SAMPLE_RATE
    env = 0.85 - 0.35 * ((t * (len(notes) / 4.8)) % 1.0)
    pulse = np.sin(phase) * 0.65 + np.sin(2.0 * phase) * 0.25
    left = np.clip(pulse * env * 9000.0, -32000.0, 32000.0).astype("<i2")
    right = np.clip(np.roll(pulse, 180) * env * 9000.0, -32000.0, 32000.0).astype("<i2")
    stereo = np.column_stack((left, right))
    with wave.open(str(out_wav), "wb") as wf:
        wf.setnchannels(2)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        wf.writeframes(stereo.tobytes())
    return out_wav


def resolve_role_sources(music_dir: Path, witness_dir: Path) -> list[tuple[str, Path, bool]]:
    """Match 02_menu..08_roulette in music_dir, synthesizing witness .wavs if any are absent."""
    avail: list[Path] = []
    if music_dir.is_dir():
        avail = sorted(
            (p for p in music_dir.iterdir() if p.is_file() and p.suffix.lower() in AUDIO_EXTS),
            key=lambda p: p.name.lower(),
        )

    used: set[Path] = set()
    resolved: list[tuple[str, Path, bool]] = []
    for idx, (role, prefixes, hz, notes) in enumerate(ROLE_SPECS):
        trk_no = idx + 2
        matched: Path | None = None
        for pref in prefixes:
            for cand in avail:
                if cand not in used and cand.stem.lower().startswith(pref):
                    matched = cand
                    break
            if matched is not None:
                break
        if matched is not None:
            used.add(matched)
            resolved.append((role, matched, False))
        else:
            wpath = synthesize_witness_wav(
                witness_dir / f"{trk_no:02d}_witness_{role.lower()}.wav", hz, notes
            )
            resolved.append((role, wpath, True))
    return resolved


def decode_to_s16le_stereo(src: Path) -> np.ndarray:
    """Decode an audio file to (N, 2) int16 little-endian stereo @ 44100 Hz."""
    ffmpeg = shutil.which("ffmpeg")
    if ffmpeg:
        cmd = [
            ffmpeg, "-nostdin", "-v", "error",
            "-i", str(src),
            "-f", "s16le", "-acodec", "pcm_s16le",
            "-ac", "2", "-ar", str(SAMPLE_RATE),
            "-",
        ]
        raw = subprocess.run(cmd, capture_output=True, check=True).stdout
    elif src.suffix.lower() == ".wav":
        with wave.open(str(src), "rb") as wf:
            if wf.getframerate() != SAMPLE_RATE or wf.getsampwidth() != 2:
                raise RuntimeError(f"{src}: ffmpeg required to resample WAV")
            raw = wf.readframes(wf.getnframes())
            if wf.getnchannels() == 1:
                mono = np.frombuffer(raw, dtype="<i2")
                return np.column_stack((mono, mono)).copy()
    else:
        raise RuntimeError(f"ffmpeg is required to decode {src.name}")

    rem = len(raw) % 4
    if rem:
        raw = raw[: len(raw) - rem]
    if not raw:
        raise ValueError(f"Decoded empty PCM stream from {src}")
    return np.frombuffer(raw, dtype="<i2").reshape(-1, 2).copy()


def trim_and_align_cdda(samples: np.ndarray) -> tuple[bytes, int, int]:
    """Trim encoder lead/tail silence, micro-fade loop edges, and align to 2352B sectors."""
    orig_frames = int(samples.shape[0])
    peaks = np.max(np.abs(samples.astype(np.int32)), axis=1)

    active_lead = np.flatnonzero(peaks > 24)
    start_idx = int(min(active_lead[0], 2048)) if active_lead.size > 0 else 0

    active_tail = np.flatnonzero(peaks > 48)
    if active_tail.size > 0 and int(active_tail[-1]) > start_idx:
        end_idx = min(orig_frames, int(active_tail[-1]) + 256)
    else:
        end_idx = orig_frames

    trimmed = samples[start_idx:end_idx].copy()
    trimmed_ms = int(round(((orig_frames - trimmed.shape[0]) * 1000.0) / SAMPLE_RATE))

    min_frames = MIN_SECTORS * SAMPLES_PER_SECTOR
    if trimmed.shape[0] < min_frames:
        reps = (min_frames + max(1, trimmed.shape[0]) - 1) // max(1, trimmed.shape[0])
        trimmed = np.tile(trimmed, (reps, 1))[:min_frames].copy()

    fade_n = min(128, trimmed.shape[0] // 8)
    if fade_n > 1:
        ramp_in = np.linspace(0.0, 1.0, fade_n, dtype=np.float32)[:, None]
        ramp_out = np.linspace(1.0, 0.0, fade_n, dtype=np.float32)[:, None]
        trimmed[:fade_n] = np.round(trimmed[:fade_n].astype(np.float32) * ramp_in).astype("<i2")
        trimmed[-fade_n:] = np.round(trimmed[-fade_n:].astype(np.float32) * ramp_out).astype("<i2")

    rem = trimmed.shape[0] % SAMPLES_PER_SECTOR
    if rem != 0:
        trimmed = np.vstack((trimmed, np.zeros((SAMPLES_PER_SECTOR - rem, 2), dtype="<i2")))

    pcm_bytes = trimmed.astype("<i2", copy=False).tobytes()
    assert len(pcm_bytes) % RAW_SECTOR_BYTES == 0
    return pcm_bytes, len(pcm_bytes) // RAW_SECTOR_BYTES, trimmed_ms


def write_cdda_header(out_header: Path, resolved: list[tuple[str, Path, bool]]) -> None:
    """Emit build/generated/cdda_tracks.h for all 7 CD-DA tracks (02..08)."""
    comments = "\n".join(
        f" *   TRACK {i + 2:02d} AUDIO ({role:8s}) : {p.name}{' [witness]' if w else ''}"
        for i, (role, p, w) in enumerate(resolved)
    )
    defines = "\n".join(
        f"#define CDDA_TRK_{role:9s} {i + 2}u" for i, (role, _p, _w) in enumerate(resolved)
    )
    text = (
        "/* Auto-generated by tools/build_cdda_tracks.py — DO NOT EDIT */\n"
        "#ifndef HUNTER_CDDA_TRACKS_H\n"
        "#define HUNTER_CDDA_TRACKS_H\n\n"
        "/*\n"
        " * Red Book CD-DA Audio Tracks (44.1 kHz, 16-bit signed LE stereo):\n"
        f"{comments}\n"
        " */\n"
        f"#define CDDA_TRACK_COUNT   {len(resolved)}u\n"
        f"{defines}\n"
        "#define CDDA_TRK_NIGHT     CDDA_TRK_HUNT\n\n"
        "#endif /* HUNTER_CDDA_TRACKS_H */\n"
    )
    out_header.parent.mkdir(parents=True, exist_ok=True)
    out_header.write_text(text, encoding="utf-8")


def cap_long_loops_to_budget(decoded: list[np.ndarray], max_cdda_mb: int) -> None:
    """Keep total 7-track CD-DA payload <= max_cdda_mb (default 94 MiB -> <100 MiB GitHub limit)."""
    if max_cdda_mb <= 0:
        return
    budget_sectors = (max_cdda_mb * 1024 * 1024) // RAW_SECTOR_BYTES - len(decoded) * PREGAP_SECTORS
    sec_counts = [( int(s.shape[0]) + SAMPLES_PER_SECTOR - 1) // SAMPLES_PER_SECTOR for s in decoded]
    if sum(sec_counts) <= budget_sectors:
        return

    # Binary-search per-track cap so short tracks (menu, pause, roulette) stay 100% full length
    lo, hi = MIN_SECTORS, max(sec_counts)
    while lo < hi:
        mid = (lo + hi + 1) // 2
        if sum(min(c, mid) for c in sec_counts) <= budget_sectors:
            lo = mid
        else:
            hi = mid - 1
    cap_frames = lo * SAMPLES_PER_SECTOR
    fade_frames = min(SAMPLE_RATE, cap_frames // 8)
    ramp = (0.5 * (1.0 + np.cos(np.linspace(0.0, math.pi, fade_frames, dtype=np.float32))))[:, None]
    for i, arr in enumerate(decoded):
        if arr.shape[0] > cap_frames:
            clipped = arr[:cap_frames].copy()
            clipped[-fade_frames:] = np.round(clipped[-fade_frames:].astype(np.float32) * ramp).astype("<i2")
            decoded[i] = clipped


def main() -> None:
    ap = argparse.ArgumentParser(description="Convert music_raw/ into 7 Neo Geo CD CD-DA tracks.")
    ap.add_argument("--music-dir", type=Path, default=Path("music_raw"))
    ap.add_argument("--out-dir", type=Path, required=True)
    ap.add_argument("--out-manifest", type=Path, required=True)
    ap.add_argument("--out-header", type=Path, required=True)
    ap.add_argument("--max-cdda-mb", type=int, default=94)
    args = ap.parse_args()

    args.out_dir.mkdir(parents=True, exist_ok=True)
    resolved = resolve_role_sources(args.music_dir, args.out_dir / "witness_wav")
    decoded = [decode_to_s16le_stereo(src_path) for _role, src_path, _w in resolved]
    cap_long_loops_to_budget(decoded, args.max_cdda_mb)

    manifest_tracks: list[dict[str, object]] = []
    total_sectors = 0
    for idx, ((role, src_path, is_witness), samples) in enumerate(zip(resolved, decoded)):
        trk_no = idx + 2
        pcm_bytes, sectors, trimmed_ms = trim_and_align_cdda(samples)
        pcm_out = args.out_dir / f"track_{trk_no:02d}.pcm"
        pcm_out.write_bytes(pcm_bytes)
        total_sectors += PREGAP_SECTORS + sectors
        manifest_tracks.append({
            "track_number": trk_no,
            "role": role,
            "source": src_path.name,
            "witness": is_witness,
            "pcm_path": str(pcm_out),
            "pregap_sectors": PREGAP_SECTORS,
            "audio_sectors": sectors,
            "bytes": len(pcm_bytes),
            "trimmed_ms": trimmed_ms,
        })

    args.out_manifest.parent.mkdir(parents=True, exist_ok=True)
    args.out_manifest.write_text(json.dumps({"tracks": manifest_tracks}, indent=2), encoding="utf-8")
    write_cdda_header(args.out_header, resolved)

    summary = ", ".join(f"T{t['track_number']:02d}={t['source']} ({t['audio_sectors']}s)" for t in manifest_tracks)
    print(f"[cdda-tracks] {len(manifest_tracks)} tracks ({total_sectors * RAW_SECTOR_BYTES} B): {summary}")


if __name__ == "__main__":
    main()
