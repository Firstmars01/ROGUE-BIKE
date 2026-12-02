// Module ui.startMenu (implémentation).
module;
import std;

module ui.startMenu;

import core.characters;
import ui.widgets;

namespace ui {

    namespace {
        constexpr Rgba menuVeilColor{10, 8, 14, 185};
        constexpr Rgba menuTitleColor{250, 200, 60, 255};
        constexpr Rgba menuSubtitleColor{235, 235, 240, 255};
        constexpr Rgba cardTitleColor{250, 200, 60, 255};
        constexpr Rgba cardTextColor{225, 225, 230, 255};
        constexpr int menuTitleFontSize{100};
        constexpr int menuSubtitleFontSize{30};
        constexpr int menuTitleTop{90};
        constexpr int menuSubtitleTop{205};
        constexpr int menuPromptTop{265};

        // Cartes des personnages : une rangée centrée sous le titre
        constexpr float cardWidth{280.0f};
        constexpr float cardHeight{390.0f};
        constexpr float cardGap{24.0f};
        constexpr float cardsTop{320.0f};
        constexpr float previewTop{80.0f};       // Centre de l'aperçu sous le haut de la carte
        constexpr int cardNameTop{160};          // Positions des lignes sous le haut de la carte
        constexpr int cardStatsTop{205};
        constexpr int cardAttacksTop{280};
        constexpr int cardLineHeight{28};
        constexpr int cardNameFontSize{26};
        constexpr int cardTextFontSize{20};
        constexpr int cardAttackFontSize{18};
        constexpr Rgba cardRankColor{250, 200, 60, 255};

        // Boutons Jouer et Quitter, centrés sous les cartes (ordre de StartChoice)
        constexpr std::array<std::string_view, 2> startLabels{"Jouer", "Quitter"};
        constexpr float startButtonWidth{340.0f};
        constexpr float startButtonHeight{80.0f};
        constexpr float startButtonGap{30.0f};
        constexpr float startButtonsTop{770.0f};

        // Renvoie les rectangles des cartes (ordre de core::allCharacters)
        std::vector<ButtonBox> CardBoxes() {
            return CenteredRow(core::allCharacters.size(), cardWidth, cardHeight, cardGap, cardsTop);
        }

        // Renvoie les rectangles des boutons (ordre de StartChoice)
        std::vector<ButtonBox> StartBoxes() {
            return CenteredRow(startLabels.size(), startButtonWidth, startButtonHeight, startButtonGap, startButtonsTop);
        }

        // Dessine le texte de la carte box pour player : nom, vitesse, zone, ses attaques, puis les seuils des rangs
        void DrawCardText(const ButtonBox& box, const core::Player& player) {
            const auto centerX = box.topLeft.x + box.width / 2.0f;
            const auto top = static_cast<int>(box.topLeft.y);
            DrawTextCenteredOn(player.GetName(), centerX, top + cardNameTop, cardNameFontSize, cardTitleColor);
            DrawTextCenteredOn(std::format("Vitesse : {}", player.GetSpeed()), centerX, top + cardStatsTop,
                               cardTextFontSize, cardTextColor);
            DrawTextCenteredOn(std::format("Zone : {}", MoveStyleLabel(player.GetMoveStyle())), centerX,
                               top + cardStatsTop + cardLineHeight, cardTextFontSize, cardTextColor);
            auto line = top + cardAttacksTop;
            for (const auto& attack : player.GetAttacks()) {
                DrawTextCenteredOn(std::format("{} : {}", attack.name, attack.damage), centerX, line,
                                   cardAttackFontSize, cardTextColor);
                line += cardLineHeight;
            }
            // Seuils de progression des attaques, sous la dernière attaque
            DrawTextCenteredOn(RankThresholdsLabel(), centerX, line, cardAttackFontSize, cardRankColor);
        }
    }

    void DrawStartMenu(const std::vector<std::unique_ptr<core::Player>>& roster, const std::size_t selected,
                       const std::optional<std::size_t> hoveredCard, const std::optional<StartChoice> hoveredButton) {
        DrawVeil(menuVeilColor);
        DrawCenteredText("ROGUE BIKE", menuTitleTop, menuTitleFontSize, menuTitleColor);
        DrawCenteredText("Survivre au quartier", menuSubtitleTop, menuSubtitleFontSize, menuSubtitleColor);
        DrawCenteredText("Choisis ton personnage", menuPromptTop, menuSubtitleFontSize, menuSubtitleColor);

        const auto boxes = CardBoxes();
        for (auto index = std::size_t{0}; index < boxes.size() && index < roster.size(); ++index) {
            DrawPanel(boxes[index], index == selected, hoveredCard == index);
            DrawCardText(boxes[index], *roster[index]);
        }
        DrawChoiceButtons(StartBoxes(), startLabels, hoveredButton);
    }

    std::optional<std::size_t> CharacterCardAt(const ScreenPos screen) {
        return ButtonIndexAt(CardBoxes(), screen);
    }

    ScreenPos CharacterPreviewCenter(const std::size_t index) {
        const auto box = CardBoxes().at(index);
        return ScreenPos{box.topLeft.x + box.width / 2.0f, box.topLeft.y + previewTop};
    }

    std::optional<StartChoice> StartButtonAt(const ScreenPos screen) {
        return ChoiceAt<StartChoice>(StartBoxes(), screen);
    }

    std::string RankThresholdsLabel() {
        auto label = std::string{"Rangs :"};
        for (auto index = std::size_t{0}; index < core::rankThresholds.size(); ++index) {
            label += std::format("{}{}", index == 0 ? " " : "/", core::rankThresholds[index]);
        }
        return label;
    }

    std::string_view MoveStyleLabel(const core::MoveStyle style) noexcept {
        switch (style) {
            case core::MoveStyle::StraightLines:
                return "Lignes droites";
            case core::MoveStyle::Diagonals:
                return "Diagonales";
            case core::MoveStyle::Jump:
                return "Saut";
            case core::MoveStyle::Walk:
                break;
        }
        return "Marche";
    }

}
