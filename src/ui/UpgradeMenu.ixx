// Module ui.upgradeMenu (interface) : choix d'un bonus quand une attaque gagne un rang
// (voile, titre, une carte par bonus proposé ; choix par clic sur une carte ou avec les touches 1, 2 et 3).
// Dessin délégué à ui.widgets (pas de raylib ici). Implémentation : UpgradeMenu.cpp
module;
import std;

export module ui.upgradeMenu;

import core.skills;
import core.game;
import ui.isoMath;
import ui.widgets;

export namespace ui {

    // Renvoie le nom affiché du bonus avec sa valeur (sans accents : police raylib)
    std::string BonusLabel(const core::SkillBonus bonus);

    // Renvoie une courte description du bonus (sans accents)
    std::string_view BonusDescription(const core::SkillBonus bonus) noexcept;

    // Renvoie les titres des cartes : un par bonus de offer, précédé de sa touche ("[1] Degats +25%")
    std::vector<std::string> OfferLines(const core::UpgradeOffer& offer);

    // Renvoie les rectangles de count cartes, centrées sous le titre
    std::vector<ButtonBox> UpgradeCardBoxes(const std::size_t count);

    // Renvoie l'index de la carte (parmi count) sous le point screen (coordonnées du canevas), ou std::nullopt
    std::optional<std::size_t> UpgradeCardAt(const std::size_t count, const ScreenPos screen);

    // Dessine le choix sur tout le canevas : voile, titre, attaque attackName et rang rank, puis une carte par bonus
    // (hovered : carte sous la souris, mise en évidence)
    void DrawUpgradeMenu(const core::UpgradeOffer& offer, const std::string_view attackName, const int rank,
                         const std::optional<std::size_t> hovered);

}
