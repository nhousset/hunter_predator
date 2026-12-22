# HUNTER PREDATOR — Game Design Document (SNK Neo Geo CD / CDZ)

## 1. Concept & Signature Arcade
*Tactical Arcade Score-Attack Survivor* en vue 3/4 top-down (`320x224` 4:3, 60 FPS, 100 % Français) fusionnant *Predator (1987)*, *Shock Troopers*, *Metal Slug* et *Vampire Survivors* sur **SNK Neo Geo CD**.

## 2. Contrôles 3 Boutons & Écran Animé « COMMENT JOUER »
- **Tir 100 % Automatique Rapide & Nerveux** vers la cible la plus proche (`9.0` à `12.0 px/frame`, hit-flash blanc 1 frame, recul canon).
- **Stick 8 directions** : Mouvement, esquive, navigation dans le donjon de jungle.
- **Bouton A (Rouge)** : *Hors couvert* = maintenu pour couper le tir (Silence, refroidit la Chaleur, active l'Aimant). *Sous un palmier intact ou dans la boue* = Furtivité totale (`COUVERT`), brise l'aggro/laser Predator et charge un tir d'embuscade (+50 % dégâts).
- **Bouton B (Jaune)** : *Hors boue* = Roulade d'invincibilité / Esquive Parfaite sur lock laser / Activation de piège. *Dans la boue* = **Relais d'Escouade** (alterne entre Dutch, Blain, Billy, Dillon et Anna en `32x48`).
- **Bouton C (Vert)** : **Surcharge Thermique** (brise le camouflage des Predators + attaque ultime) / Embuscade explosive en sortie de boue.
- **Bouton START** : Pause tactique ouvrant l'écran **`AMELIORATIONS RECOLTEES`** (`hd_collected_upgrades`) avec musique dédiée (`07_pause`).
- **Écran `COMMENT JOUER` (`howtoplay_screen`)** : Affiché après l'écran-titre (`hd_title_screen`), anime séquentiellement sur 6 s le Stick et l'enfoncement des boutons A, B, C façon *Metal Slug* (skippable via `A`/`START`).

## 3. Donjon de Jungle Procédural (`4096x2048`) — Ravin, Pont & Zéro Cul-de-Sac
À chaque run et `BOUCLE +1`, `proc_map.c` génère une carte `256x128` tuiles (`16x8` méta-blocs `256x256`) :
- **Montagnes & Ravins (`hd_cliffs_ravine_bridges`)** : Massifs rocheux infranchissables (bloquent marche et balles) et grande **Crevasse abyssale** coupant la carte en deux régions (bloque la marche, laisse passer les tirs/lasers).
- **Pont Obligatoire** : Un **Pont Suspendu** ou **Pont de Tronc Géant** enjambe le ravin et sert de goulet d'étranglement stratégique vers le secteur du Boss et la LZ Hélico.
- **Grandes Arènes & Couloirs « Braid Maze »** : 4 à 5 grandes arènes ouvertes (`512x512+`) reliées par des canyons sinueux avec **suppression systématique des culs-de-sac** (chaque couloir boucle sur au moins 2 issues).
- **350+ Palmiers Destructibles & Cachettes (`hd_palms_jungle_props`)** : Grille `O(1)` (`128x64` cellules). Un palmier intact (`4 PV`) affiche une couronne **tramée semi-transparente** quand le joueur se cache dessous ; sous les rafales, il passe en tronc criblé (`2 PV`), puis s'abat en 4 frames (`0 PV`) en laissant une souche éclatée.

## 4. Armes Cumulables, Points de Chasse Predator & Roulette de Palier
- **Cumul Vampire Survivors (`LV.1` à `LV.5` sur 12 améliorations — `hd_bonus_icons_clean`)** :
  - *Sprites Composites LSPC2* (`hd_destructible_props_loot`) : Balle traçante simple -> double -> triple salve sur un seul sprite à hitbox élargie + éventails diagonaux, tir arrière, obus de feu, traits cyan perforants, grenades auto en cloche et mines auto.
- **Chasse aux Predators = Source Principale de Bonus (`hd_predator_trophies_roulette`)** :
  - Tuer des Predators lâche des **Trophées** (Cœur plasma `+50`, Bio-masque `+100`, Lames `+120`, Crâne d'or Boss `+250` ; ennemis mineurs = éclat `+5`).
  - **Jauge de Palier & Roulette** : À chaque palier atteint (`100, 180, 280, 400...`), la musique bascule sur `08_roulette` et le **Cadre de Roulette lumineux** fait défiler les médaillons avant de tirer au sort un bonus (`NV.+1`).
  - **Escalade à 5 Crânes** : Chaque palier augmente la densité et le rang des Predators (1 à 5 crânes rouges au HUD) pour alimenter les paliers suivants.
- **Caches Destructibles Rares (`hd_destructible_props_loot`)** :
  - Seulement **6 Capsules Dorées rares** par carte sont cachées dans ~2 palmiers secrets et ~4 structures destructibles (caisses, coffres, carcasses de Jeep, épaves d'hélico, cabanes en bambou). Ces trouvailles rares offrent un **choix manuel parmi 3 médaillons**.

## 5. HUD Tactique Complet (`hd_tactical_hud`) & Extraction Hélico Animée (`hd_helicopter_extraction`)
- **HUD Hybride `FIX` + Sprites** : Portrait `32x32` (propre/boueux) + PV + 5 badges escouade (Haut-Gauche) ; Chrono `10:00`, Jauge Palier Predator, Menace `1..5` Crânes et alertes FR (Haut-Centre) ; Score, Combo, Kills Predator, Plaques et mini-icônes d'armes `Lv` (Haut-Droite) ; Jauges Thermique/Couvert et Surcharge `[C]` (Bas) ; Flèches Radar 8 directions aux bords (Rouge = Predator, Or = Trophée/Capsule, Cyan = Pont/Objectif, Vert = Hélico).
- **Extraction Finale Animée (`00:20` / Mort de l'Elder Predator `64x64`)** : Fumigène vert LZ -> approche de l'ombre grandissante et descente du Huey `96x64` -> stationnaire avec rotors 4 frames, souffle de poussière et échelle de corde -> accrochage du commando à l'échelle, décollage cabré hors-champ et flash blanc d'autodestruction -> Victoire (Dutch au cigare multi-palettes `hd_portraits_cutscenes`), Classement (`hd_highscore_screen`) ou `BOUCLE +1`.

## 6. Pistes Audio CD-DA (`music_raw/` -> Pistes 02..08) & QG RPG (`hd_hq_screen`)
- **CD-DA** : `02_menu`, `03_jungle`, `04_hunt`, `05_boss`, `06_victory`, `07_pause` (écran START), `08_roulette` (tirage bonus), doublées par les SFX Z80 / YM2610 ADPCM-A.
- **QG Sauvegardé** : Arbre 3x3 (*Survie*, *Arsenal*, *Guérilla*) sauvegardé sur mémoire interne Neo Geo CD (`BIOSF_CRDACCESS`).
