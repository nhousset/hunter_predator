# HUNTER PREDATOR — Game Design Document (SNK Neo Geo CD / CDZ)

## 1. Vision & Cible Matérielle
**HUNTER PREDATOR** est un *Tactical Arcade Score-Attack Survivor* en vue de dessus (top-down 75°) inspiré de *Predator (1987)*, *Mercs*, *Metal Slug*, *Shock Troopers* et *Vampire Survivors*.

- **Plateforme** : SNK Neo Geo CD / CDZ (format Mixed-Mode `.cue` + `.bin` `MODE1/2352` + pistes audio `CD-DA`)
- **Affichage** : **4:3 Horizontal Natif (`320x224`)** à 60 FPS constants
- **Langue** : **100 % Français** (interface, écran `COMMENT JOUER`, HUD, compétences, briefings et cinématiques)
- **Audio** : Bande-son **CD-DA 44.1 kHz Stéréo** (pistes personnalisées depuis `music_raw/` lues en boucle par le lecteur CD) + bruitages arcade Z80 / YM2610 ADPCM-A
- **Contrôles** : Stick 8 directions + **3 Boutons (A, B, C)** + `START`

---

## 2. Contrôles 3 Boutons & Écran Animé « COMMENT JOUER »
Le tir principal est **100 % automatique** vers l'ennemi visible le plus proche (distance de Manhattan `|dx| + |dy|`). Les 3 boutons servent exclusivement à la tactique :

| Entrée | Hors de la Boue (`COMBAT`) | Dans une Flaque de Boue (`DANS LA BOUE`) |
| :--- | :--- | :--- |
| **Stick 8 dir.** | Déplacement, esquive, exploration vers les objectifs. | Repositionnement discret dans la flaque. |
| **Bouton A (Rouge)** | **Relâché** : Tir auto actif (fait monter la *Chaleur*). **Maintenu** : Coupe le tir bruyant, refroidit la *Chaleur* et aspire les *Plaques*. | Silence thermique, charge un tir d'embuscade (+dégâts) et **Aimant Butin**. |
| **Bouton B (Jaune)** | **Roulade / Plongeon** (invincibilité). **Devant un mécanisme** : active le piège. **Sur un lock laser** : **Esquive Parfaite** (ralenti 0,5 s + combo). | **RELAIS D'ESCOUADE** : Change instantanément de commando (*Onde de boue* répulsive + soin lent en réserve). |
| **Bouton C (Vert)** | **Surcharge & Impulsion Thermique** (jauge pleine) : fige l'écran 1 s, brise le camouflage des Predators et lance l'attaque ultime. | **Embuscade +25 %** (sortie de boue explosive à dégâts majorés). |
| **Bouton D (Bleu)** | *Inactif / Non utilisé* | *Inactif / Non utilisé* |

### Séquence de Démarrage & Animation « COMMENT JOUER » (Style Metal Slug)
1. **Écran-Titre (`title_screen.jpg`)** -> Appui sur `START` (ou rotation automatique en *Attract Mode* après 10 s).
2. **Écran `COMMENT JOUER` (`howtoplay_screen.jpg`, durée 6 secondes / skippable avec `A` ou `START`)** :
   - Affiche le panel arcade Neo Geo en français (`TIR 100% AUTOMATIQUE !`) avec la double grille `COMBAT` / `DANS LA BOUE`.
   - **Animation cyclique en 4 temps (90 frames par étape)** :
     - *Temps 1 (Stick)* : Le pommeau rouge du stick s'incline successivement Gauche -> Haut -> Droite -> Bas.
     - *Temps 2 (Bouton A Rouge)* : Le bouton A s'enfonce (`+2 px` + reflet pressé) pendant que sa colonne (`TIR AUTO / SILENCE` & `AIMANT BUTIN`) clignote en surbrillance.
     - *Temps 3 (Bouton B Jaune)* : Le bouton B s'enfonce pendant que sa colonne (`ROULADE / PIEGE` & `RELAIS ESCOUADE`) s'illumine.
     - *Temps 4 (Bouton C Vert)* : Le bouton C s'enfonce pendant que sa colonne (`SURCHARGE` & `EMBUSCADE +25%`) s'illumine (le bouton D bleu reste grisé/fixe).
   - Le message `APPUYEZ SUR A OU START` clignote au bas de l'écran ; valider passe avec un son sec ADPCM au **Choix de Difficulté / Camp de Base QG**.

---

## 3. Agencement HUD Horizontal (`320x224` — Couche `FIX` en Français)
- **Haut Gauche** : Portrait `32x32` du perso actif (propre ou boueux), barre de PV, statut des 5 membres (`[D][B][L][I][A]`).
- **Haut Centre** : Chrono (`10:00` -> `00:00`), `BOUCLE` (`x1`, `x2`, `x4`...) et alertes (`VERROUILLAGE !`, `BOUE ACTIVE`, `REJOINS L'HELICO !`).
- **Haut Droite** : `SCORE`, `COMBO x1..x8`, jauge `CHALEUR / BOUE` et jauge `SURCHARGE`.
- **Bords d'écran** : Flèches clignotantes vers les objectifs hors-champ (`OTAGE`, `CAISSE`, `PISTE`, `HELICO`).

---

## 4. Animations des Personnages & Assets (`assets_raw/`)
Toutes les entités utilisent les planches pixel art fournies dans `assets_raw/` avec leurs états d'animation réels :
- **Escouade (`squad_sprites.jpg` & `commando_mud.jpg`)** :
  - **5 commandos jouables** : **Dutch** (M16 + lance-grenades, boue +50 %), **Blain** (Minigun M134 perforante, chaleur x2), **Billy** (Pompe + machette, dégâts x3 en sortie de boue), **Dillon** (Double MP5, +50 % score *Contre-Tir*), **Anna** (Carabine + leurres auto, rayon aimant x2).
  - Animations par perso : *Attente*, *Marche 8 directions (3-4 frames)*, *Tir + flash canon*, *Roulade / Plongeon*, *Variante couverte de boue*, *Splash de relais* et *Portrait HUD*.
- **Ennemis (`predators_sheet.jpg`)** : Guérilleros (course + tir), Chiens aliens (course quadrupède), *Predator Scouts & Hunters* (marche, camouflage scintillant, visée laser 3 points rouges, tir plasma) et *Chef Predator* (masqué Phase 1, démasqué mandibules ouvertes Phase 2, écrasé sous rondin).
- **Décors, Pièges & Écrans (`jungle_tileset.jpg`, `scenes_cultes.jpg`, `traps_boss.jpg`, `title_screen.jpg`, `howtoplay_screen.jpg`, `cutscenes*.jpg`, `end_screen.jpg`)**.

---

## 5. Carte Multi-Biomes (`1024x1024`), Timeline 10 Min & Boucles de Score
- **4 Biomes connectés** : *Camp Rebelle* (Sud, otages et barils), *Clairière Déforestée* (Ouest, caisses), *Rivière & Tronc Géant* (Est, l'eau lave instantanément la boue), *Marais & Cratère* (Nord, boue abondante et arène de pièges du Boss).
- **Timeline d'une Boucle (10 minutes)** :
  - `10:00 – 07:30` : *Assaut du Camp* | `07:30 – 05:00` : *Contact !* | `05:00 – 02:30` : *Traque Nocturne* | `02:30 – 01:00` : *Chasse Maximale* | `01:00 – 00:20` : *Duel du Cratère (Chef Predator)* | `00:20 – 00:00` : *Autodestruction ("Rejoins l'hélico !")*.
- **Difficultés & Boucles Infinies** : `RECRUE` (Boucle 1, `x1`), `COMMANDO` (Boucle 2, `x2`), `PREDATEUR` (Boucle 3, `x4` + Vraie Fin), puis `BOUCLE +1` (`x6`, `x8`...) en conservant score, escouade et améliorations.

---

## 6. Progression RPG au QG & Pistes Musicales CD-DA (`music_raw/`)
- **Camp de Base (QG en Français)** : Sauvegarde sur mémoire Neo Geo CD de **3 branches × 3 niveaux** :
  - *Survie* : `Peau de Boue` -> `Roulade Commando` -> `Sang-Froid`
  - *Arsenal* : `Chargeur Étendu` -> `Balles Perforantes` -> `Refroidissement`
  - *Guérilla* : `Sapeur` -> `Réflexe Laser` -> `Maître des Pièges`
- **Cartes de Largage (en run)** : 1 choix sur 3 en français (*Munitions Incendiaires*, *Bottes de Marais*, *Détecteur Thermique*, *Poulies Renforcées*, *Ration Médicale*).
- **Pistes CD-DA (`music_raw/` -> Pistes 02+ du CD)** :
  - `02_menu.*` : Écran-titre, Comment Jouer, QG RPG & Crédits
  - `03_jungle.*` : Assaut du Camp & Jungle (`10:00` -> `05:00`)
  - `04_hunt.*` : Traque Nocturne (`05:00` -> `01:00`)
  - `05_boss.*` : Duel du Cratère & Sprint Hélico (`01:00` -> `00:00`)
  *(Adaptation dynamique au nombre réel de fichiers présents dans `music_raw/`).*
