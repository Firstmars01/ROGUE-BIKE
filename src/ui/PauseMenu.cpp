// Module ui.pauseMenu (implémentation).
module;
import std;

module ui.pauseMenu;

import ui.widgets;

namespace ui {

    namespace {
        constexpr Rgba pauseVeilColor{10, 8, 14, 170};
        constexpr Rgba pauseTitleColor{250, 200, 60, 255};
        constexpr int pauseTitleFontSize{100};
        constexpr int pauseTitleTop{330};

        // Boutons centrés sous le titre (ordre de PauseChoice)
        constexpr std::array<std::string_view, 3> pauseLabels{"[Echap] Continuer", "Menu", "Quitter"};
        constexpr float pauseButtonWidth{340.0f};
        constexpr float pauseButtonHeight{70.0f};
        constexpr float pauseButtonGap{30.0f};
        constexpr float pauseButtonsTop{520.0f};

        // Renvoie les rectangles des boutons (ordre de PauseChoice)
        std::vector<ButtonBox> PauseBoxes() {
            return CenteredRow(pauseLabels.size(), pauseButtonWidth, pauseButtonHeight, pauseButtonGap, pauseButtonsTop);
        }
    }

    void DrawPauseMenu(const std::optional<PauseChoice> hovered) {
        DrawVeil(pauseVeilColor);
        DrawCenteredText("PAUSE", pauseTitleTop, pauseTitleFontSize, pauseTitleColor);
        const auto boxes = PauseBoxes();
        for (auto index = std::size_t{0}; index < boxes.size(); ++index) {
            DrawButton(boxes[index], pauseLabels[index], hovered && static_cast<std::size_t>(*hovered) == index);
        }
    }

    std::optional<PauseChoice> PauseButtonAt(const ScreenPos screen) {
        const auto index = ButtonIndexAt(PauseBoxes(), screen);
        return index ? std::optional{static_cast<PauseChoice>(*index)} : std::nullopt;
    }

}
