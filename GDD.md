# HUNTER PREDATOR — Game Design Document Consolidé (SNK Neo Geo CD)

## 1. Séquence d'Ouverture Animée & Sélection Commando = Difficulté
1. **Splash Studios (`hd_splash_studios`)** : Fade-in RGB555 sur *"BELLEVUE STUDIO ET LE BUNKER PRESENTENT — UN JEU DE NICOLAS DUPLESSIER"* (avec maison/palmier Bellevue Studio et blason Le Bunker), lancement de `02_menu`, maintien 3 s puis fade-out (skippable via `START`/`A`).
2. **Écran-Titre Animé (`hd_title_bg_clean` + `hd_title_logo_anim`)** :
   - Orage nocturne avec flashs d'éclairs -> balayage et verrouillage du viseur laser rouge à 3 points (sans logo ni texte `START`).
   - Impact vertical lourd de **`HUNTER`** (shake écran), suivi de l'impact explosif de **`PREDATOR`** avec les 3 frames de slash plasma cyan/orange, puis balayage en 4 frames du reflet métallique sur les lettres.
   - **Seulement après l'impact complet du logo**, apparition en bas de la plaque clignotante **`APPUYEZ SUR START`**.
3. **Choix du Commando = Difficulté & Quota d'Otages (`hd_select_commando`, zéro switch en jeu)** :
   - **BLAIN (`FACILE`)** : Minigun M134, `150 PV`, **`3` Otages** à sauver, Score `x1`.
   - **DUTCH (`NORMAL`)** : M16/M203, `100 PV`, **`5` Otages** à sauver, Score `x2`.
   - **DILLON (`DIFFICILE`)** : Double MP5, `80 PV`, **`7` Otages** à sauver, Score `x3`.
   - **BILLY (`EXTRÊME`)** : Pompe + Machette, `60 PV`, **`9` Otages** à sauver, Score `x4`.
4. **Briefing Visuel Épuré** : **`hd_controls_screen`** (Stick + boutons A/B/C/START animés) -> **`hd_mission_goal`** (3 vignettes visuelles quasi sans texte : *1. Otages -> 2. Pont & Boss -> 3. Extraction*) -> Mission (ou QG graphique `hd_hq_screen`).

## 2. Contrôles Arcade Directs, Fond Uni & Mode Boue Court
- **Stick** : Mouvement 8 directions + **Tir Automatique Cumulatif** ultra-nerveux (`9..12 px/frame`).
- **Bouton A** : Maintenu = Coupe le tir (Silence + Aimant à Plaques élargi + Furtivité sous palmier intact ou dans la boue).
- **Bouton B** : **Roulade / Plongeon d'esquive** (4 frames d'invincibilité, fonctionne partout).
- **Bouton C** : **Surcharge Thermique** (onde explosive + brise le camouflage Predator).
- **Bouton START (`$380000`)** : Pause ouvrant **`AMELIORATIONS RECOLTEES`** (`hd_collected_upgrades` + musique `07_pause` + grande carte radar des otages).
- **Sol Uni Haute Lisibilité (`PALETTE_RAM[0x0FFF]`)** : Vert sous-bois sombre uni (`#1E2B18` / `#181A22` en cratère) sans aucun damier, agrémenté uniquement de rares touffes/flaques basse-contraste.
- **Mode Boue Court (`3,0 s` = `180 frames`)** : S'écaille 2x plus vite (`-2/frame`) si le joueur tire, s'annule dans l'eau, clignote sur les `45` dernières frames, et préserve toujours la visibilité du bandeau/contour du héros.

## 3. Donjon Procédural Sans Cul-de-Sac, Otages sur Radar & Pont Verrouillé
- **Donjon `4096x2048` (`proc_map.c`)** : Montagnes `64x64` cohérentes (`hd_cliffs_ravine_bridges`), grande crevasse centrale, **Pont obligatoire**, 4-5 grandes arènes et couloirs bouclés (*Braid Maze* = zéro impasse), peuplés de 350+ palmiers destructibles (`hd_palms_jungle_props`) et ~25 structures destructibles (`hd_destructible_props_loot` avec seulement 6 Capsules Dorées rares).
- **Libération des Otages (`hd_hostages_gate_radar`)** :
  - Les `3 / 5 / 7 / 9` otages alliés (en cages de bambou destructibles `8 PV`, invulnérables aux tirs du joueur) apparaissent en temps réel sous forme de **points cyan clignotants sur la Mini-Carte Radar `56x36` du HUD** + flèche radar cyan au bord de l'écran.
  - Libérer un otage déclenche son salut, lâche un pack soin + Plaques, et l'otage grimpe à sa corde d'extraction.
  - **Accès Boss Verrouillé** : La **Barricade Cadenassée Rouge** bloque le Pont du Ravin tant qu'il reste un otage captif. Dès le dernier otage sauvé, le cadenas explose (`PONT OUVERT -> BOSS !`, gyrophare vert), donnant accès à l'**Elder Predator (`64x64`)** puis à l'arrivée et au décollage animés du **Huey UH-1 (`hd_helicopter_extraction`)**.

## 4. Bullet-Heaven à Plaques de Soldat & Vagues Vietnamiennes
- **Vagues Animées (`hd_anim_vietnam_waves` & `hd_anim_predators`)** : Guérilleros *Nón lá*, soldats coloniaux (grenades/RPG), snipers feuillage, nids de mitrailleuse, villageois vietnamiens en fuite et meutes de Predators (escalade de menace de `1` à `5` crânes rouges au HUD).
- **Plaques de Soldat = Roulette (`hd_dogtags_megashots`)** : Tuer **villageois en fuite, soldats et Predators** fait jaillir des **Plaques de Soldat** (Argent `+10`, Double Bronze `+25`, Triple Or Predator `+120..180`, Boss `+400`) aspirées avec traînée lumineuse pour remplir la jauge et lancer la **Roulette Bonus** (`08_roulette`, boîte opaque sans texte superposé).
- **Cumul Simultané Jouissif (`LV.1..5`)** : Toutes les armes gagnées tirent **en même temps** via des méga-sprites composites LSPC2 : éventail 5 balles + diagonales/arrière, double torrent de flammes + ondes de choc en chaîne, grand croissant plasma cyan perforant tout l'écran, essaims de micro-roquettes et `1..4` couteaux/drones orbitaux.
