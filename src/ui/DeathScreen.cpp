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

    void DrawDeathScreen(const core::GameStats& stats) {
        DrawRectangle(0, 0, core::windowWidth, core::windowHeight, veilColor);
        DrawCenteredText("VOUS ETES MORT", headingTop, headingFontSize, headingColor);
        auto top = statsTop;
        for (const auto& line : StatLines(stats)) {
            DrawCenteredText(line, top, statFontSize, statColor);
            top += statLineHeight;
        }
    }

}
