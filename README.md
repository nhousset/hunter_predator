# HUNTER PREDATOR (`v1.0.0`) — SNK Neo Geo CD / CDZ (Édition 4:3 Horizontale Française)

*Tactical Arcade Score-Attack Survivor* **100 % en français**, développé en **C99 & Assembleur Motorola 68000 (@ 12 MHz)** et **Assembleur Zilog Z80 (YM2610 ADPCM-A)** avec **NGDevKit**, conçu exclusivement pour l'architecture matérielle **SNK Neo Geo CD / CDZ** (`NEO-GRC` / `NEO-GRC2`, DRAM 7 Mo) en format **4:3 horizontal natif (`320x224`)** avec **Stick 8 directions + 3 boutons (A, B, C) + START** et bande-son stéréo **Red Book CD-DA**.

---

## Installation Directe (Aucune Compilation Requise)

L'image disque Mixed-Mode **`MODE1/2352` + `AUDIO`** prête à jouer et ses médias EmulationStation sont fournis statiquement dans [`dist/neogeocd/`](dist/neogeocd/) :

```text
dist/neogeocd/
├── hunter_predator.cue
├── hunter_predator.bin
├── gamelist.hunter_predator.xml
└── images/
    ├── hunter_predator-image.png
    └── hunter_predator-marquee.png
```

1. Copiez manuellement le contenu de [`dist/neogeocd/`](dist/neogeocd/) (`hunter_predator.cue`, `hunter_predator.bin` et, si souhaité, `images/` + l'entrée de `gamelist.hunter_predator.xml`) dans votre répertoire de jeux **`neogeocd`** (par exemple `/userdata/roms/neogeocd/` sur Batocera, ou directement sur un ODE / graveur CD-R Disc-At-Once pour console Neo Geo CD / CDZ).
2. Assurez-vous que votre BIOS officiel **SNK Neo Geo CD / CDZ** (`neocdz.zip` / `neocd.bin` / `top-sp1.bin` / `uni-bioscd.rom` + `000-lo.lo`, non inclus dans ce dépôt pour raisons légales) est présent dans le dossier BIOS de votre système, ou utilisez une console **Neo Geo CD / CDZ** matérielle. Le disque démarre automatiquement en **4:3 horizontal natif (`320x224`)** après le logo `NEO-GEO CD` — aucune rotation d'écran n'est nécessaire.

---

## 1. Architecture Matérielle SNK Neo Geo CD / CDZ

- **Disque Mixed-Mode Single-File `MODE1/2352` (`ECMA-130`) + Pistes `CD-DA` (`Red Book`)** :
  - `TRACK 01 MODE1/2352` : secteurs RAW complets de **`2352` octets** conformes au Yellow Book / ECMA-130 (Sync `12 o` `00 FF..FF 00`, en-tête MSF BCD `4 o` à `lba + 150`, système `ISO9660 Level 1` `2048 o` en noms 8.3 MAJUSCULES sans `;1`, `CPY.TXT`/`BIB.TXT`/`ABS.TXT` officiels SNK, postgap `150` secteurs, CRC-32 EDC `4 o` et parités Reed-Solomon RSPC P `172 o` + Q `104 o`).
  - `TRACK 02..NN AUDIO` : pistes musicales stéréo Red Book CD-DA (`44,1 kHz`, 16-bit signed LE, pregap `INDEX 00` de `150` secteurs chacune) converties depuis `music_raw/` et pilotées en boucle matérielle par `BIOSF_CDDACMD` (`jsr $C0056A`), pendant que le Z80 mixe les bruitages d'impact YM2610 ADPCM-A.
  - Chargement initial en DRAM (`7 Mo`) orchestré par `IPL.TXT` (`CR+LF` + `0x1A`) :
    1. `HUNTER.FIX` (`128 Ko` — police droite `8x8`, accents français `À/Ç/È/É/Ê/Î/Ô/Û` et tuiles HUD en FIX DRAM)
    2. `HUNTER.SPR` (`256 Ko` — `1582` tuiles `16x16` actives multi-frames encodées selon l'entrelacement 4 plans `(p1, p0, p3, p2)` de la Sprite DRAM Neo Geo CD)
    3. `HUNTER.Z80` (`32 Ko <= 64 Ko` — pilote audio temps réel Z80 en Z80 RAM)
    4. `HUNTER.PCM` (`<= 512 Ko` — banque d'échantillons YM2610 ADPCM-A 18,5 kHz en PCM DRAM)
    5. `HUNTER.PRG` (`~70 Ko` — exécutable 68000 big-endian natif non byte-swappé en Program DRAM `0x000000..0x07FFFF`)
- **Bootstrap `NEO-GRC` / `NEO-GRC2` (`src/neocd_crt0.s` & `src/neocd.ld`)** :
  - Table des vecteurs 68000 adaptée au câblage `NEO-GRC` de la Neo Geo CD : **VBlank sur Vecteur 26 / Level 2 (`0x000068`)**, Timer LSPC2 sur Vecteur 25 / Level 1 (`0x000064`), trampolines CD-ROM universels sur `0x54..0x5C`, bascule matérielle des vecteurs sur la DRAM programme (`REG_SWPROM` `0x3A0013` + `NEO-GRC` `0xFF016D`), sélection FIX DRAM (`REG_CRTFIX` `0x3A001B`), Palette Bank 0 (`REG_PALBANK0` `0x3A000F`) et pile superviseur à `0x10F300`.
  - En-tête `0x100..0x200` conforme au System ROM CDZ : `"NEO-GEO\x02"` (mode Direct `BIOSF_CDDACMD` avec `$13A = 0x0000`), `NGH = 0x0202`, `Eyecatcher = 0x02` (`0x114`), tables Software DIPs françaises et `Security Code` officiel SNK (61 mots) pointé à `0x182`.
- **Moteur Vidéo LSPC2 4:3 Horizontal (`320x224`)** :
  - Carte `1024x1024` (4 biomes) rendue par un **buffer circulaire de 21 colonnes matérielles LSPC2 de 15 tuiles de haut (`sticky bit`, IDs `1..21`)** avec streaming VBlank incrémental, sous les plafonds stricts de `380` sprites au total et `96` sprites par scanline à **60 FPS constants**.
- **Sauvegarde Interne Neo Geo CD (`8 Ko` Backup RAM)** :
  - Persistance des *Plaques*, des 9 compétences de l'arbre QG 3×3 et du **Top 5 Meilleurs Scores** (initiales 3 lettres) via l'API BIOS Memory Card Neo Geo CD (`BIOSF_CRDACCESS` `$C00468`) et la Backup RAM interne `8 Ko` (`0x800000`, octets impairs) protégée par `CRC16`.

---

## 2. Compilation & Personnalisation Audio CD-DA (`Makefile`)

Placez vos pistes `.wav`, `.mp3`, `.ogg` ou `.flac` dans `music_raw/` par ordre alphabétique (`02_menu`, `03_jungle`, `04_night`, `05_boss` — si le dossier est vide, 2 pistes `.wav` témoins sont générées automatiquement), puis lancez :

```bash
# Nettoyage complet + extraction animations + encodage CD-DA + mastering Mixed-Mode BIN + CUE
make distclean && make -j4

# Mise à jour du dossier statique prêt à copier dist/neogeocd/
make dist

# Auto-vérification ECMA-130 + TOC Mixed-Mode CD-DA (Sync, MSF BCD, EDC, ECC P/Q & pistes AUDIO)
python3 tools/iso_to_mode1_2352.py --verify-bin dist/neogeocd/hunter_predator.bin --verify-cue dist/neogeocd/hunter_predator.cue
```

---

## 3. Contrôles Arcade (Stick 8 Directions + 3 Boutons A / B / C + START — D Inactif)

Un écran tutoriel animé **`COMMENT JOUER`** (style *Metal Slug*, 6 secondes, passable via `A` ou `START`) s'affiche après l'écran-titre et dans la boucle *Attract Mode* :

| Entrée | En Combat (Hors de la Boue) | Dans la Boue (`BOUE ACTIVE`) | Menus / QG / Cartes de Largage |
| :--- | :--- | :--- | :--- |
| **Stick 8 dir.** | Déplacement 8 directions, contournement sous les pièges, exploration POIs | Furtivité totale (`THERM 0%`) | Navigation curseur / Choix initiales `A..Z` |
| **Bouton A (Rouge)** | **Relâché** : Tir 100 % automatique (+Chaleur)<br>**Maintenu** : **Silence** (coupe le tir, refroidit) + **Aimant à Plaques** | Silence maintenu + aspiration des plaques à distance | Passer tutoriel / Acheter au QG / Choisir **Carte [A]** |
| **Bouton B (Jaune)** | **Près d'un piège (`< 24 px`)** : **Active le piège** (*Piège Fatal* `+2500`)<br>**Sinon** : **Roulade** / **Esquive Parfaite** sur laser | **RELAIS D'ESCOUADE** : Passe au survivant suivant + éclaboussure répulsive | Choisir directement la **Carte [B]** |
| **Bouton C (Vert)** | **SURCHAUFFE** (jauge `100 %`) : flash thermique, brise les camouflages Predators + arme ultime | **EMBUSCADE** : Sortie explosive de la boue (`+25 %` dégâts) | Choisir directement la **Carte [C]** |
| **Bouton D (Bleu)** | *Non utilisé* | *Non utilisé* | *Non utilisé* |
| **START** | — | — | Lancer partie / Passer tutoriel ou cinématique / Déployer |

---

## 4. Architecture du Code Source (`100 % <= 400 lignes`)

| Fichier | Rôle |
| :--- | :--- |
| `src/neocd_crt0.s` / `src/neocd.ld` | Vecteurs `NEO-GRC` (`0x68` VBlank, `0x64` Timer), `BIOSF_CDDACMD` (`$C0056A`), `BIOSF_CRDACCESS` (`$C00468`) & en-tête CDZ |
| `src/main.c` | Boucle principale 60 Hz, états (`STATE_HOW_TO_PLAY`, QG, Jeu), *hitstop*, secousse caméra & *Cycles* |
| `src/video.c` | Moteur LSPC2 4:3 (`320x224`) : 21 colonnes BG × 15 tuiles (`sticky bit`), H-flip matériel & surbrillance VBlank |
| `src/fix_hud.c` | Couche `FIX` horizontale (`40x28`), décodeur UTF-8 d'accents français, chrono `MM:SS`, barre Boss & alertes |
| `src/ui_screens.c` | Écran-titre, `COMMENT JOUER` animé 360 frames, Classement, Difficulté, QG 3×3, Cinématiques & Fin |
| `src/rpg_save.c` | Persistance Backup RAM interne Neo Geo CD `8 Ko` (`0x800000` + `CRC16`), arbre 3×3 & *Cartes de Largage* |
| `src/sound.c` / `sound/z80_driver.s` | Musiques CD-DA en boucle (`BIOSF_CDDACMD`) + bruitages YM2610 ADPCM-A temps réel (`HUNTER.Z80 <= 64 Ko`) |
| `src/player.c` / `src/squad.c` | Physique `8.8`, animateur multi-frames 8 directions, portraits HUD `32x32`, boue, relais & *Embuscade* |
| `src/weapons.c` | Armes automatiques des 5 commandos, grenades M203, fusées éclairantes, *Balles Perforantes* & aimant |
| `src/enemies.c` / `src/laser_fx.c` | Animations ennemis/molosses/Predators/Elder Boss (état écrasé sous rondin), camouflage & visée 3 points |
| `src/map_poi.c` / `src/traps.c` | Carte `64x64` à 4 biomes, 8 POIs balisés et 12 pièges de rondins géants animés en 4 états |
| `src/director.c` | Séquencement de 10:00, Boss *Elder Predator* en 2 phases dans le Cratère & sprint hélico `00:20` |
| `tools/build_cdda_tracks.py` | Décodage `music_raw/`, découpe des silences, alignement `2352` o Red Book CD-DA & génération `cdda_tracks.h` |
| `tools/build_neocd_assets.py` | Convertisseur et validateur des binaires Neo Geo CD (`.PRG`, `.SPR`, `.FIX`, `.Z80 <= 64 Ko`, `.PCM`) |
| `tools/make_neocd_iso.py` / `tools/iso_to_mode1_2352.py` | Générateur & vérificateur Mixed-Mode `ISO9660 Level 1` + ECMA-130 `MODE1/2352` + `TRACK 02..NN AUDIO` |
| `tools/package_neocd.py` | Assemblage du dossier statique prêt à copier `dist/neogeocd/` (`BIN`, `CUE`, `XML`, `PNG`) |
