// Tests unitaires du module core.wanderWorker : thread de calcul des pas des civils
// (réponses complètes et valides, appels concurrents, arrêt propre).
#include <catch2/catch_all.hpp>
#include <algorithm>
#include <thread>
#include <memory>
#include <vector>

import core.grid;
import core.dungeonGenerator;
import core.wander;
import core.wanderWorker;

using namespace core;

namespace {
    // Grille 12x12 de sol
    Grid MakeFloor() {
        auto grid = Grid{12, 12};
        for (auto y = 0; y < 12; ++y) {
            for (auto x = 0; x < 12; ++x) {
                grid.SetTile(GridPos{x, y}, TileType::Floor);
            }
        }
        return grid;
    }
}

TEST_CASE("Le thread repond a chaque demande par un pas valide", "[wanderWorker]") {
    const auto grid = MakeFloor();
    const auto room = Room{1, 1, 10, 10};
    auto worker = WanderWorker{grid, GENERATE(range(0u, 20u))};

    for (auto x = 1; x <= 10; ++x) {
        worker.Submit(WanderRequest{GridPos{x, 5}, room, {GridPos{x, 4}}});
    }
    worker.WaitUntilIdle();
    const auto results = worker.TakeResults();
    REQUIRE(results.size() == 10);
    for (const auto& result : results) {
        const auto options = WanderOptions(grid, room, result.from, {GridPos{result.from.x, 4}});
        REQUIRE(std::ranges::find(options, result.to) != options.end());
    }
    REQUIRE(worker.TakeResults().empty());   // la liste est vidée à la lecture
}

TEST_CASE("Un civil bloque recoit sa propre case", "[wanderWorker]") {
    auto worker = WanderWorker{MakeFloor(), 1};
    worker.Submit(WanderRequest{GridPos{1, 1}, Room{1, 1, 1, 1}, {}});   // salle d'une seule case
    worker.WaitUntilIdle();
    const auto results = worker.TakeResults();
    REQUIRE(results.size() == 1);
    REQUIRE(results[0].to == GridPos{1, 1});
}

TEST_CASE("Plusieurs threads peuvent deposer des demandes en meme temps", "[wanderWorker]") {
    const auto room = Room{1, 1, 10, 10};
    auto worker = WanderWorker{MakeFloor(), 7};
    {
        auto producers = std::vector<std::jthread>{};
        for (auto producer = 0; producer < 4; ++producer) {
            producers.emplace_back([&worker, &room] {
                for (auto request = 0; request < 100; ++request) {
                    worker.Submit(WanderRequest{GridPos{5, 5}, room, {}});
                }
            });
        }
    }   // les jthread sont attendus ici
    worker.WaitUntilIdle();
    REQUIRE(worker.TakeResults().size() == 400);
}

TEST_CASE("La destruction arrete le thread meme avec des demandes en attente", "[wanderWorker]") {
    auto worker = std::make_unique<WanderWorker>(MakeFloor(), 3);
    for (auto request = 0; request < 1000; ++request) {
        worker->Submit(WanderRequest{GridPos{5, 5}, Room{1, 1, 10, 10}, {}});
    }
    worker.reset();   // ne doit pas bloquer
    REQUIRE(worker == nullptr);
}
