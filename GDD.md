# HUNTER PREDATOR — Game Design Document Consolidé (SNK Neo Geo CD)

## 1. Séquence d'Ouverture en 2 Temps, Écran-Titre Sobre, Reprise Sauvegarde & Sélection Photo + Animée
1. **Double Splash Studios à URL Différée (`src/title_intro.c`, skippable via `START` / `A`)** :
   - **Écran 1 — Bellevue Studio (`hd_splash_bellevue`)** : Lancement continu de `02_menu.mp3` (CD-DA Track 02). Fade-in RGB555 sur fond noir pur `#000000`. Après ~1,1 s (`70 frames`), apparition en fondu du sprite **`bellevue-studio.fr`** (`hd_title_logo_v2`), maintien puis fade-out au noir.
   - **Écran 2 — Collaboration Le Bunker (`hd_splash_bunker` + `hd_bunker_url_sprite`)** : Fade-in RGB555 sur *"EN COLLABORATION AVEC"* et **`LE BUNKER`** sur fond noir. Après ~1,1 s (`70 frames`), apparition en fondu du bandeau YouTube **`https://www.youtube.com/@TheSkynetBunker`**, maintien puis fade-out au noir.
2. **Écran-Titre Sobre (`hd_title_bg_clean` + `hd_title_logo_v2`)** :
   - Orage nocturne sans aucun viseur laser rouge. Impact du lettrage rouge à dents blanches **`PREDATOR`**, suivi du sous-titre acier **`HUNTER`**, puis de **`APPUYEZ SUR START`**. `TITLE_J/U/E.SYS` reprennent ce même logo.
3. **Choix du Commando = Échelle de Difficulté & Reprise `CONTINUER SAUVEGARDE` (`hd_select_commando_clean` + `hd_select_photo_portraits` + `hd_squad_animations`)** :
   - Châssis neutre à 4 alcôves avec curseur doré mobile en sprites LSPC2, **Portrait Photo `48x48`** en haut et **nouveau sprite détaillé `32x48` animé** en bas :
     - **Diff 0 — BLAIN (`FACILE`)** : Arme signature `0` (`RAFALE COMMANDO`), `150 PV`, **`3` Otages** (Zone 2), Max **`2` Têtes Predator**, Score `x1`.
     - **Diff 1 — BILLY (`NORMAL`, défaut)** : Arme signature `1` (`TAILLADE MACHETTE`), `100 PV`, **`5` Otages** (Zone 2), Max **`2` Têtes Predator**, Score `x2`.
     - **Diff 2 — DILLON (`DIFFICILE`)** : Arme signature `3` (`LASER PLASMA RICOCHET`), `080 PV`, **`7` Otages** (Zone 2), Max **`2` Têtes Predator**, Score `x3`.
     - **Diff 3 — DUTCH (`EXTRÊME` / `EXTRÊME+`)** : Arme signature `5` (`MORTIER AUTOMATIQUE`), `060 PV`, **`9` Otages** (Zone 2), **`0` Tête Predator (`TETE:---`)**, Score `x4` (`x5+` en `EXTRÊME+`).
   - **Reprise Sauvegarde (`CONTINUER SAUVEGARDE`)** : Structure `16 octets` `'HUNTER_P'` en Backup RAM BIOS Neo Geo CD + Code Tactique 6 lettres (`C:CHARGER`).
4. **Double Tutoriel 100 % Animé en Temps Réel** :
   - **Écran 1 — `COMMENT JOUER` (`hd_controls_screen`)** : *1. `STICK : TIR AUTO`* -> *2. `A / B : ROULADE`* -> *3. `BOMBES : AUTO 2S`*.
   - **Écran 2 — `OBJECTIF : SAUVER LES OTAGES` (`hd_hostage_howto_screen`)** : *1. `REPÉRER LES CAGES` (`SOS` + radar)* -> *2. `BRISER LA CAGE`* -> *3. `OTAGE LIBÉRÉ !` (`+20 PV` + Barricade Nord)*.

## 2. Moteur de Décors Fixes Tuilés LSPC2 Haute Performance (`src/tilemap_bg.c`, `src/video.c`)
- **Fenêtre Matérielle Glissante (`Scrolling Tilemap Window`, `slots 1..80`)** :
  - `slots 1..72` : 18 buckets persistants de 4 colonnes chaînées (`Sticky Bit` dans `SCB3`, blocs `64x64` / `32x32` / `32x64`) posés directement sur la couleur Backdrop du biome (`PALETTE_RAM[0x0FFF]` = `#C48E54` ocre canyon en Zone 1, `#4B4326` terre brune en Zone 2, `#2D3620` humus sombre en Zone 3), sans jamais superposer deux couches opaques de décor (`< 80` sprites/scanline, `< 300` actifs).
  - `slots 73..80` : Mares de sang persistantes `16x16` (`1` colonne LSPC2 fixe par mare).
  - **Cache Différentiel `SCB1` 60 FPS** : Tant que le scroll caméra ne change pas la cellule propriétaire d'un bucket, **zéro réécriture `SCB1`** ; seule l'écriture `SCB3` (Y) et `SCB4` (X) sur la colonne de tête déplace tout le bloc chaîné par `Sticky Bit` !
- **Collisions Solides en `O(1)` (`tile_collision_map[y][x]`)** :
  - Table 2-bits statique par biome : `0 = Sol praticable / Route / Pont`, `1 = Vide / Gouffre / Rivière profonde (infranchissable hors Pont)`, `2 = Mur solide (Falaise, Cabane, Sacs de sable, Muraille d'arbres, Statue)`.

## 3. Animations Complètes Style *Shock Troopers* (`tools/`, `src/anim.c`, `src/player.c`, `src/enemies.c`)
- **Détourage Magenta Strict Préservant 100 % des Rouges** : Flood-fill bordures + seuil strict `R >= 180 && G <= 70 && B >= 170 && (B - G) >= 100` vers l'index `0` transparent, protégeant intégralement les rouges `B < 90` (bandana de Dutch, bérets rouges des officiers, murets de briques).
- **Commandos (`32x48` = `2x3` tuiles LSPC2, pieds verrouillés à `Y=46`)** (`hd_squad_animations`) :
  - `ANIM_IDLE` (2f), `ANIM_RUN` (5-6f fluides à `4 VBlanks/frame`), `ANIM_FIRE` / course-tir avec flash (4f), `ANIM_ROLL` (4f de vraie roulade/plongeon sur `A/B`), `ANIM_MELEE` (taillade machette/couteau 3f) et `ANIM_HIT` (2f).
- **Troupes Ennemies Humaines (`32x48` = `2x3` tuiles)** (`hd_enemy_animations`) :
  - Guérilleros chapeau conique, Chargeurs machette (`ANIM_MELEE_CHARGE` 4f), Soldats casqués, Officiers béret rouge et Unités lourdes (`ANIM_PATROL`, `ANIM_RUN` 6f, `ANIM_HIT` recul 2f) -> disparition immédiate à `PV <= 0` derrière geyser + mare de sang rouge (`hd_blood_gore_fx`), **zéro boulette rouge ennemie**.
- **Predators (`32x48`) & Boss Elder (`48x48` = `3x3` tuiles)** (`hd_predator_animations`) :
  - Chasseur Bio-Mask : sprint de traque (6f), double taillade aux lames de poignet (4f), bond d'assaut (3f), transition de camouflage optique translucide (4f).
  - Berserker sans masque : course mandibules ouvertes (5f) + taillade féroce (4f).
  - **Boss Elder Predator** (cape + lance Combi-Staff) : marche lourde (5f), grand balayage d'estoc au Combi-Staff (3f), **onde de choc Slam au sol** (4f) et défaite.

## 4. Campagne Construite en 3 Zones Fixes + Cut-Scene (`src/biomes.c`, `src/cutscene.c`)
1. **ZONE 1 — LE CANYON ROCHEUX (`hd_bg_biome1_canyon`, `1024x1792`, Sud -> Nord)** :
   - Sentier désertique ocre craquelé (`#C48E54`) encadré par les falaises abruptes sculptées, crevasses franchies par **2 ponts suspendus en bois**, `12..16` palmiers épars et **Grande Arche / Tunnel Nord** taillé dans la falaise.
   - `8 à 12` éclaireurs max simultanés (~60 FPS), premières Médailles et C4 auto 2s, `0` otage (`OBJECTIF : FRANCHIR LE CANYON`). Entrer dans l'Arche Nord lance la Cut-Scene.
2. **CUT-SCENE IN-ENGINE — ENTRÉE DU VILLAGE (`STATE_CUTSCENE_VILLAGE`, `~4,5 s`, skippable `START`/`A`)** :
   - Purge VRAM atomique (`video_purge_all_sprites_and_cache()`), bandes cinéma noires `FIX` haut/bas : le commando émerge sur la route pavée vers l'arche en bambou pendant qu'un Predator camouflé traverse les palmiers (cliquetis ADPCM), travelling sur les cabanes sur pilotis, la rivière et une cage `SOS`, briefing `ZONE 2 : VILLAGE FORTIFIE` / `LIBEREZ TOUS LES OTAGES !` (conservation intégrale des PV, Médailles, Score et Deck).
3. **ZONE 2 — LE VILLAGE DE LA JUNGLE (`hd_bg_biome2_village` + `hd_village_huts_biomes`, `1792x1792`)** :
   - Sol terre brune (`#4B4326`) & mousse, réseau de routes en vieux pavés, rivière turquoise franchie par **2 ponts en bois**, haies denses de palmiers, **10 à 12 Cabanes (`64x64`)**, puits central en pierre, murets de briques en ruine, barricades en sacs de sable et chicanes de bambou abritant les **`3 / 5 / 7 / 9` Cages d'Otages (`SOS`)**.
   - `10 à 15` soldats/officiers max simultanés. À `100 %` des otages libérés, la **Barricade Nord du Village** explose et ouvre l'accès à la Zone 3.
4. **ZONE 3 — LE SANCTUAIRE PREDATOR (`hd_bg_biome3_sanctuary`, `1280x1536`)** :
   - Sol sombre d'humus (`#2D3620`), racines entrelacées et dalles moussues bordé par la muraille d'arbres géants, totems de crânes, marches anciennes menant au **Grand Parvis Nord dominé par la Tête Monumentale en pierre** et les **médaillons circulaires au sol**.
   - **100 % Predators d'élite (`PV x2.5`, Chasseurs camouflés + Berserkers, sang vert fluo), ZÉRO soldat humain**, limités à `8 à 12` Predators simultanés (50-60 FPS) -> combat final contre le **Boss Elder Predator** au Combi-Staff -> Extraction **Huey UH-1** -> **`DIFFICULTE SUIVANTE` (`MAX 3` cartes sauvegardées)**.

## 5. Deck-Builder, Quota Têtes Predator & HUD Temps Réel
- **Séparation Stricte `CARD_BIG_TILE[10]` (`48x64`) vs `CARD_MINI_TILE[10]` (`16x16`)** dans `ARSENAL TACTIQUE`, `DIFFICULTE SUIVANTE` et le Rack HUD (`X = 12, 30, 48, 66`, `Y = 42`).
- **Quota Têtes de Predator** : Max `2` par run (`TETE:0/2..2/2`) en `FACILE / NORMAL / DIFFICILE`, et **`0` en `EXTRÊME` (`TETE:---`)**.
- **HUD & Radar Multi-Zones (`src/fix_hud.c`)** : Portrait photo `32x32`, badge `Z1/Z2/Z3` + `FAC/NOR/DIF/EXT`, `PV`, `MED`, `OTAGES` (ou `TUNNEL` / `TEMPLE`), `TETE:X/2` (`---` en Extrême), `PLQ:XXXX`, `FPS:XX` et Mini-Carte Radar `56x36` calibrée sur les dimensions exactes de la Zone `1 / 2 / 3`.
