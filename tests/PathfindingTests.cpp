// Tests unitaires du module core.pathfinding : zones de déplacement (marche, lignes droites, diagonales, saut).
#include <catch2/catch_all.hpp>
#include <algorithm>
#include <vector>

import core.grid;
import core.pathfinding;

using namespace core;

// Grille width x height entièrement en sol
static Grid MakeOpenGrid(const int width, const int height) {
    auto grid = Grid{width, height};
    for (auto y = 0; y < height; ++y) {
        for (auto x = 0; x < width; ++x) {
            grid.SetTile(GridPos{x, y}, TileType::Floor);
        }
    }
    return grid;
}

TEST_CASE("Sur un sol degage, la zone forme un losange autour du depart", "[pathfinding]") {
    const auto grid = MakeOpenGrid(11, 11);
    const auto center = GridPos{5, 5};

    // Portée 1 : les 4 voisins ; portée 2 : 4 + 8 cases ; le départ n'est jamais inclus
    REQUIRE(ReachableTiles(grid, center, 1).size() == 4);
    REQUIRE(ReachableTiles(grid, center, 2).size() == 12);
    REQUIRE_FALSE(Contains(ReachableTiles(grid, center, 2), center));
    REQUIRE_FALSE(Contains(ReachableTiles(grid, center, 2), GridPos{7, 7}));  // diagonale : 4 pas
}

TEST_CASE("La zone contourne les murs (distance en marchant)", "[pathfinding]") {
    // Mur vertical en x = 1 sur les lignes 0 et 1 : pour aller de (0,0) à (2,0), il faut passer par la ligne 2
    auto grid = MakeOpenGrid(3, 3);
    grid.SetTile(GridPos{1, 0}, TileType::Wall);
    grid.SetTile(GridPos{1, 1}, TileType::Wall);

    REQUIRE_FALSE(Contains(ReachableTiles(grid, GridPos{0, 0}, 3), GridPos{2, 0}));  // 2 cases à vol d'oiseau
    REQUIRE(Contains(ReachableTiles(grid, GridPos{0, 0}, 6), GridPos{2, 0}));        // 6 pas en marchant
    REQUIRE_FALSE(Contains(ReachableTiles(grid, GridPos{0, 0}, 6), GridPos{1, 0}));  // jamais sur un mur
}

TEST_CASE("Un obstacle ne peut etre ni atteint ni traverse", "[pathfinding]") {
    // Couloir d'une case de large : (0,0) ... (4,0), obstacle en (2,0)
    const auto grid = MakeOpenGrid(5, 1);
    const auto obstacles = std::vector<GridPos>{GridPos{2, 0}};
    const auto tiles = ReachableTiles(grid, GridPos{0, 0}, 10, obstacles);

    REQUIRE(tiles.size() == 1);                          // seulement (1,0)
    REQUIRE(Contains(tiles, GridPos{1, 0}));
    REQUIRE_FALSE(Contains(tiles, GridPos{2, 0}));       // case de l'obstacle
    REQUIRE_FALSE(Contains(tiles, GridPos{3, 0}));       // derrière l'obstacle
}

TEST_CASE("Portee nulle ou depart non praticable : zone vide", "[pathfinding]") {
    auto grid = MakeOpenGrid(5, 5);
    grid.SetTile(GridPos{2, 2}, TileType::Wall);

    REQUIRE(ReachableTiles(grid, GridPos{0, 0}, 0).empty());
    REQUIRE(ReachableTiles(grid, GridPos{0, 0}, -3).empty());
    REQUIRE(ReachableTiles(grid, GridPos{2, 2}, 4).empty());
    REQUIRE(ReachableTiles(grid, GridPos{-1, 0}, 4).empty());
}

TEST_CASE("La zone ne sort jamais de la carte", "[pathfinding]") {
    const auto grid = MakeOpenGrid(3, 3);
    const auto tiles = ReachableTiles(grid, GridPos{0, 0}, 10);

    REQUIRE(tiles.size() == 8);  // les 9 cases moins le départ
    for (const auto& tile : tiles) {
        REQUIRE(grid.IsInBounds(tile));
    }
}

// ----- Lignes droites -----

TEST_CASE("Les lignes droites partent dans les 4 directions jusqu'a la portee", "[straightLines]") {
    const auto grid = MakeOpenGrid(11, 11);
    const auto tiles = StraightLineTiles(grid, GridPos{5, 5}, 3);
    REQUIRE(tiles.size() == 12);   // 4 directions x 3 cases
    REQUIRE(Contains(tiles, GridPos{5, 2}));
    REQUIRE(Contains(tiles, GridPos{8, 5}));
    REQUIRE_FALSE(Contains(tiles, GridPos{6, 6}));   // pas de diagonale
    REQUIRE_FALSE(Contains(tiles, GridPos{5, 5}));   // pas le départ
}

TEST_CASE("Une ligne droite s'arrete avant un mur, un obstacle ou le bord", "[straightLines]") {
    auto grid = MakeOpenGrid(11, 11);
    grid.SetTile(GridPos{7, 5}, TileType::Wall);
    const auto tiles = StraightLineTiles(grid, GridPos{5, 5}, 4, {GridPos{5, 3}});
    REQUIRE(Contains(tiles, GridPos{6, 5}));
    REQUIRE_FALSE(Contains(tiles, GridPos{8, 5}));   // derrière le mur
    REQUIRE(Contains(tiles, GridPos{5, 4}));
    REQUIRE_FALSE(Contains(tiles, GridPos{5, 3}));   // obstacle
    REQUIRE_FALSE(Contains(tiles, GridPos{5, 2}));   // derrière l'obstacle
    REQUIRE(StraightLineTiles(grid, GridPos{0, 0}, 3).size() == 6);   // coin : 2 directions seulement
}

// ----- Diagonales -----

TEST_CASE("Les diagonales partent dans les 4 diagonales et s'arretent aux murs", "[diagonals]") {
    auto grid = MakeOpenGrid(11, 11);
    REQUIRE(DiagonalTiles(grid, GridPos{5, 5}, 2).size() == 8);
    grid.SetTile(GridPos{7, 7}, TileType::Wall);
    const auto tiles = DiagonalTiles(grid, GridPos{5, 5}, 3, {GridPos{4, 4}});
    REQUIRE(Contains(tiles, GridPos{6, 6}));
    REQUIRE_FALSE(Contains(tiles, GridPos{8, 8}));   // derrière le mur
    REQUIRE_FALSE(Contains(tiles, GridPos{4, 4}));   // obstacle
    REQUIRE_FALSE(Contains(tiles, GridPos{3, 3}));
    REQUIRE(Contains(tiles, GridPos{2, 8}));
    REQUIRE_FALSE(Contains(tiles, GridPos{5, 4}));   // pas de ligne droite
}

// ----- Saut -----

TEST_CASE("Le saut atteint toutes les cases libres a portee, par-dessus les obstacles", "[jump]") {
    const auto grid = MakeOpenGrid(11, 11);
    const auto tiles = JumpTiles(grid, GridPos{5, 5}, 2, {GridPos{6, 5}, GridPos{4, 4}});
    REQUIRE(tiles.size() == 22);   // carré 5x5 sans le départ ni les 2 obstacles
    REQUIRE(Contains(tiles, GridPos{7, 5}));   // derrière un obstacle
    REQUIRE(Contains(tiles, GridPos{7, 7}));   // en diagonale
    REQUIRE_FALSE(Contains(tiles, GridPos{6, 5}));
    REQUIRE_FALSE(Contains(tiles, GridPos{8, 5}));   // hors portée
}

TEST_CASE("Le saut ne traverse pas les murs", "[jump]") {
    auto grid = MakeOpenGrid(11, 11);
    for (auto y = 0; y < 11; ++y) {
        grid.SetTile(GridPos{6, y}, TileType::Wall);   // mur vertical
    }
    const auto tiles = JumpTiles(grid, GridPos{5, 5}, 3);
    REQUIRE_FALSE(Contains(tiles, GridPos{7, 5}));
    REQUIRE_FALSE(Contains(tiles, GridPos{6, 5}));
    REQUIRE(Contains(tiles, GridPos{3, 3}));
}

TEST_CASE("Les zones sont vides sans portee ou depuis une case non praticable", "[straightLines][diagonals][jump]") {
    auto grid = MakeOpenGrid(5, 5);
    grid.SetTile(GridPos{2, 2}, TileType::Wall);
    REQUIRE(StraightLineTiles(grid, GridPos{1, 1}, 0).empty());
    REQUIRE(DiagonalTiles(grid, GridPos{2, 2}, 2).empty());
    REQUIRE(JumpTiles(grid, GridPos{2, 2}, 2).empty());
    REQUIRE(JumpTiles(grid, GridPos{1, 1}, -1).empty());
}

TEST_CASE("MoveZone appelle la forme demandee", "[pathfinding]") {
    const auto grid = MakeOpenGrid(11, 11);
    const auto start = GridPos{5, 5};
    REQUIRE(MoveZone(MoveStyle::Walk, grid, start, 3) == ReachableTiles(grid, start, 3));
    REQUIRE(MoveZone(MoveStyle::StraightLines, grid, start, 3) == StraightLineTiles(grid, start, 3));
    REQUIRE(MoveZone(MoveStyle::Diagonals, grid, start, 3) == DiagonalTiles(grid, start, 3));
    REQUIRE(MoveZone(MoveStyle::Jump, grid, start, 3) == JumpTiles(grid, start, 3));
}
