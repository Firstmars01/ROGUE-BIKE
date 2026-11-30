// Module ui.startMenu (implémentation).
module;
import std;

module ui.startMenu;

import ui.widgets;

namespace ui {

    namespace {
        constexpr Rgba menuVeilColor{10, 8, 14, 170};
        constexpr Rgba menuTitleColor{250, 200, 60, 255};
        constexpr Rgba menuSubtitleColor{235, 235, 240, 255};
        constexpr int menuTitleFontSize{120};
        constexpr int menuSubtitleFontSize{36};
        constexpr int menuTitleTop{300};
        constexpr int menuSubtitleTop{450};

        constexpr std::string_view playLabel{"Jouer"};
        constexpr float playWidth{340.0f};
        constexpr float playHeight{80.0f};
        constexpr float playTop{620.0f};

        // Renvoie le rectangle du bouton Jouer (seul bouton, centré)
        ButtonBox PlayBox() {
            return CenteredRow(1, playWidth, playHeight, 0.0f, playTop).front();
        }
    }

    void DrawStartMenu(const bool playHovered) {
        DrawVeil(menuVeilColor);
        DrawCenteredText("ROGUE BIKE", menuTitleTop, menuTitleFontSize, menuTitleColor);
        DrawCenteredText("Survivre au quartier", menuSubtitleTop, menuSubtitleFontSize, menuSubtitleColor);
        DrawButton(PlayBox(), playLabel, playHovered);
    }

    bool IsPlayButtonAt(const ScreenPos screen) {
        return Contains(PlayBox(), screen);
    }

}
