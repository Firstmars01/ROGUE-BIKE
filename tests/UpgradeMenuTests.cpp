// Tests unitaires du module ui.upgradeMenu : textes des bonus et lignes du choix (sans fenêtre).
#include <catch2/catch_all.hpp>
#include <string>
#include <vector>

import core.skills;
import core.game;
import ui.isoMath;
import ui.widgets;
import ui.upgradeMenu;

using namespace core;
using namespace ui;

TEST_CASE("BonusLabel affiche le nom et la valeur de chaque bonus, sans accents", "[upgradeMenu]") {
    REQUIRE(BonusLabel(SkillBonus::Damage) == "Degats +25%");
    REQUIRE(BonusLabel(SkillBonus::Cooldown) == "Recharge -25%");
    REQUIRE(BonusLabel(SkillBonus::Area) == "Zone +1");
    REQUIRE(BonusLabel(SkillBonus::Range) == "Portee +1");
    REQUIRE(BonusLabel(SkillBonus::Lock) == "Immobilisation -30%");
    REQUIRE(BonusLabel(SkillBonus::Burn) == "Brulure (+30% en 3 s)");
    REQUIRE(BonusLabel(SkillBonus::Stun) == "Etourdissement (+1.5 s)");
    REQUIRE(BonusLabel(SkillBonus::Knockback) == "Recul (1 case)");
    REQUIRE(BonusLabel(SkillBonus::Lifesteal) == "Vol de vie (15%)");
    for (const auto bonus : allSkillBonuses) {
        for (const auto letter : BonusLabel(bonus)) {
            REQUIRE(static_cast<unsigned char>(letter) < 128);   // police raylib : pas d'accents
        }
    }
}

TEST_CASE("OfferLines numerote les bonus proposes", "[upgradeMenu]") {
    const auto offer = UpgradeOffer{2, {SkillBonus::Area, SkillBonus::Burn, SkillBonus::Lifesteal}};
    REQUIRE(OfferLines(offer) == std::vector<std::string>{"[1] Zone +1", "[2] Brulure (+30% en 3 s)",
                                                         "[3] Vol de vie (15%)"});
}

TEST_CASE("Chaque bonus a une description courte, sans accents", "[upgradeMenu]") {
    for (const auto bonus : allSkillBonuses) {
        const auto description = BonusDescription(bonus);
        REQUIRE_FALSE(description.empty());
        for (const auto letter : description) {
            REQUIRE(static_cast<unsigned char>(letter) < 128);
        }
    }
}

TEST_CASE("Les cartes de bonus sont centrees et cliquables", "[upgradeMenu]") {
    const auto boxes = UpgradeCardBoxes(3);
    REQUIRE(boxes.size() == 3);
    REQUIRE(boxes[1].topLeft.x + boxes[1].width / 2.0f == Catch::Approx(960.0f));   // carte du milieu centrée
    const auto inSecond = ScreenPos{boxes[1].topLeft.x + 10.0f, boxes[1].topLeft.y + 10.0f};
    REQUIRE(UpgradeCardAt(3, inSecond) == std::size_t{1});
    REQUIRE_FALSE(UpgradeCardAt(3, ScreenPos{5.0f, 5.0f}).has_value());
    REQUIRE(UpgradeCardBoxes(2).size() == 2);                                       // moins de 3 bonus proposés
}
