// Tests unitaires du module core.dungeonPreloader : étages préparés en arrière-plan
// (identiques à une génération directe, attente, demande remplacée, arrêt propre).
#include <catch2/catch_all.hpp>
#include <chrono>
#include <cstdint>
#include <memory>
#include <thread>

import core.grid;
import core.dungeonGenerator;
import core.dungeonPreloader;

using namespace core;

namespace {
    constexpr auto width{60};
    constexpr auto height{45};

    // Indique si deux étages sont identiques (carte, départ, sortie, boss, ennemis, civils)
    bool SameDungeon(const Dungeon& a, const Dungeon& b) {
        return a.grid.GetTiles() == b.grid.GetTiles() && a.playerStart == b.playerStart && a.stairs == b.stairs
               && a.bossPosition == b.bossPosition && a.enemySpawns == b.enemySpawns
               && a.civilianSpawns == b.civilianSpawns;
    }

    // Renvoie l'étage seed généré directement
    Dungeon Direct(const std::uint32_t seed) {
        return DungeonGenerator{seed}.Generate(width, height);
    }
}

TEST_CASE("Un etage prepare est identique a une generation directe", "[preloader]") {
    const auto seed = GENERATE(range(0u, 10u));
    auto preloader = DungeonPreloader{width, height};
    preloader.Prepare(seed);
    REQUIRE(SameDungeon(preloader.Take(seed), Direct(seed)));   // attend la fin du thread si besoin
    REQUIRE_FALSE(preloader.IsReady(seed));                     // l'étage a été remis à l'appelant
}

TEST_CASE("Un etage prepare finit par etre pret", "[preloader]") {
    auto preloader = DungeonPreloader{width, height};
    preloader.Prepare(5);
    const auto limit = std::chrono::steady_clock::now() + std::chrono::seconds{10};
    while (!preloader.IsReady(5) && std::chrono::steady_clock::now() < limit) {
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    REQUIRE(preloader.IsReady(5));
    REQUIRE_FALSE(preloader.IsReady(6));
}

TEST_CASE("Un etage non prepare est genere tout de suite", "[preloader]") {
    auto preloader = DungeonPreloader{width, height};
    preloader.Prepare(1);
    REQUIRE(SameDungeon(preloader.Take(2), Direct(2)));   // autre graine : génération immédiate
    REQUIRE(SameDungeon(preloader.Take(1), Direct(1)));   // la graine préparée reste disponible
}

TEST_CASE("Une nouvelle demande remplace l'ancienne", "[preloader]") {
    auto preloader = DungeonPreloader{width, height};
    preloader.Prepare(3);
    preloader.Prepare(4);
    REQUIRE(SameDungeon(preloader.Take(4), Direct(4)));
    REQUIRE(SameDungeon(preloader.Take(3), Direct(3)));
}

TEST_CASE("La destruction pendant une generation ne bloque pas", "[preloader]") {
    auto preloader = std::make_unique<DungeonPreloader>(width, height);
    preloader->Prepare(9);
    preloader.reset();
    REQUIRE(preloader == nullptr);
}
