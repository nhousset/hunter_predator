# HUNTER PREDATOR (`v2.0.0`) — SNK Neo Geo CD / CDZ (Édition Masterpiece 4:3 Horizontale Française)

*Tactical Arcade Score-Attack Survivor* **100 % en français**, développé en **C99 & Assembleur Motorola 68000 (@ 12 MHz)** et **Assembleur Zilog Z80 (YM2610 ADPCM-A)**, conçu exclusivement pour l'architecture matérielle **SNK Neo Geo CD / CDZ** (`NEO-GRC` / `NEO-GRC2`, DRAM 7 Mo) en format **4:3 horizontal natif (`320x224`)** avec **Stick 8 directions + 3 boutons (A, B, C) + START** et bande-son stéréo **Red Book CD-DA 7 pistes**.

---

## Installation Directe (Aucune Compilation Requise)

L'image disque Mixed-Mode **`MODE1/2352` + `AUDIO`** prête à jouer et ses médias EmulationStation sont fournis dans [`dist/neogeocd/`](dist/neogeocd/) :

```text
dist/neogeocd/
├── hunter_predator.cue
├── hunter_predator.bin
├── gamelist.hunter_predator.xml
└── images/
    ├── hunter_predator-image.png
    └── hunter_predator-marquee.png
```

1. Copiez le contenu de [`dist/neogeocd/`](dist/neogeocd/) (`hunter_predator.cue`, `hunter_predator.bin`, `images/` et l'entrée de `gamelist.hunter_predator.xml`) dans votre répertoire **`neogeocd`** (`/userdata/roms/neogeocd/` sur Batocera / `neocd_libretro`, ODE ou gravure CD-R Disc-At-Once sur console Neo Geo CD / CDZ).
2. Assurez-vous que votre BIOS officiel **SNK Neo Geo CD / CDZ** (`neocdz.zip` / `neocd.bin` / `top-sp1.bin` / `uni-bioscd.rom` + `000-lo.lo`, non inclus) est présent dans le dossier BIOS de votre système. Le disque démarre automatiquement en **4:3 horizontal natif (`320x224`)** après le logo `NEO-GEO CD`.

---

## 1. Architecture Matérielle SNK Neo Geo CD (Front Loader, Top Loader, CDZ & `neocd_libretro`)

- **Disque Mixed-Mode Single-File `MODE1/2352` (`ECMA-130`) + 7 Pistes `CD-DA` (`Red Book`)** :
  - `TRACK 01 MODE1/2352` (`INDEX 01 00:00:00`) : secteurs RAW complets de **`2352` octets** (Sync `12 o`, MSF BCD à `lba + 150`, `ISO9660 Level 1` `2048 o` avec L-Path Table LE et **M-Path Table Big-Endian 68000**, noms 8.3 MAJUSCULES sans `;1`, offsets PVD ECMA-119 `702=CPY.TXT` / `739=ABS.TXT` / `776=BIB.TXT`, chaînes SNK exactes sans octets résiduels, `TITLE_J.SYS` / `TITLE_U.SYS` / `TITLE_E.SYS` de `7200 o = $1C20` générés depuis le logo `144x80` de `hd_title_screen`, postgap `150` secteurs Mode 1, CRC-32 EDC + Reed-Solomon RSPC P/Q sur 100 % des secteurs).
  - `TRACK 02..08 AUDIO` : **7 pistes musicales stéréo Red Book CD-DA** (`02_menu`, `03_jungle`, `04_night`, `05_boss`, `06_victory`, `07_pause`, `08_roulette`) précédées chacune de `150` secteurs PCM silencieux écrits physiquement dans le `.bin` avec `INDEX 00` + `INDEX 01` (**zéro mot-clé `PREGAP`/`POSTGAP`**), pilotées via `BIOSF_CDDACMD` (`jsr $C0056A`) avec reprise automatique de la piste de gameplay après la Pause (`07_pause`) ou la Roulette (`08_roulette`).
  - Chargement initial en DRAM (`7 Mo`) via `IPL.TXT` (`CR+LF` + `0x1A`) :
    1. `HUNTER.FIX` (`128 Ko` — police métallique ombrée SNK `8x8` à dégradé vertical 5 tons + contour noir `1px`, accents français `À/Â/Ç/È/É/Ê/Î/Ô/Û` et jauges HUD)
    2. `HUNTER.SPR` (`~464 Ko` — `3 650` tuiles `16x16` encodées en `(p1, p0, p3, p2)` avec **clustering multi-palettes par tuile `16x16` + tramage Bayer `2x2` RGB555** exploitant **`214` palettes matérielles**)
    3. `HUNTER.Z80` (`32 Ko <= 64 Ko` — pilote audio temps réel Z80 YM2610 ADPCM-A)
    4. `HUNTER.PCM` (`64 Ko <= 512 Ko` — banque d'échantillons ADPCM-A 18,5 kHz)
    5. `HUNTER.PRG` (`~81 Ko` — exécutable MC68000 big-endian `-m68000 -mstrict-align -Wall -Wextra -Werror`, pile à `0x10F300`, vecteurs IRQ CD-ROM du BIOS `$54..$60 -> $C004F2..$C004E0` préservés).

---

## 2. Nouveautés Gameplay & Refonte Visuelle HD

- **Donjon de Jungle Procédural `4096x2048` (`256x128` tuiles / `16x8` méta-blocs)** :
  - Massifs montagneux infranchissables, **crevasse abyssale centrale** (franchissable par les tirs mais bloquant la marche), **Pont obligatoire** (suspendu ou tronc géant), **5 grandes arènes** et couloirs bouclés (**Dead-End Braiding = zéro cul-de-sac**, vérifié par BFS).
  - Grille `O(1)` de **350+ palmiers destructibles** (couronne tramée semi-transparente offrant l'état `COUVERT` et un tir d'embuscade `+50 %` quand le joueur maintient `A` sous un palmier intact ; tronc criblé, chute animée en 4 frames et souche sous les tirs) + ~25 structures destructibles (caisses, coffres, Jeeps, épaves d'hélico, cabanes) abritant **strictement 6 Capsules Dorées rares** par carte.
- **Tir Nerveux Cumulable (`9..12 px/frame`) & Boucle de Chasse Predator** :
  - 12 améliorations cumulables `LV.1..5` (salves composites simple/double/triple, cônes diagonaux, tir arrière, traits cyan perforants, boules de feu, grenades M203 en cloche, mines auto).
  - Les Predators éliminés lâchent des **Trophées** (`+5` à `+250 pts`) remplissant la Jauge de Palier HUD -> déclenche la **Roulette animée 4 frames** (`08_roulette`) et fait grimper la **Menace Predator de 1 à 5 crânes rouges**.
  - **Pause `START`** : ouvre l'écran `AMÉLIORATIONS RÉCOLTÉES` (`07_pause`) présentant les 12 emplacements, niveaux `LV.1..5` et étoiles.
  - **Extraction Finale Animée (`00:20` / mort de l'Elder Predator)** : fumigène vert LZ, ombre grandissante, descente freinée du Huey `96x64`, stationnaire (rotors 4 frames, anneau de poussière, échelle de corde), accrochage du commando sur la 3e pose, décollage cabré et flash nucléaire -> Victoire Cigare (`06_victory`) & `BOUCLE +1`.

---

## 3. Compilation, Captures Quantifiées & Audit Matériel (`Makefile`)

```bash
# Reconstruction complète depuis zéro + mastering BIN/CUE + audit matériel
make distclean && make -j4

# Export des 8 captures PNG 320x224 du rendu quantifié réel Neo Geo (build/preview_*.png)
make previews

# Assemblage de dist/neogeocd/ + audit matériel complet (PVD, M-Path BE, EDC/ECC, CUE, <=400 lignes)
make dist
```

---

## 4. Architecture Modulaire (`100 % des fichiers .c / .h / .py <= 400 lignes`, `0` fichier `.sh`)

| Module | Rôle |
| :--- | :--- |
| `src/neocd_crt0.s` / `src/neocd.ld` | Vecteurs `NEO-GRC` (`$54..$60` BIOS CD, `$68` VBlank), `BIOSF_CDDACMD` (`$C0056A`), `BIOSF_CRDACCESS` |
| `src/cdda_audio.{c,h}` / `src/sound.{c,h}` | Pile BGM 7 pistes CD-DA (reprise auto après Pause/Roulette) + SFX Z80 YM2610 ADPCM-A |
| `src/video.{c,h}` / `src/fix_hud.{c,h}` | Moteur LSPC2 multi-palettes par tuile `16x16`, 21 colonnes BG (`sticky bit`), HUD Tactique `< 96` spr/ligne |
| `src/proc_map.{c,h}` | Générateur procédural `256x128` (Montagnes, Crevasse, Pont obligatoire, 5 Arènes, Braiding + BFS) |
| `src/palm_grid.{c,h}` / `src/destructibles.{c,h}` | Grille `128x64` de 350+ palmiers destructibles (`COUVERT`, chute 4 frames) & ~25 structures + 6 capsules |
| `src/hunt_xp.{c,h}` / `src/ui_pause_upg.{c,h}` | Trophées Predator, Roulette 4 frames, Menace 1..5 crânes, Capsules 3 choix & Pause `AMÉLIORATIONS RÉCOLTÉES` |
| `src/weapons.{c,h}` / `src/player.{c,h}` / `src/squad.{c,h}` | Tirs rapides `9..12 px/f` cumulables `LV.1..5`, 5 commandos `32x48`, boue/couvert, roulade & surcharge |
| `src/enemies.{c,h}` / `src/director.{c,h}` / `src/laser_fx.{c,h}` | Guérilleros/Molosses/Predators `32x48`, Boss Elder `64x64`, visée tri-laser & escalade par crânes |
| `src/heli_extract.{c,h}` / `src/ui_screens.{c,h}` | Séquence d'extraction Huey `96x64` animée, Écran-Titre, `COMMENT JOUER` Metal Slug, QG, Cigare & Classement |
| `tools/normalize_ai_sheet.py` / `tools/quantize_crom.py` | Détourage `#FF00FF` sans halo rose, clustering multi-palettes `16x16` + Bayer `2x2` RGB555 (`208` palettes) |
| `tools/render_previews.py` / `tools/verify_neocd_master.py` | Rendu LSPC2 réel `build/preview_*.png` & auditeur matériel strict Neo Geo CD / `neocd_libretro` |
