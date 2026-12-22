# Roadmap d'Exécution Consolidée — HUNTER PREDATOR (Vraie Neo Geo CD)

1. **Chantier 1 — Mastering Hardware Neo Geo CD & Audio CD-DA 7 Pistes (`tools/` & `src/cdda_audio.c`)** :
   - Corriger le `.cue/.bin` Mixed-Mode (`INDEX 00`/`INDEX 01` sans `PREGAP`), le PVD ISO9660 avec **M-Path Table Big-Endian**, l'ordre ECMA-119 `702/739/776` (`CPY/ABS/BIB.TXT`), générer `TITLE_J/U/E.SYS` (`7200` octets), préserver les vecteurs IRQ CD `$54..$5C` et câbler les pistes `02_menu` à `08_roulette` (incluant la bascule musicale en Pause `START` et sur la Roulette).

2. **Chantier 2 — Pipeline Graphique Multi-Palettes SNK & Détourage `#FF00FF` (`tools/`)** :
   - Découper proprement toutes les nouvelles planches `hd_*` + `howtoplay_screen` (détourage magenta sans halo, sprites `32x48` héros/Predators, `64x64` Boss, `96x64` Hélico, médaillons `48x48`).
   - Encoder les écrans 4:3, vignettes cinématiques et biomes de sol en **multi-palettes par tuile `16x16` (160..240 palettes RGB555 + tramage Bayer 2x2)** et générer une police `FIX` ombrée à dégradé métallique.

3. **Chantier 3 — Donjon Procédural `4096x2048`, Ravin/Pont & Palmiers Destructibles (`src/proc_map.c`, `src/palm_grid.c`, `src/destructibles.c`)** :
   - Générer la carte `256x128` tuiles avec montagnes, crevasse centrale, pont obligatoire, grandes arènes et couloirs bouclés **sans aucun cul-de-sac**.
   - Intégrer la grille `O(1)` de 350+ palmiers destructibles avec cachette tramée sous frondaison (`COUVERT` + Bouton A) et les structures destructibles (caisses, jeeps, hélicos crashés, cabanes) abritant seulement 6 Capsules Dorées rares.

4. **Chantier 4 — Tir Nerveux Cumulatif, Chasse Predator, Roulette, HUD & Hélico (`src/weapons.c`, `src/hunt_xp.c`, `src/fix_hud.c`, `src/heli_extract.c`, `src/ui_screens.c`)** :
   - Implémenter les projectiles rapides cumulables (`LV.1..5`, sprites composites + armes auto), les trophées Predator remplissant la jauge de palier, l'escalade `1..5` crânes, la Roulette animée au palier, l'écran pause `AMELIORATIONS RECOLTEES`, l'écran animé `COMMENT JOUER`, le nouveau HUD complet et l'arrivée/décollage animé du Huey en fin de niveau.
