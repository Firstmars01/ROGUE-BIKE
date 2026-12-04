// Tests unitaires du module core.game : activation des adversaires, frappes, murs, attaques du joueur,
// retrait des morts, combat, immobilisation, fin de partie, frappes transmises à l'interface et statistiques.
#include <catch2/catch_all.hpp>
#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <vector>

import core.grid;
import core.attacks;
import core.entities;
import core.bosses;
import core.characters;
import core.skills;
import core.dungeonGenerator;
import core.fog;
import core.game;

using namespace core;

// Arène de test : 26x10 cases de sol et 3 salles
//   salle 0 (départ) : x 0..3,   y 0..3
//   salle 1          : x 8..13,  y 0..5
//   salle 2 (boss)   : x 16..23, y 0..7, sortie en (19,3), boss en (20,3) sur 2x2 cases
// Les colonnes 4..7 et 14..15 sont hors des salles (couloirs).
static Dungeon MakeArena(const GridPos playerStart, const std::vector<EnemySpawn>& enemies,
                         const std::vector<GridPos>& civilians = {}) {
    auto grid = Grid{26, 10};
    for (auto y = 0; y < 10; ++y) {
        for (auto x = 0; x < 26; ++x) {
            grid.SetTile(GridPos{x, y}, TileType::Floor);
        }
    }
    grid.SetTile(GridPos{19, 3}, TileType::Stairs);   // sortie, comme dans un vrai étage
    return Dungeon{std::move(grid), {Room{0, 0, 4, 4}, Room{8, 0, 6, 6}, Room{16, 0, 8, 8}},
                   playerStart, GridPos{19, 3}, GridPos{20, 3}, enemies, civilians};
}

TEST_CASE("Une partie generee place le joueur, les ennemis, les civils et le boss", "[game]") {
    const auto game = Game{60, 45};
    REQUIRE(game.GetPlayer().GetPosition() == game.GetDungeon().playerStart);
    REQUIRE(game.GetEnemies().size() == game.GetDungeon().enemySpawns.size());
    REQUIRE(game.GetCivilians().size() == game.GetDungeon().civilianSpawns.size());
    REQUIRE_FALSE(game.GetCivilians().empty());
    REQUIRE(game.GetBoss() != nullptr);
    REQUIRE(game.GetState() == GameState::Playing);
}

TEST_CASE("Les adversaires ne s'activent que quand le joueur entre dans leur salle", "[game]") {
    auto game = Game{MakeArena(GridPos{1, 1}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Fast}}), 1};

    game.Update(Seconds{10.0f});
    REQUIRE_FALSE(game.GetEnemies()[0]->IsActive());
    REQUIRE(game.GetPlayer().GetHealth() == 100);

    // Brouillard : on avance de case révélée en case révélée
    REQUIRE(game.TryMove(GridPos{4, 1}));   // couloir (à 3 cases : dans le rayon de vision), qui se révèle en entier
    REQUIRE(game.TryMove(GridPos{7, 1}));   // bout du couloir
    REQUIRE(game.TryMove(GridPos{9, 1}));   // entrée dans la salle 1
    game.Update(Seconds{0.0f});
    REQUIRE(game.GetEnemies()[0]->IsActive());
    REQUIRE_FALSE(game.GetBoss()->IsActive());
}

TEST_CASE("Un ennemi frappe sa zone a la fin de son compteur", "[game]") {
    // Couteau : carré de rayon 1 autour de (11,2), 8 dégâts au bout de 2 s
    SECTION("Joueur dans la zone : touché") {
        auto game = Game{MakeArena(GridPos{10, 1}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Fast}}), 1};
        game.Update(Seconds{0.0f});   // activation
        game.Update(Seconds{1.5f});
        REQUIRE(game.GetPlayer().GetHealth() == 100);   // compteur pas encore fini
        game.Update(Seconds{0.5f});
        REQUIRE(game.GetPlayer().GetHealth() == 92);
    }
    SECTION("Joueur hors de la zone : épargné") {
        auto game = Game{MakeArena(GridPos{8, 4}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Fast}}), 1};
        game.Update(Seconds{0.0f});
        game.Update(Seconds{2.0f});
        REQUIRE(game.GetPlayer().GetHealth() == 100);
    }
}

TEST_CASE("Un mur protege le joueur de la frappe d'un ennemi", "[game]") {
    // Batte : carré de rayon 2 autour de (11,2) ; mur en (10,2) entre l'ennemi et le joueur en (9,2)
    auto dungeon = MakeArena(GridPos{9, 2}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Heavy}});
    dungeon.grid.SetTile(GridPos{10, 2}, TileType::Wall);
    auto game = Game{std::move(dungeon), 1};

    game.Update(Seconds{0.0f});
    game.Update(Seconds{5.0f});
    REQUIRE(game.GetPlayer().GetHealth() == 100);
}

TEST_CASE("Le joueur attaque, l'ennemi perd des PV puis disparait a sa mort", "[game]") {
    auto game = Game{MakeArena(GridPos{10, 1}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Heavy}}), 1};

    REQUIRE(game.TryAttack(0, GridPos{11, 2}));          // coup de casque : 25 dégâts
    REQUIRE(game.GetEnemies()[0]->GetHealth() == 50);
    REQUIRE(game.GetEnemies()[0]->IsActive());           // touché : il s'active
    REQUIRE_FALSE(game.TryAttack(0, GridPos{11, 2}));    // cooldown de 0,5 s

    game.Update(Seconds{0.5f});
    REQUIRE(game.TryAttack(0, GridPos{11, 2}));
    game.Update(Seconds{0.5f});
    REQUIRE(game.TryAttack(0, GridPos{11, 2}));
    REQUIRE(game.GetEnemies().empty());                  // mort : retiré de la partie
    REQUIRE_FALSE(game.IsInCombat());
}

TEST_CASE("Une attaque hors de portee, hors de vue ou sur un mur est refusee", "[game]") {
    auto dungeon = MakeArena(GridPos{5, 2}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Fast}});
    dungeon.grid.SetTile(GridPos{7, 4}, TileType::Wall);
    auto game = Game{std::move(dungeon), 1};

    REQUIRE_FALSE(game.TryAttack(0, GridPos{11, 2}));    // casque : portée 1
    REQUIRE_FALSE(game.TryAttack(2, GridPos{7, 4}));     // cocktail sur un mur
    REQUIRE_FALSE(game.TryAttack(1, GridPos{6, 2}));     // klaxon : portée 0, seulement sur soi
    REQUIRE_FALSE(game.TryAttack(9, GridPos{5, 2}));     // attaque inexistante
    REQUIRE_FALSE(game.GetPlayer().IsLocked());          // aucune attaque lancée
}

TEST_CASE("Le klaxon touche tous les ennemis autour du joueur", "[game]") {
    auto game = Game{MakeArena(GridPos{10, 2}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Fast},
                                                 EnemySpawn{GridPos{12, 4}, EnemyKind::Fast},
                                                 EnemySpawn{GridPos{13, 2}, EnemyKind::Fast}}), 1};

    REQUIRE(game.TryAttack(1, GridPos{10, 2}));   // carré de rayon 2 : x 8..12, y 0..4
    REQUIRE(game.GetEnemies()[0]->GetHealth() == 55);
    REQUIRE(game.GetEnemies()[1]->GetHealth() == 55);
    REQUIRE(game.GetEnemies()[2]->GetHealth() == 75);   // trop loin
}

TEST_CASE("Un adversaire touche de loin s'active meme hors de la salle du joueur", "[game]") {
    auto game = Game{MakeArena(GridPos{7, 2}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Fast}}), 1};

    // Cocktail depuis le couloir sur (10,2), case révélée (rayon de vision) : la croix touche le voyou en (11,2)
    REQUIRE(game.TryAttack(2, GridPos{10, 2}));
    REQUIRE(game.GetEnemies()[0]->GetHealth() == 35);
    REQUIRE(game.GetEnemies()[0]->IsActive());
}

TEST_CASE("En combat, les deplacements sont espaces et bloques par l'immobilisation", "[game]") {
    auto game = Game{MakeArena(GridPos{9, 1}, {EnemySpawn{GridPos{12, 4}, EnemyKind::Fast}}), 1};
    REQUIRE(game.IsInCombat());

    REQUIRE(game.TryMove(GridPos{9, 2}));
    REQUIRE_FALSE(game.TryMove(GridPos{9, 3}));   // délai de 0,6 s
    game.Update(Player::moveDelay);
    REQUIRE(game.TryMove(GridPos{9, 3}));

    game.Update(Player::moveDelay);
    REQUIRE(game.TryAttack(1, GridPos{9, 3}));    // klaxon : immobilisé 1,5 s
    REQUIRE_FALSE(game.TryMove(GridPos{9, 2}));
    game.Update(hornBlast.lockDuration);
    REQUIRE(game.TryMove(GridPos{9, 2}));
}

TEST_CASE("Hors combat, les deplacements s'enchainent", "[game]") {
    auto game = Game{MakeArena(GridPos{1, 1}, {}), 1};
    REQUIRE_FALSE(game.IsInCombat());
    REQUIRE(game.TryMove(GridPos{2, 1}));
    REQUIRE(game.TryMove(GridPos{3, 1}));
}

TEST_CASE("Le boss ne prend les degats d'une attaque qu'une fois et frappe sa grande zone", "[game]") {
    auto game = Game{MakeArena(GridPos{18, 3}, {}), 1};
    game.Update(Seconds{0.0f});
    REQUIRE(game.GetBoss()->IsActive());

    REQUIRE(game.TryAttack(1, GridPos{18, 3}));   // klaxon : touche 2 cases du boss, 20 dégâts une seule fois
    REQUIRE(game.GetBoss()->GetHealth() == 980);

    game.Update(shockwave.cooldown);              // onde de choc : 40 dégâts
    REQUIRE(game.GetPlayer().GetHealth() == 60);
}

TEST_CASE("Le joueur sans PV met fin a la partie", "[game]") {
    auto game = Game{MakeArena(GridPos{18, 3}, {}), 1};
    game.Update(Seconds{0.0f});
    for (auto strike = 0; strike < 3; ++strike) {   // 3 ondes de choc : 120 dégâts
        game.Update(shockwave.cooldown);
    }
    REQUIRE(game.GetPlayer().GetHealth() == 0);
    REQUIRE(game.GetState() == GameState::GameOver);
    REQUIRE_FALSE(game.TryMove(GridPos{18, 4}));
    REQUIRE_FALSE(game.TryAttack(0, GridPos{19, 3}));
}

TEST_CASE("Les cases du boss et des ennemis sont des obstacles", "[game]") {
    auto game = Game{MakeArena(GridPos{18, 3}, {EnemySpawn{GridPos{18, 5}, EnemyKind::Fast}}), 1};
    const auto reachable = game.PlayerReachableTiles();
    REQUIRE(std::ranges::find(reachable, GridPos{20, 3}) == reachable.end());
    REQUIRE(std::ranges::find(reachable, GridPos{18, 5}) == reachable.end());
    REQUIRE_FALSE(game.TryMove(GridPos{21, 4}));
}

// ----- Saut des adversaires après une frappe -----

// Indique si pos est une case libre de sol de la salle room
static bool IsFreeFloorOf(const Game& game, const Room& room, const GridPos pos) {
    return room.Contains(pos) && game.GetDungeon().grid.GetTile(pos) == TileType::Floor
           && !(pos == game.GetPlayer().GetPosition());
}

TEST_CASE("Apres sa frappe, un ennemi saute sur une case libre proche dans sa salle", "[jump]") {
    const auto seed = GENERATE(range(0u, 50u));
    auto game = Game{MakeArena(GridPos{9, 1}, {EnemySpawn{GridPos{12, 4}, EnemyKind::Fast},
                                                EnemySpawn{GridPos{13, 0}, EnemyKind::Heavy}}), seed};
    const auto before = game.GetEnemies()[0]->GetPosition();
    game.Update(Seconds{0.0f});
    game.Update(knifeStab.cooldown);   // l'ennemi rapide frappe puis saute

    const auto after = game.GetEnemies()[0]->GetPosition();
    REQUIRE_FALSE(after == before);
    REQUIRE(ChebyshevDistance(after, before) <= Game::maxHostileJump);
    REQUIRE(IsFreeFloorOf(game, game.GetDungeon().rooms[1], after));
    REQUIRE_FALSE(after == game.GetEnemies()[1]->GetPosition());
}

TEST_CASE("Le rapide se colle au joueur, le costaud garde ses distances", "[jump]") {
    const auto seed = GENERATE(range(0u, 50u));
    auto game = Game{MakeArena(GridPos{9, 1}, {EnemySpawn{GridPos{12, 4}, EnemyKind::Fast},
                                                EnemySpawn{GridPos{13, 2}, EnemyKind::Heavy}}), seed};
    game.Update(Seconds{0.0f});
    game.Update(batSwing.cooldown);   // les deux ont frappé au moins une fois et sauté

    const auto player = game.GetPlayer().GetPosition();
    REQUIRE(ChebyshevDistance(game.GetEnemies()[0]->GetPosition(), player) == Enemy::fastPreferredDistance);
    REQUIRE(ChebyshevDistance(game.GetEnemies()[1]->GetPosition(), player) == Enemy::heavyPreferredDistance);
}

TEST_CASE("Le boss saute avec ses 4 cases dans sa salle, sans couvrir la sortie", "[jump]") {
    const auto seed = GENERATE(range(0u, 50u));
    auto game = Game{MakeArena(GridPos{16, 7}, {}), seed};
    const auto before = game.GetBoss()->GetPosition();
    game.Update(Seconds{0.0f});
    game.Update(shockwave.cooldown);

    REQUIRE(ChebyshevDistance(game.GetBoss()->GetPosition(), before) <= Game::maxHostileJump);
    for (const auto& tile : game.GetBoss()->OccupiedTiles()) {
        REQUIRE(IsFreeFloorOf(game, game.GetDungeon().rooms[2], tile));
        REQUIRE_FALSE(tile == game.GetDungeon().stairs);
    }
}

TEST_CASE("Les sauts sont reproductibles avec la meme graine", "[jump]") {
    auto first = Game{MakeArena(GridPos{9, 1}, {EnemySpawn{GridPos{12, 4}, EnemyKind::Fast}}), 7};
    auto second = Game{MakeArena(GridPos{9, 1}, {EnemySpawn{GridPos{12, 4}, EnemyKind::Fast}}), 7};
    for (auto step = 0; step < 5; ++step) {
        first.Update(knifeStab.cooldown);
        second.Update(knifeStab.cooldown);
        REQUIRE(first.GetEnemies()[0]->GetPosition() == second.GetEnemies()[0]->GetPosition());
    }
}

TEST_CASE("En pleine melee, les adversaires restent dans leur salle sans jamais se chevaucher", "[jump]") {
    const auto seed = GENERATE(range(0u, 50u));
    auto game = Game{MakeArena(GridPos{10, 2}, {EnemySpawn{GridPos{8, 0}, EnemyKind::Fast},
                                                 EnemySpawn{GridPos{13, 0}, EnemyKind::Heavy},
                                                 EnemySpawn{GridPos{8, 5}, EnemyKind::Fast},
                                                 EnemySpawn{GridPos{13, 5}, EnemyKind::Heavy}}), seed};
    const auto& room = game.GetDungeon().rooms[1];

    // 10 s par pas de 0,1 s : les 4 ennemis frappent et sautent plusieurs fois
    for (auto step = 0; step < 100; ++step) {
        game.Update(Seconds{0.1f});
        auto tiles = std::vector<GridPos>{game.GetPlayer().GetPosition()};
        for (const auto& enemy : game.GetEnemies()) {
            REQUIRE(room.Contains(enemy->GetPosition()));
            tiles.push_back(enemy->GetPosition());
        }
        for (auto i = std::size_t{0}; i < tiles.size(); ++i) {
            for (auto j = i + 1; j < tiles.size(); ++j) {
                REQUIRE_FALSE(tiles[i] == tiles[j]);
            }
        }
    }
}

// ----- Requêtes pour l'affichage -----

TEST_CASE("AttackTargets renvoie les cases visables avec chaque attaque", "[display]") {
    auto dungeon = MakeArena(GridPos{10, 2}, {});
    dungeon.grid.SetTile(GridPos{11, 2}, TileType::Wall);
    const auto game = Game{std::move(dungeon), 1};

    REQUIRE(game.AttackTargets(0).size() == 7);   // casque : 8 voisins moins le mur
    REQUIRE(game.AttackTargets(1) == std::vector<GridPos>{GridPos{10, 2}});   // klaxon : sur soi
    REQUIRE(game.AttackTargets(9).empty());       // attaque inexistante
}

TEST_CASE("AttackArea suit la meme regle que TryAttack", "[display]") {
    const auto game = Game{MakeArena(GridPos{10, 2}, {}), 1};

    REQUIRE(game.AttackArea(2, GridPos{13, 2}).size() == 5);   // cocktail : croix de rayon 1
    REQUIRE(game.AttackArea(2, GridPos{16, 2}).empty());       // portée 6 : trop loin
    REQUIRE(game.AttackArea(1, GridPos{11, 2}).empty());       // klaxon : seulement sur soi
}

TEST_CASE("ImminentStrikeTiles n'annonce que les frappes proches d'adversaires actifs", "[display]") {
    auto game = Game{MakeArena(GridPos{9, 1}, {EnemySpawn{GridPos{12, 4}, EnemyKind::Fast}}), 1};
    REQUIRE(game.ImminentStrikeTiles(Seconds{1.0f}).empty());   // pas encore actif

    game.Update(Seconds{0.0f});                                  // actif, frappe dans 2 s
    REQUIRE(game.ImminentStrikeTiles(Seconds{1.0f}).empty());
    game.Update(Seconds{1.5f});                                  // frappe dans 0,5 s
    const auto danger = game.ImminentStrikeTiles(Seconds{1.0f});
    REQUIRE(danger == game.StrikeArea(*game.GetEnemies()[0]));
    REQUIRE(danger.size() == 9);
}

TEST_CASE("Une attaque du joueur produit une frappe avec ses cibles touchees", "[events]") {
    auto game = Game{MakeArena(GridPos{10, 2}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Fast},
                                                 EnemySpawn{GridPos{13, 2}, EnemyKind::Fast}}), 1};
    REQUIRE(game.TakeStrikeEvents().empty());

    REQUIRE(game.TryAttack(1, GridPos{10, 2}));   // klaxon : seul l'ennemi en (11,2) est dans la zone
    const auto events = game.TakeStrikeEvents();
    REQUIRE(events.size() == 1);
    REQUIRE(events[0].attack.id == AttackId::HornBlast);
    REQUIRE(events[0].origin == GridPos{10, 2});
    REQUIRE(events[0].area == game.AttackArea(1, GridPos{10, 2}));
    REQUIRE(events[0].hits.size() == 1);
    REQUIRE(events[0].hits[0].position == GridPos{11, 2});
    REQUIRE(events[0].hits[0].damage == 20);

    REQUIRE(game.TakeStrikeEvents().empty());     // la liste est vidée à la lecture
}

TEST_CASE("Une attaque refusee ne produit aucune frappe", "[events]") {
    auto game = Game{MakeArena(GridPos{5, 2}, {}), 1};
    REQUIRE_FALSE(game.TryAttack(0, GridPos{11, 2}));
    REQUIRE(game.TakeStrikeEvents().empty());
}

TEST_CASE("La frappe d'un adversaire est transmise, qu'elle touche le joueur ou non", "[events]") {
    SECTION("Joueur touché") {
        auto game = Game{MakeArena(GridPos{10, 1}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Fast}}), 1};
        game.Update(Seconds{0.0f});
        game.Update(Seconds{2.0f});
        const auto events = game.TakeStrikeEvents();
        REQUIRE(events.size() == 1);
        REQUIRE(events[0].attack.id == AttackId::KnifeStab);
        REQUIRE(events[0].origin == GridPos{11, 2});   // position avant le saut
        REQUIRE(events[0].hits.size() == 1);
        REQUIRE(events[0].hits[0].position == GridPos{10, 1});
        REQUIRE(events[0].hits[0].damage == 8);
    }
    SECTION("Joueur épargné") {
        auto game = Game{MakeArena(GridPos{8, 4}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Fast}}), 1};
        game.Update(Seconds{0.0f});
        game.Update(Seconds{2.0f});
        const auto events = game.TakeStrikeEvents();
        REQUIRE(events.size() == 1);
        REQUIRE_FALSE(events[0].area.empty());
        REQUIRE(events[0].hits.empty());
    }
}

TEST_CASE("Une nouvelle partie a des statistiques a zero", "[stats]") {
    const auto game = Game{MakeArena(GridPos{1, 1}, {}), 1};
    const auto& stats = game.GetStats();
    REQUIRE(stats.enemiesKilled == 0);
    REQUIRE(stats.damageDealt == 0);
    REQUIRE(stats.damageTaken == 0);
    REQUIRE(stats.survivalTime == Seconds{0.0f});
    REQUIRE(stats.bossesDefeated == 0);
}

TEST_CASE("Les degats infliges comptent les PV reellement retires et les ennemis tues", "[stats]") {
    auto game = Game{MakeArena(GridPos{10, 1}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Heavy}}), 1};
    for (auto strike = 0; strike < 3; ++strike) {    // 3 coups de casque : 75 PV exactement
        REQUIRE(game.TryAttack(0, GridPos{11, 2}));
        game.Update(helmetStrike.cooldown);
    }
    REQUIRE(game.GetStats().damageDealt == 75);
    REQUIRE(game.GetStats().enemiesKilled == 1);
    REQUIRE(game.GetStats().bossesDefeated == 0);
}

TEST_CASE("Le klaxon sur le boss ne compte qu'une fois ses degats", "[stats]") {
    auto game = Game{MakeArena(GridPos{18, 3}, {}), 1};
    REQUIRE(game.TryAttack(1, GridPos{18, 3}));
    REQUIRE(game.GetStats().damageDealt == 20);
}

TEST_CASE("Les degats recus et le temps de survie s'arretent a la mort", "[stats]") {
    auto game = Game{MakeArena(GridPos{18, 3}, {}), 1};
    game.Update(Seconds{0.0f});
    for (auto strike = 0; strike < 3; ++strike) {   // 3 ondes de choc : 120 dégâts pour 100 PV
        game.Update(shockwave.cooldown);
    }
    REQUIRE(game.GetState() == GameState::GameOver);
    REQUIRE(game.GetStats().damageTaken == 100);
    REQUIRE(game.GetStats().survivalTime == shockwave.cooldown * 3.0f);

    game.Update(Seconds{10.0f});                    // partie finie : plus rien ne change
    REQUIRE(game.GetStats().survivalTime == shockwave.cooldown * 3.0f);
}

TEST_CASE("Une duree negative ne fait pas reculer le temps de survie", "[stats]") {
    auto game = Game{MakeArena(GridPos{1, 1}, {}), 1};
    game.Update(Seconds{1.0f});
    game.Update(Seconds{-5.0f});
    REQUIRE(game.GetStats().survivalTime == Seconds{1.0f});
}

// ----- Civils -----

TEST_CASE("Un civil avance d'une case libre de sa salle a chaque pas", "[civilians]") {
    auto game = Game{MakeArena(GridPos{1, 1}, {}, {GridPos{10, 2}}), GENERATE(range(0u, 50u))};
    const auto& room = game.GetDungeon().rooms[1];
    auto previous = game.GetCivilians()[0].GetPosition();
    for (auto step = 0; step < 20; ++step) {
        game.Update(Civilian::moveDelay);   // demande de pas envoyée au thread
        game.SyncCivilianSteps();           // réponse attendue puis appliquée
        const auto current = game.GetCivilians()[0].GetPosition();
        REQUIRE(std::abs(current.x - previous.x) + std::abs(current.y - previous.y) == 1);
        REQUIRE(room.Contains(current));
        previous = current;
    }
}

// Arène où le civil est coincé dans le coin (13,0) de la salle 1 (murs en (12,0) et (13,1)) :
// il ne bouge jamais, ce qui rend les tests de dégâts prévisibles
static Dungeon MakeCornerArena(const GridPos playerStart, const std::vector<EnemySpawn>& enemies) {
    auto dungeon = MakeArena(playerStart, enemies, {GridPos{13, 0}});
    dungeon.grid.SetTile(GridPos{12, 0}, TileType::Wall);
    dungeon.grid.SetTile(GridPos{13, 1}, TileType::Wall);
    return dungeon;
}

TEST_CASE("Les civils bloquent le joueur", "[civilians]") {
    auto game = Game{MakeArena(GridPos{9, 2}, {}, {GridPos{10, 2}}), 1};
    const auto reachable = game.PlayerReachableTiles();
    REQUIRE(std::ranges::find(reachable, game.GetCivilians()[0].GetPosition()) == reachable.end());
    REQUIRE_FALSE(game.TryMove(game.GetCivilians()[0].GetPosition()));
}

TEST_CASE("Tuer un civil rend 10 PV au joueur et compte dans les statistiques", "[civilians]") {
    // Costaud en (10,3) : sa batte (rayon 2) touche le joueur en (12,1) mais pas le civil en (13,0)
    auto game = Game{MakeCornerArena(GridPos{12, 1}, {EnemySpawn{GridPos{10, 3}, EnemyKind::Heavy}}), 1};
    game.Update(Seconds{0.0f});
    game.Update(batSwing.cooldown);
    REQUIRE(game.GetPlayer().GetHealth() == 75);
    REQUIRE(game.GetCivilians()[0].GetHealth() == 30);

    REQUIRE(game.TryAttack(0, GridPos{13, 0}));    // coup de casque : 30 -> 5
    REQUIRE(game.GetCivilians()[0].GetHealth() == 5);
    REQUIRE(game.GetPlayer().GetHealth() == 75);
    game.TakeStrikeEvents();

    game.Update(helmetStrike.cooldown);
    REQUIRE(game.TryAttack(0, GridPos{13, 0}));    // mort du civil : +10 PV
    REQUIRE(game.GetCivilians().empty());
    REQUIRE(game.GetPlayer().GetHealth() == 85);
    REQUIRE(game.GetStats().civiliansKilled == 1);
    REQUIRE(game.GetStats().damageDealt == 0);     // seuls les adversaires comptent

    const auto events = game.TakeStrikeEvents();
    REQUIRE(events.size() == 1);
    REQUIRE(events[0].hits.size() == 1);
    REQUIRE(events[0].hits[0].target == HitTarget::Civilian);
    REQUIRE(events[0].hits[0].position == GridPos{13, 0});
}

TEST_CASE("Les frappes des adversaires blessent aussi les civils", "[civilians]") {
    // Rapide en (12,1) : son couteau (rayon 1) touche le civil en (13,0) ; le joueur en (9,4) active la salle
    auto game = Game{MakeCornerArena(GridPos{9, 4}, {EnemySpawn{GridPos{12, 1}, EnemyKind::Fast}}), 1};
    game.Update(Seconds{0.0f});
    game.Update(knifeStab.cooldown);
    REQUIRE(game.GetCivilians()[0].GetHealth() == 22);
    REQUIRE(game.GetPlayer().GetHealth() == 100);

    const auto events = game.TakeStrikeEvents();
    REQUIRE(events.size() == 1);
    REQUIRE(events[0].hits.size() == 1);
    REQUIRE(events[0].hits[0].target == HitTarget::Civilian);
}

TEST_CASE("Les adversaires ne sautent jamais sur un civil", "[civilians]") {
    const auto seed = GENERATE(range(0u, 50u));
    auto game = Game{MakeArena(GridPos{9, 1}, {EnemySpawn{GridPos{12, 4}, EnemyKind::Fast}},
                               {GridPos{10, 3}, GridPos{11, 4}, GridPos{12, 2}}), seed};
    game.Update(Seconds{0.0f});
    for (auto round = 0; round < 10; ++round) {
        game.Update(Seconds{0.4f});
        for (const auto& civilian : game.GetCivilians()) {
            for (const auto& enemy : game.GetEnemies()) {
                REQUIRE_FALSE(enemy->GetPosition() == civilian.GetPosition());
            }
            REQUIRE_FALSE(civilian.GetPosition() == game.GetPlayer().GetPosition());
        }
    }
}

// ----- Personnages -----

TEST_CASE("La partie utilise le personnage choisi : zone et attaques", "[characters]") {
    auto game = Game{MakeArena(GridPos{9, 2}, {EnemySpawn{GridPos{13, 2}, EnemyKind::Fast}}), 1, CharacterKind::GangMember};
    REQUIRE(game.GetPlayer().GetName() == "Membre de gang");
    REQUIRE(game.PlayerReachableTiles() == game.GetPlayer().MoveTiles(game.GetDungeon().grid, {GridPos{13, 2}}));

    REQUIRE(game.TryAttack(1, GridPos{13, 2}));   // bouteille : portée 4, 45 dégâts
    REQUIRE(game.GetEnemies()[0]->GetHealth() == 30);
    REQUIRE(game.TakeStrikeEvents()[0].attack.id == AttackId::BottleThrow);
}

TEST_CASE("Le biker a chopper ne se deplace qu'en ligne droite", "[characters]") {
    auto game = Game{MakeArena(GridPos{1, 1}, {}), 1, CharacterKind::ChopperBiker};
    REQUIRE_FALSE(game.TryMove(GridPos{2, 2}));   // diagonale : refusée
    REQUIRE(game.TryMove(GridPos{3, 1}));         // 2 cases en ligne droite
}

// ----- Bouche de métro et étages -----

TEST_CASE("La graine d'un etage est son numero", "[levels]") {
    STATIC_REQUIRE(Game::SeedForLevel(1) == 1);
    STATIC_REQUIRE(Game::SeedForLevel(5) == 5);
    STATIC_REQUIRE(Game::SeedForLevel(0) == 1);   // étage invalide : étage 1
}

TEST_CASE("La bouche de metro reste fermee tant qu'il reste un adversaire", "[levels]") {
    // Joueur à côté de la sortie (19,3), dans la salle du boss
    auto game = Game{MakeArena(GridPos{18, 3}, {}), 1};
    REQUIRE_FALSE(game.IsExitOpen());
    const auto reachable = game.PlayerReachableTiles();
    REQUIRE(std::ranges::find(reachable, GridPos{19, 3}) == reachable.end());
    REQUIRE_FALSE(game.TryMove(GridPos{19, 3}));
    REQUIRE_FALSE(game.IsOnOpenExit());
}

// Salle du boss murée : il ne reste que ses 4 cases (20..21, 3..4), la sortie (19,3) et le couloir (16..18, 3).
// Le boss ne peut plus sauter, et le joueur en (16,3) est à 4 cases : hors de portée de l'onde de choc (rayon 3).
static Dungeon MakeBossFortress() {
    auto dungeon = MakeArena(GridPos{16, 3}, {});
    for (auto y = 0; y < 8; ++y) {
        for (auto x = 16; x < 24; ++x) {
            const auto pos = GridPos{x, y};
            const auto keep = (y == 3 && x <= 19) || (x >= 20 && x <= 21 && y >= 3 && y <= 4);
            if (!keep) {
                dungeon.grid.SetTile(pos, TileType::Wall);
            }
        }
    }
    return dungeon;
}

TEST_CASE("La bouche de metro s'ouvre quand le dernier adversaire meurt, puis le joueur peut y aller", "[levels]") {
    auto game = Game{MakeBossFortress(), 1, CharacterKind::ChopperBiker};
    // Bidon d'essence (portée 4, 70 dégâts) sur le boss, un lancer par cooldown
    while (game.GetBoss()) {
        REQUIRE_FALSE(game.IsExitOpen());
        REQUIRE(game.TryAttack(2, GridPos{20, 3}));
        while (game.GetUpgradeOffer()) {   // nouveau rang : on prend le premier bonus proposé
            REQUIRE(game.ChooseUpgrade(0));
        }
        game.Update(fuelCan.cooldown);
    }
    REQUIRE(game.GetPlayer().GetHealth() == 100);   // jamais touché
    REQUIRE(game.IsExitOpen());
    REQUIRE(game.GetStats().bossesDefeated == 1);

    // Le biker avance en ligne droite de 2 cases : (16,3) -> (18,3) -> sortie (19,3)
    REQUIRE(game.TryMove(GridPos{18, 3}));
    REQUIRE_FALSE(game.IsOnOpenExit());
    REQUIRE(game.TryMove(GridPos{19, 3}));
    REQUIRE(game.IsOnOpenExit());
}

TEST_CASE("Les adversaires sont plus forts de 10 % par etage", "[levels]") {
    const auto game = Game{MakeArena(GridPos{1, 1}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Heavy}}), 1,
                           CharacterKind::Biker, 3};
    REQUIRE(game.GetLevel() == 3);
    REQUIRE(game.GetEnemies()[0]->GetHealth() == 90);                    // 75 x 1,2
    REQUIRE(game.GetEnemies()[0]->GetAttackType().damage == 30);         // batte : 25 x 1,2
    REQUIRE(game.GetBoss()->GetHealth() == 1200);
    REQUIRE(game.GetBoss()->GetAttackType().damage == 48);               // onde de choc : 40 x 1,2
    REQUIRE(game.GetPlayer().GetHealth() == 100);                        // le joueur repart à 100 PV
}

TEST_CASE("Les statistiques des etages precedents continuent de s'additionner", "[levels]") {
    const auto previous = GameStats{3, 150, 60, Seconds{40.0f}, 1, 2};
    auto game = Game{MakeArena(GridPos{10, 1}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Heavy}}), 2,
                     CharacterKind::Biker, 2, previous};
    REQUIRE(game.GetLevel() == 2);
    REQUIRE(game.GetStats().enemiesKilled == 3);

    REQUIRE(game.TryAttack(0, GridPos{11, 2}));   // casque : 25 dégâts de plus
    game.Update(Seconds{1.0f});
    REQUIRE(game.GetStats().damageDealt == 175);
    REQUIRE(game.GetStats().survivalTime == Seconds{41.0f});
    REQUIRE(game.GetStats().bossesDefeated == 1);
}

// ----- Progression des attaques -----

TEST_CASE("Les PV retires aux adversaires font progresser l'attaque utilisee, pas ceux des civils", "[skills]") {
    auto game = Game{MakeArena(GridPos{10, 1}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Heavy}}, {GridPos{11, 0}}), 1};
    REQUIRE(game.TryAttack(1, GridPos{10, 1}));   // klaxon : 20 dégâts au voyou et au civil
    REQUIRE(game.GetPlayer().GetSkills()[1].RankProgress() == Catch::Approx(0.2f));   // 20 / 100
    REQUIRE(game.GetPlayer().GetSkills()[0].RankProgress() == Catch::Approx(0.0f));
    REQUIRE(game.GetState() == GameState::Playing);
}

TEST_CASE("Un nouveau rang fige la partie jusqu'au choix d'un bonus", "[skills]") {
    auto game = Game{MakeBossFortress(), 1, CharacterKind::ChopperBiker};
    REQUIRE(game.TryAttack(2, GridPos{20, 3}));   // bidon : 70
    REQUIRE_FALSE(game.GetUpgradeOffer().has_value());
    game.Update(fuelCan.cooldown);
    REQUIRE(game.TryAttack(2, GridPos{20, 3}));   // 140 : rang 1

    REQUIRE(game.GetState() == GameState::ChoosingUpgrade);
    const auto offer = *game.GetUpgradeOffer();
    REQUIRE(offer.attackIndex == 2);
    REQUIRE(offer.bonuses.size() == upgradeOfferCount);

    // Partie figée : ni temps, ni attaque, ni déplacement
    game.Update(Seconds{10.0f});
    REQUIRE(game.GetStats().survivalTime == fuelCan.cooldown);
    REQUIRE_FALSE(game.TryAttack(0, GridPos{17, 3}));
    REQUIRE_FALSE(game.TryMove(GridPos{17, 3}));

    // Choix validé par la partie
    REQUIRE_FALSE(game.ChooseUpgrade(upgradeOfferCount));
    REQUIRE(game.ChooseUpgrade(1));
    REQUIRE(game.GetPlayer().GetSkills()[2].Has(offer.bonuses[1]));
    REQUIRE(game.GetState() == GameState::Playing);
    REQUIRE_FALSE(game.GetUpgradeOffer().has_value());
    REQUIRE_FALSE(game.ChooseUpgrade(0));          // plus rien à choisir
}

TEST_CASE("Deux rangs gagnes d'un coup donnent deux choix a la suite", "[skills]") {
    auto skills = Player::Skills{};
    skills[0].AddDamage(300);                      // rang 2 sans bonus choisi
    auto game = Game{MakeArena(GridPos{1, 1}, {}), 1, CharacterKind::Biker, 1, {}, skills};
    REQUIRE(game.GetState() == GameState::ChoosingUpgrade);
    REQUIRE(game.ChooseUpgrade(0));
    REQUIRE(game.GetState() == GameState::ChoosingUpgrade);
    const auto second = *game.GetUpgradeOffer();
    REQUIRE(std::ranges::none_of(second.bonuses, [&game](const SkillBonus bonus) {
        return game.GetPlayer().GetSkills()[0].Has(bonus);   // jamais un bonus déjà pris
    }));
    REQUIRE(game.ChooseUpgrade(0));
    REQUIRE(game.GetState() == GameState::Playing);
}

TEST_CASE("La progression reprise d'un etage precedent ameliore les attaques", "[skills]") {
    auto skills = Player::Skills{};
    skills[0].AddDamage(300);
    REQUIRE(skills[0].ApplyBonus(SkillBonus::Damage));   // casque : 25 -> 31
    REQUIRE(skills[0].ApplyBonus(SkillBonus::Range));    // portée 1 -> 2
    auto game = Game{MakeArena(GridPos{9, 2}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Heavy}}), 1,
                     CharacterKind::Biker, 2, {}, skills};
    REQUIRE(game.GetState() == GameState::Playing);
    REQUIRE(game.GetPlayer().GetSkills()[0].GetRank() == 2);

    const auto targets = game.AttackTargets(0);
    REQUIRE(std::ranges::find(targets, GridPos{11, 2}) != targets.end());   // à 2 cases
    REQUIRE(game.TryAttack(0, GridPos{11, 2}));
    REQUIRE(game.GetEnemies()[0]->GetHealth() == 82 - 31);                  // voyou de l'étage 2 : 82 PV
    REQUIRE(game.TakeStrikeEvents()[0].attack.damage == 31);
}

// ----- Effets spéciaux -----

// Renvoie une progression où l'attaque index a les bonus de bonuses (1 à 3), sans choix en attente :
// son rang est exactement le nombre de bonus
static Player::Skills SkillsWith(const std::size_t index, const std::vector<SkillBonus>& bonuses) {
    auto skills = Player::Skills{};
    skills[index].AddDamage(rankThresholds[bonuses.size() - 1]);
    for (const auto bonus : bonuses) {
        skills[index].ApplyBonus(bonus);
    }
    return skills;
}

// Renvoie les événements de progression de type kind
static std::vector<SkillEvent> EventsOf(const std::vector<SkillEvent>& events, const SkillEventKind kind) {
    auto found = std::vector<SkillEvent>{};
    std::ranges::copy_if(events, std::back_inserter(found), [kind](const SkillEvent& event) { return event.kind == kind; });
    return found;
}

TEST_CASE("Brulure : 30 % des degats en plus sur 3 s, comptes dans les statistiques et la progression", "[effects]") {
    auto game = Game{MakeArena(GridPos{10, 1}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Heavy}}), 1,
                     CharacterKind::Biker, 1, {}, SkillsWith(0, {SkillBonus::Burn})};
    REQUIRE(game.GetState() == GameState::Playing);
    REQUIRE(game.TryAttack(0, GridPos{11, 2}));            // casque : 25, brûlure : 7
    game.Update(burnDuration);

    REQUIRE(game.GetEnemies()[0]->GetHealth() == 75 - 25 - 7);
    REQUIRE(game.GetStats().damageDealt == 32);
    // Progression : 100 + 32, soit 32 / 200 vers le rang 2
    REQUIRE(game.GetPlayer().GetSkills()[0].GetRank() == 1);
    REQUIRE(game.GetPlayer().GetSkills()[0].RankProgress() == Catch::Approx(32.0f / 200.0f));
    auto burned = 0;
    for (const auto& event : EventsOf(game.TakeSkillEvents(), SkillEventKind::Burn)) {
        REQUIRE(event.position == GridPos{11, 2});
        burned += event.amount;
    }
    REQUIRE(burned == 7);
}

TEST_CASE("Etourdissement : la prochaine frappe de l'adversaire est retardee", "[effects]") {
    auto game = Game{MakeArena(GridPos{10, 1}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Heavy}}), 1,
                     CharacterKind::Biker, 1, {}, SkillsWith(0, {SkillBonus::Stun})};
    REQUIRE(game.TryAttack(0, GridPos{11, 2}));            // le coup active le voyou (batte : 5 s), puis + 1,5 s
    REQUIRE(game.GetEnemies()[0]->TimeBeforeStrike().count() == Catch::Approx((batSwing.cooldown + stunDelay).count()));
    REQUIRE(EventsOf(game.TakeSkillEvents(), SkillEventKind::Stun).size() == 1);
}

TEST_CASE("Recul : l'adversaire est pousse d'une case loin du joueur, s'il y a la place", "[effects]") {
    SECTION("Case libre en diagonale") {
        auto game = Game{MakeArena(GridPos{10, 1}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Heavy}}), 1,
                         CharacterKind::Biker, 1, {}, SkillsWith(0, {SkillBonus::Knockback})};
        REQUIRE(game.TryAttack(0, GridPos{11, 2}));
        REQUIRE(game.GetEnemies()[0]->GetPosition() == GridPos{12, 3});
        const auto events = EventsOf(game.TakeSkillEvents(), SkillEventKind::Knockback);
        REQUIRE(events.size() == 1);
        REQUIRE(events[0].position == GridPos{12, 3});
        REQUIRE(events[0].entity == game.GetEnemies()[0]->GetId());   // l'interface sait qui glisse
        // La frappe indique aussi quelle entité a été touchée (l'interface la fait reculer)
        const auto strikes = game.TakeStrikeEvents();
        REQUIRE(strikes.size() == 1);
        REQUIRE(strikes[0].hits.size() == 1);
        REQUIRE(strikes[0].hits[0].entity == game.GetEnemies()[0]->GetId());
    }
    SECTION("Bord de la salle : il reste en place") {
        auto game = Game{MakeArena(GridPos{12, 2}, {EnemySpawn{GridPos{13, 2}, EnemyKind::Heavy}}), 1,
                         CharacterKind::Biker, 1, {}, SkillsWith(0, {SkillBonus::Knockback})};
        REQUIRE(game.TryAttack(0, GridPos{13, 2}));        // (14,2) est hors de la salle
        REQUIRE(game.GetEnemies()[0]->GetPosition() == GridPos{13, 2});
        REQUIRE(EventsOf(game.TakeSkillEvents(), SkillEventKind::Knockback).empty());
    }
}

TEST_CASE("Vol de vie : 15 % des degats reels rendus au joueur, sans depasser son maximum", "[effects]") {
    auto game = Game{MakeArena(GridPos{10, 1}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Heavy}}), 1,
                     CharacterKind::Biker, 1, {}, SkillsWith(2, {SkillBonus::Lifesteal})};
    // À 100 PV : rien à rendre
    REQUIRE(game.TryAttack(2, GridPos{11, 2}));            // cocktail : 40
    REQUIRE(game.GetPlayer().GetHealth() == 100);
    REQUIRE(EventsOf(game.TakeSkillEvents(), SkillEventKind::Lifesteal).empty());

    // Le voyou frappe (batte : 25) et saute ; 5 s : le cocktail est rechargé.
    // Un second cocktail retire les 35 PV restants et en rend 15 %.
    game.Update(batSwing.cooldown);
    REQUIRE(game.GetPlayer().GetHealth() == 75);
    const auto target = game.GetEnemies()[0]->GetPosition();
    REQUIRE(game.TryAttack(2, target));
    REQUIRE(game.GetPlayer().GetHealth() == 75 + LifestealFor(35));
    const auto events = EventsOf(game.TakeSkillEvents(), SkillEventKind::Lifesteal);
    REQUIRE(events.size() == 1);
    REQUIRE(events[0].amount == LifestealFor(35));
}

TEST_CASE("Un nouveau rang est signale par un evenement", "[effects]") {
    auto game = Game{MakeBossFortress(), 1, CharacterKind::ChopperBiker};
    REQUIRE(game.TryAttack(2, GridPos{20, 3}));
    game.Update(fuelCan.cooldown);
    REQUIRE(game.TryAttack(2, GridPos{20, 3}));            // 140 : rang 1
    const auto events = EventsOf(game.TakeSkillEvents(), SkillEventKind::RankUp);
    REQUIRE(events.size() == 1);
    REQUIRE(events[0].attackIndex == 2);
    REQUIRE(events[0].amount == 1);
}

// ----- Boss -----

TEST_CASE("Le policier tire sur la case ou etait le joueur quand son compteur a demarre", "[bosses][police]") {
    auto game = Game{MakeBossFortress(), 1, CharacterKind::ChopperBiker, 1, {}, {}, BossKind::Policeman};
    REQUIRE(game.TryAttack(2, GridPos{20, 3}));   // bidon : réveille le policier, qui verrouille (16,3)
    REQUIRE(Contains(game.ImminentStrikeTiles(Seconds{10.0f}), GridPos{16, 3}));   // zone annoncée en rouge
    game.Update(policeShot.cooldown);
    REQUIRE(game.GetPlayer().GetHealth() == 100 - policeShot.damage);
}

TEST_CASE("La voiture charge jusqu'au bord de sa salle, touche le joueur et s'arrete avant lui", "[bosses][car]") {
    // Salle du boss : x 16..23 ; voiture en (20,3) sur 2x2 cases ; joueur aligné sur sa ligne, au bord de la salle
    auto game = Game{MakeArena(GridPos{23, 3}, {}), 1, CharacterKind::Biker, 1, {}, {}, BossKind::Car};
    game.Update(carCharge.cooldown);              // activée en entrant dans la salle, puis charge vers la droite
    REQUIRE(game.GetPlayer().GetHealth() == 100 - carCharge.damage);
    REQUIRE(game.GetBoss()->GetPosition() == GridPos{21, 3});   // cases x 21..22 : jamais sur le joueur
    REQUIRE(game.GetBoss()->TimeBeforeStrike().count()
            == Catch::Approx((carCharge.cooldown + Car::dazeDuration).count()));   // étourdie contre le mur
}

TEST_CASE("Une voiture qui charge reste toujours sur un sol libre de sa salle", "[bosses][car]") {
    const auto seed = GENERATE(range(0u, 50u));
    auto dungeon = DungeonGenerator{seed}.Generate(60, 45);
    const auto bossRoom = dungeon.rooms.back();
    // Joueur dans la salle du boss : première case de sol libre (ni la sortie, ni sous la voiture)
    const auto carTiles = Car{dungeon.bossPosition}.OccupiedTiles();
    for (const auto& tile : bossRoom.Tiles()) {
        if (dungeon.grid.GetTile(tile) == TileType::Floor && !Contains(carTiles, tile)) {
            dungeon.playerStart = tile;
            break;
        }
    }
    auto game = Game{dungeon, seed, CharacterKind::GangMember, 1, {}, {}, BossKind::Car};
    // Plusieurs charges : la voiture reste dans sa salle, sur du sol (jamais la sortie), jamais sur le joueur
    for (auto round = 0; round < 6 && game.GetState() == GameState::Playing; ++round) {
        game.Update(carCharge.cooldown + Car::dazeDuration);
        for (const auto& tile : game.GetBoss()->OccupiedTiles()) {
            REQUIRE(bossRoom.Contains(tile));
            REQUIRE(game.GetDungeon().grid.GetTile(tile) == TileType::Floor);
            REQUIRE_FALSE(tile == game.GetPlayer().GetPosition());
        }
    }
}

TEST_CASE("Le reveil du boss est signale une seule fois, avec son nom", "[bosses]") {
    auto game = Game{MakeArena(GridPos{17, 6}, {}), 1, CharacterKind::Biker, 1, {}, {}, BossKind::Granny};
    REQUIRE(game.TakeBossEvents().empty());           // rien avant la première image
    game.Update(Seconds{0.1f});                       // joueur dans sa salle : réveil
    const auto events = game.TakeBossEvents();
    REQUIRE(events.size() == 1);
    REQUIRE(events[0].kind == BossEventKind::Appeared);
    REQUIRE(events[0].name == "Mamie a la canne");
    game.Update(Seconds{0.1f});
    REQUIRE(game.TakeBossEvents().empty());           // déjà réveillée : pas de nouvelle annonce
}

// ----- Identifiants -----

// Renvoie les identifiants de toutes les entités de game : joueur, ennemis, civils, boss
static std::vector<EntityId> AllIds(const Game& game) {
    auto ids = std::vector<EntityId>{game.GetPlayer().GetId()};
    for (const auto& enemy : game.GetEnemies()) {
        ids.push_back(enemy->GetId());
    }
    for (const auto& civilian : game.GetCivilians()) {
        ids.push_back(civilian.GetId());
    }
    if (game.GetBoss()) {
        ids.push_back(game.GetBoss()->GetId());
    }
    return ids;
}

TEST_CASE("Chaque entite d'une partie a un identifiant unique, jamais 0", "[game][ids]") {
    const auto seed = GENERATE(range(0u, 50u));
    const auto game = Game{DungeonGenerator{seed}.Generate(60, 45), seed};
    auto ids = AllIds(game);
    REQUIRE(std::ranges::find(ids, EntityId{0}) == ids.end());
    std::ranges::sort(ids);
    REQUIRE(std::ranges::adjacent_find(ids) == ids.end());
}

TEST_CASE("Les identifiants suivent les entites quand elles bougent ou que d'autres meurent", "[game][ids]") {
    // Deux voyous ; le premier meurt, le second garde son identifiant
    auto game = Game{MakeArena(GridPos{10, 1}, {EnemySpawn{GridPos{11, 2}, EnemyKind::Fast},
                                                EnemySpawn{GridPos{13, 5}, EnemyKind::Heavy}},
                               {GridPos{9, 4}}), 1, CharacterKind::GangMember};
    const auto survivorId = game.GetEnemies()[1]->GetId();
    const auto civilianId = game.GetCivilians()[0].GetId();
    REQUIRE(game.TryAttack(0, GridPos{11, 2}));   // poing américain : 35
    game.Update(brassKnuckles.cooldown);
    REQUIRE(game.TryAttack(0, GridPos{11, 2}));   // 70 : le voyou rapide (75 PV) survit encore...
    game.Update(brassKnuckles.cooldown);
    REQUIRE(game.TryAttack(0, GridPos{11, 2}));   // ... puis meurt
    game.SyncCivilianSteps();

    REQUIRE(game.GetEnemies().size() == 1);
    REQUIRE(game.GetEnemies()[0]->GetId() == survivorId);
    REQUIRE(game.GetCivilians()[0].GetId() == civilianId);
}

// ----- Brouillard de guerre -----

TEST_CASE("Brouillard : au depart, seule la zone du joueur est revelee", "[game][fog]") {
    auto game = Game{MakeArena(GridPos{1, 1}, {}), 1};
    REQUIRE(game.GetFog().IsRevealed(GridPos{1, 1}));
    REQUIRE(game.GetFog().IsRevealed(GridPos{3, 3}));          // toute la salle de départ
    REQUIRE(game.GetFog().IsRevealed(GridPos{4, 1}));          // rayon de vision
    REQUIRE_FALSE(game.GetFog().IsRevealed(GridPos{5, 1}));    // au-delà
    REQUIRE_FALSE(game.GetFog().IsRevealed(GridPos{19, 3}));   // sortie cachée

    // L'interface reçoit la zone de départ une seule fois
    const auto first = game.TakeRevealedTiles();
    REQUIRE(Contains(first, GridPos{1, 1}));
    REQUIRE(game.TakeRevealedTiles().empty());
}

TEST_CASE("Brouillard : deplacement refuse vers une case cachee, meme a portee", "[game][fog]") {
    auto game = Game{MakeArena(GridPos{1, 1}, {}), 1};
    // (5,1) est à 4 pas (portée du motard) mais pas encore vue
    const auto reachable = game.PlayerReachableTiles();
    REQUIRE_FALSE(Contains(reachable, GridPos{5, 1}));
    REQUIRE(Contains(reachable, GridPos{4, 1}));
    REQUIRE_FALSE(game.TryMove(GridPos{5, 1}));
    REQUIRE(game.GetPlayer().GetPosition() == GridPos{1, 1});
}

TEST_CASE("Brouillard : un deplacement revele la rue en entier et signale les nouvelles cases", "[game][fog]") {
    auto game = Game{MakeArena(GridPos{1, 1}, {}), 1};
    game.TakeRevealedTiles();
    REQUIRE(game.TryMove(GridPos{4, 1}));
    REQUIRE(game.GetFog().IsRevealed(GridPos{7, 9}));          // bout lointain de la même rue
    REQUIRE(game.GetFog().IsRevealed(GridPos{1, 1}));          // la salle de départ reste révélée
    const auto revealed = game.TakeRevealedTiles();
    REQUIRE(Contains(revealed, GridPos{7, 9}));
    REQUIRE_FALSE(Contains(revealed, GridPos{1, 1})); // déjà révélée : pas renvoyée
}

TEST_CASE("Brouillard : attaque refusee sur une case cachee, meme a portee et en vue", "[game][fog]") {
    // Membre de gang : bouteille de portée 4 ; (5,1) est à 4 cases en ligne droite, mais cachée
    auto game = Game{MakeArena(GridPos{1, 1}, {}), 1, CharacterKind::GangMember};
    REQUIRE_FALSE(Contains(game.AttackTargets(1), GridPos{5, 1}));
    REQUIRE(Contains(game.AttackTargets(1), GridPos{4, 1}));
    REQUIRE(game.AttackArea(1, GridPos{5, 1}).empty());
    REQUIRE_FALSE(game.TryAttack(1, GridPos{5, 1}));
    REQUIRE(game.TakeStrikeEvents().empty());
}

TEST_CASE("Brouillard d'un vrai etage : sortie et boss caches au depart", "[game][fog]") {
    const auto seed = GENERATE(range(1u, 51u));
    const auto game = Game{DungeonGenerator{seed}.Generate(60, 45), seed};
    REQUIRE(game.GetFog().IsRevealed(game.GetDungeon().playerStart));
    REQUIRE_FALSE(game.GetFog().IsRevealed(game.GetDungeon().stairs));
    REQUIRE_FALSE(game.GetFog().IsRevealed(game.GetBoss()->GetPosition()));
}
