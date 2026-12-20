# HUNTER PREDATOR — Game Design Document (SNK Neo Geo CD / CDZ)

## 1. Vision & Cible Technique
**HUNTER PREDATOR** est un *Tactical Arcade Score-Attack Survivor* en vue de dessus (top-down 75°) inspiré de *Predator (1987)*, *Ikari Warriors*, *Mercs* et *Vampire Survivors*, conçu nativement en orientation verticale **TATE** pour le matériel **SNK Neo Geo CD / CDZ**.

- **Plateforme** : **SNK Neo Geo CD / CDZ** (`NEO-GRC` / `NEO-GRC2`, DRAM 7 Mo, disque RAW `MODE1/2352` `.bin + .cue`)
- **SDK & Langage** : **NGDevKit** en C99 & Assembleur (Motorola 68000 @ 12 MHz + Zilog Z80 / YM2610 ADPCM-A & FM/SSG)
- **Affichage** : Mode vertical **TATE** (`224x320` logique affiché sur framebuffer `320x224` tourné à 90°), **60 FPS constants**
- **Contrôles** : Stick Arcade Neo Geo **8 directions + 3 Boutons (A, B, C) + START**
- **Cœur du jeu** : Runs intenses de **10 minutes max** orientées **High-Score**, avec système de **Loops infinis (New Game+)**, **Switch d'escouade dans la boue**, exploration tactique et méta-progression **RPG / Rogue-lite** sauvegardée dans la **Backup RAM interne 8 Ko de la Neo Geo CD** (`BIOSF_CRDACCESS`).

---

## 2. Contrôles 3 Boutons & Tir 100 % Automatique
Le tir principal est **100 % automatique** sur la cible visible la plus proche (calcul ultra-rapide par distance de Manhattan `|dx| + |dy|`). Les 3 boutons servent exclusivement à la survie, à la furtivité et aux pièges :

| Entrée | Hors de la Boue (Traque & Combat) | Dans une Flaque de Boue (Poste Tactique) |
| :--- | :--- | :--- |
| **Stick 8 dir.** | Déplacement, *kiting* de la horde, exploration vers les POIs. | Repositionnement furtif dans la flaque. |
| **Bouton A** *(Silence / Aimant)* | **Relâché** : Tir automatique actif (augmente la *Chaleur*). **Maintenu** : Coupe le tir bruyant, fait baisser la *Chaleur* et active l'**Auto-Magnet** (aspire tous les *Dog Tags* et *Trophées* visibles). | Maintient le silence thermique et aspire le loot à distance. |
| **Bouton B** *(Dash / Piège / Switch)* | **Mud Dash** : Roulade d'esquive avec frames d'invincibilité (*dash-cancel*). **Contextuel** près d'une corde/levier : déclenche le piège. **Pendant un lock laser** : **Perfect Dodge** (ralenti 0,5 s + bonus combo). | **SWITCH D'ESCOUADE** : Passe instantanément au survivant suivant (*Mud Tag Bonus* : onde de boue répulsive + régénération lente du perso mis en réserve). |
| **Bouton C** *(Overdrive / Flare)* | Déclenche l'**Impulsion Thermique & Overdrive** du perso actif (si jauge pleine) : flash vision Predator, brise tous les camouflages aliens et lance l'attaque ultime. | Sortie d'embuscade explosive en Overdrive. |

---

## 3. Boucle Centrale : « Chaleur -> Boue -> Purge »
Contrairement à un *Vampire Survivors* passif, la horde réagit à la **Signature Thermique (`0..100 %`)** du joueur :

1. **La Traque (Chaleur & Lasers)** :
   - Tirer en continu fait grimper la jauge de Chaleur. Plus elle est élevée, plus les vagues convergent vite et plus les *Predators* camouflés apparaissent.
   - Les *Predators* sont quasi invisibles (clignotement optique / palette furtive) et ignorés par le tir auto standard tant qu'ils sont camouflés. Avant de tirer au plasma, ils projettent un **triangle laser rouge (3 points)** sur le joueur.
2. **L'Abri de Boue (Camouflage & Relais)** :
   - Plonger ou marcher dans une flaque active l'état `isMuddy`.
   - La signature thermique tombe à zéro : les triangles lasers décrochent, les ennemis passent en patrouille erratique (`STATE_WANDER`) et s'agglutinent autour des goulots d'étranglement.
   - **Règle Boue vs Eau** : Traverser une rivière **lave la boue instantanément** (sauf compétence *Sang Froid*).
   - Se trouver dans la boue autorise le **Switch de personnage (Bouton B)**.
3. **La Purge (Pièges & Court-circuit)** :
   - Une explosion, un *Flare*, une compétence perforante ou l'Overdrive (Bouton C) court-circuite le camouflage des *Predators*, les rendant 100 % visibles et ciblables par le tir automatique.
   - Attirer la meute sous un piège environnemental (rondin suspendu, barils, fosse à pieux) et l'activer avec **B** déclenche un **Trap-Kill** massif (*hitstop* de 4 frames + *screen shake* + pluie de *Dog Tags*).

---

## 4. L'Escouade Jouable (Roster de 5 Personnages)
Un seul commando est présent sur le terrain. Les membres en réserve récupèrent progressivement leurs PV. Si le perso actif tombe à 0 PV, il est mis KO pour le Loop en cours et le suivant prend le relais ; la partie s'arrête si toute l'escouade tombe.

| Personnage | Arme Automatique | Passif / Rôle Tactique | Overdrive (Bouton C) |
| :--- | :--- | :--- | :--- |
| **Dutch** *(Leader)* | M16 + Grenades M203 périodiques | **Peau de Boue** : durée de boue +50 %. Polyvalent. | Barrage de 6 grenades autour de lui |
| **Blain** *(Heavy)* | Minigun M134 (cône perforant) | **Surchauffe** : génère x2 Chaleur (aimant à horde). | Balayage rotatif 360° pendant 90 frames |
| **Billy** *(Éclaireur)* | Fusil à pompe + Machette proche | **Chasseur Silencieux** : dégâts x3 en boue / sortie de boue. | Ruée d'entailles éclair invulnérable |
| **Dillon** *(CIA)* | Double MP5 (double cible) | **Traqueur d'Élite** : +50 % de points sur les *Counter-Kills*. | Tir croisé rotatif double PM + grenades |
| **Anna** *(Tactique)* | Carabine légère + Flares auto | **Radar & Aimant** : révèle les Predators proches, rayon d'aimant x2. | Impulsion EMP thermique (révèle et étourdit tout) |

---

## 5. Carte Multi-Biomes, Exploration & Timeline de 10 Minutes
Chaque Loop se déroule sur une carte connectée (`1024x1024` px) divisée en **4 biomes** avec **Points d'Intérêt (`pois[8]`)** signalés par des flèches sur les bords du HUD `FIX` :

- **Sud — Camp de Guérilla & Ruines** : Couloirs étroits, barils explosifs, cages d'otages (`+5000 pts` + Overdrive).
- **Ouest — Clairière Déforestée** : Zone ouverte à haute visibilité, caisses d'armes et largages radio.
- **Est — Rivière & Ravin du Tronc Géant** : Pont étroit au-dessus de l'eau ; l'eau lave la boue.
- **Nord — Marais Sombre & Cratère Ancien** : Riche en flaques de boue, abrite l'arène de pièges de l'**Elder Predator**.
- **Timeline (10:00 -> 00:00)** : *Camp Assault* (`00:00–02:30`) -> *Contact!* (`02:30–05:00`) -> *Nightfall Ambush* (`05:00–07:30`) -> *Maximum Hunt* (`07:30–09:00`) -> **Duel Boss Elder Predator** (`09:00`) -> **Autodestruction 20 s ("Get to the Chopper!")** vers la LZ d'extraction.

---

## 6. Scoring Arcade, Difficultés & Endless Loops
- **Compteur de Combo (`x1` à `x8`)** : Alimenté par chaque élimination ou piège (expire après 4,5 s ; gelé pendant un *Perfect Dodge*).
- **Bonus** *(Base × Combo × Multiplicateur de Loop)* : **Trap-Kill** (`+2 500`), **Counter-Kill** (`+1 000`), **Mud Ambush** (`+500`), **Extraction Speed** (`+1 500 / sec restante`).
- **Difficulté = Loop de Départ** : **Recruit** (Loop 1 `×1`), **Commando** (Loop 2 `×2`), **Predator** (Loop 3 `×4` + Vraie Fin Rang S), suivis des **Endless Loops (`×6`, `×8`, `×10`...)**.

---

## 7. Composante RPG & Rogue-lite (Backup RAM Neo Geo CD 8 Ko)
1. **En cours de Run (Drop Cards)** : Sélection rapide d'1 carte parmi 3 (*Incendiary Ammo*, *Swamp Boots*, *Motion Tracker*, *Reinforced Rope*, *Medevac Ration*) à chaque palier de *Dog Tags* et fin de Loop.
2. **Au QG (Méta-RPG permanent)** : Les *Dog Tags*, les 9 compétences de l'arbre **3×3** (*Survie*, *Arsenal*, *Guérilla*) et le **Top 5 High-Scores** sont sauvegardés dans la **Backup RAM interne 8 Ko de la Neo Geo CD** (`0x800000` / `BIOSF_CRDACCESS`) avec validation `CRC16`.