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
import core.bossPatterns;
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

// ----- Policier et mamie -----

// Grille de test : 10x8 cases de sol
static Grid MakeOpenGrid() {
    auto grid = Grid{10, 8};
    for (auto y = 0; y < 8; ++y) {
        for (auto x = 0; x < 10; ++x) {
            grid.SetTile(GridPos{x, y}, TileType::Floor);
        }
    }
    return grid;
}

TEST_CASE("Le policier tire sur la case verrouillee, puis alterne avec le tir en croix en deuxieme phase", "[bosses][police]") {
    const auto grid = MakeOpenGrid();
    auto police = Policeman{GridPos{1, 1}};
    police.OnCountdownStart(GridPos{7, 5});
    REQUIRE(police.GetAimedTile() == GridPos{7, 5});
    const auto context = StrikeContext{grid, [&grid](const GridPos tile) { return grid.IsWalkable(tile); }, GridPos{7, 5}};
    REQUIRE(police.StrikeArea(context) == AimedImpact(grid, police.OccupiedTiles(), GridPos{7, 5}, policeShot));
    REQUIRE(police.StrikeDamage() == 35);

    // Première phase : toujours le tir visé (la moitié des PV pile ne suffit pas)
    police.TakeDamage(350);
    REQUIRE_FALSE(police.IsInSecondPhase());
    police.AfterStrike(true);
    REQUIRE_FALSE(police.IsCrossShotNext());

    // Deuxième phase : un tir sur deux en croix, à 30 dégâts
    police.TakeDamage(1);
    REQUIRE(police.IsInSecondPhase());
    police.AfterStrike(false);
    REQUIRE(police.IsCrossShotNext());
    REQUIRE(police.StrikeArea(context) == ShotLines(grid, police.OccupiedTiles()));
    REQUIRE(police.StrikeDamage() == Policeman::crossDamage);
    police.AfterStrike(false);
    REQUIRE_FALSE(police.IsCrossShotNext());
}

TEST_CASE("La mamie frappe de plus en plus fort, sans jamais redescendre, jusqu'au plafond", "[bosses][granny]") {
    auto granny = Granny{GridPos{0, 0}};
    REQUIRE(granny.StrikeDamage() == 10);
    granny.AfterStrike(true);
    REQUIRE(granny.StrikeDamage() == 15);
    granny.AfterStrike(false);                    // coup raté : les dégâts restent
    REQUIRE(granny.StrikeDamage() == 15);
    for (auto strike = 0; strike < 100; ++strike) {
        granny.AfterStrike(true);
    }
    REQUIRE(granny.StrikeDamage() == Granny::maxDamage);

    // Étage 3 : base et plafond +20 %
    REQUIRE(Granny{GridPos{0, 0}, 3}.StrikeDamage() == 12);
    auto deep = Granny{GridPos{0, 0}, 3};
    for (auto strike = 0; strike < 100; ++strike) {
        deep.AfterStrike(true);
    }
    REQUIRE(deep.StrikeDamage() == 84);
}

TEST_CASE("La mamie se soigne de 10 % tous les 4 coups, seulement en deuxieme phase", "[bosses][granny]") {
    auto calm = Granny{GridPos{0, 0}};
    calm.TakeDamage(100);                         // 500 PV : première phase
    for (auto strike = 0; strike < 8; ++strike) {
        calm.AfterStrike(false);
    }
    REQUIRE(calm.GetHealth() == 500);

    auto hurt = Granny{GridPos{0, 0}};
    hurt.TakeDamage(400);                         // 200 PV : deuxième phase
    for (auto strike = 0; strike < 3; ++strike) {
        hurt.AfterStrike(false);
    }
    REQUIRE(hurt.GetHealth() == 200);
    hurt.AfterStrike(false);                      // 4e coup : +60
    REQUIRE(hurt.GetHealth() == 260);
}

// ----- Voiture et deuxième phase -----

TEST_CASE("La voiture vise le joueur sur 8 directions, alignee sur ses lignes et ses colonnes", "[bosses][car]") {
    auto car = Car{GridPos{4, 3}};                // cases x 4..5, y 3..4
    car.OnCountdownStart(GridPos{9, 4});
    REQUIRE(car.GetChargeStep() == GridPos{1, 0});   // même ligne : tout droit
    car.OnCountdownStart(GridPos{0, 0});
    REQUIRE(car.GetChargeStep() == GridPos{-1, -1}); // en haut à gauche : diagonale
    car.OnCountdownStart(GridPos{5, 7});
    REQUIRE(car.GetChargeStep() == GridPos{0, 1});   // même colonne : vers le bas
}

TEST_CASE("Apres une charge, la voiture reste etourdie 1,5 s contre le mur", "[bosses][car]") {
    auto car = Car{GridPos{4, 3}};
    car.Activate();
    car.OnCountdownStart(GridPos{9, 4});
    REQUIRE_FALSE(car.IsDazed());                 // pas encore chargé

    car.AfterStrike(true);                        // la charge vient d'avoir lieu
    car.Rearm();
    car.OnCountdownStart(GridPos{9, 4});
    REQUIRE(car.IsDazed());
    REQUIRE(car.TimeBeforeStrike().count() == Catch::Approx((carCharge.cooldown + Car::dazeDuration).count()));
    car.Update(Car::dazeDuration + Seconds{0.1f});
    REQUIRE_FALSE(car.IsDazed());
}

TEST_CASE("Le chef de gang et la voiture frappent plus souvent en deuxieme phase", "[bosses]") {
    auto leader = GangLeader{GridPos{0, 0}};
    REQUIRE(leader.StrikeCooldown() == shockwave.cooldown);
    leader.TakeDamage(501);
    REQUIRE(leader.StrikeCooldown() == GangLeader::secondPhaseCooldown);

    auto car = Car{GridPos{0, 0}};
    REQUIRE(car.StrikeCooldown() == carCharge.cooldown);
    car.TakeDamage(701);
    REQUIRE(car.StrikeCooldown() == Car::secondPhaseCooldown);
    car.Rearm();
    REQUIRE(car.TimeBeforeStrike() == Car::secondPhaseCooldown);
}

TEST_CASE("Seule la voiture peut etre etourdie ; le policier vise la case verrouillee", "[bosses]") {
    for (const auto kind : {BossKind::GangLeader, BossKind::Policeman, BossKind::Granny}) {
        REQUIRE_FALSE(MakeBoss(kind, GridPos{0, 0})->IsDazed());
    }
    auto police = Policeman{GridPos{1, 1}};
    REQUIRE(police.StrikeTarget() == GridPos{0, 0});        // rien de verrouillé : case par défaut
    police.OnCountdownStart(GridPos{7, 5});
    REQUIRE(police.StrikeTarget() == GridPos{7, 5});
    REQUIRE(GangLeader{GridPos{3, 4}}.StrikeTarget() == GridPos{3, 4});   // frappe autour de lui
}
