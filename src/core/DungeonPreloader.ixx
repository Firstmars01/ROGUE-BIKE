// Module core.dungeonPreloader (interface) : génération du quartier suivant en arrière-plan.
// Pendant la partie, un thread dédié génère l'étage de la graine demandée ; quand le joueur passe au quartier
// suivant, l'étage est déjà prêt (sinon il est attendu, ou généré tout de suite s'il n'était pas demandé).
// Implémentation : DungeonPreloader.cpp
module;
import std;

export module core.dungeonPreloader;

import core.dungeonGenerator;

export namespace core {

    // Préparation d'étages en arrière-plan : thread démarré à la construction, arrêté et attendu à la destruction
    class DungeonPreloader {
    public:
        // width x height : taille des étages générés
        DungeonPreloader(const int width, const int height);

        // Demande l'arrêt du thread puis l'attend (un étage en cours de génération est terminé puis abandonné)
        ~DungeonPreloader() = default;

        DungeonPreloader(const DungeonPreloader&) = delete;
        DungeonPreloader& operator=(const DungeonPreloader&) = delete;
        DungeonPreloader(DungeonPreloader&&) = delete;
        DungeonPreloader& operator=(DungeonPreloader&&) = delete;

        // Lance en arrière-plan la génération de l'étage seed (remplace une demande pas encore commencée)
        void Prepare(const std::uint32_t seed);

        // Indique si l'étage seed est prêt (Take le renverra sans attendre)
        bool IsReady(const std::uint32_t seed) const;

        // Renvoie l'étage seed : celui préparé en arrière-plan (attendu s'il est en cours), sinon généré tout de suite.
        // Lève GameException si la génération échoue.
        Dungeon Take(const std::uint32_t seed);

    private:
        // Étage généré et sa graine
        struct Prepared {
            std::uint32_t seed;
            Dungeon dungeon;
        };

        // Boucle du thread : attend une demande (ou l'arrêt), génère l'étage hors du verrou, le dépose
        void Run(const std::stop_token stopToken);

        // Génère l'étage seed (dans le thread appelant)
        Dungeon Generate(const std::uint32_t seed) const;

        const int width;
        const int height;
        mutable std::mutex mutex;                  // Protège wanted, inProgress et prepared
        std::condition_variable_any changed;       // Nouvelle demande, étage déposé ou arrêt demandé
        std::optional<std::uint32_t> wanted;       // Graine demandée, pas encore commencée
        std::optional<std::uint32_t> inProgress;   // Graine en cours de génération
        std::optional<Prepared> prepared;          // Dernier étage prêt
        std::jthread thread;                       // Déclaré en dernier : arrêté avant la destruction du reste
    };

}
