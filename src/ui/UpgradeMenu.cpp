// Module ui.upgradeMenu (implémentation).
module;
import std;

module ui.upgradeMenu;

namespace ui {

    namespace {
        constexpr Rgba upgradeVeilColor{10, 8, 14, 185};
        constexpr Rgba upgradeTitleColor{250, 200, 60, 255};
        constexpr Rgba upgradeTextColor{240, 240, 245, 255};
        constexpr Rgba upgradeHintColor{180, 175, 190, 255};
        constexpr int upgradeTitleFontSize{80};
        constexpr int upgradeSubtitleFontSize{34};
        constexpr int upgradeTitleTop{200};
        constexpr int upgradeSubtitleTop{320};

        // Cartes des bonus : une rangée centrée sous le titre
        constexpr float cardWidth{400.0f};
        constexpr float cardHeight{230.0f};
        constexpr float cardGap{40.0f};
        constexpr float cardsTop{430.0f};
        constexpr int cardTitleTop{45};          // Positions des lignes sous le haut de la carte
        constexpr int cardDescriptionTop{115};
        constexpr int cardHintTop{175};
        constexpr int cardTitleFontSize{24};
        constexpr int cardDescriptionFontSize{22};
        constexpr int cardHintFontSize{18};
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

    std::string_view BonusDescription(const core::SkillBonus bonus) noexcept {
        switch (bonus) {
            case core::SkillBonus::Damage:
                return "Plus de degats par coup";
            case core::SkillBonus::Cooldown:
                return "Attaque plus souvent";
            case core::SkillBonus::Area:
                return "Touche plus de cases";
            case core::SkillBonus::Range:
                return "Vise plus loin";
            case core::SkillBonus::Lock:
                return "Moins longtemps immobile";
            case core::SkillBonus::Burn:
                return "Les ennemis brulent";
            case core::SkillBonus::Stun:
                return "Retarde leur frappe";
            case core::SkillBonus::Knockback:
                return "Repousse l'ennemi";
            case core::SkillBonus::Lifesteal:
                return "Rend des PV au joueur";
        }
        return "";
    }

    std::vector<std::string> OfferLines(const core::UpgradeOffer& offer) {
        auto lines = std::vector<std::string>{};
        for (auto index = std::size_t{0}; index < offer.bonuses.size(); ++index) {
            lines.push_back(std::format("[{}] {}", index + 1, BonusLabel(offer.bonuses[index])));
        }
        return lines;
    }

    std::vector<ButtonBox> UpgradeCardBoxes(const std::size_t count) {
        return CenteredRow(count, cardWidth, cardHeight, cardGap, cardsTop);
    }

    std::optional<std::size_t> UpgradeCardAt(const std::size_t count, const ScreenPos screen) {
        return ButtonIndexAt(UpgradeCardBoxes(count), screen);
    }

    void DrawUpgradeMenu(const core::UpgradeOffer& offer, const std::string_view attackName, const int rank,
                         const std::optional<std::size_t> hovered) {
        DrawVeil(upgradeVeilColor);
        DrawCenteredText("NOUVEAU RANG", upgradeTitleTop, upgradeTitleFontSize, upgradeTitleColor);
        DrawCenteredText(std::format("{} : rang {} - choisis un bonus", attackName, rank), upgradeSubtitleTop,
                         upgradeSubtitleFontSize, upgradeTextColor);

        // Une carte par bonus : titre avec sa touche, description, rappel du choix
        const auto titles = OfferLines(offer);
        const auto boxes = UpgradeCardBoxes(offer.bonuses.size());
        for (auto index = std::size_t{0}; index < boxes.size(); ++index) {
            const auto& box = boxes[index];
            const auto centerX = box.topLeft.x + box.width / 2.0f;
            const auto top = static_cast<int>(box.topLeft.y);
            DrawPanel(box, hovered == index, hovered == index);
            DrawTextCenteredOn(titles[index], centerX, top + cardTitleTop, cardTitleFontSize, upgradeTitleColor);
            DrawTextCenteredOn(BonusDescription(offer.bonuses[index]), centerX, top + cardDescriptionTop,
                               cardDescriptionFontSize, upgradeTextColor);
            DrawTextCenteredOn(std::format("Clic ou touche {}", index + 1), centerX, top + cardHintTop,
                               cardHintFontSize, upgradeHintColor);
        }
    }

}
