// Tests unitaires des modules ui.widgets et ui.startMenu : placement des boutons et clics (sans fenêtre).
#include <catch2/catch_all.hpp>

import ui.isoMath;
import ui.widgets;
import ui.startMenu;

using namespace ui;

TEST_CASE("Contains inclut les bords gauche et haut, pas les bords droit et bas", "[widgets]") {
    constexpr auto box = ButtonBox{ScreenPos{10.0f, 20.0f}, 100.0f, 50.0f};
    STATIC_REQUIRE(Contains(box, ScreenPos{10.0f, 20.0f}));
    STATIC_REQUIRE(Contains(box, ScreenPos{109.0f, 69.0f}));
    STATIC_REQUIRE_FALSE(Contains(box, ScreenPos{110.0f, 40.0f}));
    STATIC_REQUIRE_FALSE(Contains(box, ScreenPos{50.0f, 70.0f}));
    STATIC_REQUIRE_FALSE(Contains(box, ScreenPos{9.0f, 40.0f}));
}

TEST_CASE("CenteredRow centre les boutons dans le canevas de 1920 px", "[widgets]") {
    const auto boxes = CenteredRow(3, 340.0f, 70.0f, 30.0f, 720.0f);   // largeur totale 1080
    REQUIRE(boxes.size() == 3);
    REQUIRE(boxes[0].topLeft == ScreenPos{420.0f, 720.0f});
    REQUIRE(boxes[1].topLeft == ScreenPos{790.0f, 720.0f});
    REQUIRE(boxes[2].topLeft == ScreenPos{1160.0f, 720.0f});
    REQUIRE(CenteredRow(1, 340.0f, 80.0f, 0.0f, 620.0f)[0].topLeft == ScreenPos{790.0f, 620.0f});
    REQUIRE(CenteredRow(0, 340.0f, 80.0f, 30.0f, 620.0f).empty());
}

TEST_CASE("ButtonIndexAt renvoie le bouton sous le point", "[widgets]") {
    const auto boxes = CenteredRow(2, 100.0f, 50.0f, 20.0f, 0.0f);   // x 850..950 et 970..1070
    REQUIRE(ButtonIndexAt(boxes, ScreenPos{900.0f, 25.0f}) == 0);
    REQUIRE(ButtonIndexAt(boxes, ScreenPos{1000.0f, 25.0f}) == 1);
    REQUIRE_FALSE(ButtonIndexAt(boxes, ScreenPos{960.0f, 25.0f}).has_value());
}

TEST_CASE("Le bouton Jouer est centre sous le titre", "[startMenu]") {
    // 340 x 80 : x de 790 à 1130, y de 620 à 700
    REQUIRE(IsPlayButtonAt(ScreenPos{960.0f, 660.0f}));
    REQUIRE(IsPlayButtonAt(ScreenPos{790.0f, 620.0f}));
    REQUIRE_FALSE(IsPlayButtonAt(ScreenPos{960.0f, 350.0f}));    // sur le titre
    REQUIRE_FALSE(IsPlayButtonAt(ScreenPos{1130.0f, 660.0f}));
}
