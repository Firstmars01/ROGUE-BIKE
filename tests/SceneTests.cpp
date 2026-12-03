// Tests unitaires du module ui.scene : immeubles qui recouvrent des cases, tables d'une image
// (surcouches, rues, occupants, cases importantes), sans raylib.
#include <catch2/catch_all.hpp>
#include <memory>
#include <optional>
#include <vector>

import core.grid;
import core.dungeonGenerator;
import core.entities;
import core.bosses;
import core.characters;
import ui.isoMath;
import ui.effects;
import ui.animation;
import ui.scene;

using namespace core;
using namespace ui;

// Carte de test : 6x4 cases de sol, une salle en x 0..2, y 0..2 ; le reste est de la rue
static Dungeon MakeSceneDungeon() {
    auto grid = Grid{6, 4};
    for (auto y = 0; y < 4; ++y) {
        for (auto x = 0; x < 6; ++x) {
            grid.SetTile(GridPos{x, y}, TileType::Floor);
        }
    }
    return Dungeon{std::move(grid), {Room{0, 0, 3, 3}}, GridPos{1, 1}, GridPos{5, 3}, GridPos{4, 2}, {}, {}};
}

TEST_CASE("Covers : un immeuble recouvre les cases juste derriere lui", "[scene]") {
    STATIC_REQUIRE(Covers(GridPos{3, 3}, GridPos{2, 3}));
    STATIC_REQUIRE(Covers(GridPos{3, 3}, GridPos{2, 2}));
    STATIC_REQUIRE(Covers(GridPos{3, 3}, GridPos{1, 1}));
    STATIC_REQUIRE_FALSE(Covers(GridPos{3, 3}, GridPos{3, 3}));   // sa propre case
    STATIC_REQUIRE_FALSE(Covers(GridPos{3, 3}, GridPos{1, 3}));   // trop décalée
    STATIC_REQUIRE_FALSE(Covers(GridPos{3, 3}, GridPos{4, 3}));   // devant lui
    STATIC_REQUIRE_FALSE(Covers(GridPos{3, 3}, GridPos{0, 0}));   // trop loin
}

TEST_CASE("SceneIndex range les surcouches, les rues et les entites par case", "[scene]") {
    const auto dungeon = MakeSceneDungeon();
    const auto player = Biker{GridPos{1, 1}};
    auto enemies = std::vector<std::unique_ptr<Enemy>>{};
    enemies.push_back(std::make_unique<Enemy>(GridPos{4, 1}, EnemyKind::Fast));
    const auto civilians = std::vector<Civilian>{};
    const auto boss = std::unique_ptr<Boss>{};
    const auto reachable = std::vector<GridPos>{GridPos{2, 1}};
    const auto none = std::vector<GridPos>{};
    const auto effects = Effects{ScreenPos{}, 1};
    const auto animator = Animator{ScreenPos{}};
    const auto scene = SceneView{dungeon, player, CharacterKind::Biker, enemies, civilians, boss,
                                 reachable, none, none, none, GridPos{2, 2}, effects, animator};
    const auto index = SceneIndex{scene};

    SECTION("Surcouches") {
        REQUIRE(index.LayersAt(GridPos{2, 1}).reachable);
        REQUIRE_FALSE(index.LayersAt(GridPos{0, 0}).reachable);
        REQUIRE(index.LayersAt(GridPos{2, 2}).hovered);
    }

    SECTION("Rues : cases praticables hors des salles") {
        REQUIRE(index.IsCorridor(GridPos{4, 0}));
        REQUIRE(index.IsCorridor(GridPos{1, 3}));
        REQUIRE_FALSE(index.IsCorridor(GridPos{1, 1}));
        REQUIRE_FALSE(index.IsCorridor(GridPos{-1, 0}));
    }

    SECTION("Occupants et cases importantes") {
        REQUIRE(index.OccupantAt(GridPos{1, 1})->kind == OccupantKind::Player);
        REQUIRE(index.OccupantAt(GridPos{4, 1})->kind == OccupantKind::Enemy);
        REQUIRE(index.OccupantAt(GridPos{4, 1})->index == 0);
        REQUIRE_FALSE(index.OccupantAt(GridPos{0, 0}).has_value());
        REQUIRE(index.IsImportant(GridPos{1, 1}));
        REQUIRE(index.IsImportant(GridPos{2, 2}));   // case survolée
        REQUIRE_FALSE(index.IsImportant(GridPos{0, 2}));
    }

    SECTION("Immeubles qui cachent une rue ou une case importante") {
        REQUIRE(index.HidesImportant(GridPos{2, 2}));   // cache le joueur en (1,1)
        REQUIRE_FALSE(index.HidesImportant(GridPos{0, 0}));
        REQUIRE(index.HidesCorridor(GridPos{5, 1}));    // cache la rue en (4,1)
        REQUIRE_FALSE(index.HidesCorridor(GridPos{1, 1}));
    }
}
