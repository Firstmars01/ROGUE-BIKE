// Module core.pathfinding (interface) : zones de déplacement des personnages, en 4 formes :
// marche (parcours en largeur), lignes droites, diagonales et saut.
// Implémentation : Pathfinding.cpp
module;
import std;

export module core.pathfinding;

import core.grid;
import core.attacks;

export namespace core {

    // Forme de la zone de déplacement d'un personnage
    enum class MoveStyle {
        Walk,            // Marche : ReachableTiles
        StraightLines,   // Lignes droites : StraightLineTiles
        Diagonals,       // Diagonales : DiagonalTiles
        Jump             // Saut : JumpTiles
    };

    // Renvoie les cases praticables atteignables depuis start en au plus range pas
    // (4 directions, murs contournés), sans start lui-même. Vide si range <= 0 ou start non praticable.
    // obstacles : cases occupées (ennemis), qu'on ne peut ni atteindre ni traverser.
    std::vector<GridPos> ReachableTiles(const Grid& grid, const GridPos start, const int range,
                                        const std::vector<GridPos>& obstacles = {});

    // Renvoie les cases atteignables depuis start en ligne droite dans les 4 directions, jusqu'à range cases :
    // chaque ligne s'arrête avant le premier mur, vide ou obstacle. Vide si range <= 0 ou start non praticable.
    std::vector<GridPos> StraightLineTiles(const Grid& grid, const GridPos start, const int range,
                                           const std::vector<GridPos>& obstacles = {});

    // Comme StraightLineTiles, mais dans les 4 diagonales
    std::vector<GridPos> DiagonalTiles(const Grid& grid, const GridPos start, const int range,
                                       const std::vector<GridPos>& obstacles = {});

    // Renvoie les cases praticables et libres à au plus range cases de start (diagonales comprises),
    // atteintes en sautant par-dessus les obstacles mais jamais à travers un mur (ligne de vue),
    // sans start lui-même. Vide si range <= 0 ou start non praticable.
    std::vector<GridPos> JumpTiles(const Grid& grid, const GridPos start, const int range,
                                   const std::vector<GridPos>& obstacles = {});

    // Renvoie la zone de forme style depuis start (appelle la fonction correspondante ci-dessus)
    std::vector<GridPos> MoveZone(const MoveStyle style, const Grid& grid, const GridPos start, const int range,
                                  const std::vector<GridPos>& obstacles = {});

}
