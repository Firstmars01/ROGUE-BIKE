// Module ui.pauseMenu (interface) : menu de pause affiché par-dessus la partie figée
// (voile sombre, titre, boutons Continuer / Menu / Quitter). Dessin délégué à ui.widgets (pas de raylib ici).
// Implémentation : PauseMenu.cpp
module;
import std;

export module ui.pauseMenu;

import ui.isoMath;

export namespace ui {

    // Choix proposés par le menu de pause (dans l'ordre des boutons)
    enum class PauseChoice {
        Resume,   // Reprendre la partie (aussi avec Échap)
        Menu,     // Abandonner la partie et revenir au menu de démarrage
        Quit      // Quitter le jeu
    };

    // Dessine le menu de pause sur tout le canevas ; hovered : bouton sous la souris (mis en évidence)
    void DrawPauseMenu(const std::optional<PauseChoice> hovered);

    // Renvoie le choix du bouton sous le point screen (coordonnées du canevas), ou std::nullopt
    std::optional<PauseChoice> PauseButtonAt(const ScreenPos screen);

}
