// Module core.bossPatterns (interface) : zones de frappe propres à certains boss (fonctions pures, sans état) :
// tirs en croix du policier, tir visé sur une case verrouillée. Aucune dépendance graphique.
// Implémentation : BossPatterns.cpp
module;
import std;

export module core.bossPatterns;

import core.grid;
import core.attacks;

export namespace core {

    // Renvoie les cases d'un tir en croix : depuis chaque case de footprint, en ligne droite dans les 4 directions,
    // jusqu'au premier mur ou vide (exclu). Les cases de footprint elles-mêmes ne sont pas touchées.
    std::vector<GridPos> ShotLines(const Grid& grid, const std::vector<GridPos>& footprint);

    // Renvoie la zone d'un tir visé sur target : zone de attack autour de target (murs respectés), si au moins
    // une case de footprint voit target ; vide si les murs cachent target (le tir est bloqué)
    std::vector<GridPos> AimedImpact(const Grid& grid, const std::vector<GridPos>& footprint, const GridPos target,
                                     const Attack& attack);

}
