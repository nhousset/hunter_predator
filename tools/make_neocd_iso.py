#!/usr/bin/env python3
"""Pure-Python ISO9660 Level 1 (-N -pad) -> Mixed-Mode RAW MODE1/2352 (.bin + .cue) builder.

Generates exact SNK System ROM recognition files (CPY.TXT, BIB.TXT, ABS.TXT) and
IPL.TXT (CR+LF + 0x1A), authors a strict ISO9660 Level 1 filesystem (sorted uppercase
8.3 unversioned filenames + 150-sector Mode 1 postgap), encodes Track 01 to ECMA-130
RAW MODE1/2352 followed by Track 02..NN Red Book CD-DA audio tracks in one single
hunter_predator.bin + hunter_predator.cue, and self-verifies.
"""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import struct

from iso_to_mode1_2352 import (
    RAW_SECTOR,
    convert_iso_bytes_to_bincue,
    verify_mode1_2352_disc,
)

SECTOR_SIZE = 2048
PAD_SECTORS = 150  # Mandatory 150-sector (2-second) Mode 1 trailing postgap
REC_DATE_7B = bytes([95, 12, 20, 12, 0, 0, 0])  # 1995-12-20 12:00:00 UTC

# Exact SNK System ROM recognition strings (no trailing CRLF so $126000..$1277FF checksum is 0x0000)
EXACT_CPY_TXT = b"Copyright by SNK corporation"
EXACT_BIB_TXT = b"Bibliographiced by SNK corporation"
EXACT_ABS_TXT = b"Abstracted by SNK corporation"
EXACT_IPL_TXT = (
    b"HUNTER.FIX,0,0\r\n"
    b"HUNTER.SPR,0,0\r\n"
    b"HUNTER.Z80,0,0\r\n"
    b"HUNTER.PCM,0,0\r\n"
    b"HUNTER.PRG,0,0\r\n"
    b"\x1a"
)


def u16_both(val: int) -> bytes:
    return struct.pack("<H", val) + struct.pack(">H", val)


def u32_both(val: int) -> bytes:
    return struct.pack("<I", val) + struct.pack(">I", val)


def str_pad(text: str, length: int) -> bytes:
    raw = text.encode("ascii")[:length]
    return raw + (b"\x20" * (length - len(raw)))


def make_dir_record(name_raw: bytes, extent_lba: int, data_len: int, is_dir: bool) -> bytes:
    rec_len = 33 + len(name_raw) + (1 if (len(name_raw) % 2 == 0) else 0)
    flags = 0x02 if is_dir else 0x00
    hdr = bytearray()
    hdr.append(rec_len)
    hdr.append(0)
    hdr += u32_both(extent_lba)
    hdr += u32_both(data_len)
    hdr += REC_DATE_7B
    hdr.append(flags)
    hdr.append(0)
    hdr.append(0)
    hdr += u16_both(1)
    hdr.append(len(name_raw))
    hdr += name_raw
    if len(hdr) < rec_len:
        hdr.append(0)
    assert len(hdr) == rec_len
    return bytes(hdr)


def write_disc_text_files(stage_dir: Path) -> None:
    (stage_dir / "CPY.TXT").write_bytes(EXACT_CPY_TXT)
    (stage_dir / "BIB.TXT").write_bytes(EXACT_BIB_TXT)
    (stage_dir / "ABS.TXT").write_bytes(EXACT_ABS_TXT)
    (stage_dir / "IPL.TXT").write_bytes(EXACT_IPL_TXT)


def build_pvd(total_sectors: int, root_lba: int, root_size: int, path_tbl_size: int,
              l_path_lba: int, m_path_lba: int) -> bytes:
    pvd = bytearray(SECTOR_SIZE)
    pvd[0] = 0x01
    pvd[1:6] = b"CD001"
    pvd[6] = 0x01
    pvd[8:40] = str_pad("NEOGEO CD", 32)
    pvd[40:72] = str_pad("HUNTER_PREDATOR", 32)
    pvd[80:88] = u32_both(total_sectors)
    pvd[120:124] = u16_both(1)
    pvd[124:128] = u16_both(1)
    pvd[128:132] = u16_both(SECTOR_SIZE)
    pvd[132:140] = u32_both(path_tbl_size)
    pvd[140:144] = struct.pack("<I", l_path_lba)
    pvd[148:152] = struct.pack(">I", m_path_lba)
    pvd[156:190] = make_dir_record(b"\x00", root_lba, root_size, is_dir=True)
    pvd[190:318] = str_pad("", 128)
    pvd[318:446] = str_pad("NICOLAS HOUSSET", 128)
    pvd[446:574] = str_pad("NGDEVKIT NEOGEO CD", 128)
    pvd[574:702] = str_pad("HUNTER PREDATOR 4_3 FR", 128)
    pvd[702:739] = str_pad("CPY.TXT", 37)  # ECMA-119 8.4.23 Copyright File Identifier
    pvd[739:776] = str_pad("ABS.TXT", 37)  # ECMA-119 8.4.24 Abstract File Identifier
    pvd[776:813] = str_pad("BIB.TXT", 37)  # ECMA-119 8.4.25 Bibliographic File Identifier
    pvd[813:830] = b"1995122012000000\x00"
    pvd[830:847] = b"1995122012000000\x00"
    pvd[847:864] = b"0000000000000000\x00"
    pvd[864:881] = b"1995122012000000\x00"
    pvd[881] = 0x01
    pvd[883:1395] = b"\x20" * 512
    return bytes(pvd)


def build_bin_and_cue(
    stage_dir: Path,
    out_bin: Path,
    out_cue: Path,
    cdda_manifest: Path | None = None,
) -> None:
    write_disc_text_files(stage_dir)

    disc_names = sorted([
        "ABS.TXT", "BIB.TXT", "CPY.TXT",
        "HUNTER.FIX", "HUNTER.PCM", "HUNTER.PRG", "HUNTER.SPR", "HUNTER.Z80",
        "IPL.TXT",
        "TITLE_E.SYS", "TITLE_J.SYS", "TITLE_U.SYS",
    ])
    payloads: dict[str, bytes] = {}
    for fn in disc_names:
        stem, ext = fn.split(".")
        if not (1 <= len(stem) <= 8 and 1 <= len(ext) <= 3 and fn == fn.upper()):
            raise ValueError(f"Non-ISO9660 Level 1 8.3 uppercase filename: {fn}")
        p = stage_dir / fn
        if not p.is_file():
            raise FileNotFoundError(f"Missing Neo Geo CD asset: {p}")
        payloads[fn] = p.read_bytes()

    l_path_lba, m_path_lba, root_lba = 18, 19, 20
    next_lba = 21
    extents: dict[str, tuple[int, int]] = {}
    for fn in disc_names:
        size = len(payloads[fn])
        sectors = max(1, (size + SECTOR_SIZE - 1) // SECTOR_SIZE)
        extents[fn] = (next_lba, size)
        next_lba += sectors

    total_sectors = next_lba + PAD_SECTORS

    root_sec = bytearray()
    root_sec += make_dir_record(b"\x00", root_lba, SECTOR_SIZE, is_dir=True)
    root_sec += make_dir_record(b"\x01", root_lba, SECTOR_SIZE, is_dir=True)
    for fn in disc_names:
        lba, size = extents[fn]
        root_sec += make_dir_record(fn.encode("ascii"), lba, size, is_dir=False)
    if len(root_sec) > SECTOR_SIZE:
        raise ValueError("Root directory exceeds single 2048-byte sector")
    root_sec += b"\x00" * (SECTOR_SIZE - len(root_sec))

    l_path = struct.pack("<BBIH", 1, 0, root_lba, 1) + b"\x00\x00"
    m_path = struct.pack(">BBIH", 1, 0, root_lba, 1) + b"\x00\x00"

    vdst = bytearray(SECTOR_SIZE)
    vdst[0] = 0xFF
    vdst[1:6] = b"CD001"
    vdst[6] = 0x01

    iso = bytearray(16 * SECTOR_SIZE)
    iso += build_pvd(total_sectors, root_lba, SECTOR_SIZE, len(l_path), l_path_lba, m_path_lba)
    iso += vdst
    iso += l_path + (b"\x00" * (SECTOR_SIZE - len(l_path)))
    iso += m_path + (b"\x00" * (SECTOR_SIZE - len(m_path)))
    iso += root_sec
    for fn in disc_names:
        data = payloads[fn]
        rem = len(data) % SECTOR_SIZE
        pad = (SECTOR_SIZE - rem) if rem else (SECTOR_SIZE if len(data) == 0 else 0)
        iso += data + (b"\x00" * pad)
    iso += b"\x00" * (PAD_SECTORS * SECTOR_SIZE)

    if len(iso) != total_sectors * SECTOR_SIZE:
        raise AssertionError(f"Logical ISO size mismatch: {len(iso)} != {total_sectors * SECTOR_SIZE}")

    audio_tracks: list[dict[str, object]] | None = None
    if cdda_manifest is not None and cdda_manifest.is_file():
        manifest_obj = json.loads(cdda_manifest.read_text(encoding="utf-8"))
        audio_tracks = list(manifest_obj.get("tracks", []))

    data_secs, total_frames = convert_iso_bytes_to_bincue(bytes(iso), out_bin, out_cue, audio_tracks)
    extracted = verify_mode1_2352_disc(out_bin, out_cue)
    for k, v in payloads.items():
        if extracted.get(k) != v:
            raise AssertionError(f"MODE1/2352 roundtrip mismatch on {k}")

    n_audio = len(audio_tracks) if audio_tracks else 0
    print(
        f"[neocd-bincue] Wrote {out_bin} ({total_frames * RAW_SECTOR} B, "
        f"T01={data_secs} MODE1/2352 + {n_audio} CD-DA tracks) + {out_cue.name}"
    )


def main() -> None:
    ap = argparse.ArgumentParser(description="Build SNK Neo Geo CDZ Mixed-Mode RAW MODE1/2352 BIN + CUE.")
    ap.add_argument("--stage-dir", type=Path, required=True)
    ap.add_argument("--cdda-manifest", type=Path, default=None)
    ap.add_argument("--out-bin", type=Path, required=True)
    ap.add_argument("--out-cue", type=Path, required=True)
    args = ap.parse_args()
    build_bin_and_cue(args.stage_dir, args.out_bin, args.out_cue, args.cdda_manifest)


if __name__ == "__main__":
    main()
