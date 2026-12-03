// Module core.dungeonGenerator (interface) : génération procédurale d'un étage
// (salles reliées par des couloirs en L, départ et sortie). Même graine = même étage.
// Implémentation : DungeonGenerator.cpp
module;
import std;

export module core.dungeonGenerator;

import core.grid;
import core.entities;
import core.bosses;

export namespace core {

    // Salle rectangulaire : coin haut-gauche (x, y) et dimensions en cases
    class Room {
    public:
        // width et height doivent être > 0, sinon lève GameException
        Room(const int x, const int y, const int width, const int height);

        // Renvoie la colonne du coin haut-gauche
        int GetX() const noexcept;

        // Renvoie la ligne du coin haut-gauche
        int GetY() const noexcept;

        // Renvoie la largeur en cases
        int GetWidth() const noexcept;

        // Renvoie la hauteur en cases
        int GetHeight() const noexcept;

        // Renvoie la case centrale
        GridPos Center() const noexcept;

        // Indique si les deux salles se chevauchent ou sont à moins de gap cases
        bool Intersects(const Room& other, const int gap) const noexcept;

        // Indique si pos est dans la salle
        bool Contains(const GridPos pos) const noexcept;

        // Renvoie les cases de la salle, ligne par ligne (de haut en bas, de gauche à droite)
        std::vector<GridPos> Tiles() const;

    private:
        int x{};
        int y{};
        int width{};
        int height{};
    };

    // Ennemi à placer : case de départ et type
    struct EnemySpawn {
        GridPos position;
        EnemyKind kind;

        bool operator==(const EnemySpawn&) const = default;
    };

    // Étage généré
    struct Dungeon {
        Grid grid;                // Carte
        std::vector<Room> rooms;  // Salles, dans l'ordre où elles sont reliées
        GridPos playerStart;      // Départ (centre de la première salle)
        GridPos stairs;           // Sortie (centre de la dernière salle, la salle du boss)
        GridPos bossPosition;     // Case en haut à gauche du boss, devant la sortie
        std::vector<EnemySpawn> enemySpawns;  // Ennemis (ni dans la salle de départ, ni dans celle du boss)
        std::vector<GridPos> civilianSpawns;  // Civils (seulement dans les salles des ennemis, jamais sur leurs cases)
    };

    // Générateur procédural basé sur std::mt19937
    class DungeonGenerator {
    public:
        static constexpr int minRoomCount{7};              // Nombre de salles visé (min)
        static constexpr int maxRoomCount{9};              // Nombre de salles visé (max)
        static constexpr int minRoomSize{5};               // Côté minimal d'une salle
        static constexpr int maxRoomSize{10};              // Côté maximal d'une salle
        static constexpr int roomGap{1};                   // Écart minimal entre deux salles
        static constexpr int maxPlacementAttempts{500};    // Garde-fou du placement des salles
        static constexpr int maxThinningPasses{10};        // Garde-fou de l'amincissement des murs
        static constexpr int minMapSize{maxRoomSize + 2};  // Carte minimale (une salle + ses murs)
        static constexpr int minEnemiesPerRoom{2};          // Ennemis dans la plus petite salle
        static constexpr int maxEnemiesPerRoom{5};          // Ennemis dans la plus grande salle
        static constexpr int bossRoomMinSize{8};            // Côté minimal de la salle du boss
        static constexpr int minCiviliansPerRoom{1};        // Civils dans la plus petite salle d'ennemis
        static constexpr int maxCiviliansPerRoom{3};        // Civils dans la plus grande salle d'ennemis

        // seed : graine du générateur aléatoire
        explicit DungeonGenerator(const std::uint32_t seed);

        // Renvoie la case en haut à gauche du boss : collé à la sortie stairs, du côté de comingFrom
        // (le centre de la salle précédente, d'où arrive le couloir)
        static GridPos BossPositionFor(const GridPos stairs, const GridPos comingFrom) noexcept;

        // Renvoie le nombre d'ennemis d'une salle : de minEnemiesPerRoom (5x5)
        // à maxEnemiesPerRoom (10x10), proportionnel à sa surface
        static int EnemyCountFor(const Room& room) noexcept;

        // Renvoie le nombre de civils d'une salle d'ennemis : de minCiviliansPerRoom (5x5)
        // à maxCiviliansPerRoom (10x10), proportionnel à sa surface
        static int CivilianCountFor(const Room& room) noexcept;

        // Génère un étage width x height. Lève GameException si la carte est trop petite
        // ou si moins de deux salles ont pu être placées.
        Dungeon Generate(const int width, const int height);

    private:
        // Renvoie un entier aléatoire dans [min, max]
        int RandomInt(const int min, const int max);

        // Place entre minRoomCount et maxRoomCount salles sans chevauchement.
        // La dernière (salle du boss) mesure au moins bossRoomMinSize de côté.
        std::vector<Room> PlaceRooms(const int width, const int height);

        // Renvoie une salle aléatoire dans la carte (côtés de minSize à maxRoomSize),
        // en laissant une bordure pour les murs
        Room RandomRoom(const int width, const int height, const int minSize);

        // Transforme la salle en sol
        static void CarveRoom(Grid& grid, const Room& room);

        // Creuse un couloir en L entre from et to (ordre des segments aléatoire)
        void CarveCorridor(Grid& grid, const GridPos from, const GridPos to);

        // Creuse une ligne droite de sol (horizontale ou verticale) de from à to inclus
        static void CarveLine(Grid& grid, const GridPos from, const GridPos to);

        // Entoure de murs toutes les cases praticables
        static void AddWallsAroundFloors(Grid& grid);

        // Remplace un mur des motifs sol / mur / mur / sol par du sol (côté couloir).
        // Renvoie true si au moins un mur a été remplacé.
        static bool ThinDoubleWalls(Grid& grid, const std::vector<Room>& rooms);

        // Renvoie un nombre de minCount (salle 5x5) à maxCount (salle 10x10), proportionnel à la surface de room
        static int CountForArea(const Room& room, const int minCount, const int maxCount) noexcept;

        // Mélange candidates puis renvoie les count premières (toutes s'il y en a moins)
        std::vector<GridPos> PickRandomTiles(std::vector<GridPos> candidates, const int count);

        // Choisit au hasard les ennemis : EnemyCountFor(salle) cases distinctes par salle,
        // sauf la première (départ) et la dernière (boss), puis un type au hasard pour chacun
        std::vector<EnemySpawn> PlaceEnemies(const std::vector<Room>& rooms);

        // Choisit au hasard les civils : CivilianCountFor(salle) cases distinctes par salle d'ennemis
        // (ni la première, ni la dernière), en dehors des cases des ennemis
        std::vector<GridPos> PlaceCivilians(const std::vector<Room>& rooms, const std::vector<EnemySpawn>& enemies);

        // Indique si une des 8 cases voisines de pos est praticable
        static bool HasWalkableNeighbour(const Grid& grid, const GridPos pos);

        std::mt19937 random;
    };

}
