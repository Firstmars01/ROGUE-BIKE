// Module ui.deathScreen (interface) : écran de mort affiché par-dessus la carte figée
// (voile rouge, titre, statistiques de la partie dont les civils tués, boutons Rejouer / Nouveau quartier / Menu / Quitter).
// Dessin délégué à ui.widgets (pas de raylib ici).
// Implémentation : DeathScreen.cpp
module;
import std;

export module ui.deathScreen;

import core.attacks;
import core.game;
import ui.isoMath;

export namespace ui {

    // Délai entre la mort du joueur et l'apparition de l'écran (pour voir le dernier coup)
    inline constexpr core::Seconds deathScreenDelay{1.0f};

    // Choix proposés par l'écran de mort (dans l'ordre des boutons)
    enum class DeathChoice {
        Replay,        // Rejouer le même quartier (même graine)
        NewDistrict,   // Jouer le quartier suivant (graine + 1)
        Menu,          // Revenir au menu de démarrage (choix du personnage)
        Quit           // Quitter le jeu
    };

    // Renvoie une durée lisible : "42 s", ou "1 min 05 s" à partir d'une minute (durée négative = 0 s)
    std::string FormatDuration(const core::Seconds duration);

    // Renvoie les lignes de statistiques affichées sous le titre (sans accents : police raylib)
    std::vector<std::string> StatLines(const core::GameStats& stats);

    // Dessine l'écran de mort sur tout le canevas : voile rouge semi-transparent, titre, statistiques
    // et boutons (hovered : bouton sous la souris, mis en évidence)
    void DrawDeathScreen(const core::GameStats& stats, const std::optional<DeathChoice> hovered);

    // Renvoie le choix du bouton sous le point screen (coordonnées du canevas), ou std::nullopt
    std::optional<DeathChoice> DeathButtonAt(const ScreenPos screen);

}
