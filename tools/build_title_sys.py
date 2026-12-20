#!/usr/bin/env python3
"""build_title_sys.py — Generate official SNK Neo Geo CD TITLE_J.SYS, TITLE_U.SYS, TITLE_E.SYS.

Hardware specification (NeoGeoDev Wiki SYS_file & real Front/Top/CDZ System ROM):
  - Loaded by System ROM at $127800..$12941F (exact size: 7200 = 0x1C20 bytes each).
  - 0x0000..0x059F (1440 = 0x5A0 bytes): 45 big-endian 16-color Neo Geo palettes (1 per tile).
  - 0x05A0..0x1C1F (5760 = 0x1680 bytes): 45 16x16 sprite tiles in Neo Geo CD .SPR format
    (right 8px half 0..63, left 8px half 64..127, planes p1, p0, p3, p2, LSB=leftmost pixel),
    mapped row-major (9 columns x 5 rows = 144x80 pixels, left-to-right, top-to-bottom).
"""

from __future__ import annotations

import argparse
from pathlib import Path
import struct
from PIL import Image, ImageDraw, ImageEnhance

LOGO_W = 144
LOGO_H = 80
TILES_X = 9
TILES_Y = 5
TILE_COUNT = TILES_X * TILES_Y  # 45
PAL_BYTES = TILE_COUNT * 32     # 0x05A0 = 1440
SPR_BYTES = TILE_COUNT * 128    # 0x1680 = 5760
SYS_TOTAL_BYTES = PAL_BYTES + SPR_BYTES  # 0x1C20 = 7200


def rgb24_to_neogeo16(r: int, g: int, b: int) -> int:
    """Encode 8-bit RGB into big-endian 16-bit Neo Geo color word (dark bit + 5-bit RGB)."""
    r5 = min(31, (r + 4) >> 3)
    g5 = min(31, (g + 4) >> 3)
    b5 = min(31, (b + 4) >> 3)
    return (
        ((r5 & 1) << 14)
        | ((g5 & 1) << 13)
        | ((b5 & 1) << 12)
        | (((r5 >> 1) & 0x0F) << 8)
        | (((g5 >> 1) & 0x0F) << 4)
        | ((b5 >> 1) & 0x0F)
    )


def neogeo16_to_rgb24(w: int) -> tuple[int, int, int]:
    """Decode Neo Geo 16-bit color word back to 24-bit RGB for self-test preview."""
    r5 = (((w >> 8) & 0x0F) << 1) | ((w >> 14) & 1)
    g5 = (((w >> 4) & 0x0F) << 1) | ((w >> 13) & 1)
    b5 = ((w & 0x0F) << 1) | ((w >> 12) & 1)
    scale = 7 if (w & 0x8000) else 8
    return (min(255, r5 * scale), min(255, g5 * scale), min(255, b5 * scale))


def compose_logo_144x80(title_path: Path) -> Image.Image:
    """Extract and frame the HUNTER PREDATOR title emblem at 144x80 pixels."""
    src = Image.open(title_path).convert("RGB")
    sw, sh = src.size
    # Crop centered HUNTER PREDATOR metallic + laser title emblem (ratio ~1.82:1 ~= 144:80)
    x0 = int(round(sw * 0.165))
    x1 = int(round(sw * 0.835))
    y0 = int(round(sh * 0.145))
    y1 = int(round(sh * 0.545))
    badge = src.crop((x0, y0, x1, y1)).resize((LOGO_W, LOGO_H), Image.Resampling.LANCZOS)
    badge = ImageEnhance.Contrast(badge).enhance(1.14)
    badge = ImageEnhance.Color(badge).enhance(1.10)

    # Crisp 2px arcade bevel frame so the badge pops cleanly inside the Neo Geo CD menu box
    draw = ImageDraw.Draw(badge)
    draw.rectangle((0, 0, LOGO_W - 1, LOGO_H - 1), outline=(12, 16, 12))
    draw.rectangle((1, 1, LOGO_W - 2, LOGO_H - 2), outline=(196, 148, 52))
    return badge


def encode_spr_tile_16x16(indices_16x16: list[list[int]]) -> bytes:
    """Encode a 16x16 4bpp matrix (values 1..15) into a 128-byte Neo Geo CD .SPR tile."""
    out = bytearray(128)
    pos = 0
    for left in (8, 0):  # Right 8x16 half first (bytes 0..63), left 8x16 half second (64..127)
        for y in range(16):
            row = indices_16x16[y]
            p0 = p1 = p2 = p3 = 0
            for x in range(8):
                c = row[left + x] & 0x0F
                p0 |= ((c >> 0) & 1) << x
                p1 |= ((c >> 1) & 1) << x
                p2 |= ((c >> 2) & 1) << x
                p3 |= ((c >> 3) & 1) << x
            # Neo Geo CD .SPR byte plane order: (p1, p0, p3, p2)
            out[pos] = p1
            out[pos + 1] = p0
            out[pos + 2] = p3
            out[pos + 3] = p2
            pos += 4
    return bytes(out)


def decode_title_sys_preview(raw: bytes) -> Image.Image:
    """Round-trip decoder verifying exact 0x1C20 TITLE_*.SYS structure."""
    if len(raw) != SYS_TOTAL_BYTES:
        raise ValueError(f"Invalid TITLE_*.SYS size: {len(raw)} != {SYS_TOTAL_BYTES}")
    im = Image.new("RGB", (LOGO_W, LOGO_H))
    px = im.load()
    for idx in range(TILE_COUNT):
        tx, ty = idx % TILES_X, idx // TILES_X
        pal = [
            neogeo16_to_rgb24(struct.unpack_from(">H", raw, idx * 32 + c * 2)[0])
            for c in range(16)
        ]
        tile = raw[PAL_BYTES + idx * 128 : PAL_BYTES + (idx + 1) * 128]
        for half, left in enumerate((8, 0)):
            for y in range(16):
                at = half * 64 + y * 4
                b0, b1, b2, b3 = tile[at], tile[at + 1], tile[at + 2], tile[at + 3]
                for x in range(8):
                    c = (
                        ((b1 >> x) & 1)
                        | (((b0 >> x) & 1) << 1)
                        | (((b3 >> x) & 1) << 2)
                        | (((b2 >> x) & 1) << 3)
                    )
                    px[tx * 16 + left + x, ty * 16 + y] = pal[c]
    return im


def build_title_sys_bytes(logo_144x80: Image.Image) -> bytes:
    """Quantize each 16x16 tile into 15 opaque colors (indices 1..15) and pack 0x1C20 bytes."""
    pal_buf = bytearray()
    spr_buf = bytearray()

    for ty in range(TILES_Y):
        for tx in range(TILES_X):
            sub = logo_144x80.crop((tx * 16, ty * 16, (tx + 1) * 16, (ty + 1) * 16))
            q = sub.quantize(colors=15, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
            raw_pal = q.getpalette() or [0] * (15 * 3)
            q_px = q.load()

            # Color 0 is hardware-transparent on LSPC2 sprites; store opaque colors in slots 1..15
            words = [0x8000]
            for c in range(15):
                base = c * 3
                r = raw_pal[base] if base < len(raw_pal) else 0
                g = raw_pal[base + 1] if (base + 1) < len(raw_pal) else 0
                b = raw_pal[base + 2] if (base + 2) < len(raw_pal) else 0
                words.append(rgb24_to_neogeo16(r, g, b))
            pal_buf += struct.pack(">16H", *words)

            grid = [[min(15, int(q_px[x, y]) + 1) for x in range(16)] for y in range(16)]
            spr_buf += encode_spr_tile_16x16(grid)

    sys_bytes = bytes(pal_buf + spr_buf)
    if len(sys_bytes) != SYS_TOTAL_BYTES:
        raise AssertionError(f"TITLE_*.SYS size mismatch: {len(sys_bytes)} != {SYS_TOTAL_BYTES}")
    return sys_bytes


def main() -> None:
    ap = argparse.ArgumentParser(description="Build SNK Neo Geo CD TITLE_J/U/E.SYS files (7200 B).")
    ap.add_argument("--title-image", type=Path, default=Path("assets_raw/title_screen.jpeg"))
    ap.add_argument("--out-dir", type=Path, required=True)
    ap.add_argument("--preview", type=Path, default=None)
    args = ap.parse_args()

    logo = compose_logo_144x80(args.title_image)
    sys_bytes = build_title_sys_bytes(logo)
    preview_im = decode_title_sys_preview(sys_bytes)

    args.out_dir.mkdir(parents=True, exist_ok=True)
    for name in ("TITLE_J.SYS", "TITLE_U.SYS", "TITLE_E.SYS"):
        (args.out_dir / name).write_bytes(sys_bytes)

    if args.preview is not None:
        args.preview.parent.mkdir(parents=True, exist_ok=True)
        preview_im.save(args.preview)

    print(
        f"[title-sys] Wrote TITLE_J.SYS, TITLE_U.SYS, TITLE_E.SYS "
        f"({len(sys_bytes)} B = 0x{len(sys_bytes):04X} each, 144x80 9x5 tiles)"
    )


if __name__ == "__main__":
    main()
