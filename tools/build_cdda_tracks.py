#!/usr/bin/env python3
"""Convert music_raw/ audio files to Red Book CD-DA PCM tracks for SNK Neo Geo CDZ.

Scans music_raw/ in alphabetical order (.wav, .mp3, .ogg, .flac):
  - If music_raw/ is empty, synthesizes 2 witness stereo 44.1 kHz .wav tracks (>= 4s)
    so builds succeed out-of-the-box without external files.
  - Decodes every track to 44100 Hz, 16-bit signed little-endian stereo PCM.
  - Trims leading encoder delay and trailing silence for seamless BIOSF_CDDACMD loops,
    applies a 128-sample anti-click micro-fade, enforces the 4-second (300-sector)
    Red Book minimum, and pads to an exact multiple of 2352 bytes (588 stereo samples).
  - Writes raw .pcm payloads, cdda_manifest.json (with 150-sector pregaps), and
    build/generated/cdda_tracks.h consumed by src/sound.c.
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
SAMPLES_PER_SECTOR = 588  # 588 stereo frames * 4 bytes = 2352 bytes
SAMPLE_RATE = 44100
MIN_SECTORS = 300         # 4 seconds Red Book CD-DA minimum track length
PREGAP_SECTORS = 150      # 2 seconds Red Book INDEX 00 transition pregap
AUDIO_EXTS = {".wav", ".mp3", ".ogg", ".flac"}


def generate_witness_wavs(witness_dir: Path) -> list[Path]:
    """Generate 2 clean 44.1 kHz stereo witness .wav loops if music_raw/ is empty."""
    witness_dir.mkdir(parents=True, exist_ok=True)
    specs = [
        ("02_witness_menu.wav", 110.0, (0, 3, 5, 7, 10, 7, 5, 3)),
        ("03_witness_jungle.wav", 146.83, (0, 2, 3, 7, 8, 7, 3, 2)),
    ]
    out_paths: list[Path] = []
    n_frames = 360 * SAMPLES_PER_SECTOR  # 4.8 seconds (> 4s Red Book minimum)
    t = np.arange(n_frames, dtype=np.float64) / SAMPLE_RATE

    for fname, root_hz, notes in specs:
        step = ((t * (len(notes) / 4.8)).astype(np.int32)) % len(notes)
        freqs = root_hz * (2.0 ** (np.take(notes, step) / 12.0))
        phase = 2.0 * math.pi * np.cumsum(freqs) / SAMPLE_RATE
        env = 0.85 - 0.35 * ((t * (len(notes) / 4.8)) % 1.0)
        pulse = np.sin(phase) * 0.65 + np.sin(2.0 * phase) * 0.25
        left = np.clip(pulse * env * 9000.0, -32000.0, 32000.0).astype("<i2")
        right = np.clip(np.roll(pulse, 180) * env * 9000.0, -32000.0, 32000.0).astype("<i2")
        stereo = np.column_stack((left, right))

        wav_path = witness_dir / fname
        with wave.open(str(wav_path), "wb") as wf:
            wf.setnchannels(2)
            wf.setsampwidth(2)
            wf.setframerate(SAMPLE_RATE)
            wf.writeframes(stereo.tobytes())
        out_paths.append(wav_path)
    return out_paths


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
        proc = subprocess.run(cmd, capture_output=True, check=True)
        raw = proc.stdout
    elif src.suffix.lower() == ".wav":
        with wave.open(str(src), "rb") as wf:
            if wf.getframerate() != SAMPLE_RATE or wf.getsampwidth() != 2:
                raise RuntimeError(f"{src}: ffmpeg required to resample non-44.1kHz/16-bit WAV")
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

    # Trim up to 45 ms of leading MP3/codec padding silence (threshold <= 24)
    active_lead = np.flatnonzero(peaks > 24)
    start_idx = int(min(active_lead[0], 2048)) if active_lead.size > 0 else 0

    # Trim trailing dead air / silence (threshold <= 48 ~= -56 dBFS) for clean looping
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

    # Anti-click 128-sample (~2.9 ms) linear micro-fade at loop boundaries
    fade_n = min(128, trimmed.shape[0] // 8)
    if fade_n > 1:
        ramp_in = np.linspace(0.0, 1.0, fade_n, dtype=np.float32)[:, None]
        ramp_out = np.linspace(1.0, 0.0, fade_n, dtype=np.float32)[:, None]
        trimmed[:fade_n] = np.round(trimmed[:fade_n].astype(np.float32) * ramp_in).astype("<i2")
        trimmed[-fade_n:] = np.round(trimmed[-fade_n:].astype(np.float32) * ramp_out).astype("<i2")

    rem = trimmed.shape[0] % SAMPLES_PER_SECTOR
    if rem != 0:
        pad = np.zeros((SAMPLES_PER_SECTOR - rem, 2), dtype="<i2")
        trimmed = np.vstack((trimmed, pad))

    pcm_bytes = trimmed.astype("<i2", copy=False).tobytes()
    assert len(pcm_bytes) % RAW_SECTOR_BYTES == 0
    return pcm_bytes, len(pcm_bytes) // RAW_SECTOR_BYTES, trimmed_ms


def write_cdda_header(out_header: Path, track_count: int, sources: list[str]) -> None:
    """Emit build/generated/cdda_tracks.h mapping gameplay phases to CD-DA tracks."""
    t_menu = 2
    t_jungle = 3 if track_count >= 2 else t_menu
    t_night = 4 if track_count >= 3 else t_jungle
    t_boss = 5 if track_count >= 4 else t_night

    comments = "\n".join(f" *   TRACK {i + 2:02d} AUDIO : {src}" for i, src in enumerate(sources))
    text = (
        "/* Auto-generated by tools/build_cdda_tracks.py — DO NOT EDIT */\n"
        "#ifndef HUNTER_CDDA_TRACKS_H\n"
        "#define HUNTER_CDDA_TRACKS_H\n\n"
        "/*\n"
        " * Red Book CD-DA Audio Tracks (44.1 kHz, 16-bit signed LE stereo):\n"
        f"{comments}\n"
        " */\n"
        f"#define CDDA_TRACK_COUNT  {track_count}u\n"
        f"#define CDDA_TRK_MENU     {t_menu}u\n"
        f"#define CDDA_TRK_JUNGLE   {t_jungle}u\n"
        f"#define CDDA_TRK_NIGHT    {t_night}u\n"
        f"#define CDDA_TRK_BOSS     {t_boss}u\n\n"
        "#endif /* HUNTER_CDDA_TRACKS_H */\n"
    )
    out_header.parent.mkdir(parents=True, exist_ok=True)
    out_header.write_text(text, encoding="utf-8")


def main() -> None:
    ap = argparse.ArgumentParser(description="Convert music_raw/ into Neo Geo CDZ CD-DA tracks.")
    ap.add_argument("--music-dir", type=Path, default=Path("music_raw"))
    ap.add_argument("--out-dir", type=Path, required=True)
    ap.add_argument("--out-manifest", type=Path, required=True)
    ap.add_argument("--out-header", type=Path, required=True)
    args = ap.parse_args()

    args.out_dir.mkdir(parents=True, exist_ok=True)
    sources: list[Path] = []
    if args.music_dir.is_dir():
        sources = sorted(
            (p for p in args.music_dir.iterdir() if p.is_file() and p.suffix.lower() in AUDIO_EXTS),
            key=lambda p: p.name.lower(),
        )

    is_witness = False
    if not sources:
        is_witness = True
        sources = generate_witness_wavs(args.out_dir / "witness_wav")

    if len(sources) > 98:
        sources = sources[:98]  # Red Book CD maximum 99 tracks total (Track 01 = Data)

    manifest_tracks: list[dict[str, object]] = []
    total_sectors = 0
    for idx, src_path in enumerate(sources):
        trk_no = idx + 2
        samples = decode_to_s16le_stereo(src_path)
        pcm_bytes, sectors, trimmed_ms = trim_and_align_cdda(samples)
        pcm_out = args.out_dir / f"track_{trk_no:02d}.pcm"
        pcm_out.write_bytes(pcm_bytes)
        total_sectors += PREGAP_SECTORS + sectors
        manifest_tracks.append({
            "track_number": trk_no,
            "source": src_path.name,
            "witness": is_witness,
            "pcm_path": str(pcm_out),
            "pregap_sectors": PREGAP_SECTORS,
            "audio_sectors": sectors,
            "bytes": len(pcm_bytes),
            "trimmed_ms": trimmed_ms,
        })

    args.out_manifest.parent.mkdir(parents=True, exist_ok=True)
    args.out_manifest.write_text(
        json.dumps({"tracks": manifest_tracks}, indent=2),
        encoding="utf-8",
    )
    write_cdda_header(args.out_header, len(manifest_tracks), [p.name for p in sources])

    summary = ", ".join(
        f"T{t['track_number']:02d}={t['source']} ({t['audio_sectors']}s, -{t['trimmed_ms']}ms)"
        for t in manifest_tracks
    )
    print(f"[cdda-tracks] {len(manifest_tracks)} tracks ({total_sectors * RAW_SECTOR_BYTES} B): {summary}")


if __name__ == "__main__":
    main()
