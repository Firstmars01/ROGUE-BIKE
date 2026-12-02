// Module ui.startMenu (interface) : menu de démarrage affiché par-dessus le premier quartier figé
// (voile sombre, titre, une carte par personnage jouable, boutons Jouer et Quitter). Dessin délégué à ui.widgets
// (pas de raylib ici) ; le sprite de chaque personnage est dessiné par ui.renderer dans sa carte.
// Implémentation : StartMenu.cpp
module;
import std;

export module ui.startMenu;

import core.entities;
import core.pathfinding;
import core.skills;
import ui.isoMath;

export namespace ui {

    // Agrandissement du sprite d'un personnage dans sa carte
    inline constexpr float characterPreviewScale{4.0f};

    // Boutons du menu de démarrage (dans l'ordre des boutons)
    enum class StartChoice {
        Play,   // Lancer la partie avec le personnage choisi
        Quit    // Quitter le jeu
    };

    // Dessine le menu de démarrage sur tout le canevas : voile, titre, une carte par personnage de roster
    // (ordre de core::allCharacters : nom, vitesse, forme de zone, attaques, seuils des rangs), puis les boutons Jouer et Quitter.
    // selected : personnage choisi (encadré en jaune) ; hoveredCard : carte sous la souris ;
    // hoveredButton : bouton sous la souris
    void DrawStartMenu(const std::vector<std::unique_ptr<core::Player>>& roster, const std::size_t selected,
                       const std::optional<std::size_t> hoveredCard, const std::optional<StartChoice> hoveredButton);

    // Renvoie l'index de la carte de personnage sous le point screen (coordonnées du canevas), ou std::nullopt
    std::optional<std::size_t> CharacterCardAt(const ScreenPos screen);

    // Renvoie le centre de l'aperçu du sprite dans la carte index
    ScreenPos CharacterPreviewCenter(const std::size_t index);

    // Renvoie le bouton (Jouer ou Quitter) sous le point screen (coordonnées du canevas), ou std::nullopt
    std::optional<StartChoice> StartButtonAt(const ScreenPos screen);

    // Renvoie la ligne des seuils de rang affichée sur chaque carte (dégâts cumulés : "Rangs : 100/300/700")
    std::string RankThresholdsLabel();

    // Renvoie le nom affiché de la forme de zone style (sans accents : police raylib)
    std::string_view MoveStyleLabel(const core::MoveStyle style) noexcept;

}
