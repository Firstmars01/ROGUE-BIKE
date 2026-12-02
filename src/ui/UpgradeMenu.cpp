// Module ui.upgradeMenu (implémentation).
module;
import std;

module ui.upgradeMenu;

import ui.widgets;

namespace ui {

    namespace {
        constexpr Rgba upgradeVeilColor{10, 8, 14, 185};
        constexpr Rgba upgradeTitleColor{250, 200, 60, 255};
        constexpr Rgba upgradeTextColor{240, 240, 245, 255};
        constexpr int upgradeTitleFontSize{80};
        constexpr int upgradeSubtitleFontSize{34};
        constexpr int upgradeLineFontSize{32};
        constexpr int upgradeTitleTop{260};
        constexpr int upgradeSubtitleTop{380};
        constexpr int upgradeLinesTop{480};
        constexpr int upgradeLineHeight{60};
    }

    std::string BonusLabel(const core::SkillBonus bonus) {
        switch (bonus) {
            case core::SkillBonus::Damage:
                return std::format("Degats +{}%", core::damageBonusPercent);
            case core::SkillBonus::Cooldown:
                return std::format("Recharge -{}%", core::cooldownBonusPercent);
            case core::SkillBonus::Area:
                return "Zone +1";
            case core::SkillBonus::Range:
                return "Portee +1";
            case core::SkillBonus::Lock:
                return std::format("Immobilisation -{}%", core::lockBonusPercent);
            case core::SkillBonus::Burn:
                return std::format("Brulure (+{}% en {:.0f} s)", core::burnPercent, core::burnDuration.count());
            case core::SkillBonus::Stun:
                return std::format("Etourdissement (+{:.1f} s)", core::stunDelay.count());
            case core::SkillBonus::Knockback:
                return "Recul (1 case)";
            case core::SkillBonus::Lifesteal:
                return std::format("Vol de vie ({}%)", core::lifestealPercent);
        }
        return "?";
    }

    std::vector<std::string> OfferLines(const core::UpgradeOffer& offer) {
        auto lines = std::vector<std::string>{};
        for (auto index = std::size_t{0}; index < offer.bonuses.size(); ++index) {
            lines.push_back(std::format("[{}] {}", index + 1, BonusLabel(offer.bonuses[index])));
        }
        return lines;
    }

    void DrawUpgradeMenu(const core::UpgradeOffer& offer, const std::string_view attackName) {
        DrawVeil(upgradeVeilColor);
        DrawCenteredText("NOUVEAU RANG", upgradeTitleTop, upgradeTitleFontSize, upgradeTitleColor);
        DrawCenteredText(std::format("{} : choisis un bonus", attackName), upgradeSubtitleTop,
                         upgradeSubtitleFontSize, upgradeTextColor);
        auto top = upgradeLinesTop;
        for (const auto& line : OfferLines(offer)) {
            DrawCenteredText(line, top, upgradeLineFontSize, upgradeTextColor);
            top += upgradeLineHeight;
        }
    }

}
