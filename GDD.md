# HUNTER PREDATOR — Game Design Document (SNK Neo Geo CD / CDZ)

## 1. Vision & Cible Matérielle
**HUNTER PREDATOR** est un *Tactical Arcade Score-Attack Survivor* en vue de dessus (top-down 75°) inspiré de *Predator (1987)*, *Mercs*, *Shock Troopers* et *Vampire Survivors*.

- **Plateforme** : SNK Neo Geo CD / CDZ (format Mixed-Mode `.cue` + `.bin` `MODE1/2352` + pistes audio `CD-DA`)
- **Affichage** : **4:3 Horizontal Natif (`320x224`)** à 60 FPS constants
- **Langue** : **100 % Français** (interface, HUD, compétences, briefings et cinématiques)
- **Audio** : Bande-son **CD-DA 44.1 kHz Stéréo** (pistes personnalisées depuis `music_raw/` lues en boucle par le lecteur CD) + bruitages arcade Z80 / YM2610 ADPCM-A
- **Contrôles** : Stick 8 directions + **3 Boutons (A, B, C)** + `START`

---

## 2. Contrôles 3 Boutons & Tir 100 % Automatique
Le tir principal est **100 % automatique** vers l'ennemi visible le plus proche (distance de Manhattan `|dx| + |dy|`). Les 3 boutons servent exclusivement à la tactique :

| Entrée | Hors de la Boue (Combat & Traque) | Dans une Flaque de Boue (Poste Tactique) |
| :--- | :--- | :--- |
| **Stick 8 dir.** | Déplacement, esquive, exploration vers les objectifs. | Repositionnement discret dans la flaque. |
| **Bouton A** *(Silence / Aimant)* | **Relâché** : Tir auto actif (fait monter la *Chaleur*). **Maintenu** : Coupe le tir bruyant, refroidit la *Chaleur* et aspire les *Plaques (Dog Tags)* au sol. | Silence thermique, charge un tir d'embuscade (+dégâts) et aspire le butin. |
| **Bouton B** *(Roulade / Piège / Relais)* | **Plongeon / Roulade** (frames d'invincibilité). **Devant un mécanisme** : active le piège. **Sur un verrouillage laser** : **Esquive Parfaite** (ralenti 0,5 s + combo). | **RELAIS D'ESCOUADE** : Change instantanément de commando (*Onde de boue* répulsive + soin lent des équipiers en réserve). |
| **Bouton C** *(Surcharge / Leurre)* | **Impulsion Thermique & Surcharge** (jauge pleine) : flash thermique qui fige l'écran 1 s, brise le camouflage des Predators et lance l'attaque ultime du perso. | Sortie d'embuscade explosive (+25 % de dégâts sur la Surcharge). |

---

### Flux de Démarrage & Écran « COMMENT JOUER » (Style Instruction Card SNK)
1. **Écran-Titre (`title_screen.jpg`)** -> Appui sur `START`.
2. **Écran `COMMENT JOUER` (`howtoplay_screen.jpg`)** :
   - S'affiche automatiquement après l'écran-titre (et tourne aussi dans la boucle *Attract Mode* après 10 s d'inactivité sur le titre).
   - Présente visuellement le panel arcade Neo Geo en français (`TIR 100% AUTOMATIQUE !`) avec le **Stick** et les **4 boutons colorés SNK** (**A** Rouge, **B** Jaune, **C** Vert, **D** Bleu grisé `NON UTILISÉ / INACTIF`) encadrés par deux bandeaux :
     - Bandeau haut **`COMBAT`** : `A` = Tir Auto / Silence, `B` = Roulade / Piège, `C` = Surcharge, `D` = Non utilisé.
     - Bandeau bas **`DANS LA BOUE`** : `A` = Aimant Butin, `B` = Relais Escouade, `C` = Embuscade +25%, `D` = Non utilisé.
   - **Durée & Skip** : Passe automatiquement à l'écran de **Choix de Difficulté / QG** après `6 secondes` (`360 frames`), ou immédiatement dès que le joueur appuie sur **`A`** ou **`START`** (avec un petit bip de validation ADPCM).

---
   
## 3. Agencement HUD Horizontal (`320x224` — Couche `FIX` en Français)
L'écran large `320x224` dégage une visibilité optimale sur la jungle tout en gardant un bandeau HUD compact :
- **Haut Gauche** : Portrait `32x32` animé/état du perso actif, PV, icônes de statut des 5 membres (`[D][B][L][I][A]`).
- **Haut Centre** : Chrono du Loop (`10:00` -> `00:00`), numéro de `BOUCLE` (`x1`, `x2`, `x4`...) et alertes contextuelles (`VERROUILLAGE !`, `BOUE ACTIVE`, `VERS L'HELICO !`).
- **Haut Droite** : `SCORE`, `COMBO x1..x8`, jauge `CHALEUR / BOUE` et jauge `SURCHARGE`.
- **Bords d'écran** : Flèches clignotantes pointant vers les objectifs hors-champ (`OTAGE`, `CAISSE`, `PISTE`, `HELICO`).

---

## 4. Animations des Personnages & Assets (`assets_raw/`)
Toutes les entités utilisent les planches pixel art fournies dans `assets_raw/` avec leurs états d'animation complets :
- **Escouade (`squad_sprites.jpg` & `commando_mud.jpg`)** :
  - **5 commandos jouables** : **Dutch** (M16 + lance-grenades, boue +50 %), **Blain** (Minigun M134 perforante, chaleur x2), **Billy** (Pompe + machette, dégâts x3 en sortie de boue), **Dillon** (Double MP5, +50 % score *Contre-Tir*), **Anna** (Carabine + leurres auto, rayon aimant x2).
  - États animés par perso : *Attente (Idle)*, *Marche 8 directions (3-4 frames)*, *Tir / Flash canon*, *Roulade / Plongeon*, *Variante couverte de boue*, et *Portrait HUD (propre / boueux)*.
- **Ennemis (`predators_sheet.jpg`)** : Soldats guérilleros (course + tir), Chiens aliens (course quadrupède), *Predator Scouts & Hunters* (marche, camouflage scintillant, visée laser 3 points rouges, tir plasma, lancer de disque) et *Elder Predator* (avec masque en Phase 1, démasqué mandibules ouvertes en Phase 2, état écrasé sous le rondin).
- **Décors & Pièges (`jungle_tileset.jpg`, `scenes_cultes.jpg`, `traps_boss.jpg`)** : Tuiles de jungle, rivière, camp, marais, cratère, barils explosifs, fosses à pieux et rondin géant suspendu (4 étapes : suspendu, chute, impact, au sol).

---

## 5. Carte Multi-Biomes (`1024x1024`), Timeline 10 Min & Boucles de Score
- **4 Biomes connectés** : *Camp Rebelle* (Sud, otages et barils), *Clairière Déforestée* (Ouest, caisses), *Rivière & Tronc Géant* (Est, l'eau lave instantanément la boue), *Marais & Cratère* (Nord, boue abondante et arène de pièges du Boss).
- **Timeline d'une Boucle (10 minutes)** :
  - `10:00 – 07:30` : *Assaut du Camp* (guérilla, libération d'otages).
  - `07:30 – 05:00` : *Contact !* (arrivée des Predators camouflés, largages radio).
  - `05:00 – 02:30` : *Traque Nocturne* (palette nuit, meutes de chiens aliens et embuscades lasers).
  - `02:30 – 01:00` : *Chasse Maximale* (escouades élites, piste de sang vert).
  - `01:00 – 00:20` : *Duel du Cratère* contre le **Chef Predator** (sensible principalement au rondin suspendu et aux pièges).
  - `00:20 – 00:00` : *Autodestruction ("Rejoins l'hélico !")* — sprint final de 20 s vers la zone d'extraction.
- **Difficultés & Boucles Infinies (Score Attack)** :
  - `RECRUE` (Boucle 1, Score `x1`), `COMMANDO` (Boucle 2, Score `x2`), `PREDATEUR` (Boucle 3, Score `x4` + Vraie Fin).
  - Chaque extraction réussie enchaîne sur `BOUCLE +1` (`x6`, `x8`...) en conservant le score, l'escouade et les améliorations.

---

## 6. Progression RPG au QG & Pistes Musicales CD-DA
- **Camp de Base (QG en Français)** : Dépense des *Plaques* sauvegardées sur la mémoire Neo Geo CD dans **3 branches × 3 niveaux** :
  - *Survie* : `Peau de Boue` -> `Roulade Commando` -> `Sang-Froid`
  - *Arsenal* : `Chargeur Étendu` -> `Balles Perforantes` -> `Refroidissement`
  - *Guérilla* : `Sapeur` -> `Réflexe Laser` -> `Maître des Pièges`
- **Cartes de Largage (Rogue-lite en run)** : Choix d'1 bonus sur 3 en français (*Munitions Incendiaires*, *Bottes de Marais*, *Détecteur Thermique*, *Poulies Renforcées*, *Ration Médicale*).
- **Pistes Musicales CD-DA (`music_raw/` -> Pistes 02+ du CD)** :
  - `02_menu.*` : Écran-titre, QG RPG & Crédits
  - `03_jungle.*` : Exploration & Combat Jungle (Minutes `10:00` à `02:30`)
  - `04_hunt.*` : Traque Nocturne intense (Minutes `05:00` à `01:00`, ou repli sur piste 03 si non fournie)
  - `05_boss.*` : Duel du Cratère & Sprint d'Autodestruction (ou repli sur la dernière piste dispo)
  *(Le moteur s'adapte dynamiquement au nombre de pistes déposées par l'utilisateur dans `music_raw/`, de 1 à 8 pistes).*
