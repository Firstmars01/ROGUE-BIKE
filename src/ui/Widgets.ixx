// Module ui.widgets (interface) : éléments communs aux écrans plein canevas (menu de démarrage, écran de mort) :
// voile, texte centré avec ombre, rangée de boutons, panneaux (cartes du menu). raylib reste cachée dans Widgets.cpp.
// Implémentation : Widgets.cpp
module;
import std;

export module ui.widgets;

import ui.isoMath;

export namespace ui {

    // Couleur RGBA (évite d'exposer le type Color de raylib)
    struct Rgba {
        std::uint8_t r;
        std::uint8_t g;
        std::uint8_t b;
        std::uint8_t a;
    };

    // Rectangle d'un bouton dans le canevas (coin en haut à gauche et taille, en pixels)
    struct ButtonBox {
        ScreenPos topLeft;
        float width;
        float height;
    };

    // Indique si le point screen est dans box (bords gauche et haut compris, droit et bas exclus)
    constexpr bool Contains(const ButtonBox& box, const ScreenPos screen) noexcept {
        return screen.x >= box.topLeft.x && screen.x < box.topLeft.x + box.width
               && screen.y >= box.topLeft.y && screen.y < box.topLeft.y + box.height;
    }

    // Renvoie count boutons width x height espacés de gap, centrés horizontalement dans le canevas, en haut à top
    std::vector<ButtonBox> CenteredRow(const std::size_t count, const float width, const float height,
                                       const float gap, const float top);

    // Renvoie l'index du bouton de boxes qui contient screen, ou std::nullopt
    std::optional<std::size_t> ButtonIndexAt(const std::vector<ButtonBox>& boxes, const ScreenPos screen);

    // Couvre tout le canevas de color (semi-transparente pour laisser voir la carte)
    void DrawVeil(const Rgba color);

    // Dessine text centré horizontalement dans le canevas, en haut à top, avec une ombre noire
    // (sans accents : police raylib par défaut)
    void DrawCenteredText(const std::string_view text, const int top, const int fontSize, const Rgba color);

    // Dessine text centré horizontalement sur centerX, en haut à top, avec une ombre noire
    void DrawTextCenteredOn(const std::string_view text, const float centerX, const int top, const int fontSize,
                            const Rgba color);

    // Dessine un panneau (fond et bordure) ; selected : bordure jaune épaisse ; hovered : fond plus clair
    void DrawPanel(const ButtonBox& box, const bool selected, const bool hovered);

    // Dessine un bouton avec label centré ; highlighted : bouton survolé (fond plus clair, bordure jaune)
    void DrawButton(const ButtonBox& box, const std::string_view label, const bool highlighted);

}
