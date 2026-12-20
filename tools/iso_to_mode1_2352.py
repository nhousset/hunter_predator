#!/usr/bin/env python3
"""ECMA-130 / Yellow Book RAW MODE1/2352 (.bin + .cue) encoder & verifier for SNK Neo Geo CDZ.

Converts a 2048-byte logical ISO9660 Level 1 image into a single-file RAW CD-ROM image
(hunter_predator.bin + hunter_predator.cue):
  - Track 01 (MODE1/2352): Sync (12B) + BCD MSF at lba+150 (3B) + Mode 0x01 (1B) +
    User Data (2048B) + ECMA-130 EDC (4B LE, poly 0xD8018001 over 0..2063) +
    Intermediate zeros (8B) + Reed-Solomon RSPC P-Parity (172B) & Q-Parity (104B)
    over GF(2^8) (x^8 + x^4 + x^3 + x^2 + 1 = 0x11D) on bytes 12..2075 (no header masking).
  - Track 02 (AUDIO): 2-second transition pregap (INDEX 00, 150 silent 2352B frames) +
    4-second Red Book minimum silent CD-DA track (INDEX 01, 300 silent 2352B frames)
    stored inside the same single hunter_predator.bin file for mixed-mode CDZ TOC compliance.
"""

from __future__ import annotations

import argparse
from pathlib import Path
import re
import struct

LOGICAL_SECTOR = 2048
RAW_SECTOR = 2352
MSF_PREGAP = 150        # 00:02:00 standard CD-ROM lead-in offset for LBA 0
AUDIO_PREGAP = 150      # 00:02:00 Track 02 INDEX 00 transition pregap
AUDIO_FRAMES = 300      # 00:04:00 Red Book minimum 4-second CD-DA track
SYNC_12B = b"\x00" + (b"\xff" * 10) + b"\x00"


def _init_ecma130_luts() -> tuple[list[int], list[int], list[int]]:
    f_lut = [0] * 256
    b_lut = [0] * 256
    edc_lut = [0] * 256
    for i in range(256):
        j = ((i << 1) ^ (0x11D if (i & 0x80) else 0)) & 0xFF
        f_lut[i] = j
        b_lut[i ^ j] = i
        edc = i
        for _ in range(8):
            edc = (edc >> 1) ^ (0xD8018001 if (edc & 1) else 0)
        edc_lut[i] = edc
    return f_lut, b_lut, edc_lut


ECC_F_LUT, ECC_B_LUT, EDC_LUT = _init_ecma130_luts()


def frames_to_msf_str(frames: int) -> str:
    mm, rem = divmod(frames, 4500)
    ss, ff = divmod(rem, 75)
    return f"{mm:02d}:{ss:02d}:{ff:02d}"


def lba_to_bcd_msf(lba: int) -> tuple[int, int, int]:
    mm, rem = divmod(lba + MSF_PREGAP, 4500)
    ss, ff = divmod(rem, 75)
    return (
        ((mm // 10) << 4) | (mm % 10),
        ((ss // 10) << 4) | (ss % 10),
        ((ff // 10) << 4) | (ff % 10),
    )


def compute_edc(buf: bytes | bytearray | memoryview, length: int = 2064) -> int:
    edc = 0
    lut = EDC_LUT
    for i in range(length):
        edc = (edc >> 8) ^ lut[(edc ^ buf[i]) & 0xFF]
    return edc


def _ecc_compute_plane(sec: bytearray, major_count: int, minor_count: int,
                       major_mult: int, minor_inc: int, dst_off: int) -> None:
    size = major_count * minor_count
    f_lut = ECC_F_LUT
    b_lut = ECC_B_LUT
    for major in range(major_count):
        idx = (major >> 1) * major_mult + (major & 1)
        ecc_a = 0
        ecc_b = 0
        for _ in range(minor_count):
            tmp = sec[12 + idx]
            idx += minor_inc
            if idx >= size:
                idx -= size
            ecc_a ^= tmp
            ecc_b ^= tmp
            ecc_a = f_lut[ecc_a]
        ecc_a = b_lut[f_lut[ecc_a] ^ ecc_b]
        sec[dst_off + major] = ecc_a
        sec[dst_off + major + major_count] = ecc_a ^ ecc_b


def encode_mode1_2352_sector(user_2048: bytes | memoryview, lba: int) -> bytes:
    if len(user_2048) != LOGICAL_SECTOR:
        raise ValueError(f"Expected 2048-byte logical sector, got {len(user_2048)}")
    sec = bytearray(RAW_SECTOR)
    sec[0:12] = SYNC_12B
    sec[12], sec[13], sec[14] = lba_to_bcd_msf(lba)
    sec[15] = 0x01  # CD-ROM Mode 1
    sec[16:2064] = user_2048
    struct.pack_into("<I", sec, 2064, compute_edc(sec, 2064))
    # sec[2068:2076] is already 8 zero bytes (ECMA-130 Mode 1 intermediate field)
    _ecc_compute_plane(sec, 86, 24, 2, 86, 2076)   # P-Parity (172 bytes: 2076..2247)
    _ecc_compute_plane(sec, 52, 43, 86, 88, 2248)  # Q-Parity (104 bytes: 2248..2351)
    return bytes(sec)


def convert_iso_bytes_to_bincue(iso_bytes: bytes, out_bin: Path, out_cue: Path) -> int:
    if len(iso_bytes) == 0 or (len(iso_bytes) % LOGICAL_SECTOR) != 0:
        raise ValueError(f"ISO payload ({len(iso_bytes)} B) is not a multiple of 2048")
    data_sectors = len(iso_bytes) // LOGICAL_SECTOR
    mv = memoryview(iso_bytes)

    out_bin.parent.mkdir(parents=True, exist_ok=True)
    with open(out_bin, "wb") as fp:
        for lba in range(data_sectors):
            fp.write(encode_mode1_2352_sector(mv[lba * LOGICAL_SECTOR : (lba + 1) * LOGICAL_SECTOR], lba))
        fp.write(b"\x00" * ((AUDIO_PREGAP + AUDIO_FRAMES) * RAW_SECTOR))

    idx00_msf = frames_to_msf_str(data_sectors)
    idx01_msf = frames_to_msf_str(data_sectors + AUDIO_PREGAP)
    cue_text = (
        f'FILE "{out_bin.name}" BINARY\n'
        f"  TRACK 01 MODE1/2352\n"
        f"    INDEX 01 00:00:00\n"
        f"  TRACK 02 AUDIO\n"
        f"    INDEX 00 {idx00_msf}\n"
        f"    INDEX 01 {idx01_msf}\n"
    )
    out_cue.write_bytes(cue_text.encode("ascii"))
    return data_sectors


def verify_sector_edc_ecc(sec: bytes | memoryview, lba: int) -> None:
    if len(sec) != RAW_SECTOR:
        raise AssertionError(f"Sector {lba}: expected 2352 B, got {len(sec)}")
    if bytes(sec[0:12]) != SYNC_12B:
        raise AssertionError(f"Sector {lba}: invalid 12-byte Mode 1 Sync header")
    exp_msf = bytes((*lba_to_bcd_msf(lba), 0x01))
    if bytes(sec[12:16]) != exp_msf:
        raise AssertionError(f"Sector {lba}: MSF/Mode {bytes(sec[12:16]).hex()} != {exp_msf.hex()}")
    if compute_edc(sec, 2068) != 0:
        raise AssertionError(f"Sector {lba}: ECMA-130 EDC CRC remainder non-zero")
    if bytes(sec[2068:2076]) != (b"\x00" * 8):
        raise AssertionError(f"Sector {lba}: Mode 1 intermediate 8-byte zero field dirty")

    f_lut = ECC_F_LUT
    for cp in range(86):
        s0 = s1 = 0
        for r in range(24):
            v = sec[12 + r * 86 + cp]
            s0 ^= v
            s1 = f_lut[s1] ^ v
        for v in (sec[2076 + cp], sec[2162 + cp]):
            s0 ^= v
            s1 = f_lut[s1] ^ v
        if s0 != 0 or s1 != 0:
            raise AssertionError(f"Sector {lba}: RSPC P-Parity syndrome error col={cp} ({s0},{s1})")

    for dp in range(52):
        d, pl = dp >> 1, dp & 1
        s0 = s1 = 0
        for j in range(43):
            v = sec[12 + ((d + j) % 26) * 86 + 2 * j + pl]
            s0 ^= v
            s1 = f_lut[s1] ^ v
        for v in (sec[2248 + dp], sec[2300 + dp]):
            s0 ^= v
            s1 = f_lut[s1] ^ v
        if s0 != 0 or s1 != 0:
            raise AssertionError(f"Sector {lba}: RSPC Q-Parity syndrome error diag={dp} ({s0},{s1})")


def verify_mode1_2352_disc(bin_path: Path, cue_path: Path) -> dict[str, bytes]:
    cue_txt = cue_path.read_text(encoding="ascii")
    if f'FILE "{bin_path.name}" BINARY' not in cue_txt or "TRACK 01 MODE1/2352" not in cue_txt:
        raise AssertionError(f"Invalid CUE header in {cue_path}")
    m = re.search(r"TRACK 02 AUDIO\s+INDEX 00 (\d\d):(\d\d):(\d\d)", cue_txt)
    if not m:
        raise AssertionError("Missing TRACK 02 AUDIO INDEX 00 in CUE")
    data_sectors = (int(m.group(1)) * 60 + int(m.group(2))) * 75 + int(m.group(3))

    raw = bin_path.read_bytes()
    total_frames = data_sectors + AUDIO_PREGAP + AUDIO_FRAMES
    if len(raw) != total_frames * RAW_SECTOR:
        raise AssertionError(f"BIN size {len(raw)} != {total_frames * RAW_SECTOR} ({total_frames} frames)")

    mv = memoryview(raw)
    # Full syndrome verification on key metadata/boot sectors + EDC/header sweep on all data sectors
    pvd_sec = mv[16 * RAW_SECTOR : 17 * RAW_SECTOR]
    if bytes(pvd_sec[12:16]) != b"\x00\x02\x16\x01":
        raise AssertionError(f"PVD Sector 16 BCD MSF mismatch: {bytes(pvd_sec[12:16]).hex()}")
    for lba in range(data_sectors):
        sec = mv[lba * RAW_SECTOR : (lba + 1) * RAW_SECTOR]
        if lba < 32 or lba >= data_sectors - 4 or (lba & 15) == 0:
            verify_sector_edc_ecc(sec, lba)
        else:
            if bytes(sec[0:12]) != SYNC_12B or compute_edc(sec, 2068) != 0:
                raise AssertionError(f"Sector {lba}: Sync/EDC failure")

    def read_user_extent(lba: int, byte_len: int) -> bytes:
        out = bytearray()
        nsec = (byte_len + LOGICAL_SECTOR - 1) // LOGICAL_SECTOR
        for s in range(nsec):
            off = (lba + s) * RAW_SECTOR + 16
            out += mv[off : off + LOGICAL_SECTOR]
        return bytes(out[:byte_len])

    pvd = read_user_extent(16, LOGICAL_SECTOR)
    if pvd[0:7] != b"\x01CD001\x01":
        raise AssertionError("PVD CD001 magic missing in MODE1/2352 sector 16")
    root_lba = struct.unpack_from("<I", pvd, 158)[0]
    root_len = struct.unpack_from("<I", pvd, 166)[0]
    root = read_user_extent(root_lba, root_len)

    files: dict[str, bytes] = {}
    pos = 0
    while pos < len(root) and root[pos] != 0:
        rlen = root[pos]
        ext_lba = struct.unpack_from("<I", root, pos + 2)[0]
        dlen = struct.unpack_from("<I", root, pos + 10)[0]
        nlen = root[pos + 32]
        raw_id = root[pos + 33 : pos + 33 + nlen]
        if raw_id not in (b"\x00", b"\x01"):
            name = raw_id.decode("ascii")
            if ";" in name:
                raise AssertionError(f"Forbidden ';1' suffix in Root Directory: {name}")
            files[name] = read_user_extent(ext_lba, dlen)
        pos += rlen

    if files.get("HUNTER.PRG", b"")[0x100:0x107] != b"NEO-GEO":
        raise AssertionError("HUNTER.PRG 'NEO-GEO' header missing from MODE1/2352 extraction")
    return files


def main() -> None:
    ap = argparse.ArgumentParser(description="Verify RAW MODE1/2352 Neo Geo CDZ BIN+CUE image.")
    ap.add_argument("--verify-bin", type=Path, required=True)
    ap.add_argument("--verify-cue", type=Path, required=True)
    args = ap.parse_args()
    files = verify_mode1_2352_disc(args.verify_bin, args.verify_cue)
    print(f"[mode1-2352-verify] OK: {args.verify_bin} ({args.verify_bin.stat().st_size} B), "
          f"files={sorted(files.keys())}, PRG[0x100]={files['HUNTER.PRG'][0x100:0x107]!r}")


if __name__ == "__main__":
    main()
