// Tests unitaires des modules ui.widgets et ui.startMenu : placement des boutons et des cartes, clics (sans fenêtre).
#include <catch2/catch_all.hpp>

import core.pathfinding;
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

TEST_CASE("Le bouton Jouer est centre sous les cartes", "[startMenu]") {
    // 340 x 80 : x de 790 à 1130, y de 770 à 850
    REQUIRE(IsPlayButtonAt(ScreenPos{960.0f, 810.0f}));
    REQUIRE(IsPlayButtonAt(ScreenPos{790.0f, 770.0f}));
    REQUIRE_FALSE(IsPlayButtonAt(ScreenPos{960.0f, 500.0f}));    // sur une carte
    REQUIRE_FALSE(IsPlayButtonAt(ScreenPos{1130.0f, 810.0f}));
}

TEST_CASE("Les 6 cartes de personnage sont alignees sous le titre", "[startMenu]") {
    // 6 cartes de 280 x 390 espacées de 24 : x de 60 à 1860, y de 320 à 710
    REQUIRE(CharacterCardAt(ScreenPos{200.0f, 500.0f}) == 0);
    REQUIRE(CharacterCardAt(ScreenPos{504.0f, 500.0f}) == 1);
    REQUIRE(CharacterCardAt(ScreenPos{1720.0f, 700.0f}) == 5);
    REQUIRE_FALSE(CharacterCardAt(ScreenPos{352.0f, 500.0f}).has_value());   // entre deux cartes
    REQUIRE_FALSE(CharacterCardAt(ScreenPos{960.0f, 810.0f}).has_value());   // sur Jouer
    REQUIRE(CharacterPreviewCenter(0) == ScreenPos{200.0f, 400.0f});
    REQUIRE(CharacterPreviewCenter(5) == ScreenPos{1720.0f, 400.0f});
}

TEST_CASE("Chaque forme de zone a un nom affichable", "[startMenu]") {
    REQUIRE(MoveStyleLabel(core::MoveStyle::Walk) == "Marche");
    REQUIRE(MoveStyleLabel(core::MoveStyle::StraightLines) == "Lignes droites");
    REQUIRE(MoveStyleLabel(core::MoveStyle::Diagonals) == "Diagonales");
    REQUIRE(MoveStyleLabel(core::MoveStyle::Jump) == "Saut");
}
