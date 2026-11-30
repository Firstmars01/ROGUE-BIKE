// Module core.dungeonPreloader (implémentation).
module;
import std;

module core.dungeonPreloader;

namespace core {

    DungeonPreloader::DungeonPreloader(const int width, const int height)
        : width{width},
          height{height},
          thread{[this](const std::stop_token stopToken) { Run(stopToken); }} {}

    void DungeonPreloader::Prepare(const std::uint32_t seed) {
        {
            const auto lock = std::lock_guard{mutex};
            if ((prepared && prepared->seed == seed) || inProgress == seed) {
                return;   // déjà prêt ou en cours
            }
            wanted = seed;
        }
        changed.notify_all();
    }

    bool DungeonPreloader::IsReady(const std::uint32_t seed) const {
        const auto lock = std::lock_guard{mutex};
        return prepared && prepared->seed == seed;
    }

    Dungeon DungeonPreloader::Take(const std::uint32_t seed) {
        {
            // Si seed est demandée ou en cours, on attend que le thread la dépose
            auto lock = std::unique_lock{mutex};
            changed.wait(lock, [this, seed] { return wanted != seed && inProgress != seed; });
            if (prepared && prepared->seed == seed) {
                auto dungeon = std::move(prepared->dungeon);
                prepared.reset();
                return dungeon;
            }
        }
        // Pas préparée (ou échec en arrière-plan) : génération immédiate, une erreur remonte à l'appelant
        return Generate(seed);
    }

    void DungeonPreloader::Run(const std::stop_token stopToken) {
        while (true) {
            auto seed = std::uint32_t{};
            {
                auto lock = std::unique_lock{mutex};
                if (!changed.wait(lock, stopToken, [this] { return wanted.has_value(); })) {
                    return;   // arrêt demandé
                }
                seed = *wanted;
                wanted.reset();
                inProgress = seed;
            }

            // Génération hors du verrou : la partie continue pendant ce temps
            auto result = std::optional<Dungeon>{};
            try {
                result = Generate(seed);
            } catch (const std::exception&) {
                // Échec : rien n'est déposé, Take refera la génération et l'erreur remontera dans le jeu
            }

            {
                const auto lock = std::lock_guard{mutex};
                if (result) {
                    prepared = Prepared{seed, std::move(*result)};
                }
                inProgress.reset();
            }
            changed.notify_all();
        }
    }

    Dungeon DungeonPreloader::Generate(const std::uint32_t seed) const {
        return DungeonGenerator{seed}.Generate(width, height);
    }

}
