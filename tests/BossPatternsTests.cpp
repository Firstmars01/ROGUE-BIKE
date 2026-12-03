// Tests unitaires du module core.bossPatterns : tirs en croix arrêtés par les murs, tir visé bloqué par les murs.
#include <catch2/catch_all.hpp>
#include <functional>
#include <vector>

import core.grid;
import core.attacks;
import core.bossPatterns;

using namespace core;

// Grille de test : 10x8 cases de sol, avec des murs aux cases walls
static Grid MakePatternGrid(const std::vector<GridPos>& walls = {}) {
    auto grid = Grid{10, 8};
    for (auto y = 0; y < 8; ++y) {
        for (auto x = 0; x < 10; ++x) {
            grid.SetTile(GridPos{x, y}, TileType::Floor);
        }
    }
    for (const auto& wall : walls) {
        grid.SetTile(wall, TileType::Wall);
    }
    return grid;
}

// Carré de 2x2 cases en (4, 3)
static const auto footprint = std::vector<GridPos>{GridPos{4, 3}, GridPos{5, 3}, GridPos{4, 4}, GridPos{5, 4}};

TEST_CASE("ShotLines suit les 2 lignes et les 2 colonnes du boss jusqu'aux bords", "[bossPatterns]") {
    const auto tiles = ShotLines(MakePatternGrid(), footprint);
    REQUIRE(tiles.size() == 16 + 12);   // 2 lignes de 8 cases, 2 colonnes de 6 cases (sans le boss)
    REQUIRE(Contains(tiles, GridPos{0, 3}));
    REQUIRE(Contains(tiles, GridPos{9, 4}));
    REQUIRE(Contains(tiles, GridPos{5, 0}));
    REQUIRE(Contains(tiles, GridPos{4, 7}));
    REQUIRE_FALSE(Contains(tiles, GridPos{4, 3}));   // pas les cases du boss
    REQUIRE_FALSE(Contains(tiles, GridPos{3, 2}));   // pas de diagonale
}

TEST_CASE("ShotLines s'arrete au premier mur", "[bossPatterns]") {
    const auto tiles = ShotLines(MakePatternGrid({GridPos{8, 3}}), footprint);
    REQUIRE(Contains(tiles, GridPos{7, 3}));
    REQUIRE_FALSE(Contains(tiles, GridPos{8, 3}));
    REQUIRE_FALSE(Contains(tiles, GridPos{9, 3}));    // derrière le mur
    REQUIRE(Contains(tiles, GridPos{9, 4}));          // l'autre ligne continue
}

TEST_CASE("AimedImpact touche un carre 3x3 autour de la cible, sauf si les murs la cachent", "[bossPatterns]") {
    const auto open = MakePatternGrid();
    REQUIRE(AimedImpact(open, footprint, GridPos{8, 5}, policeShot).size() == 9);

    // Mur plein en x = 7 : le policier ne voit pas la case (9, 5)
    auto walls = std::vector<GridPos>{};
    for (auto y = 0; y < 8; ++y) {
        walls.push_back(GridPos{7, y});
    }
    const auto blocked = MakePatternGrid(walls);
    REQUIRE(AimedImpact(blocked, footprint, GridPos{9, 5}, policeShot).empty());
}

// Renvoie un test « case libre » : sol de grid, sauf la case blocked
static std::function<bool(GridPos)> FreeTiles(const Grid& grid, const GridPos blocked = GridPos{-1, -1}) {
    return [&grid, blocked](const GridPos tile) { return grid.GetTile(tile) == TileType::Floor && tile != blocked; };
}

TEST_CASE("ChargeLane avance jusqu'au bord, ou jusqu'au mur", "[bossPatterns][car]") {
    const auto open = MakePatternGrid();
    const auto free = FreeTiles(open);
    const auto lane = ChargeLane(GridPos{1, 1}, 2, GridPos{1, 0}, free, free, 50);
    REQUIRE(lane.end == GridPos{8, 1});           // cases x 8..9 : bord de la grille
    REQUIRE(lane.swept.size() == 14);             // x 3..9 sur 2 lignes (sans le départ)
    REQUIRE_FALSE(Contains(lane.swept, GridPos{1, 1}));

    const auto walled = MakePatternGrid({GridPos{6, 1}});
    const auto stopped = ChargeLane(GridPos{1, 1}, 2, GridPos{1, 0}, FreeTiles(walled), FreeTiles(walled), 50);
    REQUIRE(stopped.end == GridPos{4, 1});        // la position x 5..6 toucherait le mur
    REQUIRE_FALSE(Contains(stopped.swept, GridPos{6, 1}));
}

TEST_CASE("ChargeLane ne passe jamais entre deux coins de mur en diagonale", "[bossPatterns][car]") {
    const auto grid = MakePatternGrid({GridPos{3, 1}});
    const auto free = FreeTiles(grid);
    const auto lane = ChargeLane(GridPos{1, 1}, 2, GridPos{1, 1}, free, free, 50);
    REQUIRE(lane.end == GridPos{1, 1});           // le pas horizontal seul toucherait le mur
    REQUIRE(lane.swept.empty());
}

TEST_CASE("ChargeLane traverse le joueur mais ne s'arrete pas sur lui", "[bossPatterns][car]") {
    const auto grid = MakePatternGrid();
    const auto lane = ChargeLane(GridPos{1, 1}, 2, GridPos{1, 0}, FreeTiles(grid), FreeTiles(grid, GridPos{9, 1}), 50);
    REQUIRE(Contains(lane.swept, GridPos{9, 1}));   // le joueur est touché
    REQUIRE(lane.end == GridPos{7, 1});             // arrêt juste avant lui
}

TEST_CASE("ChargeLane est bornee et sans effet sans direction", "[bossPatterns][car]") {
    const auto grid = MakePatternGrid();
    const auto free = FreeTiles(grid);
    REQUIRE(ChargeLane(GridPos{1, 1}, 2, GridPos{0, 0}, free, free, 50).end == GridPos{1, 1});
    REQUIRE(ChargeLane(GridPos{1, 1}, 2, GridPos{1, 0}, free, free, 3).end == GridPos{4, 1});
}

TEST_CASE("ChargeStepToward donne la direction du joueur", "[bossPatterns][car]") {
    REQUIRE(ChargeStepToward(GridPos{4, 3}, 2, GridPos{9, 3}) == GridPos{1, 0});
    REQUIRE(ChargeStepToward(GridPos{4, 3}, 2, GridPos{0, 9}) == GridPos{-1, 1});
    REQUIRE(ChargeStepToward(GridPos{4, 3}, 2, GridPos{5, 4}) == GridPos{0, 0});   // dans le carré
}
