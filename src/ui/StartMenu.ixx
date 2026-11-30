// Module ui.startMenu (interface) : menu de démarrage affiché par-dessus le premier quartier figé
// (voile sombre, titre, sous-titre, bouton Jouer). Dessin délégué à ui.widgets (pas de raylib ici).
// Implémentation : StartMenu.cpp
module;
import std;

export module ui.startMenu;

import ui.isoMath;

export namespace ui {

    // Dessine le menu de démarrage sur tout le canevas ; playHovered : le bouton Jouer est sous la souris
    void DrawStartMenu(const bool playHovered);

    // Indique si le point screen (coordonnées du canevas) est sur le bouton Jouer
    bool IsPlayButtonAt(const ScreenPos screen);

}
