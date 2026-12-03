// Tests unitaires du module core.bosses : fiches des 4 boss, appels à travers Boss, création par type,
// tirage au hasard sans répétition (50 graines) et boss transmis à la partie.
#include <catch2/catch_all.hpp>
#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <random>
#include <vector>

import core.grid;
import core.attacks;
import core.entities;
import core.bosses;
import core.characters;
import core.dungeonGenerator;
import core.game;

using namespace core;

TEST_CASE("Chaque boss a sa fiche, utilisable a travers Boss", "[bosses]") {
    struct Expected {
        BossKind kind;
        std::string_view name;
        int health;
        AttackId attack;
        int preferredDistance;
    };
    const auto expected = std::array{
        Expected{BossKind::GangLeader, "Chef de gang", 1000, AttackId::Shockwave, 3},
        Expected{BossKind::Policeman, "Policier", 700, AttackId::PoliceShot, 4},
        Expected{BossKind::Granny, "Mamie a la canne", 600, AttackId::CaneStrike, 1},
        Expected{BossKind::Car, "Voiture", 1400, AttackId::CarCharge, 1},
    };
    for (const auto& boss : expected) {
        const auto made = MakeBoss(boss.kind, GridPos{4, 6});
        const Boss& base = *made;   // appels virtuels à travers la classe de base
        REQUIRE(base.GetKind() == boss.kind);
        REQUIRE(base.GetName() == boss.name);
        REQUIRE(base.GetHealth() == boss.health);
        REQUIRE(base.GetAttackType().id == boss.attack);
        REQUIRE(base.GetPreferredDistance() == boss.preferredDistance);
        REQUIRE(base.OccupiedTiles() == std::vector<GridPos>{GridPos{4, 6}, GridPos{5, 6}, GridPos{4, 7}, GridPos{5, 7}});
    }
}

TEST_CASE("Les boss sont plus forts de 10 % par etage", "[bosses][levels]") {
    REQUIRE(Policeman{GridPos{0, 0}, 3}.GetHealth() == 840);                      // 700 x 1,2
    REQUIRE(Policeman{GridPos{0, 0}, 3}.GetAttackType().damage == 42);            // 35 x 1,2
    REQUIRE(MakeBoss(BossKind::Car, GridPos{0, 0}, 2)->GetHealth() == 1540);     // 1400 x 1,1
}

TEST_CASE("DrawBoss ne tire jamais deux fois de suite le meme boss", "[bosses]") {
    auto random = std::mt19937{GENERATE(range(0u, 50u))};
    auto previous = std::optional<BossKind>{};
    for (auto draw = 0; draw < 20; ++draw) {
        const auto kind = DrawBoss(previous, random);
        REQUIRE(kind != previous);
        REQUIRE(std::ranges::find(allBosses, kind) != allBosses.end());
        previous = kind;
    }
}

TEST_CASE("DrawBoss finit par tirer les 4 boss", "[bosses]") {
    auto random = std::mt19937{1};
    auto seen = std::array<int, allBosses.size()>{};
    auto previous = std::optional<BossKind>{};
    for (auto draw = 0; draw < 200; ++draw) {
        previous = DrawBoss(previous, random);
        ++seen[static_cast<std::size_t>(*previous)];
    }
    for (const auto count : seen) {
        REQUIRE(count > 0);
    }
}

TEST_CASE("La partie utilise le boss choisi, et le chef de gang par defaut", "[bosses][game]") {
    const auto dungeon = DungeonGenerator{1}.Generate(60, 45);
    const auto byDefault = Game{dungeon, 1};
    REQUIRE(byDefault.GetBoss()->GetKind() == BossKind::GangLeader);

    const auto withGranny = Game{dungeon, 1, CharacterKind::Biker, 2, {}, {}, BossKind::Granny};
    REQUIRE(withGranny.GetBoss()->GetKind() == BossKind::Granny);
    REQUIRE(withGranny.GetBoss()->GetName() == "Mamie a la canne");
    REQUIRE(withGranny.GetBoss()->GetHealth() == 660);                            // étage 2 : 600 x 1,1
    REQUIRE(withGranny.GetBoss()->GetPosition() == dungeon.bossPosition);
}
