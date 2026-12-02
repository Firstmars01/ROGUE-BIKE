// Module ui.hud (implémentation).
module;
#include <cassert>
#include <raylib.h>
import std;

module ui.hud;

import core.config;
import core.attacks;
import ui.widgets;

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
    }

    void DrawAttackBar(const core::Player& player, const std::optional<std::size_t> selected) {
        const auto boxes = AttackBoxes();
        for (auto index = std::size_t{0}; index < boxes.size(); ++index) {
            // Attaque améliorée : dégâts et recharge affichés sont ceux réellement utilisés
            const auto effective = player.GetEffectiveAttack(index);
            if (!effective) {
                continue;
            }
            const auto& attack = *effective;
            const auto& box = boxes[index];
            DrawBox(box, buttonColor);

            // Voile de cooldown : sa hauteur suit le temps restant (contrat : cooldown > 0)
            assert(attack.cooldown > core::Seconds{0.0f});
            const auto remaining = player.AttackCooldownRemaining(index);
            // Borné à 1 : un bonus de recharge choisi pendant un cooldown le rend plus court que le temps restant
            DrawBox(LowerPart(box, std::clamp(remaining / attack.cooldown, 0.0f, 1.0f)), cooldownColor);

            const auto isSelected = selected == index;
            DrawFrame(box, isSelected ? 3.0f : 1.0f, isSelected ? selectedBorderColor : borderColor);

            // Texte sans accents : police raylib par défaut
            const auto left = static_cast<int>(box.topLeft.x) + 12;
            const auto top = static_cast<int>(box.topLeft.y);
            const auto title = std::format("[{}] {}", index + 1, attack.name);
            DrawText(title.c_str(), left, top + 10, titleFontSize, RAYWHITE);
            const auto ready = player.CanUseAttack(index);
            const auto detail = ready ? std::format("Pret  -  {} degats", attack.damage)
                                      : std::format("{:.1f} s", remaining.count());
            DrawText(detail.c_str(), left, top + 42, detailFontSize, ready ? readyTextColor : LIGHTGRAY);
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
