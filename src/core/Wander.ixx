// Module core.wander (interface) : règles de déplacement des civils (une case vers un voisin libre de leur salle).
// Fonctions pures, sans état : utilisables depuis n'importe quel thread.
// Implémentation : Wander.cpp
module;
import std;

export module core.wander;

import core.grid;
import core.dungeonGenerator;

export namespace core {

    // Renvoie les cases où un civil en from peut avancer : voisines (4 directions), dans room,
    // en sol simple (jamais la sortie) et absentes de taken (joueur, adversaires, autres civils)
    std::vector<GridPos> WanderOptions(const Grid& grid, const Room& room, const GridPos from,
                                       const std::vector<GridPos>& taken);

    // Renvoie une case tirée au hasard parmi WanderOptions, ou from si le civil est bloqué
    GridPos ChooseWanderStep(const Grid& grid, const Room& room, const GridPos from,
                             const std::vector<GridPos>& taken, std::mt19937& random);

}
