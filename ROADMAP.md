# HUNTER PREDATOR — Roadmap & Checklist Master (SNK Neo Geo CD)

## Phase 1 — Socle Matériel Neo Geo CD & Mastering Red Book [VALIDÉ]
- [x] Boot `crt0` Neo Geo CD, `IPL.TXT`, fichiers système `TITLE_J/U/E.SYS` (7200 octets) et ISO9660 Big-Endian (`MODE1/2352`).
- [x] Mastering `.cue/.bin` multi-pistes (Track 01 Data + Tracks 02..08 CD-DA 44.1 kHz stéréo avec `INDEX 00/01` sans `PREGAP`).
- [x] Double-buffering `Shadow Sprite Buffer` commité dès la ligne 0 du VBlank + partitionnement strict (`1..299` Monde / `300..360` HUD) + purge atomique `video_purge_all_sprites_and_cache()` aux frontières d'états.

## Phase 2 — Identité Visuelle, Séquence d'Ouverture & Menus Animés [VALIDÉ]
- [x] **Splash 1 — Bellevue Studio** (`hd_splash_bellevue`) + `bellevue-studio.fr` différé + lancement continu de `02_menu`.
- [x] **Splash 2 — Collaboration Le Bunker** (`hd_splash_bunker`) + `https://www.youtube.com/@TheSkynetBunker` différé.
- [x] **Écran-Titre Sobre** (`hd_title_bg_clean` + `hd_title_logo_v2`) : `PREDATOR`, `HUNTER`, plaque `APPUYEZ SUR START`.
- [x] **Sélection Commando Photo + Animée** (`hd_select_commando_clean` + `hd_select_photo_portraits`) : curseur doré mobile, portraits photo `48x48` + sprites `32x32` animés + reprise `CONTINUER SAUVEGARDE (C : CHARGER)`.
- [x] **Tutoriels Animés 1 & 2** : `COMMENT JOUER` & `OBJECTIF : SAUVER LES OTAGES`.

## Phase 3 — Moteur 60 FPS *Shock Troopers* x *Vampire Survivors* [VALIDÉ]
- [x] Sprites `32x32` normalisés, mouvement sous-pixel `24.8` fluide, *corner-sliding*, sol clair `#58523A` et grandes clairières ouvertes à murs de palmiers fixes opaques (`hd_palm_walls_arena`).
- [x] Suppression totale des boulettes rouges ennemies, des viseurs/flèches rouges et débridage `FPS:60` (`1` seul `wait_vblank()`, cache différentiel `SCB1`, `0` `__divsi3`/`__modsi3`/`__mulsi3`).
- [x] Gore arcade *Metal Slug* (`hd_blood_gore_fx`) avec disparition immédiate des ennemis morts + bombes C4 auto `2,0 s`.

## Phase 4 — Deck-Builder Rogue-lite, Alignement Cartes & Quota Têtes Predator [EN COURS -> VALIDATION]
- [x] **Séparation Stricte `CARD_BIG_TILE[10]` (`48x64` = `3x4` tuiles) vs `CARD_MINI_TILE[10]` (`16x16` = `1x1` tuile)** : deux plages C-ROM contiguës distinctes, palettes vives dédiées `< CROM_MPAL_FIRST_SLOT` sur les mini-icônes `16x16`, grandes cartes `48x64` réservées aux 4 grands cadres d'`ARSENAL TACTIQUE` et aux 3 cadres centraux de `DIFFICULTE SUIVANTE`, mini-icônes `16x16` réservées aux 8 encoches carrées et aux 4 slots d'armes du HUD (`X = 12, 30, 48, 66`, `Y = 42`).
- [x] **Table Unique Verrouillée `g_card_defs[10]` (`src/deck.c`)** : correspondance 1:1 `CardId <-> Sprite Big <-> Sprite Mini <-> Palette <-> Nom & Description` (`0=RAFALE COMMANDO`, `1=TAILLADE MACHETTE`, `2=SALVE BOULES DE FEU`, `3=LASER PLASMA RICOCHET`, `4=COUTEAUX ORBITAUX`, `5=MORTIER AUTOMATIQUE`, `6=AIMANT A MEDAILLES`, `7=BOTTES COMMANDO`, `8=GILET KEVLAR`, `9=MUNITIONS LOURDES`) + texte `FIX` propre en haut d'`ARSENAL TACTIQUE` sans `--` parasites.
- [x] **Quota Strict Têtes de Predator (`src/roulette.c`, `src/fix_hud.c`)** : **Max `2` par niveau** en `FACILE / NORMAL / DIFFICILE` (`TETE:0/2 -> 1/2 -> 2/2`, `(collected + on_ground) < 2`) et **`0` Tête de Predator en `EXTRÊME` / `EXTRÊME+`** (`diff >= 3`, `TETE:0/0`, zéro drop, zéro roulette aléatoire).
- [x] **Difficulté Suivante & Sauvegarde 16 Octets (`src/save_carryover.c`)** : `MAX 3` bonus conservés, fusion du `LV` signature, sauvegarde `'HUNTER_P'` en Backup RAM BIOS Neo Geo CD + Code Tactique 6 lettres.
- [x] **Validation Master & 3 Captures VRAM de Preuve** :
  - Export de `build/preview_arsenal_cards_fixed.png`, `build/preview_hud_mini_deck_icons.png` et `build/preview_dutch_extreme_zero_heads.png`.
  - Validation `tools/verify_neocd_master.py` (`<= 400` lignes partout, `-Wall -Wextra -Werror`, `< 300` sprites) et mastering `dist/neogeocd/hunter_predator.cue` + `.bin`.
