# Rogue Bike

Jeu de rôle tactique en temps réel en vue isométrique (pixel art 2.5D), réalisé en C++23 moderne (TP noté C++ Moderne, esimed).
Le joueur choisit l'un des 6 personnages (motard, membre de gang, biker, pilote de cross, motarde, livreur), puis parcourt des quartiers générés procéduralement (places reliées par des rues), part d'une plaque d'égout, affronte des voyous et un boss tiré au hasard (chef de gang, policier, mamie à la canne ou voiture) au milieu de joggeurs qui se promènent, puis rejoint la bouche de métro pour descendre à l'étage suivant.
Chaque quartier est d'abord plongé dans un brouillard de guerre : seules les places et les rues déjà parcourues sont visibles.
Une fois les voyous et le boss vaincus, la bouche de métro s'ouvre et le joueur descend à l'étage suivant, plus difficile, pour aller le plus loin possible.
Plus une attaque inflige de dégâts, plus elle progresse : à chaque rang, le joueur choisit un bonus (dégâts, recharge, zone, portée, immobilisation) ou un effet spécial (brûlure, étourdissement, recul, vol de vie).
Le jeu est animé uniquement par le code (sans nouveaux sprites) : déplacements en glissade ou en saut, personnages qui respirent au repos, caméra qui suit en douceur, recul des entités touchées, secousse de l'écran et arrêt à l'impact.
Deux threads tournent à côté du jeu : l'un calcule les pas des civils, l'autre prépare le quartier suivant.

## Technologies

- C++23 avec modules (`.ixx` / `.cpp`, `import std;`)
- LLVM/Clang 22 (LLVM-MinGW UCRT), CMake ≥ 3.29, Ninja
- [raylib 5.5](https://www.raylib.com/) pour l'affichage (récupérée par `FetchContent`)
- [Catch2 v3](https://github.com/catchorg/Catch2) pour les tests unitaires (récupérée par `FetchContent`)
- Python 3 + Pillow (optionnel) pour régénérer les sprites
- IDE : JetBrains CLion
- Plateforme testée : Windows uniquement

## Arborescence

```
.
├── CMakeLists.txt          # Cibles : rogueCore, rogueUi, RogueBike, tests, copyAssets
├── cmake/
│   ├── std.cmake           # Bibliothèque standard compilée en module (modèle du cours)
│   ├── compile_options.cmake
│   ├── raylib.cmake        # Téléchargement de raylib 5.5
│   └── catch2.cmake        # Téléchargement de Catch2 v3.7.0
├── assets/sprites/         # Sprites pixel art isométriques (copiés à côté de l'exécutable au build)
├── tools/
│   └── GenerateSprites.py  # Script Python (Pillow) qui régénère les sprites (décor, personnages, effets)
├── src/
│   ├── core/               # Bibliothèque rogueCore : logique du jeu, SANS dépendance graphique
│   │   ├── Config.ixx                                  # core.config : fenêtre, taille de carte, graine
│   │   ├── Exceptions.ixx / Exceptions.cpp             # core.exceptions : GameException
│   │   ├── Grid.ixx / Grid.cpp                         # core.grid : GridPos, Direction, TileType, Grid
│   │   ├── Attacks.ixx / Attacks.cpp                   # core.attacks : Attack, zones d'effet, ligne de vue, Cooldown
│   │   ├── Skills.ixx / Skills.cpp                     # core.skills : rangs des attaques, bonus, attaque améliorée
│   │   ├── Fog.ixx / Fog.cpp                           # core.fog : brouillard de guerre (salles, rues, rayon de vision)
│   │   ├── Pathfinding.ixx / Pathfinding.cpp           # core.pathfinding : zones de déplacement (marche, lignes droites, diagonales, saut)
│   │   ├── Entities.ixx / Entities.cpp                 # core.entities : Entity -> Player (abstraite), Civilian ; Entity -> Hostile -> Enemy
│   │   ├── Bosses.ixx / Bosses.cpp                     # core.bosses : Boss (abstraite) -> 4 boss, création et tirage
│   │   ├── BossPatterns.ixx / BossPatterns.cpp         # core.bossPatterns : tirs en croix, tir visé, charge (fonctions pures)
│   │   ├── Characters.ixx / Characters.cpp             # core.characters : PlayableCharacter et les 6 personnages jouables
│   │   ├── DungeonGenerator.ixx / DungeonGenerator.cpp # core.dungeonGenerator : Room, Dungeon, génération
│   │   ├── DungeonPreloader.ixx / DungeonPreloader.cpp # core.dungeonPreloader : thread qui prépare le quartier suivant
│   │   ├── Wander.ixx / Wander.cpp                     # core.wander : règles des pas des civils (fonctions pures)
│   │   ├── WanderWorker.ixx / WanderWorker.cpp         # core.wanderWorker : thread qui calcule les pas des civils
│   │   └── Game.ixx / Game.cpp                         # core.game : règles d'une partie en temps réel
│   ├── ui/                 # Bibliothèque rogueUi : affichage et entrées (seule partie qui utilise raylib)
│   │   ├── IsoMath.ixx                       # ui.isoMath : projection grille <-> écran, caméra (constexpr)
│   │   ├── Effects.ixx / Effects.cpp         # ui.effects : effets des attaques (logique pure, sans raylib)
│   │   ├── Animation.ixx / Animation.cpp     # ui.animation : déplacements, recul, postures, fondu du brouillard et caméra (logique pure, sans raylib)
│   │   ├── Impact.ixx / Impact.cpp           # ui.impact : secousse de l'écran et arrêt à l'impact (logique pure, sans raylib)
│   │   ├── Widgets.ixx / Widgets.cpp         # ui.widgets : voile, texte centré, boutons (communs aux écrans)
│   │   ├── StartMenu.ixx / StartMenu.cpp     # ui.startMenu : menu de démarrage (choix du personnage, bouton Jouer)
│   │   ├── PauseMenu.ixx / PauseMenu.cpp     # ui.pauseMenu : menu de pause (Continuer, Menu, Quitter)
│   │   ├── UpgradeMenu.ixx / UpgradeMenu.cpp # ui.upgradeMenu : choix d'un bonus au passage de rang d'une attaque
│   │   ├── DeathScreen.ixx / DeathScreen.cpp # ui.deathScreen : écran de mort (statistiques, boutons)
│   │   ├── Window.ixx / Window.cpp           # ui.window : fenêtre RAII + canevas virtuel 1920x1080
│   │   ├── Scene.ixx / Scene.cpp             # ui.scene : SceneView et tables par case d'une image (sans raylib)
│   │   ├── Renderer.ixx / Renderer.cpp       # ui.renderer : sprites (RAII), ordre du peintre, repères, surcouches
│   │   ├── Hud.ixx / Hud.cpp                 # ui.hud : barre des attaques (boutons, cooldowns, rangs, progression)
│   │   └── Application.ixx / Application.cpp # ui.application : boucle, entrées, affichage d'une core::Game
│   └── main.cpp            # Point d'entrée : crée l'application et la lance
└── tests/                  # Tests unitaires Catch2 (logique du jeu + projection isométrique)
    ├── ConfigTests.cpp
    ├── GridTests.cpp
    ├── AttacksTests.cpp
    ├── SkillsTests.cpp
    ├── PathfindingTests.cpp
    ├── EntitiesTests.cpp
    ├── BossesTests.cpp
    ├── BossPatternsTests.cpp
    ├── CharactersTests.cpp
    ├── DungeonGeneratorTests.cpp
    ├── FogTests.cpp
    ├── IsoMathTests.cpp
    ├── EffectsTests.cpp
    ├── AnimationTests.cpp
    ├── ImpactTests.cpp
    ├── DeathScreenTests.cpp
    ├── UpgradeMenuTests.cpp
    ├── HudTests.cpp
    ├── WidgetsTests.cpp
    ├── SceneTests.cpp
    ├── WanderTests.cpp
    ├── WanderWorkerTests.cpp
    ├── DungeonPreloaderTests.cpp
    └── GameTests.cpp
```

## Installation

1. Installer la toolchain : LLVM-MinGW 22.x (UCRT), CMake, Ninja, CLion.
2. Cloner le dépôt :
   ```
   git clone https://github.com/Firstmars01/ROGUE-BIKE.git
   ```
3. Ouvrir le dossier dans CLion (toolchain LLVM). Le premier chargement de CMake télécharge raylib et Catch2.

Remarque : CLion affiche aussi `catch2-src` et `raylib-src` dans ses dépôts Git. Ce sont les sources téléchargées par `FetchContent` dans `cmake-build-debug/_deps/`, ignorées par le `.gitignore`.

### Sprites (optionnel)

Les PNG de `assets/sprites/` sont versionnés. Pour les modifier puis les régénérer :
```
pip install pillow
python tools/GenerateSprites.py
```

## Lancement

- Dans CLion : configuration **RogueBike** pour le jeu, **tests** pour les tests unitaires.
- En ligne de commande :
  ```
  cmake -B build -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug
  cmake --build build
  .\build\RogueBike.exe
  .\build\tests.exe
  ```
  Les sprites sont copiés automatiquement dans `build/assets/` (cible `copyAssets`).

## Utilisation

### Commandes

| Action | Effet |
|---|---|
| Menu de démarrage : clic sur une carte | Choisit le personnage (le motard est choisi par défaut) |
| Menu de démarrage : clic sur « Jouer » | Lance la partie avec le personnage choisi |
| Menu de démarrage : clic sur « Quitter » | Quitte le jeu |
| Survol de la souris | La case visée est éclaircie |
| Clic gauche sur une case bleue (aucune attaque choisie) | Le joueur y glisse (le pilote de cross y saute) ; un clic hors de la zone, sur une case cachée par le brouillard ou pendant le mouvement ne fait rien |
| `1`, `2`, `3` ou clic sur un bouton en bas | Choisit l'une des 3 attaques du personnage (un second appui annule) |
| Clic gauche avec une attaque choisie | Attaque la case visée, si elle a déjà été vue (une attaque de portée 0 frappe toujours autour du joueur) ; retour au déplacement si l'attaque part |
| Clic droit | Annule l'attaque choisie |
| Clic sur « Descendre (etage N) » | Sur la bouche de métro ouverte : passe à l'étage suivant |
| Molette | Zoom par paliers x1 à x4 (x1 : vue fixe de toute la carte ; à partir de x2 : caméra qui suit le joueur en douceur) |
| Écran de mort : `Entrée` ou bouton « Rejouer » | Nouvelle partie à l'étage 1 avec le même personnage |
| Écran de mort : `M` ou bouton « Menu » | Revient au menu de démarrage (choix du personnage) |
| Écran de mort : bouton « Quitter » | Quitte le jeu |
| Nouveau rang d'une attaque : clic sur une carte, ou `1`, `2`, `3` | Choisit l'un des bonus proposés (partie figée jusqu'au choix) |
| `Échap` pendant la partie | Ouvre le menu de pause (partie figée) |
| Pause : `Échap` ou bouton « Continuer » | Reprend la partie |
| Pause : bouton « Menu » | Abandonne la partie et revient au menu de démarrage |
| Pause : bouton « Quitter » | Quitte le jeu |

### Affichage

- Plein écran sans bordure. Le jeu est dessiné sur un canevas fixe de 1920x1080, mis à l'échelle et centré si l'écran a une autre taille ; la souris est convertie de la même façon.
- Caméra : au lancement (zoom x1), vue fixe de toute la carte ; à partir de x2, la caméra suit le joueur en douceur (voir « Animations »). Paliers entiers pour garder le pixel art net. La barre d'attaques et l'aide ne sont pas zoomées.
- Brouillard de guerre : voir la section « Brouillard de guerre ».
- L'étage, le zoom courant et l'aide sont affichés en haut à gauche, avec l'état de l'étage suivant (« Etage suivant : pret » ou « en preparation »).

### Entités

| Entité | Sprite | PV | Attaques | Règles |
|---|---|---|---|---|
| Joueur (6 personnages au choix) | Voir « Personnages » ; barre verte | 100 | 3 par personnage | Part de la plaque d'égout ; zone de déplacement propre à son personnage |
| Ennemi (voyou rapide ou costaud, au hasard) | Rapide : sweat vert en trottinette ; costaud : blouson bordeaux en rollers ; barre rouge | 75 à l'étage 1 (+10 % par étage) | Couteau (rapide) ou Batte (costaud), dégâts +10 % par étage | 2 à 5 par salle selon sa surface (5x5 : 2, 10x10 : 5) ; jamais dans la salle de départ ni dans celle du boss |
| Civil (joggeur) | Débardeur turquoise et bandeau, en pleine course ; barre bleu clair | 30 | Aucune | 1 à 3 par salle de voyous selon sa surface (5x5 : 1, 10x10 : 3), jamais sur un voyou ; avance d'une case toutes les 0,8 s, au hasard, sans quitter sa salle |
| Boss (tiré au hasard à chaque étage, jamais le même deux fois de suite) | Chef de gang : cycliste en maillot jaune ; policier : uniforme bleu, casquette et pistolet ; mamie : chignon gris, robe violette et canne ; voiture : berline rouge ; barre rouge large | Chef de gang 1000, policier 700, mamie 600, voiture 1400 à l'étage 1 (+10 % par étage) | Onde de choc, tir, canne, charge | Occupe 2x2 cases, collé à la bouche de métro du côté d'où arrive le couloir ; seul dans sa salle (au moins 8x8) |

- La zone de déplacement du joueur s'affiche en bleu (forme et taille selon le personnage).
- Chaque entité reçoit de la partie un identifiant unique et stable (`Entity::GetId`, attribué une seule fois : joueur, ennemis, civils, puis boss). Il suit l'entité quand elle bouge ou que d'autres meurent : l'interface s'en sert pour animer chaque entité.
- Les ennemis, les civils et le boss sont des obstacles : le joueur ne peut ni s'arrêter sur leurs cases ni passer à travers. La sortie reste toujours accessible en contournant le boss. Les adversaires ne sautent jamais sur un civil, et un civil ne marche jamais sur une autre entité ni sur la sortie.
- Les civils sont blessés par les attaques du joueur comme par les frappes des voyous et du boss. Chaque civil tué **par le joueur** lui rend 10 PV (sans dépasser 100).
- Les adversaires ne marchent pas : ils frappent leur zone à intervalle régulier puis sautent sur une autre case de leur salle.

### Génération et rendu

- Carte de 60x45 cases, 7 à 9 salles de 5x5 à 10x10, reliées par des couloirs en L ; murs toujours d'une seule case d'épaisseur.
- Thème urbain :
  - places pavées (salles) et rues en asphalte (couloirs) ;
  - immeubles de 2 étages en 3 variantes (brique, béton, crépi) pour les murs ;
  - trottoirs gris à la place des immeubles qui cacheraient une rue ;
  - plaque d'égout sur la case de départ, bouche de métro sur la sortie ;
  - quadrillage fin sur toutes les cases praticables.
- Un immeuble qui cache le joueur, un ennemi, un civil, le boss ou la case visée devient à moitié transparent.
- Le dessin d'une image prépare d'abord des tables indexées par case (`ui::SceneIndex` : surcouches, rues, cases à ne pas cacher, entité à dessiner) : chaque case est ensuite traitée en temps constant, sans reparcourir les listes d'entités.
- La graine d'un étage est son numéro (`Game::SeedForLevel`) : l'étage 1 est toujours le même quartier.

### Étages

- La bouche de métro reste fermée (c'est un obstacle) tant qu'il reste un voyou ou le boss. Quand l'étage est vidé, elle s'ouvre : le joueur s'y rend et le bouton « Descendre (etage N) » apparaît au-dessus de la barre d'attaques.
- À chaque étage : nouveau quartier (préparé à l'avance par un thread), nouveau boss tiré au hasard, voyous et boss plus forts (PV et dégâts +10 % de leur valeur de base par étage), joueur à 100 PV.
- Conservés d'un étage à l'autre : le personnage, la progression des attaques (rangs et bonus) et les statistiques. Une mort remet tout à zéro.

### Brouillard de guerre (modules `core.fog`, `core.game`, `ui.scene`, `ui.renderer` et `ui.animation`)

- Au début de chaque étage, tout est caché sauf la zone de départ. Une case révélée le reste jusqu'à la fin de l'étage (le brouillard repart de zéro à l'étage suivant).
- Ce qui révèle la carte, à chaque déplacement du joueur (`FogOfWar::RevealAround`) :
  - la place (salle) où il se trouve, en entier ;
  - la rue où il se trouve, en entier, de place à place (les autres rues restent cachées) ;
  - tout ce qu'il voit à 3 cases autour de lui, diagonales comprises (`visionRadius`) : les murs arrêtent la vue, comme pour les attaques ;
  - les murs (immeubles) qui bordent toutes ces cases.
- La bouche de métro et la salle du boss sont cachées comme le reste : il faut les trouver.
- Règle de jeu, validée dans `core` : on ne peut ni se déplacer ni attaquer sur une case jamais vue. La zone bleue et les cases orange ne s'étendent pas dans le brouillard ; la zone touchée par une attaque, elle, peut déborder sur des cases cachées.
- Affichage :
  - cases jamais vues en silhouette très sombre (on devine le sol et les immeubles), sans quadrillage ;
  - voyous, civils et boss cachés tant que leur case n'est pas révélée (le boss apparaît dès qu'une de ses 4 cases est vue), avec leur barre de vie et leur compteur ;
  - aucune surcouche dans le brouillard, sauf le rouge des frappes imminentes, toujours visible ;
  - une rue cachée ne trahit pas son tracé : l'immeuble devant elle reste un immeuble au lieu de devenir un trottoir ;
  - une case cachée n'est ni éclaircie au survol ni cliquable ;
  - même brouillard à tous les zooms et sur le fond du menu de démarrage.
- Fondu : chaque case découverte passe du sombre à sa couleur en 0,3 s, et les entités qui s'y trouvent apparaissent en transparence en même temps (sprite, barre de vie, compteur). La zone de départ d'un étage est visible tout de suite.
- Fonctionnement : `core::Game` possède le brouillard (`GetFog()`) et signale les cases nouvellement révélées (`TakeRevealedTiles()`) ; `ui::SceneIndex` en tire une fois par image une table des cases cachées et de l'avancement de leur fondu.
- Limite connue : un objet lancé sur une case vue peut déborder sur un voyou caché ; son chiffre de dégâts et les flammes s'affichent alors.

### Personnages (modules `core.entities`, `core.characters` et `core.pathfinding`)

Héritage : `Entity` → `Player` (classe abstraite) → `PlayableCharacter<Personnage>` → 6 classes `final`. `Player` gère ce qui est commun (100 PV, cooldowns, immobilisation, délai de déplacement en combat, `TryMoveTo`, `MoveTiles`) ; `PlayableCharacter` redéfinit une seule fois `GetName`, `GetSpeed`, `GetAttacks` et `GetMoveStyle` en lisant la fiche du personnage (constantes `name`, `speed`, `attacks`, `moveStyle` déclarées par chaque classe). La partie possède le joueur par un `std::unique_ptr<Player>` créé par `MakePlayer(CharacterKind, case)`, et tout le jeu (zone, attaques, barre d'attaques, cartes du menu) passe par la classe de base.

Règle d'équilibrage : plus un personnage est rapide, moins il frappe fort, et plus ses cooldowns et son immobilisation sont courts (vérifié par les tests).

| Personnage (classe) | Sprite | Vitesse | Zone | Attaques (dégâts) |
|---|---|---|---|---|
| Motard (`Biker`, par défaut) | Casque intégral rouge, blouson noir | 4 | Marche | Coup de casque (25), Klaxon (20), Cocktail (40) |
| Membre de gang (`GangMember`) | Bandana rouge, sweat gris | 3 | Marche | Poing américain (35), Bouteille (45), Batte cloutée (40) |
| Biker (`ChopperBiker`) | Bandana noir, lunettes, barbe, gilet en cuir | 2 | Lignes droites | Clé à molette (45), Moteur rugissant (35), Bidon d'essence (70) |
| Pilote de cross (`MotocrossRider`) | Casque et maillot orange, lunettes jaunes | 5 | Saut | Guidon (20), Gerbe de boue (16), Atterrissage (25) |
| Motarde (`FemaleBiker`) | Casque rose, queue de cheval, cuir noir | 6 | Lignes droites | Botte (15), Chaîne (12), Pétard (20) |
| Livreur (`DeliveryRider`) | Casque bleu, sac de livraison vert | 7 | Diagonales | Sac (12), Dérapage (10), Colis lancé (18) |

Formes de zone (`MoveStyle`, fonctions pures de `core.pathfinding`) :
- **Marche** : au plus N pas, murs et obstacles contournés (parcours en largeur) ;
- **Lignes droites** : jusqu'à N cases dans les 4 directions, arrêt avant le premier mur ou obstacle ;
- **Diagonales** : pareil dans les 4 diagonales ;
- **Saut** : toute case libre à N cases au plus, par-dessus les entités mais jamais à travers un mur (ligne de vue).

### Attaques (modules `core.attacks`, `core.characters` et `core.game`)

Portée et zones carrées mesurées en cases, diagonales comprises (distance de Tchebychev). Les murs bloquent la ligne de vue et la zone d'effet. Temps en secondes (`std::chrono`).

| Qui | Attaque | Portée | Zone | Dégâts | Cooldown | Immobilisation |
|---|---|---|---|---|---|---|
| Motard | Coup de casque | 1 | 1 case | 25 | 0,5 s | 1 s |
| Motard | Klaxon | 0 (autour de lui) | carré de rayon 2 | 20 | 3 s | 1,5 s |
| Motard | Cocktail | 5 | croix de rayon 1 | 40 | 5 s | 2 s |
| Membre de gang | Poing américain | 1 | 1 case | 35 | 0,7 s | 1,2 s |
| Membre de gang | Bouteille | 4 | 1 case | 45 | 3 s | 1,5 s |
| Membre de gang | Batte cloutée | 0 | carré de rayon 1 | 40 | 4 s | 1,5 s |
| Biker | Clé à molette | 1 | 1 case | 45 | 1 s | 1,5 s |
| Biker | Moteur rugissant | 0 | carré de rayon 2 | 35 | 4 s | 2 s |
| Biker | Bidon d'essence | 4 | croix de rayon 2 | 70 | 7 s | 2,5 s |
| Pilote de cross | Guidon | 1 | 1 case | 20 | 0,5 s | 0,6 s |
| Pilote de cross | Gerbe de boue | 3 | croix de rayon 1 | 16 | 2,5 s | 1 s |
| Pilote de cross | Atterrissage | 0 | carré de rayon 1 | 25 | 4 s | 1 s |
| Motarde | Botte | 1 | 1 case | 15 | 0,4 s | 0,4 s |
| Motarde | Chaîne | 0 | carré de rayon 1 | 12 | 1,5 s | 0,6 s |
| Motarde | Pétard | 4 | croix de rayon 1 | 20 | 3 s | 0,8 s |
| Livreur | Sac | 1 | 1 case | 12 | 0,3 s | 0,3 s |
| Livreur | Dérapage | 0 | carré de rayon 1 | 10 | 1,5 s | 0,5 s |
| Livreur | Colis lancé | 5 | 1 case | 18 | 2 s | 0,5 s |
| Ennemi rapide | Couteau | autour de lui | carré de rayon 1 | 8 | 2 s | - |
| Ennemi lourd | Batte | autour de lui | carré de rayon 2 | 25 | 5 s | - |
| Chef de gang | Onde de choc | autour de lui | carré de rayon 3 | 40 | 4 s (2,5 s en deuxième phase) | - |
| Policier | Tir visé | case où était le joueur quand son compteur a démarré (bloqué si les murs la cachent) | carré de rayon 1 autour de cette case | 35 | 3 s | - |
| Policier (deuxième phase, une frappe sur deux) | Tir en croix | ses 2 lignes et ses 2 colonnes | jusqu'au premier mur | 30 | 3 s | - |
| Mamie à la canne | Canne | autour d'elle | carré de rayon 1 | 10, +5 à chaque coup qui touche, sans jamais redescendre (70 au plus) | 1,5 s | - |
| Voiture | Charge | en ligne droite vers la case où était le joueur quand son compteur a démarré (8 directions) | toutes les cases traversées, jusqu'au bord de sa salle, un mur, la sortie ou un autre adversaire | 60 | 5 s (3,5 s en deuxième phase), + 1,5 s d'étourdissement contre le mur | - |

- Joueur : chaque attaque a son propre cooldown ; après une attaque, il est immobilisé (colonne Immobilisation). En combat, deux déplacements sont espacés d'au moins 0,6 s.
- Chaque adversaire frappe à travers son patron (`Hostile::StrikeArea`, `StrikeDamage`, `StrikeCooldown`, `OnCountdownStart`, `AfterStrike`, `PositionAfterStrike`) : les voyous et le chef de gang frappent la zone de leur attaque autour d'eux ; les autres boss ont leur propre patron (voir « Boss »).
- Ennemis et boss (`Hostile`) : immobiles, leur compteur démarre quand le joueur entre dans leur salle (ou quand il les touche de loin) ; à 0, ils frappent leur zone puis le compteur repart.
- Après chaque frappe, l'adversaire saute sur une case de sol libre de sa salle, à 3 cases au plus (jamais sur le joueur, un autre adversaire ou la sortie), en visant une distance au joueur qui lui permet de le toucher : 1 case pour le rapide, 2 pour le costaud, 3 pour le chef de gang, 4 pour le policier, 1 pour la mamie et la voiture (les boss sautent avec leurs 4 cases). Parmi les meilleures cases, le choix est tiré au hasard (reproductible avec la même graine).
- `core::Game::Update(dt)` fait avancer la partie à chaque image (temps réel) : minuteries, activation, frappes, retrait des morts (`std::erase_if`), fin de partie (`GameState::GameOver`, voir « Écran de mort »).
- Affichage du combat :
  - barre d'attaques en bas : nom, touche, dégâts ou temps restant, voile gris qui descend avec le cooldown, attaque choisie encadrée en jaune ;
  - attaque choisie : cases visables en orange, zone touchée sous la souris en rouge vif (même règle que l'attaque réelle) ;
  - adversaires actifs : temps avant leur prochaine frappe au-dessus de leur barre de vie ; leur zone de frappe s'affiche en rouge pendant la dernière seconde ;
  - joueur immobilisé après une attaque : son sprite est grisé.
- Orientation : le joueur regarde vers la case sous la souris, les adversaires se tournent vers le joueur (sprite retourné horizontalement).
- Une attaque à distance ne peut jamais viser la case du joueur ; une attaque de portée 0 ne vise que lui.

### Boss (modules `core.bosses`, `core.bossPatterns` et `core.game`)

- 4 boss, tous sur 2x2 cases, seuls dans leur salle : `Hostile` → `Boss` (abstraite) → `GangLeader`, `Policeman`, `Granny`, `Car` (`final`). Comme les personnages, chaque boss ne déclare que sa fiche (nom, PV, attaque, distance préférée) ; le modèle `BossOf` écrit une seule fois les méthodes communes, et la partie les appelle à travers `Boss&`.
- Tirage (`DrawBoss`) à chaque lancement d'un étage, à chances égales, jamais le même boss deux étages de suite. Le générateur est initialisé au hasard une seule fois (`std::random_device`) : une même carte peut avoir un boss différent d'une partie à l'autre. Les tests passent le boss explicitement à `Game` pour rester reproductibles.
- PV et dégâts +10 % par étage. Deuxième phase sous la moitié des PV (pile la moitié : encore la première).
- Au réveil du boss (le joueur entre dans sa salle ou le touche de loin), son nom s'affiche dans un bandeau ; les zones de frappe de tous les boss s'affichent en rouge pendant la dernière seconde.

| Boss | PV | Première phase | Deuxième phase | Après une frappe |
|---|---|---|---|---|
| Chef de gang | 1000 | Onde de choc autour de lui (rayon 3), 40 dégâts, toutes les 4 s | Toutes les 2,5 s | Saute à 3 cases du joueur |
| Policier | 700 | Tir visé : la case où était le joueur quand le compteur a démarré est verrouillée ; impact 3x3, 35 dégâts, toutes les 3 s ; bloqué si les murs cachent la case | Une frappe sur deux : tir en croix (ses 2 lignes et 2 colonnes jusqu'aux murs), 30 dégâts | S'éloigne à 4 cases |
| Mamie à la canne | 600 | Coups de canne autour d'elle (rayon 1), 10 dégâts, toutes les 1,5 s ; +5 à chaque coup qui touche, sans jamais redescendre (70 au plus) | Se soigne de 10 % de ses PV maximum tous les 4 coups | Colle au joueur |
| Voiture | 1400 | Charge vers la case où était le joueur (8 directions) jusqu'au bord de sa salle, un mur, la sortie ou un autre adversaire ; 60 dégâts à tout ce qu'elle traverse, toutes les 5 s | Toutes les 3,5 s | Reste contre l'obstacle, étourdie 1,5 s |

- Voiture : elle charge tout droit quand le joueur est dans la bande de ses 2 lignes ou de ses 2 colonnes, sinon en diagonale ; en diagonale, elle ne passe jamais entre deux coins de mur. Elle traverse le joueur (et le touche) mais ne s'arrête jamais sur lui.

### Progression des attaques (modules `core.skills`, `core.entities`, `core.game` et `ui.upgradeMenu`)

- Chaque attaque du joueur a sa propre progression : les PV réellement retirés aux voyous et au boss avec cette attaque remplissent sa barre (les civils ne comptent pas).
- 3 rangs, à 100, 300 et 700 dégâts cumulés. À chaque rang gagné, la partie se fige (`GameState::ChoosingUpgrade` : temps, adversaires, brûlures, attaques et déplacements arrêtés) et jusqu'à 3 bonus tirés au hasard sont proposés, parmi ceux qui ne sont pas encore pris et qui ont un effet sur l'attaque ; on en choisit un par un clic sur sa carte ou avec `1`, `2` ou `3`. Si plusieurs rangs sont gagnés d'un coup, les choix s'enchaînent.
- La progression est conservée d'un étage à l'autre et repart de zéro sur une nouvelle partie (mort, « Rejouer » ou retour au menu).
- Le jeu utilise toujours l'attaque améliorée (`Player::GetEffectiveAttack`) : cases visables, zone, dégâts, recharge, immobilisation, barre d'attaques.
- Écran de choix (`ui.upgradeMenu`) : voile, « NOUVEAU RANG », nom de l'attaque et rang, puis une carte par bonus (nom et valeur, courte description). La carte survolée s'éclaircit ; un clic ou la touche indiquée la choisit.
- Barre d'attaques (`ui.hud`) : chaque bouton affiche « Rang N/3 » et une barre dorée qui se remplit vers le rang suivant (pleine au rang 3).

| Bonus | Effet | Plafond / condition |
|---|---|---|
| Dégâts | +25 % | — |
| Recharge | −25 % | 0,2 s minimum |
| Zone | rayon +1 | rayon 3 ; jamais proposé pour une attaque sur une seule case |
| Portée | +1 case | 6 cases ; jamais proposé pour une attaque centrée sur le joueur |
| Immobilisation | −30 % | proposé seulement si l'attaque immobilise |
| Brûlure | +30 % des PV retirés, en 6 tranches sur 3 s | une nouvelle brûlure s'ajoute à la précédente et repart pour 3 s ; ses dégâts comptent dans les statistiques et font progresser l'attaque |
| Étourdissement | compteur de frappe de l'adversaire retardé de 1,5 s | à chaque coup |
| Recul | l'adversaire est poussé d'une case, loin du joueur (diagonales comprises) | seulement si toutes ses cases tiennent sur un sol libre de sa salle (même règle que ses sauts) |
| Vol de vie | 15 % des PV réellement retirés rendus au joueur | sans dépasser 100 PV |

Chaque bonus ne peut être pris qu'une fois par attaque. Les effets spéciaux ne s'appliquent qu'aux adversaires qui survivent au coup (jamais aux civils). La partie signale à l'interface les nouveaux rangs, les tranches de brûlure, les étourdissements, les reculs et les PV rendus (`Game::TakeSkillEvents`).

### Effets des attaques (module `ui.effects`)

`core::Game` enregistre chaque frappe (attaque, case de l'attaquant, case visée, zone, entités touchées avec leur type et leurs dégâts) dans un `StrikeEvent`. À chaque image, `ui::Application` les récupère avec `TakeStrikeEvents()` et les transforme en effets. `core` ne sait rien de l'affichage.

| Attaque | Effet | Durée |
|---|---|---|
| Coup de casque | Étoile d'impact qui grossit, étincelles projetées | 0,3 à 0,4 s |
| Klaxon | Onde bleue sur chaque case, propagée depuis le joueur (0,1 s par case) | environ 0,65 s |
| Cocktail | Bouteille lancée en cloche (0,4 s), puis flammes sur la croix, braises et fumée | flammes pendant l'immobilisation (2 s) |
| Couteau | Entaille blanche sur chaque case | 0,25 s |
| Coups au corps à corps des personnages (Guidon, Botte, Poing américain, Clé à molette) | Impact, avec d'autant plus d'étincelles ou de poussière que le coup est fort | 0,3 à 0,4 s |
| Sac (livreur) | Arc de mouvement et poussière | 0,25 s |
| Dérapage, Chaîne, Atterrissage, Batte cloutée, Moteur rugissant | Poussière et fumée, anneau de chaîne, choc au sol, choc et entaille, ondes de fumée ; propagés depuis le personnage | 0,4 à 1,2 s |
| Colis, Pétard, Gerbe de boue, Bouteille, Bidon d'essence | L'objet vole en cloche (0,3 ou 0,4 s) puis : impact, explosion, flaque de boue, éclats de verre, flammes (2,5 s pour le bidon) | jusqu'à la fin des flammes |
| Batte | Choc au sol et poussière, propagés depuis le voyou | environ 0,5 s |
| Onde de choc (chef de gang) | Onde orange sur chaque case et poussière, propagées depuis le boss | environ 0,8 s |

- Chaque entité touchée clignote en rouge (0,3 s) et un chiffre de dégâts monte au-dessus d'elle en s'effaçant : jaune sur un adversaire, rouge sur le joueur, bleu clair sur un civil.
- Progression (`Effects::AddSkillEvent`) : « Rang N ! » doré au-dessus du joueur avec des étincelles, et le bouton de l'attaque clignote (1,2 s) ; chaque tranche de brûlure affiche un chiffre orange, une flamme et des braises sur l'adversaire ; un étourdissement fait un anneau et des étincelles ; un recul soulève de la poussière ; les PV rendus montent en vert (« +6 »). Il apparaît quand l'effet atteint sa case (arrivée du cocktail, passage de l'onde).
- Boss : le tir visé du policier fait un éclair au canon puis une balle qui vole jusqu'à la case visée (le tir en croix n'a que l'éclair et les impacts) ; la canne de la mamie fait un arc brun ; la charge de la voiture soulève de la fumée au départ puis de la poussière case après case ; la voiture étourdie a des étoiles au-dessus d'elle ; quand la mamie se soigne, une croix et un chiffre vert (« +60 ») montent au-dessus d'elle.
- Au réveil du boss, un bandeau doré « Boss : Mamie a la canne ! » s'affiche en haut de l'écran pendant 2,5 s, puis s'efface (`Game::TakeBossEvents`, `Effects::GetBanner`).
- Sprites `fx_*.png` et `boss*.png` générés par `tools/GenerateSprites.py` (les sprites déjà existants ne changent pas quand on le relance). Particules : trajectoire calculée (`départ + vitesse × t + gravité × t² / 2`), taille et opacité selon l'avancement ; fonctions `constexpr` testées sans raylib.
- Un objet lancé (`ProjectileOf`) retombe exactement au centre de la case visée, et l'effet d'arrivée attend la fin du vol (vérifié par les tests pour les 24 attaques : personnages, voyous et boss).
- Les effets sont purement visuels : les dégâts sont appliqués par `core` au moment de la frappe.

### Animations (modules `ui.animation` et `ui.impact`)

- `core` déplace les entités d'un coup ; l'interface les montre en mouvement jusqu'à leur nouvelle case, sans changer le rythme du jeu.
- Glissement (0,12 s, ralenti à l'arrivée) : joueur et civils. Saut en cloche (0,25 s, 10 px) : voyous, boss et pilote de cross. Glissade (0,04 s par case, 40 cases comptées au plus) : charge de la voiture et recul (`SkillEvent::entity` indique l'adversaire reculé).
- Chaque entité est repérée par son identifiant (`Animator::Track`) ; un mouvement interrompu repart de la position affichée ; les entités mortes sont oubliées (`Retain`), tout est remis à zéro à chaque étage (`Clear`).
- Le joueur attend la fin de son mouvement : clics de déplacement, d'attaque et de descente ignorés pendant ce temps (les boutons d'attaque restent sélectionnables).
- Au repos, chaque personnage se balance (1,5 px, toutes les secondes) et respire (étirement vertical de 4 %, toutes les 2 s), avec un décalage selon son identifiant pour que tout le monde ne bouge pas en même temps (`IdlePose`). En mouvement, il se penche de 6° au plus dans le sens du déplacement (`MotionTilt`). La barre de vie reste fixe.
- La caméra (zoom x2 et plus) rejoint la position affichée du joueur en douceur : à 98 % du chemin en 0,2 s, quel que soit le nombre d'images par seconde (`FollowStep`, `CameraFollow`). La case sous la souris est calculée avec la même caméra que le dessin. À chaque étage, la caméra se replace d'un coup.
- L'horloge du repos est ramenée dans [0, 2 s[ : elle ne grandit pas sans fin.
- Recul : chaque entité touchée est repoussée de 3 px à l'opposé de l'attaquant, puis revient en place en 0,12 s, au moment où le coup arrive (après le vol d'un objet lancé ou la propagation d'une onde). `Hit::entity` indique l'entité touchée. Le recul n'empêche pas le joueur d'agir.
- Secousse de l'écran (4 px, qui s'atténue en 0,25 s) quand le joueur est touché, à chaque frappe de boss (onde de choc, tir, canne, charge) et à chaque explosion (cocktail, pétard, bidon), au moment de l'impact. Plusieurs coups en même temps ne s'additionnent pas (on garde le plus fort, 8 secousses au plus en attente) ; elle marche à tous les zooms et la case sous la souris en tient compte.
- Arrêt à l'impact : quand un coup au corps à corps touche, la partie se fige 0,06 s (`HitStop::Consume` ne lui donne pas ce temps) ; les effets, les mouvements et la caméra continuent. Un nouveau coup relance la durée sans la cumuler.

### Menu de démarrage (module `ui.startMenu`)

- Au lancement, le premier quartier est affiché figé et assombri, avec le titre « ROGUE BIKE », le sous-titre « Survivre au quartier », « Choisis ton personnage », une carte par personnage et le bouton « Jouer ».
- Chaque carte montre le sprite du personnage (agrandi 4 fois), son nom, sa vitesse, sa forme de zone, ses 3 attaques avec leurs dégâts, lus à travers `Player&`, et les seuils des rangs (« Rangs : 100/300/700 »). La carte choisie a une bordure jaune épaisse, la carte survolée s'éclaircit ; le motard est présélectionné.
- La partie ne démarre qu'au clic sur « Jouer », avec le personnage choisi : rien ne bouge avant. Le bouton « Quitter », à côté de « Jouer », ferme le jeu (Échap ne fait rien dans ce menu). Le choix est conservé pour « Rejouer ».
- Le menu et l'écran de mort partagent le module `ui.widgets` (voile, texte centré avec ombre, rangée de boutons centrée) : même style de boutons, pas de code dupliqué.

### Menu de pause (module `ui.pauseMenu`)

- Échap ne ferme plus la fenêtre (`SetExitKey(KEY_NULL)`) : pendant la partie, il ouvre le menu de pause. Dans le menu de démarrage et sur l'écran de mort, il ne fait rien.
- Pendant la pause, tout est figé (voyous, civils, compteurs, cooldowns, effets, temps de survie) : la partie n'est plus mise à jour. Un voile sombre couvre la partie, avec le titre « PAUSE » et 3 boutons : « Continuer » (ou Échap), « Menu » (abandon direct de la partie, retour au choix du personnage) et « Quitter ».
- Le jeu se quitte uniquement par un bouton « Quitter » (menu de démarrage, pause, écran de mort) : la boucle s'arrête proprement et les textures, la fenêtre et les threads sont libérés normalement.

### Écran de mort (modules `core.game` et `ui.deathScreen`)

- `core::Game` tient des statistiques (`GameStats`, via `GetStats()`) : ennemis tués, civils tués (par le joueur ou par les adversaires), dégâts réellement infligés aux adversaires et reçus (un ennemi à 10 PV touché par le cocktail ne compte que 10), temps survécu (arrêté à la mort), boss vaincus.
- 1 s après la mort (pour voir le dernier coup), un voile rouge semi-transparent couvre la carte figée, avec le titre « VOUS ETES MORT », les statistiques et 3 boutons : « Rejouer » (ou Entrée), « Menu » (ou M, retour au choix du personnage), « Quitter ». Le bouton sous la souris est encadré en jaune.
- Pendant l'écran de mort, seules ses commandes sont actives (Échap ne fait rien). Une nouvelle partie remet à zéro la partie, les statistiques, la progression des attaques, les effets, la visée et l'écran.

### Threads (modules `core.wanderWorker` et `core.dungeonPreloader`)

raylib ne dessine que depuis le thread principal, et la partie n'est jamais partagée entre threads : chaque thread reçoit des **copies** des données dont il a besoin et rend un résultat. Seules les files d'échange sont partagées, protégées par un `std::mutex`.

| Thread | Rôle | Échanges |
|---|---|---|
| Pas des civils (`WanderWorker`) | Choisit le pas de chaque civil prêt à bouger (`core.wander`) | La partie dépose une demande (case, salle, cases occupées) ; à l'image suivante, elle applique la réponse si le civil est toujours là et que la case est encore libre |
| Quartier suivant (`DungeonPreloader`) | Génère l'étage graine + 1 pendant qu'on joue | `Prepare(graine)` lance la génération, `Take(graine)` remet l'étage prêt (ou l'attend, ou le génère tout de suite s'il n'était pas demandé) : la descente est immédiate |

- `std::jthread` démarré à la construction, arrêté et attendu automatiquement à la destruction (RAII) ; `std::condition_variable_any` avec `std::stop_token` : le thread dort tant qu'il n'a rien à faire et se réveille aussi pour s'arrêter.
- Les calculs se font hors du verrou : le jeu n'est jamais bloqué par un thread qui travaille.
- Un étage préparé est identique à un étage généré directement (vérifié par les tests) : la graine décide de tout.
- Vérifié sans course de données avec ThreadSanitizer (tests du jeu, des pas et de la préparation).

### Tests

Lancer `tests` : Catch2 affiche le résultat (`All tests passed`). Les tests du générateur sont répétés sur 50 graines (`GENERATE`) : dimensions, placement des salles, accessibilité de la sortie et de toutes les salles, murs d'une case, placement des ennemis, des civils et du boss, reproductibilité. `EffectsTests` vérifie les effets sans raylib : durées, trajectoires (le cocktail retombe exactement sur la case visée), effets propres à chaque attaque, clignotements et chiffres de dégâts. `DeathScreenTests` vérifie les textes de l'écran de mort (durées, statistiques) et la position de ses boutons ; `WidgetsTests` vérifie le placement des boutons et des cartes du menu, les clics, les boutons « Jouer » et « Quitter », les 3 boutons de la pause et les noms des formes de zone ; `CharactersTests` vérifie les 6 personnages (nom, vitesse, attaques toutes différentes, forme de zone, ordre du menu) et la règle « plus rapide = moins de dégâts » ; `PathfindingTests` vérifie les 4 formes de zone ; `BossesTests` vérifie les 4 boss (fiches, appels à travers `Boss`, PV par étage), le tirage sans répétition sur 50 graines, le boss transmis à la partie, le policier (case verrouillée, passage en deuxième phase, alternance des tirs) et la mamie (dégâts croissants plafonnés, soin en deuxième phase seulement) ; `EffectsTests` vérifie aussi les effets des boss (éclair et balle du tir visé, tir en croix sans balle, canne, charge, bandeau qui s'efface, soin) ; `GameTests` vérifie que le réveil du boss n'est annoncé qu'une fois ; `GameTests` et `EntitiesTests` vérifient aussi les identifiants (uniques sur 50 étages, attribués une seule fois, conservés quand une autre entité meurt) ; `BossPatternsTests` vérifie les tirs en croix arrêtés par les murs, le tir visé bloqué par les murs, la direction de la charge et le couloir de la charge (bord, mur, coins en diagonale, joueur traversé, boucle bornée) ; `GameTests` vérifie aussi le tir du policier et la charge de la voiture dans une partie, et que la voiture reste sur un sol libre de sa salle sur 50 graines ; `BossesTests` vérifie aussi l'étourdissement de la voiture et la deuxième phase du chef de gang et de la voiture ; `SkillsTests` vérifie la progression des attaques (rangs, choix des bonus, plafonds, bonus proposés sur 50 graines) ; `UpgradeMenuTests` vérifie les textes et les cartes du choix de bonus ; `HudTests` vérifie le rang et la barre de progression des boutons ; `EffectsTests` vérifie aussi les effets de progression (« Rang N ! », clignotement du bouton, brûlure, PV rendus, étourdissement, recul) ; `GameTests` et `EntitiesTests` vérifient aussi les effets spéciaux (brûlure comptée dans les statistiques et la progression, étourdissement, recul bloqué au bord d'une salle, vol de vie borné), les dégâts crédités, la partie figée pendant le choix, les choix enchaînés et la progression reprise d'un étage à l'autre ; `AnimationTests` vérifie les durées, les trajectoires (saut à pleine hauteur à mi-chemin, glissement ralenti) et l'animateur (première apparition sur place, reprise d'un mouvement interrompu, recul en glissade une seule fois, durée négative et identifiant 0 ignorés, entités oubliées), les postures (balancement et respiration bornés sur 50 identifiants, posture qui se répète, inclinaison selon le sens du mouvement) et la caméra (même trajet quel que soit le nombre d'images, 98 % du chemin en 0,2 s, placée directement au début), le recul (immédiat ou à l'arrivée du coup, retour en place, cas invalides ignorés) et le fondu des cases révélées (avancement, fondus finis oubliés, durée négative ignorée) ; `ImpactTests` vérifie le choix des réactions (boss, explosions, joueur touché, objet lancé sans arrêt à l'impact), la secousse (bornée, retardée, finie) et l'arrêt à l'impact (temps donné à la partie, pas de cumul) ; `FogTests` vérifie le brouillard de guerre (tout caché au départ, salle et rue révélées en entier avec leurs murs, rayon de vision de 3 cases arrêté par les murs, case révélée une seule fois, joueur hors de la carte, et sur 50 graines : salle de départ révélée, sortie et boss cachés, rien de révélé loin du départ) ; `GameTests` vérifie aussi le brouillard dans la partie (zone de départ seule révélée, déplacement et attaque refusés sur une case cachée même à portée, rue révélée en entier après un pas, nouvelles cases signalées une seule fois, et sur 50 graines : sortie et boss cachés au départ) ; `SceneTests` vérifie les tables d'une image (surcouches, rues, occupants, immeubles qui cachent une case) et le brouillard (entités, civils et boss cachés, visée et survol ignorés dans le brouillard, frappes imminentes toujours visibles, rue cachée sans trottoir, avancement du fondu par case) ; `GridTests` vérifie aussi le calcul d'index (`CellIndex`) et `AppendUnique` ; `GameTests` vérifie les statistiques et le comportement des civils (pas, obstacles, dégâts, +10 PV). `WanderTests` vérifie les règles des pas, `WanderWorkerTests` le thread des pas (réponses valides, 4 threads qui déposent des demandes en même temps, arrêt avec des demandes en attente) et `DungeonPreloaderTests` le thread de préparation (étage identique, attente, demande remplacée, arrêt pendant une génération). `Game::SyncCivilianSteps()` permet aux tests d'attendre les réponses du thread pour rester reproductibles.

## Conventions de code

- Classes et fonctions en `CamelCase` (1re majuscule)
- Modules, espaces de noms, données, paramètres et variables en `camelCase`, sans préfixe
- Chaque module est séparé en interface `.ixx` (déclarations commentées : rôle, paramètres, retour) et implémentation `.cpp` (`module nom;`, commentaires sur les étapes importantes uniquement)  ; seules les constantes, les fonctions `constexpr` et les modèles (`template`) restent dans l'interface
- Pas de code mort ni de code dupliqué
- `struct` uniquement pour les données sans code (`GridPos`, `Dungeon`, `SceneView`, `Motion`, `Pose`, `Impact`, `RevealingTile`), `class` pour le reste
- Polymorphisme : classes de base abstraites (`Entity`, `Player`, `Hostile`, `Boss`), classes concrètes `final`, appels à travers la classe de base
- Modèles (CRTP) : `PlayableCharacter<Personnage>` et `BossOf<Boss>` écrivent une seule fois ce qui est commun aux personnages et aux boss
- `const` sur les paramètres, y compris dans les déclarations des `.ixx`
- Initialisation `{}`, `auto`, `const` dès que possible
- Gestion mémoire : `std::unique_ptr` pour la possession, références pour l'accès ; aucun `new`/`delete`, ni `std::shared_ptr`/`std::weak_ptr` ; pas de `std::span`
- raylib n'est incluse que dans les `.cpp` de `ui` : les interfaces des modules n'en dépendent pas
- Threads : `std::jthread` (jamais `std::thread` détaché), données partagées uniquement derrière un `std::mutex`, aucune variable globale
- Le code qui ne sert qu'aux tests vit dans les tests (ex. `WorldToScreen`, reproduction de la caméra raylib dans `IsoMathTests`)

## Sécurité

- Avertissements traités comme des erreurs (`-Werror`) sur tout le code du projet.
- Aucune allocation manuelle : gestion mémoire en RAII (`std::unique_ptr`, conteneurs STL).
- Fenêtre raylib et canevas gérés par `ui::Window` (RAII, non copiable) : créés avant les textures, détruits après elles, canevas libéré avant la fermeture du contexte graphique. Si le canevas ne peut pas être créé, la fenêtre est fermée avant que l'erreur remonte.
- Les erreurs fatales sont attrapées dans `main` et affichées avec un message court, sans détail interne.
- Accès à la grille avec vérification des bornes (`std::optional`) pour éviter les dépassements mémoire.
- Threads sûrs : aucune donnée de la partie partagée (copies dans les demandes, grille copiée dans le thread des pas), files protégées par un `std::mutex`, threads arrêtés et attendus à la destruction (`std::jthread`) même avec des demandes en attente. Une réponse du thread des pas est revérifiée avant d'être appliquée (la partie a pu changer entre-temps).
- Une erreur de génération dans le thread de préparation n'y est pas perdue : l'étage est regénéré par le jeu et l'erreur remonte normalement jusqu'à `main`.
- Effets visuels bornés : `TakeStrikeEvents()` vide la liste des frappes à chaque lecture, et chaque effet est retiré dès qu'il est terminé (pas d'accumulation en mémoire). Une durée négative est ignorée.
- Animations bornées : les fondus du brouillard sont oubliés dès qu'ils sont finis (chaque case n'est révélée qu'une fois par étage), les entités mortes sont oubliées par l'animateur, tout est remis à zéro à chaque étage, les horloges du repos et de la secousse sont ramenées dans un intervalle fixe, 8 secousses au plus en attente, durée d'une glissade comptée sur 40 cases au plus, arrêt à l'impact sans cumul (la partie ne peut pas rester figée). Les animations sont purement visuelles : `core` reste seul juge des positions, des dégâts et des entrées (un clic ignoré pendant un mouvement n'est jamais rejoué).
- Valeurs invalides (dimensions de grille, de carte ou de salle, PV ≤ 0, génération impossible) refusées par une exception dédiée `core::GameException`.
- Les PV ne deviennent jamais négatifs et des dégâts négatifs sont ignorés.
- Les déplacements sont validés dans `core` (portée, murs, obstacles, brouillard de guerre), jamais seulement dans l'interface. Une case jamais vue ne peut être ni rejointe ni visée, même si l'interface envoie un clic dessus (`Game::TryMove`, `Game::AttackArea`).
- Les déplacements des boss sont vérifiés dans `core` : la charge de la voiture ne s'arrête que sur un sol libre de sa salle (jamais la sortie ni le joueur) et avance au plus largeur + hauteur de la grille pas ; le tir en croix s'arrête au premier mur ; les soins et les dégâts croissants de la mamie sont plafonnés.
- Le choix d'un bonus est validé dans `core` (`Game::ChooseUpgrade` : état, offre, index, bonus pas encore pris) ; la progression ignore les dégâts négatifs et son cumul est borné au dernier seuil. La brûlure en attente est bornée (`maxBurnDamage`) et ses tranches sont calculées dans une boucle bornée ; le recul vérifie la case d'arrivée dans `core`.
- Programmation par contrat : `assert` sur les préconditions internes (actif en Debug) : index des cases dans le parcours en largeur et les tables du rendu, index des attaques choisies, sprites des personnages et des effets, cooldown non nul dans la barre d'attaques.
- Génération bornée : nombre d'essais de placement et de passes d'amincissement limité (pas de boucle infinie).
- Brouillard borné : la révélation d'une rue est un parcours en largeur où chaque case entre au plus une fois ; une case hors de la carte n'est jamais révélée (accès vérifié par `CellIndex`) ; un `assert` vérifie que le brouillard est utilisé avec l'étage qui l'a créé. Le brouillard est purement une règle de `core` : l'interface ne peut pas révéler une case ni agir sur une case cachée.
- Dépendances téléchargées depuis leurs dépôts officiels avec une version figée (`GIT_TAG`).
- Le jeu ne lit aucune donnée externe hormis ses sprites, chargés depuis un chemin fixe relatif à l'exécutable (aucune donnée utilisateur dans le chemin), et ne fait aucun accès réseau.
- Un sprite manquant provoque une erreur claire (nom du fichier uniquement, sans chemin complet).
