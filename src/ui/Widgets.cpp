// Module ui.widgets (implémentation).
module;
#include <raylib.h>
import std;

module ui.widgets;

import core.config;

namespace ui {

    namespace {
        constexpr Color textShadowColor{0, 0, 0, 200};
        constexpr int textShadowOffset{3};

        constexpr int widgetFontSize{26};
        constexpr Rgba widgetColor{40, 20, 24, 235};
        constexpr Rgba hoveredWidgetColor{110, 30, 34, 245};
        constexpr Rgba widgetBorderColor{230, 190, 190, 255};
        constexpr Rgba hoveredWidgetBorderColor{250, 200, 60, 255};

        // Convertit une couleur du module en couleur raylib
        Color ToColor(const Rgba color) {
            return Color{color.r, color.g, color.b, color.a};
        }

        // Convertit un rectangle du module en rectangle raylib
        Rectangle ToRectangle(const ButtonBox& box) {
            return Rectangle{box.topLeft.x, box.topLeft.y, box.width, box.height};
        }

        // Dessine text en (x, y) avec une ombre noire décalée
        void DrawShadowed(const std::string& text, const int x, const int y, const int fontSize, const Color color) {
            DrawText(text.c_str(), x + textShadowOffset, y + textShadowOffset, fontSize, textShadowColor);
            DrawText(text.c_str(), x, y, fontSize, color);
        }
    }

    std::vector<ButtonBox> CenteredRow(const std::size_t count, const float width, const float height,
                                       const float gap, const float top) {
        const auto total = static_cast<float>(count) * width + static_cast<float>(count > 0 ? count - 1 : 0) * gap;
        const auto left = (static_cast<float>(core::windowWidth) - total) / 2.0f;
        auto boxes = std::vector<ButtonBox>{};
        for (auto index = std::size_t{0}; index < count; ++index) {
            boxes.push_back(ButtonBox{ScreenPos{left + static_cast<float>(index) * (width + gap), top}, width, height});
        }
        return boxes;
    }

    std::optional<std::size_t> ButtonIndexAt(const std::vector<ButtonBox>& boxes, const ScreenPos screen) {
        for (auto index = std::size_t{0}; index < boxes.size(); ++index) {
            if (Contains(boxes[index], screen)) {
                return index;
            }
        }
        return std::nullopt;
    }

    void DrawVeil(const Rgba color) {
        DrawRectangle(0, 0, core::windowWidth, core::windowHeight, ToColor(color));
    }

    void DrawCenteredText(const std::string_view text, const int top, const int fontSize, const Rgba color) {
        DrawTextCenteredOn(text, static_cast<float>(core::windowWidth) / 2.0f, top, fontSize, color);
    }

    void DrawTextCenteredOn(const std::string_view text, const float centerX, const int top, const int fontSize,
                            const Rgba color) {
        const auto value = std::string{text};
        const auto left = static_cast<int>(centerX - static_cast<float>(MeasureText(value.c_str(), fontSize)) / 2.0f);
        DrawShadowed(value, left, top, fontSize, ToColor(color));
    }

    void DrawBox(const ButtonBox& box, const Rgba color) {
        DrawRectangleRec(ToRectangle(box), ToColor(color));
    }

    void DrawFrame(const ButtonBox& box, const float thickness, const Rgba color) {
        DrawRectangleLinesEx(ToRectangle(box), thickness, ToColor(color));
    }

    void DrawPanel(const ButtonBox& box, const bool selected, const bool hovered) {
        // Fond selon le survol, bordure selon la sélection
        DrawBox(box, hovered ? hoveredWidgetColor : widgetColor);
        DrawFrame(box, selected ? 4.0f : 1.0f, selected ? hoveredWidgetBorderColor : widgetBorderColor);
    }

    void DrawButton(const ButtonBox& box, const std::string_view label, const bool highlighted) {
        // Fond et bordure selon le survol, puis libellé centré
        DrawBox(box, highlighted ? hoveredWidgetColor : widgetColor);
        DrawFrame(box, highlighted ? 3.0f : 1.0f, highlighted ? hoveredWidgetBorderColor : widgetBorderColor);
        const auto text = std::string{label};
        const auto textWidth = static_cast<float>(MeasureText(text.c_str(), widgetFontSize));
        DrawText(text.c_str(), static_cast<int>(box.topLeft.x + (box.width - textWidth) / 2.0f),
                 static_cast<int>(box.topLeft.y + (box.height - static_cast<float>(widgetFontSize)) / 2.0f),
                 widgetFontSize, RAYWHITE);
    }

}
