// Tests unitaires du module core.wander : cases où un civil peut avancer.
#include <catch2/catch_all.hpp>
#include <algorithm>
#include <random>
#include <vector>

import core.grid;
import core.dungeonGenerator;
import core.wander;

using namespace core;

namespace {
    // Grille 10x10 de sol avec une salle de x 2..6, y 2..6
    Grid MakeFloor() {
        auto grid = Grid{10, 10};
        for (auto y = 0; y < 10; ++y) {
            for (auto x = 0; x < 10; ++x) {
                grid.SetTile(GridPos{x, y}, TileType::Floor);
            }
        }
        return grid;
    }

    const auto room = Room{2, 2, 5, 5};
}

TEST_CASE("WanderOptions donne les 4 voisins libres de la salle", "[wander]") {
    const auto grid = MakeFloor();
    REQUIRE(WanderOptions(grid, room, GridPos{4, 4}, {}).size() == 4);
}

TEST_CASE("WanderOptions exclut l'exterieur de la salle, les murs, la sortie et les cases prises", "[wander]") {
    auto grid = MakeFloor();
    // Coin (2,2) : (1,2) et (2,1) sont hors de la salle
    REQUIRE(WanderOptions(grid, room, GridPos{2, 2}, {}) == std::vector<GridPos>{GridPos{2, 3}, GridPos{3, 2}});

    grid.SetTile(GridPos{4, 3}, TileType::Wall);
    grid.SetTile(GridPos{4, 5}, TileType::Stairs);
    const auto options = WanderOptions(grid, room, GridPos{4, 4}, {GridPos{3, 4}});
    REQUIRE(options == std::vector<GridPos>{GridPos{5, 4}});
}

TEST_CASE("ChooseWanderStep reste sur place si le civil est bloque, sinon choisit un voisin libre", "[wander]") {
    const auto grid = MakeFloor();
    auto random = std::mt19937{GENERATE(range(0u, 50u))};

    const auto blocked = std::vector<GridPos>{GridPos{2, 3}, GridPos{3, 2}};
    REQUIRE(ChooseWanderStep(grid, room, GridPos{2, 2}, blocked, random) == GridPos{2, 2});

    const auto step = ChooseWanderStep(grid, room, GridPos{4, 4}, {GridPos{4, 3}}, random);
    const auto options = WanderOptions(grid, room, GridPos{4, 4}, {GridPos{4, 3}});
    REQUIRE(std::ranges::find(options, step) != options.end());
}
