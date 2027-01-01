# HUNTER PREDATOR — Roadmap & Checklist Master (SNK Neo Geo CD)

## Phase 1 — Socle Matériel Neo Geo CD & Mastering Red Book [VALIDÉ]
- [x] Boot `crt0` Neo Geo CD, `IPL.TXT`, fichiers système `TITLE_J/U/E.SYS` (7200 octets) et ISO9660 Big-Endian (`MODE1/2352`).
- [x] Mastering `.cue/.bin` multi-pistes (Track 01 Data + Tracks 02..08 CD-DA 44.1 kHz stéréo avec `INDEX 00/01` sans `PREGAP`).
- [x] Double-buffering `Shadow Sprite Buffer` commité au VBlank + purge atomique `video_purge_all_sprites_and_cache()`.

## Phase 2 — Identité Visuelle, Séquence d'Ouverture & Menus Animés [VALIDÉ]
- [x] **Splash 1 — Bellevue Studio** (`hd_splash_bellevue`) + `bellevue-studio.fr` différé + lancement continu de `02_menu.mp3`.
- [x] **Splash 2 — Collaboration Le Bunker** (`hd_splash_bunker`) + `https://www.youtube.com/@TheSkynetBunker` différé.
- [x] **Écran-Titre Sobre** (`hd_title_bg_clean` + `hd_title_logo_v2`) : `PREDATOR`, `HUNTER`, plaque `APPUYEZ SUR START` (zéro mire rouge).
- [x] **Sélection Commando Photo + Animée** (`hd_select_commando_clean` + `hd_select_photo_portraits` + `hd_squad_animations`) : `0=Blain, 1=Billy, 2=Dillon, 3=Dutch Extrême`, portraits `48x48` et reprise `CONTINUER SAUVEGARDE`.
- [x] **Tutoriels Animés 1 & 2** : `COMMENT JOUER` & `OBJECTIF : SAUVER LES OTAGES`.

## Phase 3 — Deck-Builder Rogue-lite, Alignement Cartes & Quota Têtes Predator [VALIDÉ]
- [x] Séparation stricte `CARD_BIG_TILE[10]` (`48x64`) vs `CARD_MINI_TILE[10]` (`16x16`) + table unique verrouillée `g_card_defs[10]`.
- [x] Quota strict Têtes de Predator : Max `2` (`TETE:0/2..2/2`) en `FACILE / NORMAL / DIFFICILE` et `0` (`TETE:---`) en `EXTRÊME`.
- [x] Écran `DIFFICULTE SUIVANTE` (`MAX 3` bonus conservés) + sauvegarde 16 octets `'HUNTER_P'` en Backup RAM Neo Geo CD.

## Phase 4 — Animations Complètes `32x48` Style *Shock Troopers* & Cut-Scene In-Engine [VALIDÉ]
- [x] Commandos `32x48` (`hd_squad_animations` : Idle, Run 6f, Tir rafale, Roulade `A/B`, Machette, Hit).
- [x] Ennemis humains `32x48` (`hd_enemy_animations` -> disparition immédiate derrière geyser + mare rouge, zéro boulette rouge).
- [x] Predators `32x48` & Boss Elder `48x48` (`hd_predator_animations` : camouflage optique, lames, Berserker, Elder Combi-Staff + Slam).
- [x] Cut-Scene in-engine (`STATE_CUTSCENE_VILLAGE`, skippable `START`/`A`) à la sortie du Tunnel Nord vers le Village Fortifié.

## Phase 5 — Architecture de Décor 100 % Continu Style *Shock Troopers* & Props Sprites [VALIDÉ]
- [x] **Chantier 1 — Pipeline Python des 3 Grandes Cartes Continues (`tools/build_continuous_maps.py`, `<= 400` lignes)** :
  - Découpage sans couture en tuiles `16x16` 100 % opaques : Biome 1 `hd_map_base_biome1` (`640x960` = `40x60`), Biome 2 `hd_map_base_biome2` (`768x1024` = `48x64`), Biome 3 `hd_map_base_biome3` (`640x960` = `40x60`).
  - `4` sous-palettes dédiées de `15` couleurs opaques par Biome + déduplication exacte & symétrique (`H-Flip`) -> `g_biome_tilemap`, `g_biome_palmap`.
  - Topographie de collision `g_biome_colmap` calée au pixel près sur les 2 ponts suspendus obliques et le tunnel Nord (Biome 1), la rivière turquoise + 2 ponts en bois + 3 esplanades + porte Nord (Biome 2), et l'escalier + arène circulaire gravée + Tête Monumentale (Biome 3).
- [x] **Chantier 2 — Moteur de Scrolling LSPC2 Continu en `21 x 16` Tuiles (`src/bg_scroll.c`, `src/video.c`)** :
  - Slots `1..21` réservés à la fenêtre glissante toroïdale (`21` colonnes x `16` tuiles = `21` sprites/scanline sur `96`, `SCB2 = 0x0FFF`).
  - Cache différentiel `SCB1` strict (`0` écriture `SCB1` tant que `(cam_x >> 4)` et `(cam_y >> 4)` sont inchangés, mise à jour `SCB3`/`SCB4` uniquement) et bornage strict de la caméra.
- [x] **Chantier 3 — Props & Éléments de Décor en Sprites (`slots 22..75`, `src/biomes.c`)** :
  - Biome 1 : palmiers sur les replats, rochers/caisses destructibles aux abords des 2 ponts suspendus, sacs de sable gardant l'escalier et le tunnel Nord (`8..12` éclaireurs max).
  - Biome 2 : `9` Cabanes `64x64` (`hd_village_huts_biomes`) sur les 3 esplanades dégagées, cours semi-labyrinthiques de palissades bambou, clôtures, sacs de sable, bidons/caisses, `3/5/7/9` Cages d'Otages (`SOS`) et Grande Barricade Cadenassée Rouge sur la porte Nord (`10..15` ennemis max).
  - Biome 3 : totems tribaux, stèles gravées et caisses autour de l'arène circulaire, `8..12` Predators d'élite (`PV x2.5`, 0 humain) + Boss Elder devant la Tête Monumentale -> Extraction Huey UH-1 -> `DIFFICULTE SUIVANTE`.
- [x] **Chantier 4 & 5 — Audit Master `verify_neocd_master.py` & 4 Captures VRAM de Preuve** :
  - `build/preview_continuous_biome1_bridges.png`
  - `build/preview_continuous_biome2_river.png`
  - `build/preview_continuous_biome2_village_huts.png`
  - `build/preview_continuous_biome3_stone_head_boss.png`
  - Mastering `dist/neogeocd/hunter_predator.cue` + `.bin`, commit et push sur `origin/main`.
