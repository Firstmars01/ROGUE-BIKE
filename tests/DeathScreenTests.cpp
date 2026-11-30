// Tests unitaires du module ui.deathScreen : textes de l'écran de mort (sans appel raylib).
#include <catch2/catch_all.hpp>
#include <string>
#include <vector>

import core.attacks;
import core.game;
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
    const auto lines = StatLines(GameStats{3, 150, 100, Seconds{83.0f}, false});
    REQUIRE(lines == std::vector<std::string>{
        "Ennemis tues : 3",
        "Degats infliges : 150",
        "Degats recus : 100",
        "Temps survecu : 1 min 23 s",
        "Chef de gang : toujours en vie"
    });
    REQUIRE(StatLines(GameStats{0, 0, 0, Seconds{0.0f}, true}).back() == "Chef de gang : vaincu");
}
