# Roadmap d'Exécution Consolidée — HUNTER PREDATOR (Build Complet Neo Geo CD)

1. **Étape 1 — Correctifs Hardware, Fond Uni, HUD `Y=2..29` & Détourage (`tools/`, `src/input.c`, `src/fix_hud.c`, `src/video.c`)** :
   - Supprimer le damier du sol -> Backdrop uni `PALETTE_RAM[0x0FFF]` + rochers `64x64` propres.
   - Lire `P1 START` / `SELECT` sur `REG_STATUS_B` (`$380000` active-low) pour réparer la Pause (`07_pause` + `hd_collected_upgrades`).
   - Forcer `REG_BRDFIX` (`$3A001B`) et dessiner tout le HUD `FIX` dans la zone visible **`Y = 2..29`** (bandeaux noirs opaques dessinés AVANT le texte, `SPR/LIG` masqué par défaut, boîte opaque `28` colonnes effacée à chaque tick sur la Roulette `08_roulette`).
   - Détourage `#FF00FF` strict vers index `0` (zéro carré rose sur ennemis/capsules, zéro carré noir sous les palmiers tramés) et Mode Boue réduit à `180` frames (`-2/frame` en tirant).

2. **Étape 2 — Intro Animée Bellevue Studio / Le Bunker & Flux Avant-Partie Sans Switch (`src/title_intro.c`, `src/ui_screens.c`)** :
   - Implémenter la séquence 4 actes : `hd_splash_studios` -> `hd_title_bg_clean` + impact en 2 temps de `hd_title_logo_anim` -> apparition différée de `APPUYEZ SUR START`.
   - Enchaîner sur `hd_select_commando` (4 héros = 4 difficultés = `3/5/7/9` otages, suppression totale du switch d'escouade), `hd_controls_screen`, `hd_mission_goal` et `hd_hq_screen` graphique.

3. **Étape 3 — Otages sur Mini-Carte Radar & Barricade du Pont vers le Boss (`src/hostages.c`, `src/proc_map.c`)** :
   - Répartir les `3/5/7/9` cages d'otages dans le donjon sans cul-de-sac avant le ravin, afficher la **Mini-Carte Radar `56x36`** au HUD avec les points cyan des otages + flèche radar, verrouiller le Pont avec la barricade cadenassée rouge jusqu'au sauvetage complet, puis ouvrir l'accès au Boss Elder `64x64` et à l'extraction animée en Huey (`hd_helicopter_extraction`).

4. **Étape 4 — Animations Multi-Frames, Vagues Vietnamiennes & Bullet-Heaven à Plaques (`src/anim_tables.c`, `src/enemies.c`, `src/villagers.c`, `src/weapons.c`, `src/hunt_xp.c`)** :
   - Intégrer `hd_anim_squad_1/2`, `hd_anim_vietnam_waves` et `hd_anim_predators` avec `H-Flip` `SCB1`.
   - Faire jaillir les Plaques de Soldat (`hd_dogtags_megashots`) sur les villageois, soldats et Predators pour déclencher la Roulette, et cumuler simultanément tous les méga-projectiles composites + armes orbitales à 60 FPS (`< 96` sprites/scanline).
