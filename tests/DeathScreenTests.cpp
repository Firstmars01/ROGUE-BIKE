// Tests unitaires du module ui.deathScreen : textes et boutons de l'écran de mort (sans fenêtre).
#include <catch2/catch_all.hpp>
#include <string>
#include <vector>

import core.attacks;
import core.game;
import ui.isoMath;
import ui.deathScreen;

using namespace core;
using namespace ui;

TEST_CASE("FormatDuration affiche les secondes, puis les minutes", "[deathScreen]") {
    REQUIRE(FormatDuration(Seconds{0.0f}) == "0 s");
    REQUIRE(FormatDuration(Seconds{42.9f}) == "42 s");
    REQUIRE(FormatDuration(Seconds{60.0f}) == "1 min 00 s");
    REQUIRE(FormatDuration(Seconds{125.5f}) == "2 min 05 s");
    REQUIRE(FormatDuration(Seconds{-3.0f}) == "0 s");
}

TEST_CASE("StatLines affiche toutes les statistiques", "[deathScreen]") {
    const auto lines = StatLines(GameStats{3, 150, 100, Seconds{83.0f}, false, 2});
    REQUIRE(lines == std::vector<std::string>{
        "Ennemis tues : 3",
        "Civils tues : 2",
        "Degats infliges : 150",
        "Degats recus : 100",
        "Temps survecu : 1 min 23 s",
        "Chef de gang : toujours en vie"
    });
    REQUIRE(StatLines(GameStats{0, 0, 0, Seconds{0.0f}, true, 0}).back() == "Chef de gang : vaincu");
}

TEST_CASE("DeathButtonAt trouve les 4 boutons centres sous les statistiques", "[deathScreen]") {
    // 4 boutons de 340 x 70 espacés de 30 : x de 235 à 1685, y de 720 à 790
    REQUIRE(DeathButtonAt(ScreenPos{405.0f, 755.0f}) == DeathChoice::Replay);
    REQUIRE(DeathButtonAt(ScreenPos{775.0f, 755.0f}) == DeathChoice::NewDistrict);
    REQUIRE(DeathButtonAt(ScreenPos{1145.0f, 755.0f}) == DeathChoice::Menu);
    REQUIRE(DeathButtonAt(ScreenPos{1515.0f, 755.0f}) == DeathChoice::Quit);
    REQUIRE_FALSE(DeathButtonAt(ScreenPos{590.0f, 755.0f}).has_value());   // entre deux boutons
    REQUIRE_FALSE(DeathButtonAt(ScreenPos{960.0f, 500.0f}).has_value());   // sur les statistiques
}
