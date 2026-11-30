// Module core.wanderWorker (implémentation).
module;
import std;

module core.wanderWorker;

import core.wander;

namespace core {

    WanderWorker::WanderWorker(Grid grid, const std::uint32_t seed)
        : grid{std::move(grid)},
          random{seed},
          thread{[this](const std::stop_token stopToken) { Run(stopToken); }} {}

    void WanderWorker::Submit(WanderRequest request) {
        {
            const auto lock = std::lock_guard{mutex};
            requests.push_back(std::move(request));
        }
        requestReady.notify_one();
    }

    std::vector<WanderResult> WanderWorker::TakeResults() {
        const auto lock = std::lock_guard{mutex};
        return std::exchange(results, {});
    }

    void WanderWorker::WaitUntilIdle() {
        auto lock = std::unique_lock{mutex};
        idle.wait(lock, [this] { return requests.empty() && !busy; });
    }

    void WanderWorker::Run(const std::stop_token stopToken) {
        while (true) {
            auto request = std::optional<WanderRequest>{};
            {
                // Attente d'une demande ; wait renvoie false si l'arrêt est demandé (destruction)
                auto lock = std::unique_lock{mutex};
                if (!requestReady.wait(lock, stopToken, [this] { return !requests.empty(); })) {
                    return;
                }
                request = std::move(requests.front());
                requests.pop_front();
                busy = true;
            }

            // Calcul hors du verrou : le jeu peut déposer d'autres demandes pendant ce temps
            const auto to = ChooseWanderStep(grid, request->room, request->from, request->taken, random);

            {
                const auto lock = std::lock_guard{mutex};
                results.push_back(WanderResult{request->from, to});
                busy = false;
            }
            idle.notify_all();
        }
    }

}
