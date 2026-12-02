// Module ui.hud (implémentation).
module;
#include <cassert>
#include <raylib.h>
import std;

module ui.hud;

import core.config;
import core.attacks;

namespace ui {

    namespace {
        constexpr float buttonWidth{260.0f};
        constexpr float buttonHeight{70.0f};
        constexpr float buttonGap{20.0f};
        constexpr float bottomMargin{25.0f};
        constexpr float buttonsTop{static_cast<float>(core::windowHeight) - bottomMargin - buttonHeight};
        constexpr int titleFontSize{20};
        constexpr int detailFontSize{16};
        constexpr Rgba buttonColor{40, 36, 48, 230};
        constexpr Rgba cooldownColor{10, 10, 14, 170};
        constexpr Rgba borderColor{110, 105, 120, 255};
        constexpr Rgba selectedBorderColor{250, 200, 60, 255};
        constexpr Color readyTextColor{120, 220, 120, 255};
        constexpr Color rankTextColor{250, 200, 60, 255};
        constexpr Rgba flashColor{90, 70, 30, 240};             // Fond du bouton qui clignote (nouveau rang)
        constexpr Rgba flashBorderColor{255, 215, 70, 255};
        constexpr Rgba progressBackColor{15, 12, 20, 220};
        constexpr Rgba progressColor{250, 200, 60, 255};

        // Barre de progression dans le bas du bouton
        constexpr float progressMargin{12.0f};
        constexpr float progressBottom{5.0f};    // Espace sous la barre (sous la ligne de détail)
        constexpr float progressHeight{5.0f};

        // Bouton Descendre, centré juste au-dessus de la barre d'attaques
        constexpr float descendWidth{360.0f};
        constexpr float descendHeight{70.0f};
        constexpr float descendGap{25.0f};       // Espace entre le bouton et la barre d'attaques

        // Renvoie le rectangle du bouton Descendre
        ButtonBox DescendBox() {
            return CenteredRow(1, descendWidth, descendHeight, 0.0f, buttonsTop - descendGap - descendHeight).front();
        }

        // Renvoie les rectangles des boutons d'attaque, centrés en bas du canevas
        std::vector<ButtonBox> AttackBoxes() {
            return CenteredRow(core::Player::attackCount, buttonWidth, buttonHeight, buttonGap, buttonsTop);
        }

        // Renvoie la partie basse de box, de hauteur ratio (0 à 1) fois la sienne (voile de cooldown)
        ButtonBox LowerPart(const ButtonBox& box, const float ratio) {
            const auto height = box.height * ratio;
            return ButtonBox{ScreenPos{box.topLeft.x, box.topLeft.y + box.height - height}, box.width, height};
        }

        // Dessine la barre de progression de skill dans le bas de box : fond, puis remplissage
        void DrawProgress(const ButtonBox& box, const core::SkillProgress& skill) {
            DrawBox(ProgressBarBox(box, 1.0f), progressBackColor);
            DrawBox(ProgressBarBox(box, skill.RankProgress()), progressColor);
        }
    }

    std::string RankLabel(const core::SkillProgress& skill) {
        return std::format("Rang {}/{}", skill.GetRank(), core::maxSkillRank);
    }

    ButtonBox ProgressBarBox(const ButtonBox& button, const float ratio) noexcept {
        const auto fullWidth = std::max(0.0f, button.width - 2.0f * progressMargin);
        return ButtonBox{
            ScreenPos{button.topLeft.x + progressMargin, button.topLeft.y + button.height - progressBottom - progressHeight},
            fullWidth * std::clamp(ratio, 0.0f, 1.0f),
            progressHeight
        };
    }

    void DrawAttackBar(const core::Player& player, const std::optional<std::size_t> selected, const Effects& effects) {
        const auto boxes = AttackBoxes();
        for (auto index = std::size_t{0}; index < boxes.size(); ++index) {
            // Attaque améliorée : dégâts et recharge affichés sont ceux réellement utilisés
            const auto effective = player.GetEffectiveAttack(index);
            if (!effective) {
                continue;
            }
            const auto& attack = *effective;
            const auto& box = boxes[index];
            const auto flashing = effects.IsAttackFlashing(index);
            DrawBox(box, flashing ? flashColor : buttonColor);

            // Voile de cooldown : sa hauteur suit le temps restant (contrat : cooldown > 0)
            assert(attack.cooldown > core::Seconds{0.0f});
            const auto remaining = player.AttackCooldownRemaining(index);
            // Borné à 1 : un bonus de recharge choisi pendant un cooldown le rend plus court que le temps restant
            DrawBox(LowerPart(box, std::clamp(remaining / attack.cooldown, 0.0f, 1.0f)), cooldownColor);

            // Bordure : dorée et épaisse pendant le clignotement, jaune si l'attaque est choisie
            const auto isSelected = selected == index;
            if (flashing) {
                DrawFrame(box, 4.0f, flashBorderColor);
            } else {
                DrawFrame(box, isSelected ? 3.0f : 1.0f, isSelected ? selectedBorderColor : borderColor);
            }

            // Texte sans accents : police raylib par défaut
            const auto left = static_cast<int>(box.topLeft.x) + 12;
            const auto top = static_cast<int>(box.topLeft.y);
            const auto title = std::format("[{}] {}", index + 1, attack.name);
            DrawText(title.c_str(), left, top + 10, titleFontSize, RAYWHITE);
            const auto ready = player.CanUseAttack(index);
            const auto detail = ready ? std::format("Pret  -  {} degats", attack.damage)
                                      : std::format("{:.1f} s", remaining.count());
            DrawText(detail.c_str(), left, top + 42, detailFontSize, ready ? readyTextColor : LIGHTGRAY);

            // Rang à droite de la ligne de détail, barre de progression en bas du bouton
            const auto& skill = player.GetSkills()[index];
            const auto rank = RankLabel(skill);
            const auto rankLeft = static_cast<int>(box.topLeft.x + box.width) - 12 - MeasureText(rank.c_str(), detailFontSize);
            DrawText(rank.c_str(), rankLeft, top + 42, detailFontSize, rankTextColor);
            DrawProgress(box, skill);
        }
    }

    std::optional<std::size_t> AttackButtonAt(const ScreenPos screen) {
        return ButtonIndexAt(AttackBoxes(), screen);
    }

    void DrawDescendButton(const int nextLevel, const bool hovered) {
        DrawButton(DescendBox(), std::format("Descendre (etage {})", nextLevel), hovered);
    }

    bool IsDescendButtonAt(const ScreenPos screen) {
        return Contains(DescendBox(), screen);
    }

}
