#!/usr/bin/env python3
"""verify_neocd_master.py — Strict Hardware Master Auditor for SNK Neo Geo CD (Front/Top/CDZ).

Audits dist/neogeocd/hunter_predator.bin + hunter_predator.cue on all 6 hardware criteria:
  1. Mixed-Mode CUE + BIN compliance (zero PREGAP/POSTGAP, exact INDEX 00/01 & 2352B alignment)
  2. 100% ECMA-130 Sync, BCD MSF, EDC CRC-32 & Reed-Solomon RSPC P/Q ECC on all Track 01 sectors
  3. ISO9660 Level 1 L-Path Table (LE) & M-Path Table (BE 68000), unversioned 8.3 dir records
  4. PVD ECMA-119 offsets 702/739/776 (CPY/ABS/BIB.TXT) & exact SNK recognition bytes ($126000)
  5. Presence & exact 0x1C20 (7200 B) structure of TITLE_J.SYS, TITLE_U.SYS, TITLE_E.SYS
  6. Front/Top/CDZ vectors ($54..$60 -> $C004F2..$C004E0, $68 VBlank), $C0056A CD-DA & RAM bounds
"""

from __future__ import annotations

import argparse
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile

from build_neocd_assets import SNK_SECURITY_CODE
from iso_to_mode1_2352 import (
    AUDIO_MIN_FRAMES,
    AUDIO_PREGAP,
    LOGICAL_SECTOR,
    RAW_SECTOR,
    msf_to_frames,
    verify_sector_edc_ecc,
)

TITLE_SYS_BYTES = 0x1C20  # 7200 bytes = 45 palettes (0x5A0) + 45 SPR tiles (0x1680)
EXPECTED_RECOG = {
    "CPY.TXT": b"Copyright by SNK corporation",
    "BIB.TXT": b"Bibliographiced by SNK corporation",
    "ABS.TXT": b"Abstracted by SNK corporation",
}


def dual_int(buf: bytes | memoryview, off: int, width: int) -> int:
    le = int.from_bytes(buf[off : off + width], "little")
    be = int.from_bytes(buf[off + width : off + 2 * width], "big")
    if le != be:
        raise AssertionError(f"ISO9660 both-endian mismatch at offset {off}: LE={le} != BE={be}")
    return le


def audit_cue_and_extract_iso(bin_path: Path, cue_path: Path) -> tuple[bytes, int]:
    cue_bytes = cue_path.read_bytes()
    if b"\r\r" in cue_bytes:
        raise AssertionError("Malformed line endings in CUE file")
    cue_txt = cue_bytes.decode("ascii")

    if re.search(r"\b(PREGAP|POSTGAP)\b", cue_txt, re.IGNORECASE):
        raise AssertionError("Forbidden PREGAP/POSTGAP keyword in CUE (breaks neocd_libretro/CD-R)")

    lines = [ln.strip() for ln in cue_txt.splitlines() if ln.strip()]
    if not lines or lines[0] != f'FILE "{bin_path.name}" BINARY':
        raise AssertionError(f"CUE line 0 must be exact case-matching FILE \"{bin_path.name}\" BINARY")
    if lines[1:3] != ["TRACK 01 MODE1/2352", "INDEX 01 00:00:00"]:
        raise AssertionError(f"Invalid Track 01 declaration: {lines[1:3]}")

    raw = bin_path.read_bytes()
    if len(raw) == 0 or (len(raw) % RAW_SECTOR) != 0:
        raise AssertionError(f"BIN size {len(raw)} is not an exact multiple of {RAW_SECTOR}")
    total_sectors = len(raw) // RAW_SECTOR

    pos = 3
    audio_tracks: list[tuple[int, int, int]] = []
    while pos < len(lines):
        if pos + 2 >= len(lines):
            raise AssertionError(f"Truncated CUE track block at: {lines[pos:]}")
        m_trk = re.fullmatch(r"TRACK (\d\d) AUDIO", lines[pos])
        m_i00 = re.fullmatch(r"INDEX 00 (\d\d):(\d\d):(\d\d)", lines[pos + 1])
        m_i01 = re.fullmatch(r"INDEX 01 (\d\d):(\d\d):(\d\d)", lines[pos + 2])
        if not (m_trk and m_i00 and m_i01):
            raise AssertionError(f"Invalid CUE audio block: {lines[pos : pos + 3]}")
        tno = int(m_trk.group(1))
        exp_tno = len(audio_tracks) + 2
        if tno != exp_tno:
            raise AssertionError(f"Non-contiguous audio track {tno:02d} (expected {exp_tno:02d})")
        s00 = msf_to_frames(int(m_i00.group(1)), int(m_i00.group(2)), int(m_i00.group(3)))
        s01 = msf_to_frames(int(m_i01.group(1)), int(m_i01.group(2)), int(m_i01.group(3)))
        if s01 - s00 != AUDIO_PREGAP:
            raise AssertionError(f"Track {tno:02d}: INDEX 01 - INDEX 00 = {s01 - s00} != 150 sectors")
        audio_tracks.append((tno, s00, s01))
        pos += 3

    data_sectors = audio_tracks[0][1] if audio_tracks else total_sectors
    mv = memoryview(raw)

    # 100% ECMA-130 Mode 1 Sync + BCD MSF + EDC + Reed-Solomon ECC P & Q sweep on Track 01
    iso_buf = bytearray(data_sectors * LOGICAL_SECTOR)
    for lba in range(data_sectors):
        sec = mv[lba * RAW_SECTOR : (lba + 1) * RAW_SECTOR]
        verify_sector_edc_ecc(sec, lba)
        iso_buf[lba * LOGICAL_SECTOR : (lba + 1) * LOGICAL_SECTOR] = sec[16:2064]

    # Audit physical 150-sector zero pregaps and audio payloads for TRACK 02..NN
    for idx, (tno, s00, s01) in enumerate(audio_tracks):
        s_end = audio_tracks[idx + 1][1] if (idx + 1) < len(audio_tracks) else total_sectors
        if s_end - s01 < AUDIO_MIN_FRAMES:
            raise AssertionError(f"Track {tno:02d}: audio length {s_end - s01} < 300 Red Book frames")
        if any(mv[s00 * RAW_SECTOR : s01 * RAW_SECTOR]):
            raise AssertionError(f"Track {tno:02d}: physical INDEX 00 pregap is not pure PCM silence")
        if not any(mv[s01 * RAW_SECTOR : min(s_end, s01 + 600) * RAW_SECTOR]):
            raise AssertionError(f"Track {tno:02d}: audio track payload is completely silent")

    return bytes(iso_buf), len(audio_tracks)


def audit_iso9660_and_bios_files(iso_bytes: bytes) -> dict[str, bytes]:
    total_sectors = len(iso_bytes) // LOGICAL_SECTOR
    pvd = iso_bytes[16 * LOGICAL_SECTOR : 17 * LOGICAL_SECTOR]
    vdst = iso_bytes[17 * LOGICAL_SECTOR : 18 * LOGICAL_SECTOR]
    if pvd[:7] != b"\x01CD001\x01" or pvd[881] != 0x01:
        raise AssertionError("Invalid ISO9660 Primary Volume Descriptor at sector 16")
    if vdst[:7] != b"\xffCD001\x01":
        raise AssertionError("Missing ISO9660 Volume Descriptor Set Terminator at sector 17")
    if dual_int(pvd, 80, 4) != total_sectors or dual_int(pvd, 128, 2) != LOGICAL_SECTOR:
        raise AssertionError("PVD Volume Space Size or Logical Block Size mismatch")
    if dual_int(pvd, 120, 2) != 1 or dual_int(pvd, 124, 2) != 1:
        raise AssertionError("PVD Volume Set Size / Sequence Number must be 1")

    # PVD ECMA-119 8.4.23..8.4.25 exact field order: 702=CPY.TXT, 739=ABS.TXT, 776=BIB.TXT
    if pvd[702:739] != b"CPY.TXT".ljust(37, b" "):
        raise AssertionError(f"PVD 702 Copyright File ID invalid: {pvd[702:739]!r}")
    if pvd[739:776] != b"ABS.TXT".ljust(37, b" "):
        raise AssertionError(f"PVD 739 Abstract File ID invalid: {pvd[739:776]!r}")
    if pvd[776:813] != b"BIB.TXT".ljust(37, b" "):
        raise AssertionError(f"PVD 776 Bibliographic File ID invalid: {pvd[776:813]!r}")

    # L-Path Table (Little-Endian @ 140) & M-Path Table (Big-Endian 68000 @ 148)
    if dual_int(pvd, 132, 4) != 10:
        raise AssertionError(f"Expected 10-byte root Path Table size, got {dual_int(pvd, 132, 4)}")
    root_lba = dual_int(pvd, 158, 4)
    root_len = dual_int(pvd, 166, 4)
    l_pt_lba = struct.unpack_from("<I", pvd, 140)[0]
    m_pt_lba = struct.unpack_from(">I", pvd, 148)[0]
    exp_l_pt = b"\x01\x00" + struct.pack("<IH", root_lba, 1) + b"\x00\x00"
    exp_m_pt = b"\x01\x00" + struct.pack(">IH", root_lba, 1) + b"\x00\x00"
    if iso_bytes[l_pt_lba * LOGICAL_SECTOR : l_pt_lba * LOGICAL_SECTOR + 10] != exp_l_pt:
        raise AssertionError("Corrupt Little-Endian L-Path Table")
    if iso_bytes[m_pt_lba * LOGICAL_SECTOR : m_pt_lba * LOGICAL_SECTOR + 10] != exp_m_pt:
        raise AssertionError("Corrupt Big-Endian M-Path Table (required by 68000 Neo Geo CD BIOS)")

    # Parse Root Directory & verify every record
    root = iso_bytes[root_lba * LOGICAL_SECTOR : root_lba * LOGICAL_SECTOR + root_len]
    files: dict[str, bytes] = {}
    extents: dict[str, tuple[int, int]] = {}
    pos = 0
    idx = 0
    max_end_sector = root_lba + (root_len // LOGICAL_SECTOR)
    while pos < len(root) and root[pos] != 0:
        rlen = root[pos]
        rec = root[pos : pos + rlen]
        elba = dual_int(rec, 2, 4)
        dlen = dual_int(rec, 10, 4)
        flags = rec[25]
        if rec[1] != 0 or rec[26] != 0 or rec[27] != 0 or dual_int(rec, 28, 2) != 1:
            raise AssertionError(f"Invalid directory record attributes at offset {pos}")
        nlen = rec[32]
        raw_name = rec[33 : 33 + nlen]
        if idx == 0:
            if raw_name != b"\x00" or flags != 0x02 or elba != root_lba:
                raise AssertionError("First Root Directory entry must be '.' (0x00, flags=0x02)")
        elif idx == 1:
            if raw_name != b"\x01" or flags != 0x02 or elba != root_lba:
                raise AssertionError("Second Root Directory entry must be '..' (0x01, flags=0x02)")
        else:
            name = raw_name.decode("ascii")
            if ";" in name or flags != 0x00 or not re.fullmatch(r"[A-Z0-9_]{1,8}\.[A-Z0-9_]{1,3}", name):
                raise AssertionError(f"Non-Level-1 unversioned filename or bad flags: {name!r} (0x{flags:02X})")
            files[name] = iso_bytes[elba * LOGICAL_SECTOR : elba * LOGICAL_SECTOR + dlen]
            extents[name] = (elba, dlen)
            nsec = (dlen + LOGICAL_SECTOR - 1) // LOGICAL_SECTOR
            max_end_sector = max(max_end_sector, elba + nsec)
        pos += rlen
        idx += 1

    if total_sectors - max_end_sector < 150:
        raise AssertionError(f"Mode 1 trailing postgap {total_sectors - max_end_sector} < 150 sectors")

    # Verify CPY.TXT, BIB.TXT, ABS.TXT exact strings AND zero residual bytes in their 2048B sectors
    for fname, exp_bytes in EXPECTED_RECOG.items():
        if files.get(fname) != exp_bytes:
            raise AssertionError(f"{fname} mismatch: {files.get(fname)!r} != {exp_bytes!r}")
        elba, _ = extents[fname]
        full_sec = iso_bytes[elba * LOGICAL_SECTOR : (elba + 1) * LOGICAL_SECTOR]
        if any(full_sec[len(exp_bytes) :]):
            raise AssertionError(f"{fname} sector has non-zero trailing bytes (breaks CDZ $C0D230 check)")

    # Verify TITLE_J.SYS, TITLE_U.SYS, TITLE_E.SYS ($1C20 = 7200 bytes each)
    for tname in ("TITLE_J.SYS", "TITLE_U.SYS", "TITLE_E.SYS"):
        tdata = files.get(tname, b"")
        if len(tdata) != TITLE_SYS_BYTES:
            raise AssertionError(f"{tname}: expected {TITLE_SYS_BYTES} (0x1C20) B, got {len(tdata)}")
        if not any(tdata[:0x5A0]) or not any(tdata[0x5A0:]):
            raise AssertionError(f"{tname}: empty palette or SPR tile section")

    # Verify IPL.TXT entries & external isoinfo parser if installed
    ipl = files.get("IPL.TXT", b"")
    if not ipl.endswith(b"\r\n\x1a") or b"\x1a" in ipl[:-1]:
        raise AssertionError(f"Invalid IPL.TXT framing: {ipl!r}")
    seen_exts: set[str] = set()
    for raw_ln in ipl[:-3].split(b"\r\n"):
        ln = raw_ln.decode("ascii")
        m = re.fullmatch(r"([A-Z0-9_]{1,8}\.[A-Z0-9_]{1,3}),([0-3]),([0-9A-F]{1,8})", ln)
        if not m or m.group(1) not in files:
            raise AssertionError(f"Invalid or missing file in IPL.TXT line: {ln!r}")
        seen_exts.add(m.group(1).rsplit(".", 1)[1])
    if seen_exts != {"FIX", "SPR", "Z80", "PCM", "PRG"}:
        raise AssertionError(f"IPL.TXT missing mandatory Neo Geo CD asset classes: {seen_exts}")

    isoinfo = shutil.which("isoinfo")
    xorriso = shutil.which("xorriso")
    if isoinfo or xorriso:
        with tempfile.NamedTemporaryFile(suffix=".iso") as tf:
            tf.write(iso_bytes)
            tf.flush()
            if isoinfo:
                d_out = subprocess.check_output([isoinfo, "-d", "-i", tf.name], text=True)
                l_out = subprocess.check_output([isoinfo, "-l", "-i", tf.name], text=True)
                if "CD-ROM is in ISO 9660 format" not in d_out or "TITLE_U.SYS" not in l_out:
                    raise AssertionError("External isoinfo validation failed on Track 01")
            if xorriso:
                x_out = subprocess.check_output(
                    [xorriso, "-indev", tf.name, "-find", "/", "-exec", "lsdl"],
                    stderr=subprocess.STDOUT,
                    text=True,
                )
                if "/HUNTER.PRG" not in x_out or "/TITLE_J.SYS" not in x_out:
                    raise AssertionError("External xorriso validation failed on Track 01")

    return files


WL_OPS = {
    "movew", "movel", "moveaw", "moveal", "clrw", "clrl", "tstw", "tstl",
    "addw", "addl", "addaw", "addal", "subw", "subl", "subaw", "subal",
    "cmpw", "cmpl", "cmpaw", "cmpal", "orw", "orl", "oriw", "oril",
    "andw", "andl", "andiw", "andil", "eorw", "eorl", "eoriw", "eoril",
}


def audit_prg_and_elf(prg: bytes, elf_path: Path | None) -> None:
    if prg[0x100:0x108] != b"NEO-GEO\x02":
        raise AssertionError(f"Unexpected HUNTER.PRG header at 0x100: {prg[0x100:0x108]!r}")
    if struct.unpack_from(">I", prg, 0x000)[0] != 0x0010F300:
        raise AssertionError("Initial SSP must be 0x0010F300 (below BIOS RAM & $127800 TITLE_*.SYS)")

    # CD-ROM IRQ vectors $54..$60 MUST point to System ROM Jump Table $C004F2..$C004E0
    cd_vecs = struct.unpack_from(">4I", prg, 0x054)
    if cd_vecs != (0x00C004F2, 0x00C004EC, 0x00C004E6, 0x00C004E0):
        raise AssertionError(f"Corrupt CD-ROM vectors at $54..$60: {[hex(v) for v in cd_vecs]}")
    for off in range(0, 0x100, 4):
        v = struct.unpack_from(">I", prg, off)[0]
        if (v & 1) != 0:
            raise AssertionError(f"Odd 68000 vector at 0x{off:02X}: 0x{v:08X}")

    scode_ptr = struct.unpack_from(">I", prg, 0x182)[0]
    if prg[scode_ptr : scode_ptr + len(SNK_SECURITY_CODE)] != SNK_SECURITY_CODE:
        raise AssertionError("SNK Security Code missing or altered")

    # Ensure JSR $C0044A (SYSTEM_IO) and JSR $C0056A (BIOSF_CDDACMD) exist, and $FF000F is untouched
    if b"\x4e\xb9\x00\xc0\x04\x4a" not in prg or b"\x4e\xb9\x00\xc0\x05\x6a" not in prg:
        raise AssertionError("Missing JSR $C0044A (SYSTEM_IO) or JSR $C0056A (BIOSF_CDDACMD) in PRG")
    if b"\x00\xff\x00\x0f" in prg:
        raise AssertionError("Forbidden direct $FF000F (CD IRQ ack) access in PRG")

    if elf_path is not None and elf_path.is_file():
        nm = shutil.which("m68k-neogeo-elf-nm") or shutil.which("m68k-linux-gnu-nm")
        if nm:
            nm_out = subprocess.check_output([nm, str(elf_path)], text=True)
            syms: dict[str, int] = {}
            bad_sym = re.compile(r"(__div|__udiv|__mod|__umod|__float|__addsf|__mulsf|\bmalloc\b|\bfree\b)")
            for ln in nm_out.splitlines():
                if bad_sym.search(ln):
                    raise AssertionError(f"Forbidden division/float/heap symbol in ELF: {ln}")
                parts = ln.split()
                if len(parts) == 3:
                    syms[parts[2]] = int(parts[0], 16)
            prg_end = syms.get("__program_end", 0)
            bss_end = max(syms.get("__bss_ram_end", 0), syms.get("__data_ram_end", 0))
            if not (0 < prg_end <= 0x080000):
                raise AssertionError(f"HUNTER.PRG end 0x{prg_end:06X} exceeds 512 KiB Program DRAM")
            if not (0x100100 <= bss_end <= 0x10E000):
                raise AssertionError(f"Work RAM end 0x{bss_end:06X} encroaches on stack/$10F300/$127800")

        objdump = shutil.which("m68k-neogeo-elf-objdump") or shutil.which("m68k-linux-gnu-objdump")
        if objdump:
            dip_start = syms.get("dip_jp_rom", 0x7FFFFFFF)
            dis = subprocess.check_output([objdump, "-d", str(elf_path)], text=True)
            in_softdip = False
            for line in dis.splitlines():
                hm = re.match(r"^[0-9a-f]+\s+<([^>]+)>:", line)
                if hm:
                    in_softdip = hm.group(1) in ("dip_jp_rom", "dip_us_rom", "dip_eu_rom")
                    continue
                if in_softdip:
                    continue
                m = re.match(r"^\s*([0-9a-f]+):\s+[0-9a-f ]+\t(\S+)\s+(.*)$", line)
                if not m:
                    continue
                pc, op, args = m.group(1), m.group(2), m.group(3)
                addr = int(pc, 16)
                if addr < 0x122 or (0x13A <= addr < 0x186) or (dip_start <= addr < dip_start + 348):
                    continue
                if op.startswith(("divs", "divu")):
                    raise AssertionError(f"Forbidden 68000 hardware division at 0x{pc}: {op} {args}")
                if op in WL_OPS:
                    for dm in re.finditer(r"%(?:a[0-7]|fp|sp)@\((-?\d+)\)", args):
                        if int(dm.group(1)) & 1:
                            raise AssertionError(f"MC68000 odd word/long offset at 0x{pc}: {op} {args}")
                    clean = re.sub(r"#-?\d+", "", args)
                    for am in re.finditer(r"(?<![0-9a-fA-F#%])([0-9a-f]{5,8})\s+<", clean):
                        if int(am.group(1), 16) & 1:
                            raise AssertionError(f"MC68000 odd word/long address at 0x{pc}: {op} {args}")


def audit_codebase_and_budgets(repo_root: Path, files: dict[str, bytes], n_audio: int) -> tuple[int, int]:
    if n_audio != 0:
        raise AssertionError(f"Expected 0 CD-DA tracks (100% native YM2610 disc), got {n_audio}")
    z80_act = len(files["HUNTER.Z80"].rstrip(b"\x00\xff"))
    pcm_act = len(files["HUNTER.PCM"].rstrip(b"\x00\x08\x80"))
    if not (14000 <= z80_act <= 65536) or not (24000 <= pcm_act <= 524288):
        raise AssertionError(f"YM2610 Z80/PCM active payload out of range: Z80={z80_act}B, PCM={pcm_act}B")

    spr_tiles = len(files["HUNTER.SPR"]) // 128
    if not (3000 <= spr_tiles <= 10000):
        raise AssertionError(f"HUNTER.SPR tile count {spr_tiles} outside target [3000..10000]")

    sh_files = [p for p in repo_root.rglob("*.sh") if ".git" not in p.parts]
    if sh_files:
        raise AssertionError(f"Forbidden .sh files in repository: {sh_files}")

    checked_dirs = [repo_root / "src", repo_root / "tools", repo_root / "build" / "generated"]
    for d in checked_dirs:
        if not d.is_dir():
            continue
        for p in sorted(d.iterdir()):
            if p.is_file() and p.suffix in (".c", ".h", ".py"):
                n_lines = len(p.read_text(encoding="utf-8").splitlines())
                if n_lines > 400:
                    raise AssertionError(f"File {p.relative_to(repo_root)} has {n_lines} lines (> 400 limit)")

    crom_h = repo_root / "build" / "generated" / "crom_assets.h"
    n_pals = 0
    if crom_h.is_file():
        m = re.search(r"#define\s+CROM_PALETTE_COUNT\s+(\d+)u", crom_h.read_text(encoding="utf-8"))
        n_pals = int(m.group(1)) if m else 0
        if not (160 <= n_pals <= 240):
            raise AssertionError(f"CROM_PALETTE_COUNT={n_pals} outside multi-palette target [160..240]")

    vid_h = (repo_root / "src" / "video.h").read_text(encoding="utf-8")
    m_spr = re.search(r"#define\s+NEO_MAX_SPRITES\s+(\d+)u", vid_h)
    m_sl = re.search(r"#define\s+NEO_MAX_SCANLINE_SPRITES\s+(\d+)u", vid_h)
    if not m_spr or int(m_spr.group(1)) >= 380 or not m_sl or int(m_sl.group(1)) >= 96:
        raise AssertionError("video.h must enforce NEO_MAX_SPRITES < 380 and NEO_MAX_SCANLINE_SPRITES < 96")

    pstats = repo_root / "build" / "preview_stats.json"
    if pstats.is_file():
        import json
        for sname, st in json.loads(pstats.read_text(encoding="utf-8")).items():
            if st["sprites"] >= 380 or st["peak_scanline"] >= 96:
                raise AssertionError(f"Preview {sname} exceeded LSPC2 budget: {st}")
    return spr_tiles, n_pals


def main() -> None:
    ap = argparse.ArgumentParser(description="Audit SNK Neo Geo CD Front/Top/CDZ Native YM2610 Master.")
    ap.add_argument("--bin", type=Path, required=True)
    ap.add_argument("--cue", type=Path, required=True)
    ap.add_argument("--elf", type=Path, default=Path("build/hunter_predator.elf"))
    args = ap.parse_args()

    repo_root = Path(__file__).resolve().parent.parent
    iso_bytes, n_audio = audit_cue_and_extract_iso(args.bin, args.cue)
    files = audit_iso9660_and_bios_files(iso_bytes)
    audit_prg_and_elf(files["HUNTER.PRG"], args.elf)
    spr_tiles, n_pals = audit_codebase_and_budgets(repo_root, files, n_audio)
    print(
        f"[verify-neocd-master] PASS: {args.bin} ({args.bin.stat().st_size} B) + {args.cue.name} | "
        f"T01={len(iso_bytes)//2048} MODE1/2352 (EDC/ECC + L/M-Path BE + 702/739/776 + TITLE_J/U/E.SYS) | "
        f"YM2610 Native ({n_audio} CD-DA) | SPR={spr_tiles} tiles, {n_pals}+6 pals | 0 .sh, 100% <=400L, MC68000 OK"
    )


if __name__ == "__main__":
    main()
