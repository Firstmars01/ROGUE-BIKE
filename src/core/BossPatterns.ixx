// Module core.bossPatterns (interface) : zones de frappe propres à certains boss (fonctions pures, sans état) :
// tirs en croix du policier, tir visé sur une case verrouillée, charge de la voiture. Aucune dépendance graphique.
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

    // Renvoie le pas (dx, dy entre -1 et 1, diagonales comprises) qui mène un carré de size x size cases
    // en topLeft vers target : 0 sur un axe quand target est dans la bande du carré sur cet axe
    // (joueur aligné sur ses lignes ou ses colonnes), {0, 0} si target est dans le carré
    GridPos ChargeStepToward(const GridPos topLeft, const int size, const GridPos target) noexcept;

    // Résultat d'une charge : cases traversées et position d'arrivée (données seulement)
    struct ChargeResult {
        std::vector<GridPos> swept{};   // Cases couvertes par le carré à chaque pas (sans celles du départ)
        GridPos end{};                  // Case en haut à gauche à l'arrivée (le départ si la charge est bloquée)
    };

    // Fait avancer un carré de size x size cases depuis topLeft, d'un pas step à la fois, tant que toutes ses cases
    // vérifient canStand. En diagonale, les deux positions voisines (pas horizontal seul, pas vertical seul)
    // doivent aussi tenir : le carré ne passe jamais entre deux coins de mur. Au plus maxSteps pas.
    // L'arrivée est la position la plus lointaine dont toutes les cases vérifient aussi canStop
    // (le carré traverse le joueur mais ne s'arrête jamais sur lui).
    ChargeResult ChargeLane(const GridPos topLeft, const int size, const GridPos step,
                            const std::function<bool(GridPos)>& canStand, const std::function<bool(GridPos)>& canStop,
                            const int maxSteps);

}
