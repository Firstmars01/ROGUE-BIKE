// Tests unitaires du module core.characters : les 6 personnages jouables (nom, vitesse, attaques,
// zone de déplacement) et la règle « plus rapide = moins de dégâts ».
#include <catch2/catch_all.hpp>
#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

import core.grid;
import core.attacks;
import core.entities;
import core.characters;
import core.pathfinding;

using namespace core;

namespace {
    // Grille 15x15 de sol avec un mur en (9,7) et un obstacle en (7,5)
    Grid MakeArea() {
        auto grid = Grid{15, 15};
        for (auto y = 0; y < 15; ++y) {
            for (auto x = 0; x < 15; ++x) {
                grid.SetTile(GridPos{x, y}, TileType::Floor);
            }
        }
        grid.SetTile(GridPos{9, 7}, TileType::Wall);
        return grid;
    }

    const auto start = GridPos{7, 7};
    const auto obstacles = std::vector<GridPos>{GridPos{7, 5}};

    // Renvoie la somme des dégâts des 3 attaques de player
    int TotalDamage(const Player& player) {
        auto total = 0;
        for (const auto& attack : player.GetAttacks()) {
            total += attack.damage;
        }
        return total;
    }
}

TEST_CASE("MakePlayer cree chaque personnage avec son nom et sa vitesse", "[characters]") {
    struct Expected {
        CharacterKind kind;
        std::string name;
        int speed;
    };
    const auto expected = std::vector<Expected>{
        {CharacterKind::Biker, "Motard", 4},
        {CharacterKind::GangMember, "Membre de gang", 3},
        {CharacterKind::ChopperBiker, "Biker", 2},
        {CharacterKind::MotocrossRider, "Pilote de cross", 5},
        {CharacterKind::FemaleBiker, "Motarde", 6},
        {CharacterKind::DeliveryRider, "Livreur", 7},
    };
    for (const auto& character : expected) {
        const auto player = MakePlayer(character.kind, start);
        REQUIRE(player->GetName() == character.name);
        REQUIRE(player->GetSpeed() == character.speed);
        REQUIRE(player->GetPosition() == start);
        REQUIRE(player->GetHealth() == Player::startHealth);
    }
}

TEST_CASE("Le motard est le premier personnage du menu", "[characters]") {
    REQUIRE(allCharacters.size() == 6);
    REQUIRE(allCharacters.front() == CharacterKind::Biker);
    // Même ordre que l'énumération : l'interface s'en sert comme index (sprites, cartes)
    for (auto index = std::size_t{0}; index < allCharacters.size(); ++index) {
        REQUIRE(static_cast<std::size_t>(allCharacters[index]) == index);
    }
}

TEST_CASE("Chaque personnage a 3 attaques valides et distinctes", "[characters]") {
    auto ids = std::vector<AttackId>{};
    for (const auto kind : allCharacters) {
        const auto player = MakePlayer(kind, start);
        for (const auto& attack : player->GetAttacks()) {
            REQUIRE(attack.damage > 0);
            REQUIRE(attack.range >= 0);
            REQUIRE(attack.radius >= 0);
            REQUIRE(attack.cooldown > Seconds{0.0f});
            REQUIRE_FALSE(attack.name.empty());
            ids.push_back(attack.id);
        }
    }
    // 18 attaques, aucune partagée entre deux personnages
    std::ranges::sort(ids);
    REQUIRE(std::ranges::adjacent_find(ids) == ids.end());
}

TEST_CASE("Plus un personnage est rapide, moins il fait de degats", "[characters]") {
    auto players = std::vector<std::unique_ptr<Player>>{};
    for (const auto kind : allCharacters) {
        players.push_back(MakePlayer(kind, start));
    }
    std::ranges::sort(players, {}, [](const auto& player) { return player->GetSpeed(); });
    for (auto index = std::size_t{1}; index < players.size(); ++index) {
        REQUIRE(players[index]->GetSpeed() > players[index - 1]->GetSpeed());
        REQUIRE(TotalDamage(*players[index]) < TotalDamage(*players[index - 1]));
    }
}

TEST_CASE("Chaque personnage utilise sa forme de zone de deplacement", "[characters]") {
    const auto grid = MakeArea();
    const auto zone = [&grid](const CharacterKind kind) { return MakePlayer(kind, start)->MoveTiles(grid, obstacles); };
    REQUIRE(zone(CharacterKind::Biker) == ReachableTiles(grid, start, Biker::speed, obstacles));
    REQUIRE(zone(CharacterKind::GangMember) == ReachableTiles(grid, start, GangMember::speed, obstacles));
    REQUIRE(zone(CharacterKind::ChopperBiker) == StraightLineTiles(grid, start, ChopperBiker::speed, obstacles));
    REQUIRE(zone(CharacterKind::FemaleBiker) == StraightLineTiles(grid, start, FemaleBiker::speed, obstacles));
    REQUIRE(zone(CharacterKind::DeliveryRider) == DiagonalTiles(grid, start, DeliveryRider::speed, obstacles));
    REQUIRE(zone(CharacterKind::MotocrossRider) == JumpTiles(grid, start, MotocrossRider::speed, obstacles));
    REQUIRE(MakePlayer(CharacterKind::DeliveryRider, start)->GetMoveStyle() == MoveStyle::Diagonals);
    REQUIRE(MakePlayer(CharacterKind::MotocrossRider, start)->GetMoveStyle() == MoveStyle::Jump);
}

TEST_CASE("Un personnage ne se deplace que dans sa zone", "[characters]") {
    const auto grid = MakeArea();
    auto rider = DeliveryRider{start};
    REQUIRE_FALSE(rider.TryMoveTo(grid, GridPos{7, 9}, obstacles, false));   // ligne droite : refusé
    REQUIRE(rider.TryMoveTo(grid, GridPos{9, 9}, obstacles, false));         // diagonale : accepté

    auto crossRider = MotocrossRider{start};
    REQUIRE(crossRider.TryMoveTo(grid, GridPos{7, 4}, obstacles, false));    // saute par-dessus l'obstacle
}
