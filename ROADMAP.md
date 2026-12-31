# HUNTER PREDATOR — Roadmap & Checklist Master (SNK Neo Geo CD)

## Phase 1 — Socle Matériel Neo Geo CD & Mastering Red Book [VALIDÉ]
- [x] Boot `crt0` Neo Geo CD, `IPL.TXT`, fichiers système `TITLE_J/U/E.SYS` (7200 octets) et ISO9660 Big-Endian (`MODE1/2352`).
- [x] Mastering `.cue/.bin` multi-pistes (Track 01 Data + Tracks 02..08 CD-DA 44.1 kHz stéréo avec `INDEX 00/01` sans `PREGAP` et reconversion propre de `music_raw/02_menu.mp3`).
- [x] Double-buffering `Shadow Sprite Buffer` en RAM 68000 commité dès la ligne 0 du VBlank + partitionnement strict des slots LSPC2 (`1..299` Monde / `300..360` HUD) + purge atomique `video_purge_all_sprites_and_cache()` aux frontières d'états.

## Phase 2 — Identité Visuelle, Séquence d'Ouverture & Menus Animés [VALIDÉ]
- [x] **Splash 1 — Bellevue Studio** (`hd_splash_bellevue`) + `bellevue-studio.fr` différé + lancement continu de `02_menu`.
- [x] **Splash 2 — Collaboration Le Bunker** (`hd_splash_bunker`) + `https://www.youtube.com/@TheSkynetBunker` différé.
- [x] **Écran-Titre Sobre** (`hd_title_bg_clean` + `hd_title_logo_v2`) : `PREDATOR` rouge à dents blanches, `HUNTER` acier brossé, plaque `APPUYEZ SUR START`.
- [x] **Sélection Commando Photo + Animée** (`hd_select_commando_clean` + `hd_select_photo_portraits`) : curseur doré mobile, portraits photo `48x48` + sprites `32x32` animés (`0=Blain Facile`, `1=Billy Normal`, `2=Dillon Difficile`, `3=Dutch Extrême`).
- [x] **Tutoriels Animés 1 & 2** : `COMMENT JOUER` (`hd_controls_screen`) & `OBJECTIF : SAUVER LES OTAGES` (`hd_hostage_howto_screen`).

## Phase 3 — Moteur 60 FPS *Shock Troopers* x *Vampire Survivors* [VALIDÉ]
- [x] Sprites `32x32` normalisés, mouvement sous-pixel `24.8` fluide, *corner-sliding*, sol clair `#58523A` et 5 à 6 grandes clairières ouvertes à murs de palmiers fixes opaques (`hd_palm_walls_arena`).
- [x] Suppression totale des boulettes rouges ennemies, des viseurs/flèches rouges et débridage `FPS:60` (`1` seul `wait_vblank()`, cache différentiel `SCB1`, `0` `__divsi3`/`__modsi3`/`__mulsi3`).
- [x] Gore arcade *Metal Slug* (`hd_blood_gore_fx`) avec disparition immédiate des ennemis morts + bombes C4 auto `2,0 s`.

## Phase 4 — Boucle Deck-Builder Rogue-lite, Têtes Predator & Carryover Save [EN COURS -> VALIDATION]
- [x] **Deck-Builder 4+4 (`src/deck.c` / `src/deck.h`)** : 4 Slots d'Armes Actives (`slot 0` signature commando + 3 choix libres parmi les 5 autres armes `LV.1..5`) + 4 Slots d'Atouts Passifs (`Aimant`, `Bottes`, `Kevlar`, `Munitions` `LV.1..5`) + Pioche Intelligente 4 cartes & Synergies `LV.5`.
- [x] **Médailles = Choix Libre (`src/deck_ui.c`, `hd_deck_builder_screen`)** : Écran `ARSENAL TACTIQUE` aux paliers `100, 180, 280, 400...` avec main de 4 cartes, curseur doré mobile, 8 encoches du Deck en bas, `B : REPIOCHER` (1/palier) et purge VRAM complète entrée/sortie.
- [x] **Têtes de Predator = Roulette Xéno Aléatoire (`src/roulette.c`, `hd_predator_heads_deck_cards`)** : Trophée luminescent (`12 s` au sol) lâché exclusivement par les Predators -> Roulette Aléatoire (`+1 LV`, carte surprise, `SURCHARGE XENO 8s`, `PLUIE DE 3 C4 AUTO`, `SOIN +50 PV`).
- [x] **Difficulté Suivante & Sauvegarde 16 Octets (`src/save_carryover.c`, `hd_deck_carryover_save`)** : Écran `DIFFICULTE SUIVANTE` après extraction Huey UH-1 (8 encoches des gains en haut -> sélection `A` de **MAX 3 bonus** dans les 3 grands cadres centraux -> fusion du `LV` signature -> `START` sauvegarde `'HUNTER_P'` en Backup RAM BIOS Neo Geo CD + Code Tactique 6 lettres + lancement direct de la difficulté supérieure avec les 3 cartes injectées à `00:00` + option `CONTINUER SAUVEGARDE (C : CHARGER)` au menu).
- [x] **HUD Combat, Pause `START` & 4 Captures VRAM de Preuve** :
  - HUD mis à jour (`FAC/NOR/DIF/EXT`, 4 slots d'armes du Deck, `TETE:XX`, `PLQ:XXXX`, `FPS:XX`) + Pause `START` (Deck 4+4 complet + Grande Carte Tactique).
  - Export de `build/preview_deck_builder_draft.png`, `build/preview_predator_head_drop.png`, `build/preview_carryover_next_difficulty.png` et `build/preview_next_diff_with_3_saved_cards.png`.
  - Validation `tools/verify_neocd_master.py` (`<= 400` lignes partout, `-Wall -Wextra -Werror`, `< 300` sprites) et mastering `dist/neogeocd/hunter_predator.cue` + `.bin`.
