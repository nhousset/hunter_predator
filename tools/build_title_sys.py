#!/usr/bin/env python3
"""build_title_sys.py — Generate official SNK Neo Geo CD TITLE_J.SYS, TITLE_U.SYS, TITLE_E.SYS.

Extracts the 144x80 (9x5 tiles) HUNTER PREDATOR metallic emblem from hd_title_screen
(.png/.jpg/.jpeg), applies Bayer 2x2 RGB555 per-tile multi-palette quantization (45 palettes +
45 Neo Geo CD .SPR tiles = 7200 = 0x1C20 bytes each), and round-trip verifies.
"""

from __future__ import annotations

import argparse
from pathlib import Path
import struct
import numpy as np
from PIL import Image, ImageDraw, ImageEnhance

from asset_utils import (
    apply_bayer_dither_rgb,
    neogeo16_to_rgb24,
    resolve_raw_asset,
    rgb24_to_neogeo16,
)

LOGO_W = 144
LOGO_H = 80
TILES_X = 9
TILES_Y = 5
TILE_COUNT = TILES_X * TILES_Y  # 45
PAL_BYTES = TILE_COUNT * 32     # 0x05A0 = 1440
SPR_BYTES = TILE_COUNT * 128    # 0x1680 = 5760
SYS_TOTAL_BYTES = PAL_BYTES + SPR_BYTES  # 0x1C20 = 7200


def compose_logo_144x80(title_path: Path) -> Image.Image:
    """Extract and frame the HUNTER PREDATOR riveted emblem from hd_title_screen at 144x80."""
    src = Image.open(title_path).convert("RGB")
    sw, sh = src.size
    # Crop centered HUNTER PREDATOR metallic + tri-laser emblem from hd_title_screen
    x0 = int(round(sw * 0.160))
    x1 = int(round(sw * 0.840))
    y0 = int(round(sh * 0.125))
    y1 = int(round(sh * 0.505))
    badge = src.crop((x0, y0, x1, y1)).resize((LOGO_W, LOGO_H), Image.Resampling.LANCZOS)
    badge = ImageEnhance.Contrast(badge).enhance(1.12)
    badge = ImageEnhance.Color(badge).enhance(1.08)

    draw = ImageDraw.Draw(badge)
    draw.rectangle((0, 0, LOGO_W - 1, LOGO_H - 1), outline=(12, 16, 12))
    draw.rectangle((1, 1, LOGO_W - 2, LOGO_H - 2), outline=(196, 148, 52))
    return badge


def encode_spr_tile_16x16(indices_16x16: list[list[int]]) -> bytes:
    """Encode a 16x16 4bpp matrix (values 1..15) into a 128-byte Neo Geo CD .SPR tile."""
    out = bytearray(128)
    pos = 0
    for left in (8, 0):  # Right 8x16 half first (0..63), left 8x16 half second (64..127)
        for y in range(16):
            row = indices_16x16[y]
            p0 = p1 = p2 = p3 = 0
            for x in range(8):
                c = row[left + x] & 0x0F
                p0 |= ((c >> 0) & 1) << x
                p1 |= ((c >> 1) & 1) << x
                p2 |= ((c >> 2) & 1) << x
                p3 |= ((c >> 3) & 1) << x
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
    """Quantize each 16x16 tile into 15 RGB555 colors with Bayer 2x2 dithering (7200 B)."""
    dithered = Image.fromarray(apply_bayer_dither_rgb(np.array(logo_144x80, dtype=np.uint8), strength=2), "RGB")
    pal_buf = bytearray()
    spr_buf = bytearray()

    for ty in range(TILES_Y):
        for tx in range(TILES_X):
            sub = dithered.crop((tx * 16, ty * 16, (tx + 1) * 16, (ty + 1) * 16))
            q = sub.quantize(colors=15, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
            raw_pal = q.getpalette() or [0] * (15 * 3)
            q_px = q.load()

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
    ap.add_argument("--assets-dir", type=Path, default=Path("assets_raw"))
    ap.add_argument("--title-image", type=Path, default=None)
    ap.add_argument("--out-dir", type=Path, required=True)
    ap.add_argument("--preview", type=Path, default=None)
    args = ap.parse_args()

    title_path = args.title_image
    if title_path is None or not title_path.is_file():
        title_path = resolve_raw_asset(args.assets_dir, "hd_title_screen", ("title_screen",))

    logo = compose_logo_144x80(title_path)
    sys_bytes = build_title_sys_bytes(logo)
    preview_im = decode_title_sys_preview(sys_bytes)

    args.out_dir.mkdir(parents=True, exist_ok=True)
    for name in ("TITLE_J.SYS", "TITLE_U.SYS", "TITLE_E.SYS"):
        (args.out_dir / name).write_bytes(sys_bytes)

    if args.preview is not None:
        args.preview.parent.mkdir(parents=True, exist_ok=True)
        preview_im.save(args.preview)

    print(
        f"[title-sys] Wrote TITLE_J.SYS, TITLE_U.SYS, TITLE_E.SYS from {title_path.name} "
        f"({len(sys_bytes)} B = 0x{len(sys_bytes):04X} each, 144x80 9x5 tiles)"
    )


if __name__ == "__main__":
    main()
