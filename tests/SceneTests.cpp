// Tests unitaires du module ui.scene : immeubles qui recouvrent des cases, tables d'une image
// (surcouches, rues, occupants, cases importantes, brouillard de guerre), sans raylib.
#include <catch2/catch_all.hpp>
#include <memory>
#include <optional>
#include <vector>

import core.grid;
import core.attacks;
import core.dungeonGenerator;
import core.entities;
import core.bosses;
import core.characters;
import core.fog;
import ui.isoMath;
import ui.effects;
import ui.animation;
import ui.scene;

using namespace core;
using namespace ui;

// Renvoie le brouillard de dungeon après l'arrivée du joueur en viewer
static FogOfWar FogSeenFrom(const Dungeon& dungeon, const GridPos viewer) {
    auto fog = FogOfWar{dungeon};
    fog.RevealAround(dungeon, viewer);
    return fog;
}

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
    const auto reveal = RevealFade{};
    // Joueur en (1,1) : salle et rayon de vision révélés (toutes les cases utilisées ci-dessous)
    const auto fog = FogSeenFrom(dungeon, GridPos{1, 1});
    const auto scene = SceneView{dungeon, fog, player, CharacterKind::Biker, enemies, civilians, boss,
                                 reachable, none, none, none, GridPos{2, 2}, effects, animator, reveal};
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

TEST_CASE("SceneIndex : rien n'est dessine sur une case cachee, sauf une frappe imminente", "[scene][fog]") {
    // Couloir de 10 cases : salle en x 0..2, rue au-delà ; joueur en (1,1) : il voit jusqu'à x = 4
    auto grid = Grid{10, 3};
    for (auto y = 0; y < 3; ++y) {
        for (auto x = 0; x < 10; ++x) {
            grid.SetTile(GridPos{x, y}, TileType::Floor);
        }
    }
    const auto dungeon = Dungeon{std::move(grid), {Room{0, 0, 3, 3}}, GridPos{1, 1}, GridPos{9, 1}, GridPos{7, 0}, {}, {}};
    const auto fog = FogSeenFrom(dungeon, GridPos{1, 1});
    const auto player = Biker{GridPos{1, 1}};
    auto enemies = std::vector<std::unique_ptr<Enemy>>{};
    enemies.push_back(std::make_unique<Enemy>(GridPos{9, 2}, EnemyKind::Fast));   // caché
    enemies.push_back(std::make_unique<Enemy>(GridPos{4, 1}, EnemyKind::Fast));   // visible
    const auto civilians = std::vector<Civilian>{Civilian{GridPos{6, 2}, Seconds{0.0f}}};   // caché
    const auto boss = MakeBoss(BossKind::GangLeader, GridPos{7, 0}, 1);              // ses 4 cases sont cachées
    const auto targets = std::vector<GridPos>{GridPos{2, 1}, GridPos{6, 1}};
    const auto danger = std::vector<GridPos>{GridPos{8, 0}};
    const auto none = std::vector<GridPos>{};
    const auto effects = Effects{ScreenPos{}, 1};
    const auto animator = Animator{ScreenPos{}};
    const auto reveal = RevealFade{};
    const auto scene = SceneView{dungeon, fog, player, CharacterKind::Biker, enemies, civilians, boss,
                                 none, targets, none, danger, GridPos{7, 1}, effects, animator, reveal};
    const auto index = SceneIndex{scene};

    CHECK_FALSE(index.IsHidden(GridPos{1, 1}));
    CHECK_FALSE(index.IsHidden(GridPos{4, 1}));
    CHECK(index.IsHidden(GridPos{6, 1}));
    CHECK_FALSE(index.IsHidden(GridPos{-1, 0}));

    // Entités : seule celle hors du brouillard est dessinée
    CHECK(index.OccupantAt(GridPos{4, 1})->index == 1);
    CHECK_FALSE(index.OccupantAt(GridPos{9, 2}).has_value());
    CHECK_FALSE(index.OccupantAt(GridPos{6, 2}).has_value());
    CHECK_FALSE(index.OccupantAt(GridPos{8, 1}).has_value());   // dernière case du boss
    CHECK_FALSE(index.IsImportant(GridPos{7, 0}));

    // Surcouches : visée seulement hors du brouillard, frappe imminente partout, survol ignoré dans le brouillard
    CHECK(index.LayersAt(GridPos{2, 1}).attackTarget);
    CHECK_FALSE(index.LayersAt(GridPos{6, 1}).attackTarget);
    CHECK(index.LayersAt(GridPos{8, 0}).danger);
    CHECK_FALSE(index.LayersAt(GridPos{7, 1}).hovered);

    // Une rue cachée ne transforme pas l'immeuble devant elle en trottoir
    CHECK(index.IsCorridor(GridPos{6, 1}));
    CHECK_FALSE(index.HidesCorridor(GridPos{7, 2}));
    CHECK(index.HidesCorridor(GridPos{4, 2}));   // devant la rue vue en (3,1)
}

TEST_CASE("SceneIndex : avancement du fondu des cases tout juste revelees", "[scene][fog]") {
    const auto dungeon = MakeSceneDungeon();
    const auto fog = FogSeenFrom(dungeon, GridPos{1, 1});
    const auto player = Biker{GridPos{1, 1}};
    const auto enemies = std::vector<std::unique_ptr<Enemy>>{};
    const auto civilians = std::vector<Civilian>{};
    const auto boss = std::unique_ptr<Boss>{};
    const auto none = std::vector<GridPos>{};
    const auto effects = Effects{ScreenPos{}, 1};
    const auto animator = Animator{ScreenPos{}};
    auto reveal = RevealFade{};
    reveal.Start({GridPos{4, 1}, GridPos{9, 9}});   // (9,9) : hors de la carte, ignorée
    reveal.Update(revealDuration / 2.0f);
    const auto scene = SceneView{dungeon, fog, player, CharacterKind::Biker, enemies, civilians, boss,
                                 none, none, none, none, std::nullopt, effects, animator, reveal};
    const auto index = SceneIndex{scene};

    CHECK(index.RevealAt(GridPos{4, 1}) == Catch::Approx(0.5f));
    CHECK(index.RevealAt(GridPos{1, 1}) == 1.0f);    // révélée depuis longtemps
    CHECK(index.RevealAt(GridPos{-1, 0}) == 1.0f);   // hors de la carte
}

