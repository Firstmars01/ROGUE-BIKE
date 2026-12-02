// Tests unitaires du module ui.hud : rang et barre de progression des boutons d'attaque (calculs sans dessin).
#include <catch2/catch_all.hpp>

import core.skills;
import ui.isoMath;
import ui.widgets;
import ui.hud;

using namespace core;
using namespace ui;

TEST_CASE("RankLabel affiche le rang sur le rang maximal", "[hud][skills]") {
    auto skill = SkillProgress{};
    REQUIRE(RankLabel(skill) == "Rang 0/3");
    skill.AddDamage(300);
    REQUIRE(RankLabel(skill) == "Rang 2/3");
}

TEST_CASE("ProgressBarBox remplit le bas du bouton selon l'avancement", "[hud][skills]") {
    const auto button = ButtonBox{ScreenPos{100.0f, 500.0f}, 260.0f, 70.0f};
    const auto full = ProgressBarBox(button, 1.0f);
    const auto half = ProgressBarBox(button, 0.5f);

    // Dans le bouton, en bas, avec une marge de chaque côté
    REQUIRE(full.topLeft.x > button.topLeft.x);
    REQUIRE(full.topLeft.x + full.width < button.topLeft.x + button.width);
    REQUIRE(full.topLeft.y + full.height < button.topLeft.y + button.height);
    REQUIRE(full.topLeft.y > button.topLeft.y + button.height / 2.0f);
    REQUIRE(half.width == Catch::Approx(full.width / 2.0f));
    REQUIRE(half.topLeft == full.topLeft);

    // Avancement borné
    REQUIRE(ProgressBarBox(button, 2.0f).width == Catch::Approx(full.width));
    REQUIRE(ProgressBarBox(button, -1.0f).width == Catch::Approx(0.0f));
}
