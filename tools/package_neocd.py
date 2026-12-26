#!/usr/bin/env python3
"""package_neocd.py — Populate static ready-to-copy dist/neogeocd/ bundle (zero scripts)."""

from __future__ import annotations

import argparse
from pathlib import Path
import shutil
import numpy as np
from PIL import Image, ImageEnhance

from asset_utils import matte_magenta_clean, resolve_raw_asset
from iso_to_mode1_2352 import verify_mode1_2352_disc

GAMELIST_DESC_FR = (
    "HUNTER PREDATOR est un Tactical Arcade Score-Attack Survivor 100 % en français en format "
    "4:3 horizontal natif (320x224) pour SNK Neo Geo CD / CDZ (Stick 8 directions + Roulade A/B "
    "+ START). Explorez un donjon de jungle procédural 4096x2048 coupé par une crevasse "
    "abyssale et son pont obligatoire, libérez les otages alliés sur le radar tactique, ramassez "
    "les bombes C4 automatiques 2s et les plaques militaires pour déclencher la Roulette Predator "
    "(6 armes cumulatives LV.1..5), terrassez l'Elder Predator et saisissez l'échelle du Huey !"
)


def compose_v2_title_art(assets_dir: Path) -> Image.Image:
    bg = np.array(
        Image.open(resolve_raw_asset(assets_dir, "hd_title_bg_clean", ("hd_title_screen",))).convert("RGB").resize((640, 480), Image.Resampling.LANCZOS),
        dtype=np.uint8,
    )
    v2_path = resolve_raw_asset(assets_dir, "hd_title_logo_v2", ("hd_title_screen",))
    if "logo_v2" in v2_path.name:
        raw = np.array(Image.open(v2_path).convert("RGB"), dtype=np.uint8)
        clean, fg = matte_magenta_clean(raw, preserve_dither_holes=True, min_comp_px=10)
        for (y0, y1, x0, x1), (dx, dy, dw, dh) in (
            ((112, 660, 54, 2257), (64, 52, 512, 128)),
            ((736, 989, 506, 1804), (160, 192, 320, 64)),
            ((1532, 1672, 1208, 2248), (176, 382, 288, 42)),
        ):
            sub_c, sub_f = clean[y0:y1, x0:x1], fg[y0:y1, x0:x1]
            ys, xs = np.where(sub_f)
            sc = sub_c[int(ys.min()):int(ys.max()) + 1, int(xs.min()):int(xs.max()) + 1].copy()
            sf = sub_f[int(ys.min()):int(ys.max()) + 1, int(xs.min()):int(xs.max()) + 1].copy()
            mk = sf.copy()
            for _ in range(4):
                emp = ~mk
                if not emp.any():
                    break
                for oy, ox in ((-1, 0), (1, 0), (0, -1), (0, 1)):
                    sm, sr = np.roll(np.roll(mk, oy, axis=0), ox, axis=1), np.roll(np.roll(sc, oy, axis=0), ox, axis=1)
                    take = emp & sm
                    sc[take], mk[take] = sr[take], True
            rc = np.array(Image.fromarray(sc, "RGB").resize((dw, dh), Image.Resampling.BOX), dtype=np.uint8)
            rm = np.array(Image.fromarray((sf.astype(np.uint8)) * 255, "L").resize((dw, dh), Image.Resampling.BOX), dtype=np.uint8) >= 112
            dst = bg[dy:dy + dh, dx:dx + dw]
            dst[rm] = rc[rm]
    return Image.fromarray(bg, "RGB")


def make_box_preview(title_img: Image.Image) -> Image.Image:
    preview = ImageEnhance.Contrast(title_img.convert("RGB").resize((640, 480), Image.Resampling.LANCZOS)).enhance(1.06)
    return preview.quantize(colors=256, method=Image.Quantize.MEDIANCUT)


def make_marquee(title_img: Image.Image) -> Image.Image:
    sw, sh = title_img.size
    crop = title_img.crop((int(sw * 0.08), int(sh * 0.08), int(sw * 0.92), int(sh * 0.58)))
    crop = crop.convert("RGBA").resize((520, 234), Image.Resampling.LANCZOS)
    w, h = crop.size
    px = crop.load()
    for y in range(h):
        ny = (y - h * 0.5) / (h * 0.5)
        for x in range(w):
            nx = (x - w * 0.5) / (w * 0.5)
            edge = max(abs(nx), abs(ny))
            if edge > 0.86:
                fade = max(0.0, 1.0 - (edge - 0.86) / 0.14)
                r, g, b, _ = px[x, y]
                px[x, y] = (r, g, b, int(255 * fade))
    return crop


def build_gamelist_xml() -> str:
    return f"""<?xml version="1.0" encoding="utf-8"?>
<gameList>
  <game>
    <path>./hunter_predator.cue</path>
    <name>HUNTER PREDATOR</name>
    <desc>{GAMELIST_DESC_FR}</desc>
    <image>./images/hunter_predator-image.png</image>
    <marquee>./images/hunter_predator-marquee.png</marquee>
    <developer>Nicolas Duplessier</developer>
    <publisher>Bellevue Studio / Le Bunker</publisher>
    <releasedate>20261222T000000</releasedate>
    <players>1</players>
    <genre>Shoot'em Up / Action</genre>
  </game>
</gameList>
"""


def main() -> None:
    ap = argparse.ArgumentParser(description="Build static dist/neogeocd/ release folder.")
    ap.add_argument("--cue", type=Path, required=True)
    ap.add_argument("--bin", type=Path, required=True)
    ap.add_argument("--assets-dir", type=Path, default=Path("assets_raw"))
    ap.add_argument("--title-image", type=Path, default=None)
    ap.add_argument("--dist-dir", type=Path, default=Path("dist"))
    args = ap.parse_args()

    verify_mode1_2352_disc(args.bin, args.cue)

    if args.dist_dir.exists():
        shutil.rmtree(args.dist_dir)
    neocd_dir = args.dist_dir / "neogeocd"
    img_dir = neocd_dir / "images"
    img_dir.mkdir(parents=True, exist_ok=True)

    shutil.copy2(args.cue, neocd_dir / "hunter_predator.cue")
    shutil.copy2(args.bin, neocd_dir / "hunter_predator.bin")
    (neocd_dir / "gamelist.hunter_predator.xml").write_text(build_gamelist_xml(), encoding="utf-8")

    title_im = Image.open(args.title_image) if (args.title_image and args.title_image.is_file()) else compose_v2_title_art(args.assets_dir)
    make_box_preview(title_im).save(img_dir / "hunter_predator-image.png", optimize=True)
    make_marquee(title_im).save(img_dir / "hunter_predator-marquee.png", optimize=True)
    print(f"[package_neocd] Ready -> {neocd_dir}/ (from hd_title_logo_v2)")


if __name__ == "__main__":
    main()
