// Module ui.startMenu (interface) : menu de démarrage affiché par-dessus le premier quartier figé
// (voile sombre, titre, une carte par personnage jouable, bouton Jouer). Dessin délégué à ui.widgets
// (pas de raylib ici) ; le sprite de chaque personnage est dessiné par ui.renderer dans sa carte.
// Implémentation : StartMenu.cpp
module;
import std;

export module ui.startMenu;

import core.entities;
import core.pathfinding;
import ui.isoMath;

export namespace ui {

    // Agrandissement du sprite d'un personnage dans sa carte
    inline constexpr float characterPreviewScale{4.0f};

    // Dessine le menu de démarrage sur tout le canevas : voile, titre, une carte par personnage de roster
    // (ordre de core::allCharacters : nom, vitesse, forme de zone, attaques), puis le bouton Jouer.
    // selected : personnage choisi (encadré en jaune) ; hoveredCard : carte sous la souris ; playHovered : Jouer survolé
    void DrawStartMenu(const std::vector<std::unique_ptr<core::Player>>& roster, const std::size_t selected,
                       const std::optional<std::size_t> hoveredCard, const bool playHovered);

    // Renvoie l'index de la carte de personnage sous le point screen (coordonnées du canevas), ou std::nullopt
    std::optional<std::size_t> CharacterCardAt(const ScreenPos screen);

    // Renvoie le centre de l'aperçu du sprite dans la carte index
    ScreenPos CharacterPreviewCenter(const std::size_t index);

    // Indique si le point screen (coordonnées du canevas) est sur le bouton Jouer
    bool IsPlayButtonAt(const ScreenPos screen);

    // Renvoie le nom affiché de la forme de zone style (sans accents : police raylib)
    std::string_view MoveStyleLabel(const core::MoveStyle style) noexcept;

}
