#!/usr/bin/env python3
"""package_neocd.py — Populate static ready-to-copy dist/neogeocd/ bundle (zero scripts)."""

from __future__ import annotations

import argparse
from pathlib import Path
import shutil
from PIL import Image, ImageEnhance

from asset_utils import resolve_raw_asset
from iso_to_mode1_2352 import verify_mode1_2352_disc

GAMELIST_DESC_FR = (
    "HUNTER PREDATOR est un Tactical Arcade Score-Attack Survivor 100 % en français en format "
    "4:3 horizontal natif (320x224) pour SNK Neo Geo CD / CDZ (Stick 8 directions + 3 boutons "
    "A/B/C + START). Explorez un donjon de jungle procédural 4096x2048 coupé par une crevasse "
    "abyssale et son pont obligatoire, cachez-vous sous 350+ palmiers destructibles ou dans la "
    "boue pour briser la visée laser Predator, récoltez les trophées de chasse pour déclencher "
    "la Roulette de Palier (LV.1..5 sur 12 médaillons), écrasez l'Elder Predator sous les pièges "
    "et accrochez-vous à l'échelle du Huey lors de l'extraction finale ! "
    "Bande-son native YM2610 (FM/SSG/ADPCM-A) 7 thèmes."
)


def make_box_preview(title_img: Image.Image) -> Image.Image:
    preview = title_img.convert("RGB").resize((640, 480), Image.Resampling.LANCZOS)
    preview = ImageEnhance.Contrast(preview).enhance(1.06)
    return preview.quantize(colors=256, method=Image.Quantize.MEDIANCUT)


def make_marquee(title_img: Image.Image) -> Image.Image:
    sw, sh = title_img.size
    crop = title_img.crop((int(sw * 0.15), int(sh * 0.12), int(sw * 0.85), int(sh * 0.52)))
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
    <developer>Nicolas Housset</developer>
    <publisher>COMMANDO TEAM</publisher>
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

    title_path = args.title_image
    if title_path is None or not title_path.is_file():
        title_path = resolve_raw_asset(args.assets_dir, "hd_title_screen", ("title_screen",))

    if args.dist_dir.exists():
        shutil.rmtree(args.dist_dir)
    neocd_dir = args.dist_dir / "neogeocd"
    img_dir = neocd_dir / "images"
    img_dir.mkdir(parents=True, exist_ok=True)

    shutil.copy2(args.cue, neocd_dir / "hunter_predator.cue")
    shutil.copy2(args.bin, neocd_dir / "hunter_predator.bin")
    (neocd_dir / "gamelist.hunter_predator.xml").write_text(build_gamelist_xml(), encoding="utf-8")

    title_im = Image.open(title_path)
    make_box_preview(title_im).save(img_dir / "hunter_predator-image.png", optimize=True)
    make_marquee(title_im).save(img_dir / "hunter_predator-marquee.png", optimize=True)
    print(f"[package_neocd] Ready -> {neocd_dir}/ (from {title_path.name})")


if __name__ == "__main__":
    main()
