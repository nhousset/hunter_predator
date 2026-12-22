#!/usr/bin/env python3
"""Convert HUNTER PREDATOR binaries to SNK Neo Geo CDZ disc assets (.PRG/.SPR/.FIX/.Z80/.PCM).

Enforces all SNK Neo Geo CD / CDZ hardware specifications:
  - HUNTER.PRG : Unswapped big-endian 68000 binary (<= 512 KiB), NEO-GRC IRQ vectors,
                 eyecatcher=0x02, valid backup block & Soft-DIPs, verbatim 61-word SNK SCODE
  - HUNTER.SPR : Sprite tiles converted to Neo Geo CD SPR plane order (p1, p0, p3, p2)
  - HUNTER.FIX : 8x8 fix layer DRAM bank (<= 128 KiB)
  - HUNTER.Z80 : Z80 YM2610 sound driver strictly <= 64 KiB (32 KiB image)
  - HUNTER.PCM : YM2610 ADPCM-A sample DRAM bank (<= 512 KiB)
"""

from __future__ import annotations

import argparse
from pathlib import Path
import struct

MAX_PRG_BYTES = 512 * 1024
MAX_SPR_BYTES = 4 * 1024 * 1024
MAX_FIX_BYTES = 128 * 1024
MAX_Z80_BYTES = 64 * 1024
TARGET_Z80_BYTES = 32 * 1024
MAX_PCM_BYTES = 512 * 1024
MIN_SPR_TILES = 3072

SNK_SECURITY_CODE = struct.pack(
    ">61H",
    0x7600, 0x4A6D, 0x0A14, 0x6600, 0x003C, 0x206D, 0x0A04, 0x3E2D,
    0x0A08, 0x13C0, 0x0030, 0x0001, 0x3210, 0x0C01, 0x00FF, 0x671A,
    0x3028, 0x0002, 0xB02D, 0x0ACE, 0x6610, 0x3028, 0x0004, 0xB02D,
    0x0ACF, 0x6606, 0xB22D, 0x0AD0, 0x6708, 0x5088, 0x51CF, 0xFFD4,
    0x3607, 0x4E75, 0x206D, 0x0A04, 0x3E2D, 0x0A08, 0x3210, 0xE049,
    0x0C01, 0x00FF, 0x671A, 0x3010, 0xB02D, 0x0ACE, 0x6612, 0x3028,
    0x0002, 0xE048, 0xB02D, 0x0ACF, 0x6606, 0xB22D, 0x0AD0, 0x6708,
    0x5888, 0x51CF, 0xFFD8, 0x3607, 0x4E75,
)


def decode_tile_row_4bpp(p0: int, p1: int, p2: int, p3: int) -> list[int]:
    return [
        ((p0 >> b) & 1) | (((p1 >> b) & 1) << 1) | (((p2 >> b) & 1) << 2) | (((p3 >> b) & 1) << 3)
        for b in range(8)
    ]


def decode_neocd_spr_row(b0: int, b1: int, b2: int, b3: int) -> list[int]:
    return decode_tile_row_4bpp(b1, b0, b3, b2)


def build_prg(raw_prg: bytes) -> bytes:
    rem = len(raw_prg) % 4
    if rem:
        raw_prg += b"\x00" * (4 - rem)
    if len(raw_prg) < 0x240 or len(raw_prg) > MAX_PRG_BYTES:
        raise ValueError(f"Invalid HUNTER.PRG size: {len(raw_prg)} bytes (max {MAX_PRG_BYTES})")
    if raw_prg[0x100:0x107] != b"NEO-GEO" or raw_prg[0x107] not in (0x00, 0x02):
        raise ValueError(f"Invalid 68000 big-endian header at 0x100: {raw_prg[0x100:0x108]!r}")

    sp0 = struct.unpack_from(">I", raw_prg, 0x000)[0]
    cd_v21, cd_v22, cd_v23, spur = struct.unpack_from(">4I", raw_prg, 0x054)
    irq_l1, irq_l2, irq_l3 = struct.unpack_from(">3I", raw_prg, 0x064)
    ngh, prog_sz, bram_ptr, bram_sz, eye, _bank = struct.unpack_from(">HIIHBB", raw_prg, 0x108)
    dip_jp, dip_us, dip_eu = struct.unpack_from(">3I", raw_prg, 0x116)
    scode_ptr = struct.unpack_from(">I", raw_prg, 0x182)[0]

    if sp0 != 0x0010F300:
        raise ValueError(f"Expected initial SSP 0x0010F300, got 0x{sp0:08X}")
    if (cd_v21, cd_v22, cd_v23, spur) != (0x00C004F2, 0x00C004EC, 0x00C004E6, 0x00C004E0):
        raise ValueError(
            f"Expected BIOS CD vectors 0xC004F2..0xC004E0 at 0x54..0x60, got "
            f"0x{cd_v21:08X}, 0x{cd_v22:08X}, 0x{cd_v23:08X}, 0x{spur:08X}"
        )
    for v_off in range(0, 0x100, 4):
        v_val = struct.unpack_from(">I", raw_prg, v_off)[0]
        if (v_val & 1) != 0:
            raise ValueError(f"Odd/uninitialized 68000 vector at 0x{v_off:02X}: 0x{v_val:08X}")
    if raw_prg[0x13A:0x13C] != b"\x00\x00":
        raise ValueError("Header 0x13A Z80 CDDA offset must be 0x0000")
    for vec_name, vec_addr in (("IRQ1/Timer", irq_l1), ("IRQ2/VBlank", irq_l2), ("IRQ3", irq_l3)):
        if not (0x200 <= vec_addr < len(raw_prg)):
            raise ValueError(f"Invalid {vec_name} vector: 0x{vec_addr:08X}")
    if ngh == 0 or prog_sz != len(raw_prg):
        raise ValueError(f"Header NGH/size mismatch: NGH=0x{ngh:04X} size={prog_sz} != {len(raw_prg)}")
    if not (0x00100000 <= bram_ptr <= 0x0010E000) or not (0 < bram_sz <= 0x1000):
        raise ValueError(f"Invalid Work-Backup block: ptr=0x{bram_ptr:08X} size=0x{bram_sz:04X}")
    if eye != 0x02:
        raise ValueError(f"Eyecatcher flag at 0x114 must be 0x02, got 0x{eye:02X}")
    for dptr in (dip_jp, dip_us, dip_eu):
        if not (0x200 <= dptr < len(raw_prg)):
            raise ValueError(f"Invalid Soft-DIP pointer: 0x{dptr:08X}")
    for off in (0x122, 0x128, 0x12E, 0x134):
        op, dst = struct.unpack_from(">HI", raw_prg, off)
        if op != 0x4EF9 or not (0x200 <= dst < len(raw_prg)):
            raise ValueError(f"Invalid JMP entry at 0x{off:03X}: 0x{op:04X} -> 0x{dst:08X}")
    if (scode_ptr & 1) != 0 or raw_prg[scode_ptr : scode_ptr + len(SNK_SECURITY_CODE)] != SNK_SECURITY_CODE:
        raise ValueError(f"SNK Security Code verification failed at 0x{scode_ptr:08X}")
    return raw_prg


def build_spr(plane_a: bytes, plane_b: bytes) -> tuple[bytes, int]:
    if len(plane_a) != len(plane_b) or (len(plane_a) % 64) != 0:
        raise ValueError(f"Tile plane bank mismatch: {len(plane_a)} vs {len(plane_b)}")
    total_tiles = len(plane_a) // 64
    last_used = 0
    zero64 = b"\x00" * 64
    for t in range(total_tiles - 1, -1, -1):
        off = t * 64
        if plane_a[off : off + 64] != zero64 or plane_b[off : off + 64] != zero64:
            last_used = t
            break

    kept_tiles = max(MIN_SPR_TILES, ((last_used + 64) // 64) * 64)
    pa_trim = plane_a[: kept_tiles * 64]
    pb_trim = plane_b[: kept_tiles * 64]

    spr = bytearray(kept_tiles * 128)
    spr[0::4] = pa_trim[1::2]
    spr[1::4] = pa_trim[0::2]
    spr[2::4] = pb_trim[1::2]
    spr[3::4] = pb_trim[0::2]
    if len(spr) > MAX_SPR_BYTES:
        raise ValueError(f"HUNTER.SPR exceeds 1 MiB bank limit: {len(spr)}")

    for row in range(32):
        ref_px = decode_tile_row_4bpp(pa_trim[64 + 2 * row], pa_trim[64 + 2 * row + 1],
                                      pb_trim[64 + 2 * row], pb_trim[64 + 2 * row + 1])
        spr_px = decode_neocd_spr_row(spr[128 + 4 * row], spr[128 + 4 * row + 1],
                                      spr[128 + 4 * row + 2], spr[128 + 4 * row + 3])
        if ref_px != spr_px:
            raise AssertionError(f"SPR bitplane mismatch at row {row}")
    return bytes(spr), last_used + 1


def build_fix(fix_raw: bytes) -> bytes:
    if len(fix_raw) == 0 or len(fix_raw) > MAX_FIX_BYTES:
        raise ValueError(f"Invalid HUNTER.FIX size: {len(fix_raw)} bytes (max {MAX_FIX_BYTES})")
    return fix_raw


def build_z80(raw_z80: bytes) -> bytes:
    trimmed = raw_z80.rstrip(b"\x00\xff")
    if len(trimmed) > MAX_Z80_BYTES:
        raise ValueError(f"Z80 code exceeds Neo Geo CD 64 KiB Z80 RAM: {len(trimmed)} bytes")
    size = min(MAX_Z80_BYTES, max(TARGET_Z80_BYTES, ((len(trimmed) + 2047) // 2048) * 2048))
    if raw_z80[0] != 0xF3 or raw_z80[1] != 0xC3:
        raise ValueError(f"Unexpected Z80 cold-boot opcode at 0x0000: {raw_z80[:4].hex()}")
    return trimmed + (b"\xff" * (size - len(trimmed)))


def build_pcm(pcm_raw: bytes) -> bytes:
    if len(pcm_raw) == 0 or len(pcm_raw) > MAX_PCM_BYTES:
        raise ValueError(f"Invalid PCM bank size: {len(pcm_raw)} (max {MAX_PCM_BYTES})")
    last_active = len(pcm_raw) - 1
    while last_active > 0 and pcm_raw[last_active] in (0x00, 0x08, 0x80):
        last_active -= 1
    kept = min(MAX_PCM_BYTES, max(65536, ((last_active + 4096 + 16383) // 16384) * 16384))
    buf = bytearray(pcm_raw[:kept])
    for i in range(last_active + 1, kept):
        buf[i] = 0x80
    return bytes(buf)


def main() -> None:
    ap = argparse.ArgumentParser(description="Build SNK Neo Geo CDZ disc binaries.")
    ap.add_argument("--raw-prg", type=Path, required=True)
    ap.add_argument("--fix-in", type=Path, required=True)
    ap.add_argument("--spr-a", type=Path, required=True)
    ap.add_argument("--spr-b", type=Path, required=True)
    ap.add_argument("--raw-z80", type=Path, required=True)
    ap.add_argument("--pcm-in", type=Path, required=True)
    ap.add_argument("--out-dir", type=Path, required=True)
    args = ap.parse_args()

    args.out_dir.mkdir(parents=True, exist_ok=True)
    prg = build_prg(args.raw_prg.read_bytes())
    spr, active_tiles = build_spr(args.spr_a.read_bytes(), args.spr_b.read_bytes())
    fix = build_fix(args.fix_in.read_bytes())
    z80 = build_z80(args.raw_z80.read_bytes())
    pcm = build_pcm(args.pcm_in.read_bytes())

    (args.out_dir / "HUNTER.PRG").write_bytes(prg)
    (args.out_dir / "HUNTER.SPR").write_bytes(spr)
    (args.out_dir / "HUNTER.FIX").write_bytes(fix)
    (args.out_dir / "HUNTER.Z80").write_bytes(z80)
    (args.out_dir / "HUNTER.PCM").write_bytes(pcm)
    print(
        f"[neocd-assets] PRG={len(prg)}B  SPR={len(spr)}B ({active_tiles} tiles)  "
        f"FIX={len(fix)}B  Z80={len(z80)}B (<=64KiB)  PCM={len(pcm)}B"
    )


if __name__ == "__main__":
    main()
