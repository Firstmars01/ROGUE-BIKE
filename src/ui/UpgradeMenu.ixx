// Module ui.upgradeMenu (interface) : choix d'un bonus quand une attaque gagne un rang
// (voile, titre, une ligne par bonus proposé, choix avec les touches 1, 2 et 3).
// Version simple de l'étape 2 : les cartes cliquables viendront à l'étape 4.
// Dessin délégué à ui.widgets (pas de raylib ici). Implémentation : UpgradeMenu.cpp
module;
import std;

export module ui.upgradeMenu;

import core.skills;
import core.game;

export namespace ui {

    // Renvoie le nom affiché du bonus avec sa valeur (sans accents : police raylib)
    std::string BonusLabel(const core::SkillBonus bonus);

    // Renvoie les lignes du choix : une par bonus de offer, précédée de sa touche ("[1] Degats +25%")
    std::vector<std::string> OfferLines(const core::UpgradeOffer& offer);

    // Dessine le choix sur tout le canevas : voile, titre, nom de l'attaque (attackName), lignes des bonus
    void DrawUpgradeMenu(const core::UpgradeOffer& offer, const std::string_view attackName);

}
