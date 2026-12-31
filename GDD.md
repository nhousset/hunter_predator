# HUNTER PREDATOR — Game Design Document Consolidé (SNK Neo Geo CD)

## 1. Séquence d'Ouverture en 2 Temps, Écran-Titre Sobre, Reprise Sauvegarde & Sélection Photo + Animée
1. **Double Splash Studios à URL Différée (`src/title_intro.c`, skippable via `START` / `A`)** :
   - **Écran 1 — Bellevue Studio (`hd_splash_bellevue`)** : Lancement continu de `02_menu` (CD-DA Track 02). Fade-in RGB555 sur fond noir pur `#000000` (maison éclairée, perron, palmiers). Après ~1,1 s (`70 frames`), apparition en fondu sous le logo du sprite **`bellevue-studio.fr`** (`hd_title_logo_v2`), maintien puis fade-out complet au noir.
   - **Écran 2 — Collaboration Le Bunker (`hd_splash_bunker` + `hd_bunker_url_sprite`)** : Fade-in RGB555 sur *"EN COLLABORATION AVEC"* et le logo compact **`LE BUNKER`** sur fond noir (sans sous-titre d'auteur). Après ~1,1 s (`70 frames`), apparition en fondu sous le logo du bandeau YouTube **`https://www.youtube.com/@TheSkynetBunker`**, maintien puis fade-out au noir.
2. **Écran-Titre Sobre (`hd_title_bg_clean` + `hd_title_logo_v2`)** :
   - Orage nocturne sans aucun viseur laser rouge.
   - Impact franc en haut du grand lettrage rouge vif à pointes/dents blanches **`PREDATOR`** (flash 1 frame + micro screen-shake), suivi 18 frames plus tard de l'apparition sobre juste en dessous du sous-titre en acier brossé **`HUNTER`**.
   - **Uniquement une fois `PREDATOR` et `HUNTER` posés**, affichage en bas de la plaque sobre **`APPUYEZ SUR START`** (et rappel discret si une sauvegarde Backup RAM existe). `TITLE_J/U/E.SYS` reprennent ce même logo.
3. **Choix du Commando = Échelle de Difficulté, Reprise `CONTINUER SAUVEGARDE` (`hd_select_commando_clean` + `hd_select_photo_portraits`)** :
   - Châssis neutre à 4 alcôves avec un **seul curseur doré mobile en sprites LSPC2** suivant `selected_col` (`0..3`).
   - Chaque alcôve affiche en **haut** le **Portrait Photo digitalisé `48x48`** du héros (éclairé sur la colonne active, assombri en veille) et en **bas** son **sprite `32x32` animé en direct** :
     - **Diff 0 — BLAIN (`FACILE`)** : Arme signature `0` (Minigun M134), `150 PV`, **`3` Otages**, Score `x1`.
     - **Diff 1 — BILLY (`NORMAL`, défaut)** : Arme signature `1` (Machette + Pompe), `100 PV`, **`5` Otages**, Score `x2`.
     - **Diff 2 — DILLON (`DIFFICILE`)** : Arme signature `3` (Plasma / Double MP5), `080 PV`, **`7` Otages**, Score `x3`.
     - **Diff 3 — DUTCH (`EXTRÊME` / `EXTRÊME+`)** : Arme signature `5` (Mortier M203 + M16), `060 PV`, **`9` Otages**, Score `x4` (`x5+` en boucle prestige `EXTRÊME+`).
   - **Reprise Sauvegarde (`CONTINUER SAUVEGARDE`)** : Si une sauvegarde valide existe en Backup RAM Neo Geo CD (`'HUNTER_P'`), un bandeau **`SAUVEGARDE : [DIFFICULTÉ] + N BONUS (C : CHARGER)`** + Code Tactique 6 lettres permet de reprendre directement au niveau de difficulté débloqué avec ses **3 bonus sauvegardés**, tandis que `A` / `START` lance librement une nouvelle partie vierge sur le commando choisi.
4. **Double Tutoriel 100 % Animé en Temps Réel (façon *Metal Slug*)** :
   - **Écran 1 — `COMMENT JOUER` (`hd_controls_screen` + `hd_howto_controls_anim`)** : 3 fenêtres animées à 60 FPS : *1. `STICK : TIR AUTO`* -> *2. `A / B : ROULADE`* -> *3. `BOMBES : AUTO 2S`*.
   - **Écran 2 — `OBJECTIF : SAUVER LES OTAGES` (`hd_hostage_howto_screen` + `hd_hostage_howto_anim`)** : 3 fenêtres animées : *1. `REPÉRER LES CAGES` (`SOS` + radar)* -> *2. `BRISER LA CAGE`* -> *3. `OTAGE LIBÉRÉ !` (soin `+20 PV` + ouverture du Pont du Boss)*.

## 2. Gameplay Hybride « Deck-Builder x Rogue-lite x Vampire Survivors » à 60 FPS
- **Contrôles « Survivor Pur » & Zéro Boulettes Rouges Ennemies** :
  - **Stick 8 directions** : Mouvement sous-pixel `24.8` fluide, rotation progressive 8 crans, *corner-sliding*, tir 100 % automatique de toutes les armes du Deck. Les hordes ennemies n'émettent **aucun projectile / boulette rouge** ni flèche rouge : la menace vient à 100 % de l'encerclement et du contact corps-à-corps.
  - **Bouton A ou B** : **Roulade d'esquive** (`18 frames` avec invincibilité ; en menus de draft/roulette/carryover, `A` valide/coche et `B` repioche).
  - **Bouton START** : Pause propre effaçant le HUD pour afficher la **Grande Carte Tactique Opaque** + le **Deck Complet 4 Armes + 4 Passifs** (`07_pause`).
- **Construction du Deck de 8 Cartes (`src/deck.c`, `LV.1..LV.5` + Synergies)** :
  - **4 Slots d'Armes Actives (`hd_predator_heads_deck_cards` Ligne 2)** : `slot 0` = arme signature du commando en cours ; **3 emplacements libres** à choisir parmi les 5 autres armes (`0=Minigun/Fusil`, `1=Machette`, `2=Boules de Feu`, `3=Laser Plasma Ricochet`, `4=Couteaux Orbitaux`, `5=Mortier Auto`).
  - **4 Slots d'Atouts Passifs (`hd_predator_heads_deck_cards` Ligne 3)** : `6=Aimant Médailles` (rayon d'aspiration), `7=Bottes Vitesse` (vitesse + récupération roulade), `8=Kevlar` (`+PV max` & réduction de dégâts), `9=Munitions` (cadence & puissance de feu).
  - **Pioche Intelligente & Synergies** : Tant qu'un slot est libre, la main de 4 cartes mixe **Nouvelles Cartes** et **Upgrades `LV+1`** ; une fois les slots pleins, elle propose uniquement des `LV+1` jusqu'à `LV.5` (puis secours `SOIN +30 PV / +SCORE`), avec bonus de **Synergie** lorsqu'une arme `LV.5` est couplée à son passif associé.
- **Médailles / Plaques = Choix Libre de Carte (`STATE_DECK_DRAFT`, `hd_deck_builder_screen`)** :
  - Les soldats et villageois lâchent des **Médailles / Plaques Militaires**. À chaque palier (`100, 180, 280, 400...`), purge VRAM atomique et ouverture d'**`ARSENAL TACTIQUE`** : **4 Cartes illustrées** au choix libre (`STICK GAUCHE/DROITE`), curseur doré ajouré, **8 encoches du Deck actuel** en bas (`4 Armes` + `4 Passifs`), **`B : REPIOCHER`** (1 fois par palier) et validation **`A` / `START`**.
- **Têtes de Predator = Seul Bonus Aléatoire (`STATE_ROULETTE`, `hd_predator_heads_deck_cards` Ligne 1)** :
  - **Seuls les Predators éliminés** lâchent au sol une **`TÊTE DE PREDATOR` luminescente** (durée `12 s`).
  - Son ramassage incrémente `TETE:XX` et déclenche la **Roulette Trophée Xéno** tirant au hasard : `+1 Niveau gratuit` sur une carte, une carte surprise dans un slot libre, `SURCHARGE XENO` (`8 s` cadence `x2` + bouclier), `PLUIE DE 3 C4 AUTO`, ou `SOIN +50 PV`.

## 3. Passage à la Difficulté Suivante (`MAX 3` Bonus Conservés) & Sauvegarde Neo Geo CD
- **Sélection Inter-Runs `DIFFICULTE SUIVANTE` (`STATE_CARRYOVER_SELECT`, `hd_deck_carryover_save`)** :
  - Une fois tous les otages sauvés, l'Elder Boss vaincu et l'extraction en Huey UH-1 réussie, l'écran **`DIFFICULTE SUIVANTE`** affiche dans ses **8 encoches supérieures** toutes les cartes/améliorations gagnées pendant la run achevée (hors arme native `LV.1` non améliorée).
  - Le joueur sélectionne avec `STICK GAUCHE/DROITE` + **`A`** jusqu'à **3 bonus maximum** placés dans les **3 grands emplacements blindés centraux** (pré-sélection auto si `<= 3` acquis ; fusion du `LV` acquis si une arme conservée correspond à l'arme signature du prochain commando).
  - **`START`** verrouille ces `<= 3` cartes, sauvegarde la progression et lance immédiatement le **Niveau de Difficulté Suivant** (`FACILE -> NORMAL -> DIFFICILE -> EXTRÊME -> EXTRÊME+`) sur une nouvelle carte procédurale en injectant dès la seconde `0` les 3 bonus sauvegardés dans le Deck de départ !
- **Sauvegarde Persistante 16 Octets (`src/save_carryover.c`)** :
  - Structure compacte `16 octets` (`'H','P','S','V'`, `target_difficulty`, `loop_rank`, `kept_card_id[3]`, `kept_card_lvl[3]`, `best_score` 24 bits, `CRC8`) enregistrée sous `'HUNTER_P'` en **Backup RAM Neo Geo CD** (appel BIOS sécurisé non-bloquant) + **Code Tactique de 6 lettres**.

## 4. Arènes Ouvertes, Gore Instantané, HUD Temps Réel & Architecture 60 FPS
- **Arènes Ouvertes (`3072x2048`) & Sol Clair `#58523A`** : 5 à 6 grandes clairières bordées de murs de palmiers opaques fixes, cages `SOS` cyan, Barricade du Pont Nord, Boss Elder `48x48` et extraction Huey UH-1.
- **Gore *Metal Slug* & Bombes C4 Auto `2,0 s`** : Gerbes + geysers + mares persistantes au sol avec disparition immédiate des ennemis morts (`active = 0`) ; sacoches C4 automatiques `2,0 s`.
- **HUD Temps Réel (`Y = 2..29`)** : Badge de difficulté (`FAC/NOR/DIF/EXT/EX+`), Portrait photo, barre `PV` + jauge Médailles, **4 slots d'armes du Deck (`LV.1..5`)**, **`OTAGES X/N`**, **`TETE:XX`**, **`PLQ:XXXX`**, **`FPS:XX`** et Mini-Carte Radar `56x36` + seul indicateur directionnel cyan/vert `16x16` (`SOS` / Pont).
- **Discipline Matérielle Neo Geo CD** : Purge atomique `video_purge_all_sprites_and_cache()` à chaque transition d'état (zéro sprite fantôme, restauration stricte de `#58523A`), cache différentiel `SCB1`, `0` float/malloc/div/mod/`__mulsi3`, tous les fichiers `.c`/`.h`/`.py` `<= 400` lignes (`-Wall -Wextra -Werror`).
