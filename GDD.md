# HUNTER PREDATOR — Game Design Document Consolidé (SNK Neo Geo CD)

## 1. Séquence d'Ouverture en 2 Temps, Écran-Titre Sobre & Sélection Photo + Animée
1. **Double Splash Studios à URL Différée (`src/title_intro.c`, skippable via `START` / `A`)** :
   - **Écran 1 — Bellevue Studio (`hd_splash_bellevue`)** : Lancement continu de `02_menu` (CD-DA Track 02). Fade-in RGB555 sur fond noir pur `#000000` (maison éclairée, perron, palmiers). Après ~1,1 s (`70 frames`), apparition en fondu sous le logo du sprite **`bellevue-studio.fr`** (`hd_title_logo_v2`), maintien puis fade-out complet au noir.
   - **Écran 2 — Collaboration Le Bunker (`hd_splash_bunker` + `hd_bunker_url_sprite`)** : Fade-in RGB555 sur *"EN COLLABORATION AVEC"* et le logo compact **`LE BUNKER`** sur fond noir (sans sous-titre d'auteur). Après ~1,1 s (`70 frames`), apparition en fondu sous le logo du bandeau YouTube **`https://www.youtube.com/@TheSkynetBunker`**, maintien puis fade-out au noir.
2. **Écran-Titre Sobre (`hd_title_bg_clean` + `hd_title_logo_v2`)** :
   - Orage nocturne sans aucun viseur laser rouge.
   - Impact franc en haut du grand lettrage rouge vif à pointes/dents blanches **`PREDATOR`** (flash 1 frame + micro screen-shake), suivi 18 frames plus tard de l'apparition sobre juste en dessous du sous-titre en acier brossé **`HUNTER`**.
   - **Uniquement une fois `PREDATOR` et `HUNTER` posés**, affichage en bas de la plaque sobre **`APPUYEZ SUR START`** (pulsation douce acier sombre / ambre toutes les 30 frames). `TITLE_J/U/E.SYS` reprennent ce même logo.
3. **Choix du Commando = Difficulté, Portraits Photo & Sprites Animés (`hd_select_commando_clean` + `hd_select_photo_portraits`)** :
   - Châssis neutre à 4 alcôves sans aucun cadre jaune peint dans le décor : un **seul curseur doré mobile en sprites LSPC2** suit `selected_col` (`0..3`).
   - Chaque alcôve affiche en **haut** le **Portrait Photo digitalisé `48x48`** du héros (version éclairée vive sur la colonne active, version assombrie sur les 3 colonnes en veille) et en **bas** son **sprite `32x32` animé en direct** (attente calme en veille, course/rafale énergique avec flash de tir sur le héros sélectionné) :
     - **Col. 0 — BLAIN (`FACILE`)** : Minigun M134, `150 PV`, **`3` Otages** à sauver, Score `x1`.
     - **Col. 1 — BILLY (`NORMAL`, défaut)** : Pompe + Machette, `100 PV`, **`5` Otages** à sauver, Score `x2`.
     - **Col. 2 — DILLON (`DIFFICILE`)** : Double MP5, `080 PV`, **`7` Otages** à sauver, Score `x3`.
     - **Col. 3 — DUTCH (`EXTRÊME`)** : M16 / M203, `060 PV`, **`9` Otages** à sauver, Score `x4`.
4. **Double Tutoriel 100 % Animé en Temps Réel (façon *Metal Slug*)** :
   - **Écran 1 — `COMMENT JOUER` (`hd_controls_screen` + `hd_howto_controls_anim`)** : 3 fenêtres animées à 60 FPS avec le commando choisi : *1. `STICK : TIR AUTO`* (stick rouge incliné + tir continu) -> *2. `A / B : ROULADE`* (boutons claqués avec étincelles + roulade 6 frames esquivant une balle) -> *3. `BOMBES : AUTO 2S`* (ramassage sacoche C4 -> décompte lumineux 2s -> méga-explosion).
   - **Écran 2 — `OBJECTIF : SAUVER LES OTAGES` (`hd_hostage_howto_screen` + `hd_hostage_howto_anim`)** : 3 fenêtres animées : *1. `REPÉRER LES CAGES`* (cage fermée + balise `SOS` cyan + radar) -> *2. `BRISER LA CAGE`* (rafales du commando faisant sauter le cadenas et éclater le bambou) -> *3. `OTAGE LIBÉRÉ !`* (otage qui salue et court + pack soin `+20 PV` + clé dorée ouvrant le cadenas vert du Pont du Boss).

## 2. Gameplay « Survivor Pur » à Un Seul Bouton, Fluidité 60 FPS *Shock Troopers* & Sol Clair
- **Contrôles Ultra-Directs (Zéro bouton de tir manuel, Zéro bouton bombe)** :
  - **Stick 8 directions** : Déplacement sous-pixel `24.8` fluide (`2.5 px/frame`, diagonales normalisées `* 181 >> 8`), rotation progressive sur 8 crans (`0..7`), ombre ovale fixe sous les bottes et glissement doux sur les obstacles (*corner-sliding*). **Toutes les armes équipées tirent 100 % automatiquement et sans interruption**, avec aimant permanent à Plaques autour du joueur.
  - **Bouton A ou Bouton B** : **Roulade d'esquive** (`18 frames` en 6 étapes fluides avec invincibilité, sans clignotement stroboscopique 30 Hz).
  - **Bouton C** : **Désactivé / Supprimé** (plus de jauge `SUR[C]` ni de bombe manuelle).
  - **Bouton START (`REG_STATUS_B` `$380000`)** : Pause propre effaçant le HUD de combat pour afficher la **Grande Carte Tactique Opaque** (clairières, arches, otages cyan clignotants, pont, boss) + **`AMELIORATIONS RECOLTEES`** + compteurs `OTAGES` & `PLAQUES` (`07_pause`).
- **Échelle Compacte `32x32` (`2x2` tuiles LSPC2) & Champ de Vision Élargi** :
  - Commandos, soldats, villageois, Predators et cages d'otages normalisés en **`32x32` px** (`H_body = 26..28 px`, hauteur constante absolue sur toutes les frames, axe tête-bassin centré à `X = 16`, pieds à `Y = 30`). Boss Elder en **`48x48` (`3x3` tuiles)**. Plaques, balles, boules de feu, bombes C4 et lames orbitales en **`16x16` (`1` seul sprite LSPC2)**.
- **Sol Clair Haute Lisibilité (`PALETTE_RAM[0x0FFF]`, coût = `0` sprite)** :
  - Terre battue ocre-olive chaude et claire **`#58523A`** (et herbe tropicale claire **`#485638`** au Nord), rehaussée de rares repères plats non-bloquants tous les `128 px` (terre, fougères plates, petits cailloux) pour accentuer la sensation de vitesse à 60 FPS.
- **Zéro Cible ni Viseur Rouge & Zéro Visée Laser Ennemie** :
  - Suppression intégrale de la mécanique de visée laser ennemie (plus de raycast laser, plus d'alerte `VISEE LASER`, plus de jauge `THM`) et suppression de **tous** les sprites de réticules/cibles rouges au sol ou sur les ennemis.
- **HUD Temps Réel Propre (`Y = 2..29`, Dirty-Check VRAM)** :
  - Portrait photo du commando, barre de `PV`, **Rack des 6 icônes d'armes cumulées (`LV.1..5`)**, compteur **`OTAGES X/N`**, compteur de Plaques Militaires **`PLQ:0000`**, compteur matériel **`FPS:60`** en haut à droite (mesuré sur l'interruption VBlank sans `float` ni division `/`), et **Mini-Carte Radar `56x36` à fond sombre 100 % opaque** en bas à droite.

## 3. Grandes Clairières Ouvertes à Murs de Palmiers Fixes, Otages `SOS` & Pont du Boss
- **Topologie « Grandes Arènes Ouvertes » (`3072x2048`, `src/proc_map.c`)** :
  - Fini le labyrinthe étroit et les 350 palmiers destructibles/transparents : la carte s'organise en **5 à 6 vastes clairières dégagées (`768x640 px`)** taillées pour kiter des hordes de 40+ ennemis.
  - Les grandes zones sont délimitées sur leur périmètre par des **murs continus de palmiers denses 100 % indestructibles et opaques** (`hd_palm_walls_arena`, collision grille binaire `O(1)`), et reliées par de **larges passages ouverts (`160..192 px`)** encadrés par des **Piliers d'Arche en bois/totems**.
- **Libération des Otages (`hd_hostages_gate_radar` + Balise `SOS`)** :
  - Les `3 / 5 / 7 / 9` cages en bambou sont surmontées d'une **balise `SOS` cyan clignotante (`16x16`)** visible de loin sur le sol clair et localisées par des **points cyan sur la Mini-Carte Radar** et la Grande Carte `START`.
  - Briser une cage libère l'otage (salut, pack médical `+20 PV` + Plaques Militaires).
- **Verrou du Pont & Extraction Finale** :
  - Une **Barricade Cadenassée Rouge** verrouille le Pont de la Crevasse Nord tant que `otages_sauves < quota`. Dès le dernier otage libéré, le cadenas explose (`PONT OUVERT -> BOSS !`), ouvrant l'arène de l'**Elder Predator (`48x48`)** puis l'extraction animée en hélicoptère **Huey UH-1 (`hd_helicopter_extraction`)**.

## 4. Hordes Denses, Gore Arcade *Metal Slug* Instantané, Bombes Auto 2s & 6 Armes Cumulatives
- **Hordes Fluides (`35..50` ennemis actifs `32x32`)** :
  - Escouades continues de soldats *Nón lá*, troupes coloniales, villageois en fuite et Predators convergeant depuis les bords hors-écran (sans dépasser `< 80` sprites/scanline).
- **Gore Massif & Disparition Immédiate des Ennemis Morts (`hd_blood_gore_fx`, `FPS:60` garanti)** :
  - Gerbes directionnelles de **sang rouge vif** à chaque impact sur les humains (**sang vert fluo** sur les Predators/Boss).
  - À `PV <= 0` : éruption immédiate d'un **gros geyser vertical de sang en 5 frames** + pose d'une **mare de sang persistante au sol** (`Ring Buffer` statique dessiné sous les ombres et les Plaques) + **libération instantanée du slot de l'ennemi (`active = 0` à la frame même de la mort, zéro cadavre empilé)**.
- **Bombes C4 Ramassables à Détonation Automatique (`hd_auto_bombs_arsenal`)** :
  - Les ennemis et caisses lâchent des **Sacoches de C4 / Grenades**. Marcher dessus arme et envoie automatiquement la charge vers la meute la plus proche : **compte à rebours clignotant rouge de `2,0 s` (`120 frames`)** avec bips accélérés, suivi d'une **méga-explosion thermique en 4 frames** (rayon `88 px`, nettoie la vague, révèle les Predators camouflés et fait pleuvoir les Plaques, sans blesser le joueur ni les otages).
- **Plaques Militaires, Roulette & 6 Armes Automatiques Cumulatives (`LV.1..5`)** :
  - Les **Plaques Militaires `16x16`** aspirées remplissent la jauge de **Roulette Bonus** (`08_roulette`, transition propre sans flash violet ni résidu HUD).
  - Les **6 armes automatiques** s'ajoutent dans le Rack HUD et tirent **toutes simultanément** à haute cadence :
    1. **Fusil / Arme Principale du Commando** (cadence `5 -> 3 frames`, simple -> éventail 5 balles + tir arrière).
    2. **Taillade de Machette Horizontale** (grands croissants gauche/droite façon Fouet au corps-à-corps).
    3. **Salve de Boules de Feu** (cône perforant de `3 à 5` boules de feu explosives).
    4. **Laser Plasma Ricochet** (rayon cyan rapide rebondissant `2 à 6` fois sur les bords d'écran et les murs).
    5. **Couteaux / Drones Orbitaux** (`1 à 5` lames tournant en continu autour du héros).
    6. **Mortier Automatique** (`1 à 4` obus tombant directement en cloche avec explosion de zone, sans cible rouge au sol).

## 5. Architecture Technique Neo Geo CD Verrouillée (`60.0 FPS`)
- **Rendu LSPC2 Sans Clignotement** : Double-buffering intégral en RAM 68000 (`Shadow Sprite Buffer`) commité atomiquement dès la ligne 0 du VBlank ; partitionnement strict des slots (`1..299` Monde / `300..360` HUD) ; **cache différentiel `SCB1`** (aucune réécriture `SCB1/SCB2` si la tuile/palette du slot n'a pas changé, seules `SCB3` Y et `SCB4` X bougent).
- **Zéro Goulot CPU 68000 @ 12 MHz** : Grille spatiale `64x64` en `O(1)` pour les collisions projectiles/ennemis, pools d'indices actifs compactés, throttling IA `1/4` frame sur les ennemis distants (mouvement intégré à 60 Hz plein), `0` `float`, `0` `malloc`, et **`0` appel `__divsi3` / `__modsi3`** dans la boucle 60 Hz.
- **Conformité Mastering CD** : Fichiers `.c`/`.h`/`.py` `<= 400` lignes (`-Wall -Wextra -Werror`), ISO9660 Big-Endian + PVD `702/739/776` + `IPL.TXT` + `TITLE_J/U/E.SYS`, `.cue/.bin` `MODE1/2352` + pistes CD-DA Red Book `02..08` avec `INDEX 00` (150 secteurs zéros PCM) et `INDEX 01` sans mot-clé `PREGAP`.
