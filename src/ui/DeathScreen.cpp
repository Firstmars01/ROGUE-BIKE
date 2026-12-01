// Module ui.deathScreen (implémentation).
module;
import std;

module ui.deathScreen;

import ui.widgets;

namespace ui {

    namespace {
        constexpr Rgba deathVeilColor{150, 10, 10, 140};
        constexpr Rgba deathHeadingColor{255, 235, 235, 255};
        constexpr Rgba statColor{245, 245, 245, 255};
        constexpr int deathHeadingFontSize{90};
        constexpr int statFontSize{32};
        constexpr int deathHeadingTop{200};
        constexpr int statsTop{360};
        constexpr int statLineHeight{50};

        // Boutons : centrés sous les statistiques, avec la touche qui fait le même choix (ordre de DeathChoice)
        constexpr std::array<std::string_view, 4> choiceLabels{"[Entree] Rejouer", "[R] Nouveau quartier", "[M] Menu",
                                                               "[Echap] Quitter"};
        constexpr float choiceWidth{340.0f};
        constexpr float choiceHeight{70.0f};
        constexpr float choiceGap{30.0f};
        constexpr float choicesTop{720.0f};

        // Renvoie les rectangles des boutons (ordre de DeathChoice)
        std::vector<ButtonBox> ChoiceBoxes() {
            return CenteredRow(choiceLabels.size(), choiceWidth, choiceHeight, choiceGap, choicesTop);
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
            std::format("Civils tues : {}", stats.civiliansKilled),
            std::format("Degats infliges : {}", stats.damageDealt),
            std::format("Degats recus : {}", stats.damageTaken),
            std::format("Temps survecu : {}", FormatDuration(stats.survivalTime)),
            std::format("Chef de gang : {}", stats.bossDefeated ? "vaincu" : "toujours en vie")
        };
    }

    void DrawDeathScreen(const core::GameStats& stats, const std::optional<DeathChoice> hovered) {
        DrawVeil(deathVeilColor);
        DrawCenteredText("VOUS ETES MORT", deathHeadingTop, deathHeadingFontSize, deathHeadingColor);
        auto top = statsTop;
        for (const auto& line : StatLines(stats)) {
            DrawCenteredText(line, top, statFontSize, statColor);
            top += statLineHeight;
        }
        const auto boxes = ChoiceBoxes();
        for (auto index = std::size_t{0}; index < boxes.size(); ++index) {
            DrawButton(boxes[index], choiceLabels[index], hovered && static_cast<std::size_t>(*hovered) == index);
        }
    }

    std::optional<DeathChoice> DeathButtonAt(const ScreenPos screen) {
        const auto index = ButtonIndexAt(ChoiceBoxes(), screen);
        return index ? std::optional{static_cast<DeathChoice>(*index)} : std::nullopt;
    }

}
