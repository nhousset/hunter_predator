# HUNTER PREDATOR — Roadmap & Checklist Master (SNK Neo Geo CD)

## Phase 1 — Socle Matériel Neo Geo CD & Mastering Red Book [VALIDÉ]
- [x] Boot `crt0` Neo Geo CD, `IPL.TXT`, fichiers système `TITLE_J/U/E.SYS` (7200 octets) et ISO9660 Big-Endian (`MODE1/2352`).
- [x] Mastering `.cue/.bin` multi-pistes (Track 01 Data + Tracks 02..08 CD-DA 44.1 kHz stéréo avec `INDEX 00/01` sans `PREGAP` et reconversion propre de `music_raw/02_menu.mp3`).
- [x] Double-buffering `Shadow Sprite Buffer` en RAM 68000 commité dès la ligne 0 du VBlank + partitionnement strict des slots LSPC2 (`1..299` Monde / `300..360` HUD).

## Phase 2 — Identité Visuelle, Séquence d'Ouverture & Menus Animés [EN FINALISATION]
- [x] **Splash 1 — Bellevue Studio** (`hd_splash_bellevue`) sur fond noir pur + apparition différée de `bellevue-studio.fr` + lancement continu de `02_menu`.
- [ ] **Splash 2 — Collaboration Le Bunker** (`hd_splash_bunker` compact `"EN COLLABORATION AVEC"` sans sous-titre auteur) + apparition différée de `https://www.youtube.com/@TheSkynetBunker` (`hd_bunker_url_sprite`).
- [x] **Écran-Titre Sobre** (`hd_title_bg_clean` + `hd_title_logo_v2`) : `PREDATOR` rouge à dents blanches en haut, `HUNTER` acier brossé en dessous, puis plaque `APPUYEZ SUR START` (zéro viseur laser rouge).
- [ ] **Sélection Commando Photo + Animée** (`hd_select_commando_clean` + `hd_select_photo_portraits`) : curseur jaune 100 % mobile, portraits photo `48x48` (éclairé / assombri) en haut des alcôves + sprites `32x32` animés en bas, nouvel ordre `0=Blain (Facile, 3 otages)`, `1=Billy (Normal, 5 otages)`, `2=Dillon (Difficile, 7 otages)`, `3=Dutch (Extrême, 9 otages)`.
- [x] **Tutoriel 1 Animé — `COMMENT JOUER`** (`hd_controls_screen` + `hd_howto_controls_anim`) : Stick Tir Auto, A/B Roulade, Bombes Auto 2s.
- [ ] **Tutoriel 2 Animé — `OBJECTIF : SAUVER LES OTAGES`** (`hd_hostage_howto_screen` + `hd_hostage_howto_anim`) : Repérer les cages (`SOS` + radar), Briser la cage, Otage libéré + ouverture du Pont du Boss.

## Phase 3 — Moteur 60 FPS *Shock Troopers* x *Vampire Survivors* [EN FINALISATION]
- [x] Normalisation des personnages/ennemis/cages en **`32x32` (`2x2` tuiles)** à hauteur constante centrée sur le torse (`X=16`, pieds `Y=30`) + ombre ovale fixe au sol, et projectiles/plaques/bombes en **`16x16` (`1x1` tuile)**.
- [x] Mouvement sous-pixel `24.8` fluide, rotation progressive sur 8 directions (`0..7`), *corner-sliding* sur les obstacles et caméra à deadzone sans jitter.
- [x] Sol clair haute lisibilité (`PALETTE_RAM[0x0FFF]` = `#58523A` / `#485638`) et topologie en **5 à 6 grandes clairières ouvertes** bordées de murs de palmiers fixes, opaques et indestructibles (`hd_palm_walls_arena`) avec arches de passage.
- [x] Contrôles « Survivor Pur » : tir 100 % auto, `A/B` = Roulade uniquement, bombes C4 ramassables à détonation automatique `2,0 s`, et **6 armes automatiques cumulatives (`LV.1..5`)** tirant simultanément.
- [ ] Suppression complète de tous les sprites de cibles / réticules / viseurs rouges (mortier auto direct, ennemis, écran-titre) et de la visée laser ennemie.
- [x] Gore arcade *Metal Slug* (`hd_blood_gore_fx`) : gerbes d'impact + geysers verticaux + mares au sol (rouge humains / vert fluo Predators) avec **disparition immédiate du sprite ennemi mort (`active = 0`)**.

## Phase 4 — Boucle de Mission, HUD Temps Réel & Audit Final Master [VALIDATION FINALE]
- [x] Cages d'otages avec balise `SOS` cyan + Mini-Carte Radar `56x36` à fond opaque + Grande Carte Tactique & Inventaire des améliorations sur `START` (`07_pause`, zéro résidu HUD).
- [x] Verrouillage du Pont Nord par la Barricade Cadenassée Rouge jusqu'au sauvetage de tous les otages -> Boss Elder Predator (`48x48`) -> Extraction animée en Huey UH-1 (`hd_helicopter_extraction`).
- [x] Compteurs HUD temps réel par *dirty-check* : **`FPS:XX`** (mesure VBlank matérielle), **`PLQ:XXXX`**, **`OTAGES X/N`**, barre de `PV` et Rack des 6 armes.
- [ ] **Checklist `tools/verify_neocd_master.py` avant Gold Master** :
  - `0` appel `__divsi3` / `__modsi3` / soft-float dans la boucle 60 Hz (`nm` / `objdump`).
  - Cache différentiel `SCB1` actif et framerate mesuré stable entre `55` et `60 FPS` en pleine horde de 40+ ennemis.
  - `100 %` des fichiers `.c`/`.h`/`.py` `<= 400` lignes, `-Wall -Wextra -Werror`, `< 300` sprites globaux et `< 80` sprites/scanline.
  - Validation des dumps VRAM de preuve dans `build/preview_*.png` et test de boot complet du couple `dist/neogeocd/hunter_predator.cue` + `.bin`.
