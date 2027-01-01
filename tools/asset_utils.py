#!/usr/bin/env python3
"""asset_utils.py — Extension-tolerant asset resolver, #FF00FF de-halo matting & RGB555 Bayer codec.

HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, Masterpiece Edition)
"""

from __future__ import annotations

from pathlib import Path
from typing import List, Optional, Sequence, Tuple
import numpy as np
from scipy import ndimage

SUPPORTED_IMG_EXTS = (".png", ".jpg", ".jpeg", ".PNG", ".JPG", ".JPEG")
BAYER_2X2 = np.array([[-3, 1], [3, -1]], dtype=np.int16)


def resolve_raw_asset(assets_dir: str | Path, stem_or_name: str,
                      fallbacks: Sequence[str] = ()) -> Path:
    """Resolve an asset in assets_dir regardless of whether it is .png, .jpg, or .jpeg."""
    base_dir = Path(assets_dir)
    for cand in (stem_or_name, *fallbacks):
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
    """Build an index-compatible 16-color Mud Palette from a hero's normal RGB555 palette."""
    out = [0x8000]
    for w in list(normal_words)[1:16]:
        r, g, b = neogeo16_to_rgb24(int(w))
        luma = (299 * r + 587 * g + 114 * b) // 1000
        if luma <= 36:
            out.append(rgb24_to_neogeo16(14, 11, 8))
        elif keep_red_bandana and r >= 115 and (r - g) >= 44 and (r - b) >= 44:
            out.append(rgb24_to_neogeo16(min(224, max(128, (r * 7) // 8)), max(18, g // 2), max(16, b // 2)))
        else:
            out.append(rgb24_to_neogeo16(
                min(148, 30 + (luma * 112) // 255),
                min(112, 22 + (luma * 84) // 255),
                min(72, 14 + (luma * 50) // 255),
            ))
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
    """Strip #FF00FF background -> index 0 (strict_blood_magenta preserves 100% of reds with B < 90)."""
    arr = rgb.astype(np.int16).copy()
    r, g, b = arr[:, :, 0], arr[:, :, 1], arr[:, :, 2]
    mag_excess = np.minimum(r, b) - g

    if strict_blood_magenta:
        # Strict blood/bandana/beret/brick-safe rule: R>=180 && G<=70 && B>=170 && (B-G)>=100
        pure_mag = (r >= 180) & (g <= 70) & (b >= 170) & ((b - g) >= 100)
        soft_mag = pure_mag | ((r >= 165) & (g <= 76) & (b >= 158) & ((b - g) >= 92))
    else:
        pure_mag = ((r >= 180) & (g <= 90) & (b >= 180)) | (
            (r > 170) & (b > 165) & (g < 98) & (mag_excess > 88) & (np.abs(r - b) < 48)
        ) | ((r >= 195) & (b >= 135) & (g <= 62) & ((b - g) >= 92))
        soft_mag = pure_mag | ((r > 148) & (b > 144) & (g < 100) & (mag_excess > 72) & (np.abs(r - b) < 48))
        if strip_mag_shadow:
            soft_mag |= (mag_excess >= 44) & (np.abs(r - b) <= 44) & (g < 86)

    lbl_bg, n_bg = ndimage.label(soft_mag)
    if n_bg > 0:
        b_ids = np.unique(np.concatenate([lbl_bg[0, :], lbl_bg[-1, :], lbl_bg[:, 0], lbl_bg[:, -1]]))
        lut = np.zeros(n_bg + 1, dtype=bool)
        lut[b_ids[b_ids > 0]] = True
        bg = lut[lbl_bg]
    else:
        bg = np.zeros(rgb.shape[:2], dtype=bool)

    if preserve_dither_holes:
        bg |= pure_mag
    fg = ~bg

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
        pink_fringe = fg & adj_bg & (
            ((mag_excess > 48) & (np.abs(r - b) < 46)) | ((r >= 175) & (b >= 120) & (g <= 78) & ((b - g) >= 72))
        )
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
        bleed_edge = fg & (r >= 140) & (b >= 125) & ((b - g) >= 65)
        if bleed_edge.any():
            arr[bleed_edge, 2] = np.minimum(g[bleed_edge] + 18, 52)

    if min_comp_px > 1 and fg.any():
        dil = ndimage.binary_dilation(fg, structure=np.ones((3, 3), dtype=bool), iterations=1)
        lbl_fg, n_fg = ndimage.label(dil, structure=np.ones((3, 3), dtype=bool))
        if n_fg > 0:
            cnts = np.bincount((lbl_fg * fg).ravel(), minlength=n_fg + 1)
            cnts[0] = 0
            fg &= (cnts[lbl_fg] >= min_comp_px)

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
