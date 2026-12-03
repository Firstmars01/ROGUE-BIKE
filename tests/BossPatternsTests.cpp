// Tests unitaires du module core.bossPatterns : tirs en croix arrêtés par les murs, tir visé bloqué par les murs.
#include <catch2/catch_all.hpp>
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
