# Plan de Migration Économique — HUNTER PREDATOR (4:3, Animations Assets, How-To-Play, FR, CD-DA)

Exécute ces 4 chantiers directement sur la base existante en respectant `.antigravityrules` :

1. **Chantier A — Bascule Vidéo 4:3 Horizontal Natif (`320x224`)** :
   - Supprimer toute rotation TATE dans le code vidéo, le HUD `FIX`, les entrées stick et `tools/`.
   - Passer la caméra en `320x224`, le ring-buffer de décor à 21 colonnes x 15 tuiles natives LSPC2, et la police `FIX` horizontale lisible en français.

2. **Chantier B — Animations Réelles (`assets_raw/`) & Écran Animé `COMMENT JOUER`** :
   - Supprimer tout sprite procédural de substitution. Découper dans `tools/` les séquences d'animation multi-frames des 5 membres d'escouade (attente, marche, tir, roulade, boue, portraits), des ennemis/Predators/Boss, des pièges (rondin animé) et des écrans vers `HUNTER.SPR`.
   - Intégrer l'état `STATE_HOW_TO_PLAY` (`assets_raw/howtoplay_screen.jpg`) dans `ui_screens.c` entre l'Écran-Titre et le Choix de Difficulté/QG (ainsi que dans l'*Attract Mode*), avec **animation séquentielle façon Metal Slug** (inclinaison du Stick 4 directions + enfoncement tour à tour des boutons A Rouge, B Jaune, C Vert et surbrillance de leur colonne `COMBAT` / `DANS LA BOUE`, skippable via `A` ou `START` ou auto-avancé après 360 frames).

3. **Chantier C — Localisation Intégrale en Français** :
   - Traduire 100 % des textes UI, HUD, difficultés, arbre QG RPG, cartes de largage, alertes gameplay et dialogues de cutscenes en français.

4. **Chantier D — Audio CD-DA (`music_raw/`) & Mastering Mixed-Mode `MODE1/2352`** :
   - Scanner `music_raw/` par ordre alphabétique (`02_*`, `03_*`...), convertir chaque piste en Red Book CD-DA (`44.1 kHz, 16-bit stéréo`, alignée sur `2352` octets + pregap `150` secteurs ; générer des pistes `.wav` témoins propres si `music_raw/` est vide).
   - Assembler `dist/neogeocd/hunter_predator.bin` + `hunter_predator.cue` en Mixed-Mode valide (`TRACK 01 MODE1/2352` ECMA-130 complet + `TRACK 02..N AUDIO`) et piloter la lecture/boucle en C via `BIOSF_CDDACMD` (`$C0056A`).
