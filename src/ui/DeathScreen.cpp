// Module ui.deathScreen (implémentation).
module;
#include <raylib.h>
import std;

module ui.deathScreen;

import core.config;

namespace ui {

    namespace {
        constexpr Color veilColor{150, 10, 10, 140};
        constexpr Color headingColor{255, 235, 235, 255};
        constexpr Color statColor{245, 245, 245, 255};
        constexpr Color shadowColor{0, 0, 0, 200};
        constexpr int headingFontSize{90};
        constexpr int statFontSize{32};
        constexpr int headingTop{230};
        constexpr int statsTop{400};
        constexpr int statLineHeight{50};
        constexpr int shadowOffset{3};

        // Boutons : centrés sous les statistiques, avec la touche qui fait le même choix
        constexpr std::array<std::string_view, 3> choiceLabels{"[Entree] Rejouer", "[R] Nouveau quartier", "[Echap] Quitter"};
        constexpr float choiceWidth{340.0f};
        constexpr float choiceHeight{70.0f};
        constexpr float choiceGap{30.0f};
        constexpr float choicesTop{720.0f};
        constexpr int choiceFontSize{26};
        constexpr Color choiceColor{40, 20, 24, 235};
        constexpr Color hoveredChoiceColor{110, 30, 34, 245};
        constexpr Color choiceBorderColor{230, 190, 190, 255};
        constexpr Color hoveredBorderColor{250, 200, 60, 255};

        // Renvoie le rectangle du bouton index (ordre de DeathChoice)
        Rectangle ChoiceRect(const std::size_t index) {
            const auto count = static_cast<float>(choiceLabels.size());
            const auto totalWidth = count * choiceWidth + (count - 1.0f) * choiceGap;
            const auto left = (static_cast<float>(core::windowWidth) - totalWidth) / 2.0f;
            return Rectangle{left + static_cast<float>(index) * (choiceWidth + choiceGap), choicesTop, choiceWidth, choiceHeight};
        }

        // Dessine le bouton index, mis en évidence si highlighted
        void DrawChoice(const std::size_t index, const bool highlighted) {
            const auto rect = ChoiceRect(index);
            DrawRectangleRec(rect, highlighted ? hoveredChoiceColor : choiceColor);
            DrawRectangleLinesEx(rect, highlighted ? 3.0f : 1.0f, highlighted ? hoveredBorderColor : choiceBorderColor);
            const auto label = std::string{choiceLabels[index]};
            const auto textWidth = static_cast<float>(MeasureText(label.c_str(), choiceFontSize));
            DrawText(label.c_str(), static_cast<int>(rect.x + (rect.width - textWidth) / 2.0f),
                     static_cast<int>(rect.y + (rect.height - static_cast<float>(choiceFontSize)) / 2.0f), choiceFontSize, RAYWHITE);
        }

        // Dessine text centré horizontalement dans le canevas, en haut à top, avec une ombre
        void DrawCenteredText(const std::string& text, const int top, const int fontSize, const Color color) {
            const auto left = (core::windowWidth - MeasureText(text.c_str(), fontSize)) / 2;
            DrawText(text.c_str(), left + shadowOffset, top + shadowOffset, fontSize, shadowColor);
            DrawText(text.c_str(), left, top, fontSize, color);
        }
    }

    std::string FormatDuration(const core::Seconds duration) {
        const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(std::max(duration, core::Seconds{0.0f}));
        const auto minutes = std::chrono::duration_cast<std::chrono::minutes>(seconds);
        if (minutes.count() == 0) {
            return std::format("{} s", seconds.count());
        }
        return std::format("{} min {:02} s", minutes.count(), (seconds - minutes).count());
    }

    std::vector<std::string> StatLines(const core::GameStats& stats) {
        return {
            std::format("Ennemis tues : {}", stats.enemiesKilled),
            std::format("Degats infliges : {}", stats.damageDealt),
            std::format("Degats recus : {}", stats.damageTaken),
            std::format("Temps survecu : {}", FormatDuration(stats.survivalTime)),
            std::format("Chef de gang : {}", stats.bossDefeated ? "vaincu" : "toujours en vie")
        };
    }

    void DrawDeathScreen(const core::GameStats& stats, const std::optional<DeathChoice> hovered) {
        DrawRectangle(0, 0, core::windowWidth, core::windowHeight, veilColor);
        DrawCenteredText("VOUS ETES MORT", headingTop, headingFontSize, headingColor);
        auto top = statsTop;
        for (const auto& line : StatLines(stats)) {
            DrawCenteredText(line, top, statFontSize, statColor);
            top += statLineHeight;
        }
        for (auto index = std::size_t{0}; index < choiceLabels.size(); ++index) {
            DrawChoice(index, hovered && static_cast<std::size_t>(*hovered) == index);
        }
    }

    std::optional<DeathChoice> DeathButtonAt(const ScreenPos screen) {
        for (auto index = std::size_t{0}; index < choiceLabels.size(); ++index) {
            if (CheckCollisionPointRec(Vector2{screen.x, screen.y}, ChoiceRect(index))) {
                return static_cast<DeathChoice>(index);
            }
        }
        return std::nullopt;
    }

}
