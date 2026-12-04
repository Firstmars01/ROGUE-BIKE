// Tests unitaires du module core.fog : révélation des salles, des rues et du rayon de vision,
// murs qui arrêtent la vue, cases révélées une seule fois, et brouillard d'un vrai étage sur 50 graines.
#include <catch2/catch_all.hpp>
#include <algorithm>
#include <cstdint>
#include <vector>

import core.grid;
import core.dungeonGenerator;
import core.fog;

using namespace core;

namespace {

    // Petit quartier 20x10 entouré de murs :
    //   salle A (1,1)-(4,4) ; salle B (10,1)-(14,5) ; salle C (1,6)-(3,7), sous A derrière un mur ;
    //   rue de (5,2) à (9,2) entre A et B ; rue isolée de (6,8) à (12,8)
    Dungeon MakeQuarter() {
        auto grid = Grid{20, 10};
        for (auto y = 0; y < 10; ++y) {
            for (auto x = 0; x < 20; ++x) {
                grid.SetTile(GridPos{x, y}, TileType::Wall);
            }
        }
        const auto rooms = std::vector<Room>{Room{1, 1, 4, 4}, Room{10, 1, 5, 5}, Room{1, 6, 3, 2}};
        for (const auto& room : rooms) {
            for (const auto tile : room.Tiles()) {
                grid.SetTile(tile, TileType::Floor);
            }
        }
        for (auto x = 5; x <= 9; ++x) {
            grid.SetTile(GridPos{x, 2}, TileType::Floor);
        }
        for (auto x = 6; x <= 12; ++x) {
            grid.SetTile(GridPos{x, 8}, TileType::Floor);
        }
        return Dungeon{std::move(grid), rooms, GridPos{2, 2}, GridPos{12, 3}, GridPos{11, 1}, {}, {}};
    }

    // Indique si toutes les cases de room sont révélées dans fog
    bool IsRoomRevealed(const FogOfWar& fog, const Room& room) {
        return std::ranges::all_of(room.Tiles(), [&fog](const GridPos tile) { return fog.IsRevealed(tile); });
    }

}

TEST_CASE("Brouillard : tout est cache au depart", "[fog]") {
    const auto dungeon = MakeQuarter();
    const auto fog = FogOfWar{dungeon};
    for (auto y = 0; y < 10; ++y) {
        for (auto x = 0; x < 20; ++x) {
            CHECK_FALSE(fog.IsRevealed(GridPos{x, y}));
        }
    }
    CHECK_FALSE(fog.IsRevealed(GridPos{-1, 0}));
    CHECK_FALSE(fog.IsRevealed(GridPos{20, 0}));
}

TEST_CASE("Brouillard : entrer dans une salle la revele en entier, avec ses murs", "[fog]") {
    const auto dungeon = MakeQuarter();
    auto fog = FogOfWar{dungeon};
    fog.RevealAround(dungeon, GridPos{2, 2});
    CHECK(IsRoomRevealed(fog, dungeon.rooms[0]));
    CHECK(fog.IsRevealed(GridPos{0, 0}));     // coin de mur
    CHECK(fog.IsRevealed(GridPos{5, 4}));     // mur au bord de la salle
    // Rayon de vision : le début de la rue est vu, pas son bout ni la salle B
    CHECK(fog.IsRevealed(GridPos{5, 2}));
    CHECK_FALSE(fog.IsRevealed(GridPos{9, 2}));
    CHECK_FALSE(IsRoomRevealed(fog, dungeon.rooms[1]));
    CHECK_FALSE(fog.IsRevealed(GridPos{10, 2}));
}

TEST_CASE("Brouillard : marcher dans une rue la revele en entier, sans les autres rues", "[fog]") {
    const auto dungeon = MakeQuarter();
    auto fog = FogOfWar{dungeon};
    fog.RevealAround(dungeon, GridPos{7, 2});
    for (auto x = 5; x <= 9; ++x) {
        CHECK(fog.IsRevealed(GridPos{x, 2}));
    }
    CHECK(fog.IsRevealed(GridPos{7, 1}));      // bords de la rue
    CHECK(fog.IsRevealed(GridPos{7, 3}));
    // Aperçu des salles voisines dans le rayon de vision (3 cases), pas au-delà
    CHECK(fog.IsRevealed(GridPos{10, 2}));
    CHECK(fog.IsRevealed(GridPos{4, 2}));
    CHECK_FALSE(fog.IsRevealed(GridPos{12, 2}));
    CHECK_FALSE(fog.IsRevealed(GridPos{1, 2}));
    // L'autre rue n'est pas reliée : elle reste cachée
    CHECK_FALSE(fog.IsRevealed(GridPos{9, 8}));
}

TEST_CASE("Brouillard : les murs arretent la vue", "[fog]") {
    const auto dungeon = MakeQuarter();
    auto fog = FogOfWar{dungeon};
    // Bas de la salle A : la salle C est à 2 cases, mais derrière le mur de la ligne 5
    fog.RevealAround(dungeon, GridPos{2, 4});
    CHECK(fog.IsRevealed(GridPos{2, 5}));        // le mur lui-même est vu
    CHECK_FALSE(fog.IsRevealed(GridPos{2, 6}));
    CHECK_FALSE(IsRoomRevealed(fog, dungeon.rooms[2]));
}

TEST_CASE("Brouillard : une case revelee le reste et n'est renvoyee qu'une fois", "[fog]") {
    const auto dungeon = MakeQuarter();
    auto fog = FogOfWar{dungeon};
    const auto first = fog.RevealAround(dungeon, GridPos{2, 2});
    CHECK_FALSE(first.empty());
    CHECK(fog.RevealAround(dungeon, GridPos{2, 2}).empty());

    // Chaque case renvoyée une seule fois (sans doublon)
    auto sorted = first;
    std::ranges::sort(sorted, {}, [](const GridPos pos) { return pos.y * 100 + pos.x; });
    CHECK(std::ranges::adjacent_find(sorted) == sorted.end());

    // En partant ailleurs, la salle A reste révélée
    fog.RevealAround(dungeon, GridPos{12, 3});
    CHECK(IsRoomRevealed(fog, dungeon.rooms[0]));
    CHECK(IsRoomRevealed(fog, dungeon.rooms[1]));
}

TEST_CASE("Brouillard : un joueur hors de la carte ne revele rien", "[fog]") {
    const auto dungeon = MakeQuarter();
    auto fog = FogOfWar{dungeon};
    CHECK(fog.RevealAround(dungeon, GridPos{-3, 2}).empty());
    CHECK(fog.RevealAround(dungeon, GridPos{25, 25}).empty());
}

TEST_CASE("Brouillard d'un vrai etage : la salle de depart est revelee, la sortie et le boss caches", "[fog]") {
    const auto seed = GENERATE(range(std::uint32_t{1}, std::uint32_t{51}));
    const auto dungeon = DungeonGenerator{seed}.Generate(60, 45);
    auto fog = FogOfWar{dungeon};
    fog.RevealAround(dungeon, dungeon.playerStart);

    const auto& start = dungeon.rooms.front();
    CHECK(IsRoomRevealed(fog, start));
    CHECK_FALSE(fog.IsRevealed(dungeon.stairs));
    CHECK_FALSE(fog.IsRevealed(dungeon.bossPosition));
    // Rien n'est révélé loin de la salle de départ (au-delà du rayon de vision et de ses murs)
    const auto margin = visionRadius + 1;
    for (auto y = 0; y < dungeon.grid.GetHeight(); ++y) {
        for (auto x = 0; x < dungeon.grid.GetWidth(); ++x) {
            const auto near = x >= start.GetX() - margin && x < start.GetX() + start.GetWidth() + margin
                              && y >= start.GetY() - margin && y < start.GetY() + start.GetHeight() + margin;
            if (!near) {
                CHECK_FALSE(fog.IsRevealed(GridPos{x, y}));
            }
        }
    }
}
