# HUNTER PREDATOR — Game Design Document Consolidé (SNK Neo Geo CD)

## 1. Séquence d'Ouverture en 2 Temps, Écran-Titre Sobre, Reprise Sauvegarde & Sélection Photo + Animée
1. **Double Splash Studios à URL Différée (`src/title_intro.c`, skippable via `START` / `A`)** :
   - **Écran 1 — Bellevue Studio (`hd_splash_bellevue`)** : Lancement continu de `02_menu` (CD-DA Track 02). Fade-in RGB555 sur fond noir pur `#000000` (maison éclairée, perron, palmiers). Après ~1,1 s (`70 frames`), apparition en fondu sous le logo du sprite **`bellevue-studio.fr`** (`hd_title_logo_v2`), maintien puis fade-out complet au noir.
   - **Écran 2 — Collaboration Le Bunker (`hd_splash_bunker` + `hd_bunker_url_sprite`)** : Fade-in RGB555 sur *"EN COLLABORATION AVEC"* et le logo compact **`LE BUNKER`** sur fond noir. Après ~1,1 s (`70 frames`), apparition en fondu sous le logo du bandeau YouTube **`https://www.youtube.com/@TheSkynetBunker`**, maintien puis fade-out au noir.
2. **Écran-Titre Sobre (`hd_title_bg_clean` + `hd_title_logo_v2`)** :
   - Orage nocturne sans aucun viseur laser rouge. Impact du lettrage rouge à dents blanches **`PREDATOR`**, suivi 18 frames plus tard du sous-titre acier **`HUNTER`**, puis de la plaque **`APPUYEZ SUR START`**. `TITLE_J/U/E.SYS` reprennent ce même logo.
3. **Choix du Commando = Échelle de Difficulté & Reprise `CONTINUER SAUVEGARDE` (`hd_select_commando_clean` + `hd_select_photo_portraits`)** :
   - Châssis neutre à 4 alcôves avec un **seul curseur doré mobile en sprites LSPC2**, **Portrait Photo `48x48`** en haut (éclairé / assombri) et **sprite `32x32` animé** en bas :
     - **Diff 0 — BLAIN (`FACILE`)** : Arme signature `0` (`RAFALE COMMANDO`), `150 PV`, **`3` Otages**, Max **`2` Têtes Predator**, Score `x1`.
     - **Diff 1 — BILLY (`NORMAL`, défaut)** : Arme signature `1` (`TAILLADE MACHETTE`), `100 PV`, **`5` Otages**, Max **`2` Têtes Predator**, Score `x2`.
     - **Diff 2 — DILLON (`DIFFICILE`)** : Arme signature `3` (`LASER PLASMA RICOCHET`), `080 PV`, **`7` Otages**, Max **`2` Têtes Predator**, Score `x3`.
     - **Diff 3 — DUTCH (`EXTRÊME` / `EXTRÊME+`)** : Arme signature `5` (`MORTIER AUTOMATIQUE`), `060 PV`, **`9` Otages**, **`0` Tête Predator** (zéro roulette aléatoire : Deck Médailles + 3 bonus sauvegardés uniquement !), Score `x4` (`x5+` en `EXTRÊME+`).
   - **Reprise Sauvegarde (`CONTINUER SAUVEGARDE`)** : Si une sauvegarde valide existe en Backup RAM Neo Geo CD (`'HUNTER_P'`), un bandeau **`SAUV: [DIFFICULTÉ] +N BONUS (C:CHARGER)`** + Code Tactique 6 lettres permet de reprendre directement au niveau débloqué avec ses **3 bonus sauvegardés**, tandis que `A` / `START` lance une nouvelle partie vierge sur le commando choisi.
4. **Double Tutoriel 100 % Animé en Temps Réel** :
   - **Écran 1 — `COMMENT JOUER` (`hd_controls_screen`)** : *1. `STICK : TIR AUTO`* -> *2. `A / B : ROULADE`* -> *3. `BOMBES : AUTO 2S`*.
   - **Écran 2 — `OBJECTIF : SAUVER LES OTAGES` (`hd_hostage_howto_screen`)** : *1. `REPÉRER LES CAGES` (`SOS` + radar)* -> *2. `BRISER LA CAGE`* -> *3. `OTAGE LIBÉRÉ !` (`+20 PV` + Pont du Boss)*.

## 2. Gameplay Hybride « Deck-Builder x Rogue-lite x Vampire Survivors » à 60 FPS
- **Contrôles « Survivor Pur » & Zéro Boulettes Rouges Ennemies** :
  - **Stick 8 directions** : Mouvement sous-pixel `24.8` fluide, *corner-sliding*, tir 100 % automatique de toutes les armes du Deck. Zéro boulette rouge ennemie, zéro flèche rouge : la menace vient à 100 % de l'encerclement et du contact physique.
  - **Bouton A ou B** : **Roulade d'esquive** (`18 frames` avec invincibilité). **Bouton START** : Pause propre (Grande Carte Tactique + Deck 4+4).
- **Table Unique Verrouillée `g_card_defs[10]` & Séparation Stricte Grandes Cartes / Mini-Icônes (`src/deck.c`, `tools/build_deck_assets.py`)** :
  - **DEUX jeux distincts de sprites par carte (`0..9`)** extraits dans l'ordre exact de `hd_predator_heads_deck_cards` :
    - **`CARD_BIG_TILE[10]` (`48x64` = `3x4` tuiles LSPC2)** : Affichées **UNIQUEMENT** dans les 4 grands cadres verticaux du haut d'`ARSENAL TACTIQUE` et les 3 grands cadres centraux de `DIFFICULTE SUIVANTE`.
    - **`CARD_MINI_TILE[10]` (`16x16` = `1x1` tuile LSPC2 à palettes vives dédiées `< CROM_MPAL_FIRST_SLOT`)** : Affichées **UNIQUEMENT** dans les 8 petites encoches carrées (`16x16`) d'`ARSENAL TACTIQUE` / `DIFFICULTE SUIVANTE` et dans le **Rack des 4 Armes du HUD de combat** (`X = 12, 30, 48, 66`, `Y = 42` sous le portrait photo, avec le niveau `1..5` juste en dessous).
  - **Correspondance verrouillée `0..9`** :
    - **Armes Actives (Ligne 2, `0..5`)** : `0 = RAFALE COMMANDO` (Minigun), `1 = TAILLADE MACHETTE`, `2 = SALVE BOULES DE FEU`, `3 = LASER PLASMA RICOCHET`, `4 = COUTEAUX ORBITAUX`, `5 = MORTIER AUTOMATIQUE`.
    - **Atouts Passifs (Ligne 3, `6..9`)** : `6 = AIMANT A MEDAILLES`, `7 = BOTTES COMMANDO`, `8 = GILET KEVLAR`, `9 = MUNITIONS LOURDES`.
- **Médailles / Plaques = Choix Libre de Carte (`STATE_DECK_DRAFT`, `hd_deck_builder_screen`)** :
  - Aux paliers `100, 180, 280, 400...`, purge VRAM atomique et ouverture d'**`ARSENAL TACTIQUE`** : **4 grandes cartes `48x64`** en haut, curseur doré mobile, titre + description courte regroupés proprement dans le bandeau supérieur (`ty = 0..1`) au-dessus d'`ARSENAL TACTIQUE`, **8 mini-icônes `16x16`** dans les encoches du bas avec niveau `L1..L5` sans `--` parasites, et `B : REPIOCH` centré en bas sans chevauchement.
- **Têtes de Predator = Quota Strict (`MAX 2` en `Diff 0..2`, `0` en `EXTRÊME`) & Roulette Xéno (`src/roulette.c`)** :
  - **En `FACILE` (`0`), `NORMAL` (`1`) et `DIFFICILE` (`2`)** : **Maximum `2` Têtes de Predator sur tout le niveau** (`(heads_collected + heads_on_ground) < 2`, affiché **`TETE:0/2` -> `1/2` -> `2/2`** au HUD). Dès `2` atteintes, plus aucun Predator n'en lâche.
  - **En `EXTRÊME` / `EXTRÊME+` (`diff >= 3`, Dutch)** : **`MAX_PREDATOR_HEADS = 0` (`TETE:0/0`)** — aucune Tête de Predator n'est jamais lâchée et aucune Roulette aléatoire ne se déclenche.

## 3. Passage à la Difficulté Suivante (`MAX 3` Bonus Conservés) & Sauvegarde 16 Octets Neo Geo CD
- **`DIFFICULTE SUIVANTE` (`STATE_CARRYOVER_SELECT`, `hd_deck_carryover_save`)** :
  - Affiche les bonus gagnés dans les **8 petites encoches `16x16` du haut** et les **`<= 3` cartes retenues en grand format `48x64` dans les 3 cadres blindés centraux** (fusion du `LV` si une arme conservée correspond à l'arme signature du prochain commando).
  - **`START`** enregistre la structure `16 octets` `'HUNTER_P'` en Backup RAM BIOS Neo Geo CD + Code Tactique 6 lettres, et lance le niveau de difficulté suivant avec les 3 cartes actives dès `00:00`.

## 4. Arènes Ouvertes, Gore Instantané, HUD Allégé & Architecture 60 FPS
- **Arènes Ouvertes (`3072x2048`) & Sol Clair `#58523A`** : 5 à 6 grandes clairières à murs de palmiers fixes, cages `SOS` cyan, Barricade du Pont Nord, Boss Elder `48x48` et extraction Huey UH-1.
- **HUD Temps Réel (`src/fix_hud.c`)** : Portrait photo `32x32`, **Rack horizontal de 4 mini-icônes d'armes `16x16` (`1x1` tuile, `X = 12, 30, 48, 66`, `Y = 42`)** + chiffre `1..5` dessous, badge `FAC/NOR/DIF/EXT/EX+`, `PV`, jauge `MED`, `OTAGES X/N`, `TETE:X/2` (`0/0` en Extrême), `PLQ:XXXX`, `FPS:XX` et Radar `56x36`.
- **Discipline Matérielle Neo Geo CD** : Purge atomique `video_purge_all_sprites_and_cache()` aux frontières d'états, cache différentiel `SCB1`, `0` float/malloc/div/mod/`__mulsi3`, tous les fichiers `.c`/`.h`/`.py` `<= 400` lignes (`-Wall -Wextra -Werror`).
