#!/usr/bin/env python3
"""asset_utils.py — Extension-tolerant asset resolver, #FF00FF de-halo matting & RGB555 Bayer codec.

HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, Masterpiece Edition)
"""

from __future__ import annotations

from collections import deque
from pathlib import Path
from typing import List, Optional, Sequence, Tuple
import numpy as np

SUPPORTED_IMG_EXTS = (".png", ".jpg", ".jpeg", ".PNG", ".JPG", ".JPEG")

# Ordered 2x2 Bayer matrix centered around 0
BAYER_2X2 = np.array([[-3, 1], [3, -1]], dtype=np.int16)


def resolve_raw_asset(assets_dir: str | Path, stem_or_name: str,
                      fallbacks: Sequence[str] = ()) -> Path:
    """Resolve an asset in assets_dir regardless of whether it is .png, .jpg, or .jpeg."""
    base_dir = Path(assets_dir)
    candidates = [stem_or_name, *fallbacks]
    for cand in candidates:
        p_direct = base_dir / cand
        if p_direct.is_file():
            return p_direct
        stem = Path(cand).stem if Path(cand).suffix.lower() in (".png", ".jpg", ".jpeg") else cand
        for ext in SUPPORTED_IMG_EXTS:
            p = base_dir / f"{stem}{ext}"
            if p.is_file():
                return p
    raise FileNotFoundError(f"Asset {stem_or_name!r} (.png/.jpg/.jpeg) not found in {base_dir}")


def rgb24_to_neogeo16(r: int, g: int, b: int) -> int:
    """Encode 8-bit RGB into big-endian 16-bit Neo Geo RGB555 + Dark Bit word."""
    r6 = min(63, (int(r) * 63 + 127) // 255)
    g6 = min(63, (int(g) * 63 + 127) // 255)
    b6 = min(63, (int(b) * 63 + 127) // 255)
    dark = 1 if ((r6 & 1) + (g6 & 1) + (b6 & 1)) <= 1 else 0
    r5, g5, b5 = r6 >> 1, g6 >> 1, b6 >> 1
    return (
        (dark << 15)
        | ((r5 & 1) << 14)
        | ((g5 & 1) << 13)
        | ((b5 & 1) << 12)
        | (((r5 >> 1) & 0x0F) << 8)
        | (((g5 >> 1) & 0x0F) << 4)
        | ((b5 >> 1) & 0x0F)
    )


def neogeo16_to_rgb24(w: int) -> Tuple[int, int, int]:
    """Decode big-endian 16-bit Neo Geo color word back to 24-bit RGB."""
    r5 = (((w >> 8) & 0x0F) << 1) | ((w >> 14) & 1)
    g5 = (((w >> 4) & 0x0F) << 1) | ((w >> 13) & 1)
    b5 = ((w & 0x0F) << 1) | ((w >> 12) & 1)
    num = 246 if (w & 0x8000) else 255
    return ((r5 * num + 15) // 31, (g5 * num + 15) // 31, (b5 * num + 15) // 31)


def derive_mud_palette_ng(normal_words: Sequence[int], keep_red_bandana: bool = False) -> List[int]:
    """Build an index-compatible 16-color Mud Palette from a hero's normal RGB555 palette.

    Index 0 stays 0x8000 (100% transparent), 1px black outlines stay dark, Dutch's red headband
    stays crimson, and skin/camo colors become rich wet-earth mud tones.
    """
    out = [0x8000]
    for w in list(normal_words)[1:16]:
        r, g, b = neogeo16_to_rgb24(int(w))
        luma = (299 * r + 587 * g + 114 * b) // 1000
        if luma <= 36:
            # Preserve crisp 1px dark outline
            out.append(rgb24_to_neogeo16(14, 11, 8))
        elif keep_red_bandana and r >= 115 and (r - g) >= 44 and (r - b) >= 44:
            # Preserve Dutch's signature red headband
            mr = min(224, max(128, (r * 7) // 8))
            mg = max(18, g // 2)
            mb = max(16, b // 2)
            out.append(rgb24_to_neogeo16(mr, mg, mb))
        else:
            # Remap skin, uniform & rifle tones to wet jungle mud gradient
            mr = min(148, 30 + (luma * 112) // 255)
            mg = min(112, 22 + (luma * 84) // 255)
            mb = min(72, 14 + (luma * 50) // 255)
            out.append(rgb24_to_neogeo16(mr, mg, mb))
    while len(out) < 16:
        out.append(0x8000)
    return out


def matte_magenta_clean(
    rgb: np.ndarray,
    preserve_dither_holes: bool = True,
    min_comp_px: int = 8,
    strip_mag_shadow: bool = True,
    strict_blood_magenta: bool = False,
) -> Tuple[np.ndarray, np.ndarray]:
    """Strip #FF00FF background -> index 0 (strict_blood_magenta protects crimson blood R high, B < 90)."""
    h, w, _ = rgb.shape
    arr = rgb.astype(np.int16).copy()
    r, g, b = arr[:, :, 0], arr[:, :, 1], arr[:, :, 2]

    mag_excess = np.minimum(r, b) - g
    if strict_blood_magenta:
        # Strict blood-safe rule: flood-fill from borders + R>=180 && G<=70 && B>=170 && (B-G)>=100
        pure_mag = (r >= 180) & (g <= 70) & (b >= 170) & ((b - g) >= 100)
        soft_mag = pure_mag | ((r >= 165) & (g <= 76) & (b >= 158) & ((b - g) >= 92))
    else:
        pure_mag = ((r >= 180) & (g <= 90) & (b >= 180)) | (
            (r > 170) & (b > 165) & (g < 98) & (mag_excess > 88) & (np.abs(r - b) < 48)
        ) | ((r >= 195) & (b >= 135) & (g <= 62) & ((b - g) >= 92))
        soft_mag = pure_mag | ((r > 148) & (b > 144) & (g < 100) & (mag_excess > 72) & (np.abs(r - b) < 48))
        if strip_mag_shadow:
            soft_mag |= (mag_excess >= 44) & (np.abs(r - b) <= 44) & (g < 86)

    bg = np.zeros((h, w), dtype=bool)
    q: deque[Tuple[int, int]] = deque()
    for x in range(w):
        for by in (0, h - 1):
            if soft_mag[by, x] and not bg[by, x]:
                bg[by, x] = True; q.append((by, x))
    for y in range(h):
        for bx in (0, w - 1):
            if soft_mag[y, bx] and not bg[y, bx]:
                bg[y, bx] = True; q.append((y, bx))
    while q:
        cy, cx = q.popleft()
        for ny, nx in ((cy - 1, cx), (cy + 1, cx), (cy, cx - 1), (cy, cx + 1)):
            if 0 <= ny < h and 0 <= nx < w and not bg[ny, nx] and soft_mag[ny, nx]:
                bg[ny, nx] = True; q.append((ny, nx))

    if preserve_dither_holes:
        bg |= pure_mag
    fg = ~bg

    # Strip 1px outer pink fringe without touching crimson blood (where B < 90)
    adj_bg = ~fg
    adj_bg = (
        np.pad(adj_bg[1:, :], ((0, 1), (0, 0)), constant_values=True)
        | np.pad(adj_bg[:-1, :], ((1, 0), (0, 0)), constant_values=True)
        | np.pad(adj_bg[:, 1:], ((0, 0), (0, 1)), constant_values=True)
        | np.pad(adj_bg[:, :-1], ((0, 0), (1, 0)), constant_values=True)
    )
    if strict_blood_magenta:
        pink_fringe = fg & adj_bg & (r >= 160) & (b >= 145) & (g <= 80) & ((b - g) >= 85)
    else:
        pink_fringe = fg & adj_bg & (((mag_excess > 48) & (np.abs(r - b) < 46)) | ((r >= 175) & (b >= 120) & (g <= 78) & ((b - g) >= 72)))
    if (~pink_fringe & fg).sum() >= 16:
        fg[pink_fringe] = False

    if not strict_blood_magenta:
        adj_bg = ~fg
        dist1 = (
            np.pad(adj_bg[1:, :], ((0, 1), (0, 0)), constant_values=True)
            | np.pad(adj_bg[:-1, :], ((1, 0), (0, 0)), constant_values=True)
            | np.pad(adj_bg[:, 1:], ((0, 0), (0, 1)), constant_values=True)
            | np.pad(adj_bg[:, :-1], ((0, 0), (1, 0)), constant_values=True)
        )
        purple_tint = fg & (((mag_excess >= 36) & (np.abs(r - b) <= 44)) | (dist1 & (mag_excess >= 16) & (np.abs(r - b) <= 48)))
        if purple_tint.any():
            sh = np.clip(g[purple_tint] + 8, 12, 120)
            arr[purple_tint, 0], arr[purple_tint, 1], arr[purple_tint, 2] = sh, sh, sh
        hot_pink = fg & (r >= 165) & (b >= 105) & (g <= 115) & ((b - g) >= 52)
        if hot_pink.any():
            arr[hot_pink, 1] = np.maximum(g[hot_pink], r[hot_pink] // 3)
            arr[hot_pink, 2] = np.minimum(arr[hot_pink, 1], 48)
    else:
        # On blood sprites, neutralize any residual magenta anti-aliasing (B >= 125) into pure crimson!
        bleed_edge = fg & (r >= 140) & (b >= 125) & ((b - g) >= 65)
        if bleed_edge.any():
            arr[bleed_edge, 2] = np.minimum(g[bleed_edge] + 18, 52)

    if min_comp_px > 1:
        vis = np.zeros((h, w), dtype=bool)
        for sy in range(h):
            for sx in range(w):
                if fg[sy, sx] and not vis[sy, sx]:
                    comp = [(sy, sx)]
                    vis[sy, sx] = True
                    cq: deque[Tuple[int, int]] = deque([(sy, sx)])
                    while cq:
                        cy, cx = cq.popleft()
                        for ny in range(max(0, cy - 2), min(h, cy + 3)):
                            for nx in range(max(0, cx - 2), min(w, cx + 3)):
                                if fg[ny, nx] and not vis[ny, nx]:
                                    vis[ny, nx] = True
                                    comp.append((ny, nx))
                                    cq.append((ny, nx))
                    if len(comp) < min_comp_px:
                        for py, px in comp:
                            fg[py, px] = False

    clean = np.clip(arr, 0, 255).astype(np.uint8)
    exact_mag_fg = fg & (clean[:, :, 0] == 255) & (clean[:, :, 1] == 0) & (clean[:, :, 2] == 255)
    clean[exact_mag_fg, 2] = 254
    return clean, fg


def apply_bayer_dither_rgb(rgb: np.ndarray, fg: Optional[np.ndarray] = None,
                           strength: int = 3) -> np.ndarray:
    """Apply subtle 2x2 ordered Bayer dithering on non-outline foreground pixels for RGB555."""
    h, w, _ = rgb.shape
    bayer = np.tile(BAYER_2X2, ((h + 1) // 2, (w + 1) // 2))[:h, :w] * strength
    arr = rgb.astype(np.int16)
    luma = (arr[:, :, 0] + arr[:, :, 1] * 2 + arr[:, :, 2]) >> 2
    active = (luma >= 18) & (luma <= 244)
    if fg is not None:
        active &= fg
    out = arr.copy()
    for ch in range(3):
        plane = out[:, :, ch]
        plane[active] = np.clip(plane[active] + bayer[active], 0, 255)
    return out.astype(np.uint8)
