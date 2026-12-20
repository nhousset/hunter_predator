# Plan de Migration Économique — HUNTER PREDATOR (4:3, Animations Assets, FR, CD-DA)

Exécute ces 4 chantiers directement sur la base existante sans réécrire la logique métier déjà fonctionnelle :

1. **Chantier A — Bascule Vidéo 4:3 Horizontal (`320x224`)** :
   - Retirer toute rotation TATE dans `tate_video.c`, `fix_hud.c`, `input.c` et `tools/`.
   - Adapter la caméra à `320x224`, le ring-buffer de décor à 21 colonnes x 15 tuiles natives LSPC2, et la police `FIX` horizontale avec support des textes français.

2. **Chantier B — Extraction des Animations Réelles depuis `assets_raw/`** :
   - Mettre à jour `tools/` pour découper automatiquement les sprites multi-frames des 5 membres d'escouade (normal + boue + portraits), des ennemis/Predators/Boss, des pièges (rondin animé) et des écrans (`title_screen.jpg`, `cutscenes*.jpg`, `end_screen.jpg`) vers `HUNTER.SPR`.
   - Brancher l'animateur de frames (`idle`, `walk_frame 0..3`, `fire`, `roll`, `mud`, `boss_phase2`) dans le rendu d'entités.
   - - Intégrer `assets_raw/howtoplay_screen.jpg` comme état `STATE_HOW_TO_PLAY` dans `ui_screens.c` (affiché entre l'Écran-Titre et le Choix de Difficulté/QG, skippable par `A` ou `START` ou auto-avancé après 360 frames, et inclus dans l'Attract Mode).

3. **Chantier C — Localisation Intégrale en Français** :
   - Traduire 100 % des chaînes UI, HUD, menus de difficulté, arbre de compétences QG, cartes Rogue-lite, alertes gameplay et dialogues de cutscenes en français propre.

4. **Chantier D — Pipeline Audio CD-DA (`music_raw/`) & Mastering Mixed-Mode CUE/BIN** :
   - Scanner `music_raw/` par ordre alphabétique (`02_*.wav/.mp3/.ogg`...), convertir en pistes Red Book CD-DA (`44.1 kHz, 16-bit stéréo`, alignées sur `2352` octets + pregap `150` secteurs), générer un `.cue` multi-pistes (`TRACK 01 MODE1/2352` + `TRACK 02..N AUDIO`) et piloter la lecture/boucle en C via `BIOSF_CDDACMD` (`$C0056A`).
