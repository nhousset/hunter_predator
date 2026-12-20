# Plan d'Architecture & Jalons — HUNTER PREDATOR (SNK Neo Geo CD / CDZ)

Ce document retrace les 5 jalons d'ingénierie de l'édition **100 % native SNK Neo Geo CD / CDZ** (`RAW MODE1/2352 BIN + CUE`, `NEO-GRC` / `NEO-GRC2`, DRAM 7 Mo).

## Jalon 0 — Bootstrap 68000 Neo Geo CDZ (`neocd_crt0.s`), Projection TATE & `FIX` DRAM
- Configurer `src/neocd.ld`, `src/neocd_crt0.s` (vecteurs `NEO-GRC` inversés `0x68` = VBlank / `0x64` = Timer, trampolines CD-ROM `0x54..0x5C` -> `0xC00054..5C`, `Eyecatcher = 0x02` à `0x114`, `Security Code` SNK officiel à `0x182`, bascule vecteurs DRAM `0x3A0013` + `0xFF016D`) et le `Makefile` produisant `HUNTER.PRG` big-endian non byte-swappé.
- Implémenter `src/tate_video.c` (projection verticale `224x320` -> `320x224`) et `tools/build_rotated_srom.py` (`HUNTER.FIX` `8x8` pré-pivoté à 90°, `<= 128 Ko`).
- Valider l'affichage HUD TATE à 60 FPS constants et la lecture temps réel du Stick 8 directions + 3 boutons A/B/C + START.

## Jalon 1 — Pipeline Graphique IA -> `.SPR` Neo Geo CD (`tools/`)
- Découper et nettoyer les planches `assets_raw/` via `tools/normalize_ai_sheet.py` et `tools/quantize_crom.py` (multiples exacts de `16x16`, quantification 15 couleurs + index 0 transparent).
- Transcoder les tuiles `16x16` au format matériel `HUNTER.SPR` de la Sprite DRAM Neo Geo CD (128 octets/tuile, entrelacement des 4 plans `(p1, p0, p3, p2)`) via `tools/build_neocd_assets.py`.

## Jalon 2 — Scrolling TATE 21 Sprites, Physique `8.8`, Chaleur & Boue
- Implémenter la carte `1024x1024` (`64x64` métatuiles) dans `tate_video.c` et `map_poi.c` via un buffer circulaire de 21 bandes de sprites chaînés (`sticky bit`), en maintenant le budget LSPC2 sous `380` sprites au total et `< 96` par scanline.
- Gérer les collisions terrain (**Boue** = `isMuddy` + `heat = 0`, **Eau** = lavage de la boue, **Solide** = AABB glissant), le `Mud Dash` (Bouton B), le tir 100 % automatique par distance de Manhattan et l'Auto-Magnet (Bouton A maintenu).

## Jalon 3 — Escouade des 5 Commandos (Switch en Boue), Horde & IA Predator
- Implémenter `squad.c` (Dutch, Blain, Billy, Dillon, Anna), le Switch tactique au Bouton B dans la boue (onde répulsive + régénération en réserve) et l'Overdrive thermique au Bouton C.
- Implémenter `enemies.c` et `laser_fx.c` : horde pilotée par la Chaleur, camouflage optique Predator, visée laser triangulaire à 3 points rouges, *Perfect Dodge* et *Counter-Kill*.

## Jalon 4 — Exploration 4 Biomes (POIs), Pièges Interactifs, Timeline 10:00 & Boss Cratère
- Structurer les 4 biomes, les 8 POIs avec flèches directionnelles sur le HUD `FIX`, et les 12 pièges interactifs (`traps.c` : barils, fosses à pieux, rondin suspendu géant du Cratère avec *hitstop* `4f` et *screen shake* `10f`).
- Implémenter `director.c` : compte à rebours `10:00` sans division 68000, duel en 2 phases contre l'**Elder Predator** et sprint final d'autodestruction de `20 s` vers l'hélicoptère.

## Jalon 5 — Audio Z80/YM2610, Arbre RPG Backup RAM CD 8 Ko & Disque RAW `MODE1/2352`
- Intégrer le pilote audio Z80 (`HUNTER.Z80` `<= 64 Ko`) et la banque ADPCM-A (`HUNTER.PCM` `<= 512 Ko`), l'écran-titre TATE, l'Attract Mode, les Cutscenes, la Vraie Fin Rang S et les *Endless Loops*.
- Implémenter `rpg_save.c` sur la **Backup RAM interne 8 Ko de la Neo Geo CD** (`0x800000` / `BIOSF_CRDACCESS` + `CRC16`), puis assembler l'image disque finale RAW `MODE1/2352` `hunter_predator.bin` + `hunter_predator.cue` (Sync/MSF BCD/EDC/ECC ECMA-130 + `IPL.TXT` + `CPY.TXT`/`BIB.TXT`/`ABS.TXT`) dans `dist/neogeocd/`.