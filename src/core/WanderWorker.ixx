// Module core.wanderWorker (interface) : thread dédié au calcul des pas des civils.
// Le jeu dépose des demandes (case de départ, salle, cases prises) ; le thread choisit un pas pour chacune
// et dépose la réponse. Les deux files sont protégées par un mutex : aucune donnée de la partie n'est partagée
// (chaque demande est une copie, et le thread a sa propre copie de la grille).
// Implémentation : WanderWorker.cpp
module;
import std;

export module core.wanderWorker;

import core.grid;
import core.dungeonGenerator;

export namespace core {

    // Demande de pas pour le civil situé en from
    struct WanderRequest {
        GridPos from;                 // Case actuelle du civil (l'identifie : deux entités n'ont jamais la même case)
        Room room;                    // Sa salle (il n'en sort jamais)
        std::vector<GridPos> taken;   // Cases occupées au moment de la demande
    };

    // Pas choisi pour le civil qui était en from (to == from s'il est bloqué)
    struct WanderResult {
        GridPos from;
        GridPos to;
    };

    // Thread de calcul des pas : démarré à la construction, arrêté et attendu à la destruction (std::jthread)
    class WanderWorker {
    public:
        // grid : copie de la grille de l'étage ; seed : graine du hasard des pas
        WanderWorker(Grid grid, const std::uint32_t seed);

        // Demande l'arrêt du thread puis l'attend (les demandes non traitées sont abandonnées)
        ~WanderWorker() = default;

        WanderWorker(const WanderWorker&) = delete;
        WanderWorker& operator=(const WanderWorker&) = delete;
        WanderWorker(WanderWorker&&) = delete;
        WanderWorker& operator=(WanderWorker&&) = delete;

        // Dépose une demande et réveille le thread (appelable depuis n'importe quel thread)
        void Submit(WanderRequest request);

        // Renvoie les réponses prêtes et vide la liste (appelable depuis n'importe quel thread)
        std::vector<WanderResult> TakeResults();

        // Bloque jusqu'à ce que toutes les demandes déposées aient reçu une réponse
        void WaitUntilIdle();

    private:
        // Boucle du thread : attend une demande (ou l'arrêt), choisit le pas hors du verrou, dépose la réponse
        void Run(const std::stop_token stopToken);

        const Grid grid;
        std::mt19937 random;                           // Utilisé seulement par le thread de calcul
        std::mutex mutex;                              // Protège requests, results et busy
        std::condition_variable_any requestReady;      // Une demande est arrivée (ou l'arrêt est demandé)
        std::condition_variable_any idle;              // Le thread a fini de traiter les demandes
        std::deque<WanderRequest> requests;
        std::vector<WanderResult> results;
        bool busy{false};                              // Une demande est en cours de calcul
        std::jthread thread;                           // Déclaré en dernier : arrêté avant la destruction du reste
    };

}
