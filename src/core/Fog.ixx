// Module core.fog (interface) : brouillard de guerre. Chaque case est cachée tant que le joueur ne l'a pas vue ;
// une fois révélée, elle le reste jusqu'à la fin de l'étage. Le joueur révèle la salle où il se trouve en entier,
// la rue où il se trouve en entier (de salle à salle) et ce qu'il voit à visionRadius cases autour de lui (les murs
// arrêtent la vue), avec les murs qui bordent ces cases. Sans dépendance graphique. Implémentation : Fog.cpp
module;
import std;

export module core.fog;

import core.grid;
import core.dungeonGenerator;

export namespace core {

    inline constexpr int visionRadius{3};   // Rayon de vision autour du joueur (cases, diagonales comprises)

    // Brouillard d'un étage
    class FogOfWar {
    public:
        // Brouillard de dungeon, entièrement caché. Les salles de dungeon sont indexées une seule fois.
        explicit FogOfWar(const Dungeon& dungeon);

        // Révèle ce que voit un joueur sur la case viewer de dungeon (le même étage que celui du constructeur) :
        // sa salle ou sa rue en entier, son rayon de vision et les murs qui les bordent.
        // Renvoie les cases nouvellement révélées (chacune une seule fois) ; rien si viewer est hors de la carte.
        std::vector<GridPos> RevealAround(const Dungeon& dungeon, const GridPos viewer);

        // Indique si pos a été révélée (false hors de la carte)
        bool IsRevealed(const GridPos pos) const noexcept;

    private:
        static constexpr int noRoom{-1};

        // Renvoie l'index de la salle qui contient pos, ou noRoom (rue, mur ou hors de la carte)
        int RoomAt(const GridPos pos) const noexcept;

        // Renvoie toutes les cases de la rue qui contient start : cases praticables hors des salles reliées
        // à start par les 4 directions (parcours en largeur, chaque case visitée une seule fois)
        std::vector<GridPos> StreetFrom(const Grid& grid, const GridPos start) const;

        // Marque tiles comme révélées et renvoie celles qui ne l'étaient pas encore
        std::vector<GridPos> MarkRevealed(const std::vector<GridPos>& tiles);

        int width{};
        int height{};
        std::vector<int> roomOf{};      // Index de la salle de chaque case (noRoom hors des salles)
        std::vector<bool> revealed{};   // Case déjà vue
    };

}
