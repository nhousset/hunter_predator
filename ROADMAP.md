# HUNTER PREDATOR — Roadmap & Checklist Master (SNK Neo Geo CD)

## Phase 1 — Socle Matériel Neo Geo CD & Mastering Red Book [VALIDÉ]
- [x] Boot `crt0` Neo Geo CD, `IPL.TXT`, fichiers système `TITLE_J/U/E.SYS` (7200 octets) et ISO9660 Big-Endian (`MODE1/2352`).
- [x] Mastering `.cue/.bin` multi-pistes (Track 01 Data + Tracks 02..08 CD-DA 44.1 kHz stéréo avec `INDEX 00/01` sans `PREGAP`).
- [x] Double-buffering `Shadow Sprite Buffer` commité au VBlank + partitionnement strict (`1..299` Monde / `300..360` HUD) + purge atomique `video_purge_all_sprites_and_cache()`.

## Phase 2 — Identité Visuelle, Séquence d'Ouverture & Menus Animés [VALIDÉ]
- [x] **Splash 1 — Bellevue Studio** (`hd_splash_bellevue`) + `bellevue-studio.fr` différé + lancement continu de `02_menu.mp3`.
- [x] **Splash 2 — Collaboration Le Bunker** (`hd_splash_bunker`) + `https://www.youtube.com/@TheSkynetBunker` différé.
- [x] **Écran-Titre Sobre** (`hd_title_bg_clean` + `hd_title_logo_v2`) : `PREDATOR`, `HUNTER`, plaque `APPUYEZ SUR START`.
- [x] **Sélection Commando Photo + Animée** (`hd_select_commando_clean` + `hd_select_photo_portraits`) : curseur doré mobile, portraits photo `48x48`, sprites animés et reprise `CONTINUER SAUVEGARDE (C : CHARGER)`.
- [x] **Tutoriels Animés 1 & 2** : `COMMENT JOUER` & `OBJECTIF : SAUVER LES OTAGES`.

## Phase 3 — Deck-Builder Rogue-lite, Alignement Cartes & Quota Têtes Predator [VALIDÉ]
- [x] Séparation stricte `CARD_BIG_TILE[10]` (`48x64`) vs `CARD_MINI_TILE[10]` (`16x16`) + table unique verrouillée `g_card_defs[10]`.
- [x] Quota strict Têtes de Predator : Max `2` (`TETE:0/2..2/2`) en `FACILE / NORMAL / DIFFICILE` et `0` (`TETE:---`) en `EXTRÊME`.
- [x] Écran `DIFFICULTE SUIVANTE` (`MAX 3` bonus conservés) + sauvegarde 16 octets `'HUNTER_P'` en Backup RAM Neo Geo CD.

## Phase 4 — Refonte Visuelle & Mise en Scène *Shock Troopers* (3 Biomes Tuilés + Animations HD + Cut-Scene) [VALIDÉ]
- [x] **Chantier 1 — Moteur de Décors Fixes Tuilés LSPC2 (`src/tilemap_bg.c`, `src/video.c`)** :
  - Fenêtre matérielle glissante dans `slots 1..80` (`20` buckets `64x64` chaînés par `Sticky Bit` + `16` mares `16x16` en `slots 81..96`), couleur Backdrop dédiée par biome (`#C48E54` Zone 1, `#4B4326` Zone 2, `#2D3620` Zone 3).
  - Cache différentiel `SCB1` (zéro réécriture `SCB1` au scroll intra-tuile, écriture `SCB3`/`SCB4` uniquement) et budget garanti `< 80` sprites/scanline (`< 300` actifs).
  - Table de collisions 2-bits en `O(1)` (`0 = Sol/Route/Pont`, `1 = Gouffre/Rivière`, `2 = Mur solide`).
- [x] **Chantier 2 — Animations Complètes *Shock Troopers* (`tools/`, `src/anim.c`, `src/player.c`, `src/enemies.c`, `src/director.c`)** :
  - Détourage magenta strict `R >= 180 && G <= 70 && B >= 170 && (B - G) >= 100` + flood-fill préservant 100 % des rouges `B < 90` (bandanas, bérets, briques).
  - Commandos `32x48` / `48x48` (`hd_squad_animations` : Idle 2f, Run 6f à `4 VBlanks/frame`, Tir rafale flash 4f, Roulade 4f, Machette 3f, Hit 2f).
  - Ennemis humains `32x48` (`hd_enemy_animations` : Guérilleros coniques, Chargeurs machette, Soldats casqués, Officiers béret rouge, Unités lourdes -> disparition immédiate derrière geyser + mare rouge, zéro boulette ennemie).
  - Predators `32x48` & Boss Elder `48x48` (`hd_predator_animations` : sprint 6f, double taillade 4f, bond 3f, transition camouflage optique 4f, Berserker sans masque, Elder Combi-Staff estoc/balayage + onde de choc Slam 4f).
- [x] **Chantier 3 — Campagne Construite en 3 Zones + Cut-Scene (`src/biomes.c`, `src/cutscene.c`)** :
  - **Zone 1 Canyon (`1024x1792`)** : falaises sculptées, 2 ponts suspendus, palmiers épars, `8..12` éclaireurs max, 0 otage, Arche du Tunnel Nord.
  - **Cut-Scene In-Engine (`STATE_CUTSCENE_VILLAGE`, ~4,5 s, skippable)** : bandes cinéma `FIX`, route pavée + arche bambou, Predator camouflé + cliquetis ADPCM, travelling village/rivière/cage `SOS`, briefing Zone 2.
  - **Zone 2 Village (`1792x1792`)** : routes pavées, rivière + 2 ponts bois, `11` cabanes `64x64`, puits, briques, sacs de sable, `3/5/7/9` cages `SOS`, `10..15` soldats/officiers max, Barricade Nord vers Zone 3.
  - **Zone 3 Sanctuaire (`1280x1536`)** : racines/dalles moussues, muraille d'arbres géants, totems, Tête Monumentale + médaillons, `8..12` Predators d'élite (`PV x2.5`, 0 humain) + Boss Elder -> Extraction Huey UH-1 -> `DIFFICULTE SUIVANTE`.
- [x] **Chantier 4 & 5 — Non-Régression, Audit Master & 4 Captures VRAM** :
  - Validation `tools/verify_neocd_master.py` (`-Wall -Wextra -Werror`, `0` float/malloc/div, `100 %` `<= 400` lignes, `< 300` sprites, `< 80`/scanline).
  - Export VRAM de `build/preview_zone1_canyon_bridge.png`, `build/preview_cutscene_village_entry.png`, `build/preview_zone2_village_paved_river.png` et `build/preview_zone3_temple_head_predators.png`.
  - Mastering `dist/neogeocd/hunter_predator.cue` + `.bin`, commit et push sur `origin/main`.
