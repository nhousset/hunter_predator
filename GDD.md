# HUNTER PREDATOR — Game Design Document Consolidé (SNK Neo Geo CD)

## 1. Séquence d'Ouverture en 2 Temps, Écran-Titre Sobre, Reprise Sauvegarde & Sélection Photo + Animée
1. **Double Splash Studios à URL Différée (`src/title_intro.c`, skippable via `START` / `A`)** :
   - **Écran 1 — Bellevue Studio (`hd_splash_bellevue`)** : Lancement continu de `02_menu.mp3` (CD-DA Track 02). Fade-in RGB555 sur fond noir pur `#000000`. Après ~1,1 s (`70 frames`), apparition en fondu du sprite **`bellevue-studio.fr`** (`hd_title_logo_v2`), maintien puis fade-out au noir.
   - **Écran 2 — Collaboration Le Bunker (`hd_splash_bunker` + `hd_bunker_url_sprite`)** : Fade-in RGB555 sur *"EN COLLABORATION AVEC"* et **`LE BUNKER`** sur fond noir. Après ~1,1 s (`70 frames`), apparition en fondu du bandeau YouTube **`https://www.youtube.com/@TheSkynetBunker`**, maintien puis fade-out au noir.
2. **Écran-Titre Sobre (`hd_title_bg_clean` + `hd_title_logo_v2`)** :
   - Orage nocturne sans aucun viseur laser rouge. Impact du lettrage rouge à dents blanches **`PREDATOR`**, suivi du sous-titre acier **`HUNTER`**, puis de **`APPUYEZ SUR START`**. `TITLE_J/U/E.SYS` reprennent ce même logo.
3. **Choix du Commando = Échelle de Difficulté & Reprise `CONTINUER SAUVEGARDE` (`hd_select_commando_clean` + `hd_select_photo_portraits` + `hd_squad_animations`)** :
   - Châssis neutre à 4 alcôves avec curseur doré mobile en sprites LSPC2, **Portrait Photo `48x48`** en haut et **sprite détaillé `32x48` animé** en bas :
     - **Diff 0 — BLAIN (`FACILE`)** : Arme signature `0` (`RAFALE COMMANDO`), `150 PV`, **`3` Otages** (Biome 2), Max **`2` Têtes Predator**, Score `x1`.
     - **Diff 1 — BILLY (`NORMAL`, défaut)** : Arme signature `1` (`TAILLADE MACHETTE`), `100 PV`, **`5` Otages** (Biome 2), Max **`2` Têtes Predator**, Score `x2`.
     - **Diff 2 — DILLON (`DIFFICILE`)** : Arme signature `3` (`LASER PLASMA RICOCHET`), `080 PV`, **`7` Otages** (Biome 2), Max **`2` Têtes Predator**, Score `x3`.
     - **Diff 3 — DUTCH (`EXTRÊME` / `EXTRÊME+`)** : Arme signature `5` (`MORTIER AUTOMATIQUE`), `060 PV`, **`9` Otages** (Biome 2), **`0` Tête Predator (`TETE:---`)**, Score `x4` (`x5+` en `EXTRÊME+`).
   - **Reprise Sauvegarde (`CONTINUER SAUVEGARDE`)** : Structure `16 octets` `'HUNTER_P'` en Backup RAM BIOS Neo Geo CD + Code Tactique 6 lettres (`C:CHARGER`).
4. **Double Tutoriel 100 % Animé en Temps Réel** :
   - **Écran 1 — `COMMENT JOUER` (`hd_controls_screen`)** : *1. `STICK : TIR AUTO`* -> *2. `A / B : ROULADE`* -> *3. `BOMBES : AUTO 2S`*.
   - **Écran 2 — `OBJECTIF : SAUVER LES OTAGES` (`hd_hostage_howto_screen`)** : *1. `REPÉRER LES CAGES` (`SOS` + radar)* -> *2. `BRISER LA CAGE`* -> *3. `OTAGE LIBÉRÉ !` (`+20 PV` + Barricade Nord)*.

## 2. Architecture de Décor 100 % Continu Style *Shock Troopers* (`tools/build_continuous_maps.py`, `src/bg_scroll.c`, `src/video.c`)
- **3 Grandes Cartes Peintes 100 % Continues (Zéro Couture, Zéro Trou, Zéro Bloc Flottant)** :
  - Chaque biome repose sur une grande illustration pixel-art continue découpée en tuiles LSPC2 `16x16` 100 % opaques :
    1. **Biome 1 — Canyon Rocheux (`hd_map_base_biome1`)** : **`640 x 960` px (`40 x 60` tuiles `16x16`)**.
    2. **Biome 2 — Village Jungle (`hd_map_base_biome2`)** : **`768 x 1024` px (`48 x 64` tuiles `16x16`)**.
    3. **Biome 3 — Sanctuaire Predator (`hd_map_base_biome3`)** : **`640 x 960` px (`40 x 60` tuiles `16x16`)**.
  - **Multi-Palettes Riches (`4` sous-palettes de `15` couleurs opaques + index `0` par Biome) & Déduplication** : Sélection par tuile `16x16` de la meilleure des 4 palettes dédiées du biome (erreur perceptuelle minimale + tramage Bayer `2x2` continu) et déduplication des tuiles identiques ou symétriques (`H-Flip`), exportant `g_biome_tilemap[H][W]`, `g_biome_palmap[H][W]` et `g_biome_colmap[H][W]`.
- **Moteur de Scrolling Matériel LSPC2 en `21 x 16` Tuiles (`slots 1..21`, 50-60 FPS)** :
  - **Slots `1..21` réservés exclusivement** à la fenêtre glissante toroïdale du fond continu (`21` colonnes indépendantes de `height = 16` tuiles = `336 x 256` px, `SCB2 = 0x0FFF`, couvrant tout l'écran `320 x 224`).
  - **Coût scanline minimal** : exactement **`21` sprites/scanline** sur les `96` du LSPC2 (`75` sprites/scanline disponibles pour les cabanes, palissades, ennemis, tirs et HUD !).
  - **Cache Différentiel `SCB1` Strict** : Tant que `(cam_x >> 4)` et `(cam_y >> 4)` n'ont pas changé, **`0` mot écrit dans `SCB1`** au VBlank (seuls `SCB3` et `SCB4` sont mis à jour). Lors d'un pas horizontal de `16 px`, seule la colonne entrante est réécrite dans `SCB1`. Caméra verrouillée dans `[0 .. map_px_w - 320]` x `[0 .. map_px_h - 224]`.
- **Props & Éléments de Décor en Sprites par-dessus le Fond Continu (`slots 22..75`)** :
  - Cabanes `64x64` sur pilotis/tôle/véranda, palissades en bambou, clôtures, sacs de sable, bidons, palmiers, rochers et totems tirés de `hd_village_huts_biomes`, posés avec leur empreinte solide dans `tile_collision_map[y][x]`.

## 3. Campagne en 3 Biomes Continus + Cut-Scene (`src/biomes.c`, `src/cutscene.c`)
1. **BIOME 1 — LE CANYON ROCHEUX (`hd_map_base_biome1`, `640x960`)** :
   - Piste sablonneuse continue Sud -> Nord encadrée par les falaises stratifiées et leurs ombres portées, grand gouffre sombre central (`Y ≈ 44%..64%`) infranchissable hors des **2 couloirs obliques des ponts suspendus en bois**, escalier rocheux et **tunnel arqué en pierre** tout au Nord (`X ≈ 52%..72%, Y ≈ 10%..22%`).
   - Props sprites (`slots 22..75`) : `10` palmiers sur les replats rocheux, rochers/caisses destructibles aux abords des 2 ponts, barricades de sacs de sable gardant l'escalier et le tunnel. `8 à 12` éclaireurs max. Franchir l'arche sombre du Tunnel Nord lance la **Cut-Scene (`ZONE 2 : VILLAGE FORTIFIE`)**.
2. **CUT-SCENE IN-ENGINE — ENTRÉE DU VILLAGE (`STATE_CUTSCENE_VILLAGE`, `~4,5 s`, skippable `START`/`A`)** :
   - Purge VRAM atomique (`video_purge_all_sprites_and_cache()`), bandes cinéma noires `FIX` : travelling sur la carte continue du Biome 2 (rivière turquoise, ponts en bois, cabanes sur pilotis, cage `SOS` et Predator camouflé).
3. **BIOME 2 — LE VILLAGE DE LA JUNGLE (`hd_map_base_biome2` + `hd_village_huts_biomes`, `768x1024`)** :
   - Sol terre/herbe continu bordé d'arbres géants, **rivière turquoise continue** (`Y ≈ 61%..75%`) infranchissable hors des **2 ponts en bois** (pont gauche `X ≈ 20%..34%`, pont droit `X ≈ 66%..82%`), routes en vieux pavés menant aux **3 grandes esplanades de terre dégagées** et à la **porte fortifiée Nord** (`X ≈ 42%..58%, Y ≈ 8%..15%`).
   - Props sprites (`slots 22..75` & `167..186`) : **`9` Cabanes détaillées `64x64`** posées sur les 3 esplanades (sans jamais bloquer les 2 ponts ni l'avenue principale), cours semi-labyrinthiques de **palissades en bambou, clôtures, sacs de sable, bidons et caisses** abritant les **`3 / 5 / 7 / 9` Cages d'Otages (`SOS`)**, et **Grande Barricade Cadenassée Rouge** verrouillant la porte Nord jusqu'au dernier otage sauvé (`10 à 15` soldats/officiers max).
4. **BIOME 3 — LE SANCTUAIRE PREDATOR (`hd_map_base_biome3`, `640x960`)** :
   - Sentier continu de dalles brisées et racines, cour à murets en ruine, grand escalier en pierre menant à l'**arène circulaire gravée** (`Y ≈ 18%..44%`) dominée au Nord par la **Tête Monumentale sculptée dans la falaise**.
   - Props sprites : totems tribaux, braseros/rochers et caisses abandonnées. **100 % Predators d'élite (`PV x2.5`, `8..12` max, ZÉRO soldat humain)** -> duel final contre le **Boss Elder Predator** au centre du médaillon circulaire devant la Tête Monumentale -> extraction **Huey UH-1** -> **`DIFFICULTE SUIVANTE` (`MAX 3` cartes sauvegardées)**.

## 4. Animations Détaillées `32x48`, Deck-Builder, Quota Têtes & Règles Non-Régression
- Conservation intégrale des animations `32x48` (`hd_squad_animations`, `hd_enemy_animations`, `hd_predator_animations`), séparation stricte `CARD_BIG_TILE[10]` (`48x64`) / `CARD_MINI_TILE[10]` (`16x16`), quota **max `2` Têtes de Predator par run (`0` en Extrême)**, zéro boulette/viseur rouge, disparition immédiate des morts derrière leur geyser de sang, `video_purge_all_sprites_and_cache()` aux transitions et compteur `FPS` + `PLQ` au HUD.
