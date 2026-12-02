// Tests unitaires du module ui.upgradeMenu : textes des bonus et lignes du choix (sans fenêtre).
#include <catch2/catch_all.hpp>
#include <string>
#include <vector>

import core.skills;
import core.game;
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
