// Module ui.deathScreen (interface) : écran de mort affiché par-dessus la carte figée
// (voile rouge, titre, statistiques de la partie). raylib reste cachée dans DeathScreen.cpp.
// Implémentation : DeathScreen.cpp
module;
import std;

export module ui.deathScreen;

import core.attacks;
import core.game;

export namespace ui {

    // Délai entre la mort du joueur et l'apparition de l'écran (pour voir le dernier coup)
    inline constexpr core::Seconds deathScreenDelay{1.0f};

    // Renvoie une durée lisible : "42 s", ou "1 min 05 s" à partir d'une minute (durée négative = 0 s)
    std::string FormatDuration(const core::Seconds duration);

    // Renvoie les lignes de statistiques affichées sous le titre (sans accents : police raylib)
    std::vector<std::string> StatLines(const core::GameStats& stats);

    // Dessine l'écran de mort sur tout le canevas : voile rouge semi-transparent, titre et statistiques
    void DrawDeathScreen(const core::GameStats& stats);

}
