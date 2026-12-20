# HUNTER PREDATOR (`v1.0.0`) — SNK Neo Geo CD / CDZ (TATE Arcade Edition)

*Tactical Arcade Score-Attack Survivor* développé en **C99 & Assembleur Motorola 68000 (@ 12 MHz)** et **Assembleur Zilog Z80 (YM2610 FM/SSG/ADPCM-A)** avec **NGDevKit**, conçu exclusivement pour l'architecture matérielle **SNK Neo Geo CD / CDZ** (`NEO-GRC` / `NEO-GRC2`, DRAM 7 Mo) en orientation verticale **TATE (`224x320`)** avec **Stick 8 directions + 3 boutons (A, B, C) + START**.

---

## Installation Directe (Aucune Compilation Requise)

L'image disque RAW **`MODE1/2352`** prête à jouer et ses médias EmulationStation sont fournis statiquement dans [`dist/neogeocd/`](dist/neogeocd/) :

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
2. Assurez-vous que votre BIOS officiel **SNK Neo Geo CD / CDZ** (`neocdz.zip` / `neocd.bin` / `top-sp1.bin` / `uni-bioscd.rom` + `000-lo.lo`, non inclus dans ce dépôt pour raisons légales) est présent dans le dossier BIOS de votre système, ou utilisez une console **Neo Geo CD / CDZ** matérielle. Le disque démarre automatiquement après le logo `NEO-GEO CD`.
3. Sur un écran horizontal 16:9, activez une rotation vidéo de **90°** dans les options d'affichage (sur un moniteur d'arcade physique tourné en TATE 90° anti-horaire, laissez la rotation à **0°**).

---

## 1. Architecture Matérielle SNK Neo Geo CD / CDZ

- **Disque RAW Single-File `MODE1/2352` (`ECMA-130`) + `ISO9660 Level 1` + `IPL.TXT`** :
  - Secteurs RAW complets de **`2352` octets** conformes au Yellow Book / ECMA-130 : Sync `12 o` (`00 FF..FF 00`), en-tête MSF BCD `4 o` (`lba + 150`, `00:02:16` au PVD secteur 16, Mode `0x01`), données `ISO9660 Level 1` `2048 o` (noms 8.3 MAJUSCULES sans `;1`, `CPY.TXT`/`BIB.TXT`/`ABS.TXT` officiels SNK, postgap `150` secteurs), CRC-32 EDC `4 o` (`0xD8018001`), champ intermédiaire `8 o` et parités Reed-Solomon RSPC P (`172 o`) + Q (`104 o`), suivis d'une piste `TRACK 02 AUDIO` silencieuse dans le même fichier unique `hunter_predator.bin`.
  - Chargement initial en DRAM (`7 Mo`) orchestré par `IPL.TXT` (`CR+LF` + `0x1A`) :
    1. `HUNTER.FIX` (`128 Ko` — police et tuiles HUD `8x8` pré-pivotées à 90° en FIX DRAM)
    2. `HUNTER.SPR` (`128 Ko` — `842` tuiles `16x16` actives encodées selon l'entrelacement 4 plans `(p1, p0, p3, p2)` de la Sprite DRAM Neo Geo CD)
    3. `HUNTER.Z80` (`32 Ko <= 64 Ko` — pilote audio temps réel Z80 en Z80 RAM)
    4. `HUNTER.PCM` (`512 Ko` — banque d'échantillons YM2610 ADPCM-A 18,5 kHz en PCM DRAM)
    5. `HUNTER.PRG` (`~65 Ko` — exécutable 68000 big-endian natif non byte-swappé en Program DRAM `0x000000..0x07FFFF`)
- **Bootstrap `NEO-GRC` / `NEO-GRC2` (`src/neocd_crt0.s` & `src/neocd.ld`)** :
  - Table des vecteurs 68000 adaptée au câblage `NEO-GRC` de la Neo Geo CD : **VBlank sur Vecteur 26 / Level 2 (`0x000068`)**, Timer LSPC2 sur Vecteur 25 / Level 1 (`0x000064`), trampolines CD-ROM universels sur `0x54..0x5C` (`0xC00054..5C`), bascule matérielle des vecteurs sur la DRAM programme (`REG_SWPROM` `0x3A0013` + `NEO-GRC` `0xFF016D`), sélection FIX DRAM (`REG_CRTFIX` `0x3A001B`), Palette Bank 0 (`REG_PALBANK0` `0x3A000F`) et pile superviseur à `0x10F300` préservant l'espace System ROM (`0x10F300..0x10FFFF`).
  - En-tête `0x100..0x200` conforme au System ROM CDZ : `"NEO-GEO\0"`, `NGH = 0x0202`, `Eyecatcher = 0x02` (`0x114`), tables Software DIPs (`JP`/`US`/`EU`) et `Security Code` officiel SNK (61 mots) pointé à `0x182`.
- **Moteur Vidéo LSPC2 TATE (`224x320` sur `320x224`)** :
  - Carte `1024x1024` (4 biomes) rendue par un **buffer circulaire de 21 sprites matériels chaînés (`sticky bit`, IDs `1..21`)** avec streaming VBlank incrémental, sous les plafonds stricts de `380` sprites au total et `96` sprites par scanline à **60 FPS constants**.
- **Sauvegarde Interne Neo Geo CD (`8 Ko` Backup RAM)** :
  - Persistance des *Dog Tags*, des 9 compétences de l'arbre QG 3×3 et du **Top 5 High-Scores** (initiales 3 lettres) via l'API BIOS Memory Card Neo Geo CD (`BIOSF_CRDACCESS` / `bios_card()`) et la Backup RAM interne `8 Ko` (`0x800000`, octets impairs) protégée par `CRC16`.

---

## 2. Compilation & Auto-Vérification depuis les Sources (`Makefile`)

Outils requis (**NGDevKit 0.5** + Python 3) :
- `m68k-neogeo-elf-gcc`, `m68k-neogeo-elf-objcopy`, `m68k-neogeo-elf-size`
- `z80-neogeo-ihx-sdasz80`, `z80-neogeo-ihx-sdldz80`, `z80-neogeo-ihx-sdobjcopy`
- `adpcmtool.py`, `python3` (`Pillow`, `numpy`)

```bash
# Nettoyage complet + compilation 68000/Z80 + génération RAW MODE1/2352 BIN + CUE
make distclean && make -j4

# Mise à jour du dossier statique prêt à copier dist/neogeocd/
make dist

# Auto-vérification ECMA-130 (Sync, MSF BCD 00:02:16, EDC & syndromes ECC P/Q)
python3 tools/iso_to_mode1_2352.py --verify-bin dist/neogeocd/hunter_predator.bin --verify-cue dist/neogeocd/hunter_predator.cue
```

---

## 3. Contrôles Arcade (Stick 8 Directions + 3 Boutons A / B / C + START)

| Entrée | En Combat (Hors de la Boue) | Dans une Flaque de Boue (`MUD`) | Menus / QG RPG / Drop Cards |
| :--- | :--- | :--- | :--- |
| **Stick 8 dir.** | Déplacement 8 directions, *kiting* sous les pièges, exploration POIs | Repositionnement furtif (`HEAT = 0%`) | Navigation curseur / Choix initiales `A..Z` |
| **Bouton A** | **Relâché** : Tir 100 % automatique (+Chaleur)<br>**Maintenu** : **Mode Silence** (coupe le tir, refroidissement rapide) + **Auto-Magnet** (*Dog Tags*) | Maintient le silence thermique & aspire les *Dog Tags* à distance | Acheter compétence QG / Choisir **Carte [A]** / Valider lettre |
| **Bouton B** | **Près d'un piège (`< 24 px`)** : **Déclenche le piège** (*Trap-Kill* `+2500`)<br>**Sinon** : **Mud Dash** (roulade invincible) / **Perfect Dodge** sur lock laser | **SWITCH D'ESCOUADE** : Relais immédiat au survivant suivant + onde de boue répulsive (réserve régénère ses PV) | Choisir directement la **Drop Card [B]** |
| **Bouton C** | **Overdrive Thermique** (jauge `100 %`) : flash thermique, brise tous les camouflages Predators à l'écran + attaque ultime du héros | Sortie d'embuscade explosive en Overdrive | Choisir directement la **Drop Card [C]** |
| **START** | — | — | Lancer partie / Déployer depuis le QG / Passer Cutscene |

---

## 4. Architecture du Code Source (`100 % <= 400 lignes`)

| Fichier | Rôle |
| :--- | :--- |
| `src/neocd_crt0.s` / `src/neocd.ld` | Vecteurs `NEO-GRC` (`0x68` VBlank, `0x64` Timer), trampolines CD `0x54..0x5C`, en-tête CDZ & DRAM map |
| `src/main.c` | Boucle principale 60 Hz, *hitstop*, *screen shake* caméra et enchaînement *Endless Loops* |
| `src/tate_video.c` | Moteur LSPC2 TATE : buffer circulaire de 21 sprites BG chaînés, staging entités `24..380` & VBlank |
| `src/fix_hud.c` | Couche `FIX` TATE (`28x40`), télémétrie LSPC2, chrono `MM:SS`, barre Boss & alertes |
| `src/ui_screens.c` | Écran-titre pixel art, Attract Mode (Ranking + Démo IA), Difficulté, QG RPG 3×3, Cutscenes & Initiales |
| `src/rpg_save.c` | Persistance Backup RAM interne Neo Geo CD `8 Ko` (`0x800000` / `BIOSF_CRDACCESS` + `CRC16`), arbre 3×3 & *Drop Cards* |
| `src/sound.c` / `sound/z80_driver.s` | File non bloquante `REG_SOUND` & pilote Z80 YM2610 (`<= 64 Ko`, 6 canaux ADPCM-A + séquenceur FM/SSG) |
| `src/player.c` / `src/squad.c` | Physique `8.8`, boue/eau (*Sang Froid*), *Mud Dash*, switch d'escouade des 5 héros & Overdrives |
| `src/weapons.c` | Armes automatiques Manhattan des 5 héros, grenades M203, flares, *Balles Perforantes* & Auto-Magnet |
| `src/enemies.c` / `src/laser_fx.c` | Horde thermique, patrouille LFSR, camouflage Predator 3 niveaux, laser 3 points & *Perfect Dodge* |
| `src/map_poi.c` / `src/traps.c` | Carte `64x64` à 4 biomes, 8 POIs avec flèches HUD et 12 pièges environnementaux interactifs |
| `src/director.c` | Séquencement de 10:00, Boss *Elder Predator* en 2 phases dans le Cratère & sprint hélico `00:20` |
| `tools/build_neocd_assets.py` | Convertisseur et validateur des binaires Neo Geo CD (`.PRG`, `.SPR`, `.FIX`, `.Z80 <= 64 Ko`, `.PCM`) |
| `tools/make_neocd_iso.py` | Générateur `ISO9660 Level 1` (`-N`, postgap `150` secteurs) + `IPL.TXT` & marqueurs SNK |
| `tools/iso_to_mode1_2352.py` | Encodeur & vérificateur ECMA-130 RAW `MODE1/2352` (`.bin + .cue`, Sync, MSF BCD, EDC & ECC RSPC P/Q) |
| `tools/package_neocd.py` | Assemblage du dossier statique prêt à copier `dist/neogeocd/` (`BIN`, `CUE`, `XML`, `PNG`) |
