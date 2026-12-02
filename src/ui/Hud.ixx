// Module ui.hud (interface) : interface fixe à l'écran, barre des attaques du joueur en bas du canevas
// (nom, touche, cooldown, attaque choisie, rang et barre de progression, clignotement au nouveau rang) et bouton Descendre sur la bouche de métro ouverte. raylib reste cachée dans Hud.cpp.
// Implémentation : Hud.cpp
module;
import std;

export module ui.hud;

import core.entities;
import core.skills;
import ui.isoMath;
import ui.widgets;
import ui.effects;

export namespace ui {

    // Dessine les boutons des attaques du joueur ; selected : attaque choisie (mise en évidence) ;
    // effects : boutons qui clignotent (attaque qui vient de gagner un rang)
    void DrawAttackBar(const core::Player& player, const std::optional<std::size_t> selected, const Effects& effects);

    // Renvoie le rang affiché sur le bouton d'une attaque ("Rang 2/3")
    std::string RankLabel(const core::SkillProgress& skill);

    // Renvoie la barre de progression dans le bas du bouton button, remplie à ratio (borné de 0 à 1)
    ButtonBox ProgressBarBox(const ButtonBox& button, const float ratio) noexcept;

    // Renvoie l'index du bouton d'attaque sous le point screen (coordonnées du canevas), ou std::nullopt
    std::optional<std::size_t> AttackButtonAt(const ScreenPos screen);

    // Dessine le bouton « Descendre » (vers l'étage nextLevel), centré au-dessus de la barre d'attaques ;
    // hovered : bouton sous la souris
    void DrawDescendButton(const int nextLevel, const bool hovered);

    // Indique si le point screen (coordonnées du canevas) est sur le bouton Descendre
    bool IsDescendButtonAt(const ScreenPos screen);

}
