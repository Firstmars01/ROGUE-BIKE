// Module ui.animation (interface) : positions affichées des entités, qui rejoignent leur position réelle
// en glissant, en sautant ou en fonçant au lieu de s'y téléporter. Logique pure, sans raylib : la partie (core)
// déplace les entités d'un coup, l'interface ne fait que les montrer en mouvement. Implémentation : Animation.cpp
module;
import std;

export module ui.animation;

import core.grid;
import core.attacks;
import core.entities;
import ui.isoMath;

export namespace ui {

    // Façon de rejoindre une nouvelle case
    enum class MotionKind {
        Glide,   // Glissement (joueur, civils)
        Hop,     // Saut en cloche (adversaires après une frappe, pilote de cross)
        Dash     // Glissade rapide, durée selon la distance (charge de la voiture, recul)
    };

    inline constexpr core::Seconds glideDuration{0.12f};      // Durée d'un glissement
    inline constexpr core::Seconds hopDuration{0.25f};        // Durée d'un saut
    inline constexpr float hopHeight{10.0f};                  // Hauteur d'un saut (pixels)
    inline constexpr core::Seconds dashStepDuration{0.04f};   // Durée d'une glissade, par case
    inline constexpr int maxDashTiles{40};                    // Garde-fou : distance comptée au plus

    // Mouvement en cours d'une entité, en pixels du monde (données seulement)
    struct Motion {
        ScreenPos from{};
        ScreenPos to{};
        MotionKind kind{MotionKind::Glide};
        core::Seconds duration{};
        core::Seconds elapsed{};
    };

    // Renvoie la durée d'un mouvement kind sur tiles cases (au moins une case pour une glissade)
    constexpr core::Seconds MotionDuration(const MotionKind kind, const int tiles) noexcept {
        switch (kind) {
            case MotionKind::Glide:
                return glideDuration;
            case MotionKind::Hop:
                return hopDuration;
            case MotionKind::Dash:
                break;
        }
        const auto counted = tiles < 1 ? 1 : (tiles > maxDashTiles ? maxDashTiles : tiles);
        return dashStepDuration * static_cast<float>(counted);
    }

    // Renvoie l'avancement de motion, de 0 (départ) à 1 (arrivée)
    constexpr float MotionProgress(const Motion& motion) noexcept {
        if (motion.duration <= core::Seconds{0.0f} || motion.elapsed >= motion.duration) {
            return 1.0f;
        }
        return motion.elapsed / motion.duration;
    }

    // Renvoie la position affichée pendant motion : ligne droite (adoucie à l'arrivée pour le glissement),
    // plus une cloche de hopHeight pixels pour le saut
    constexpr ScreenPos MotionPosition(const Motion& motion) noexcept {
        const auto t = MotionProgress(motion);
        // Glissement : ralentit en arrivant (1 - (1 - t)²) ; saut et glissade : vitesse constante
        const auto eased = motion.kind == MotionKind::Glide ? 1.0f - (1.0f - t) * (1.0f - t) : t;
        const auto lift = motion.kind == MotionKind::Hop ? 4.0f * hopHeight * t * (1.0f - t) : 0.0f;
        return ScreenPos{
            motion.from.x + (motion.to.x - motion.from.x) * eased,
            motion.from.y + (motion.to.y - motion.from.y) * eased - lift
        };
    }

    // Positions affichées des entités, repérées par leur identifiant
    class Animator {
    public:
        // origin : centre de la case (0, 0) à l'écran (voir CenteredOrigin)
        explicit Animator(const ScreenPos origin);

        // Donne la case réelle de l'entité id. La première fois, elle y est affichée tout de suite ; ensuite, si
        // la case a changé, elle la rejoint par un mouvement kind (depuis sa position affichée actuelle).
        // Un identifiant 0 (pas attribué) est ignoré.
        void Track(const core::EntityId id, const core::GridPos tile, const MotionKind kind);

        // Le prochain changement de case de l'entité id sera une glissade (recul), quel que soit kind
        void ExpectDash(const core::EntityId id);

        // Fait avancer les mouvements de elapsed (durée négative ignorée)
        void Update(const core::Seconds elapsed);

        // Oublie les entités qui ne sont pas dans alive (mortes)
        void Retain(const std::vector<core::EntityId>& alive);

        // Oublie toutes les entités (nouvel étage)
        void Clear() noexcept;

        // Renvoie la position affichée de l'entité id (pixels du monde), ou fallback si elle est inconnue
        ScreenPos PositionOf(const core::EntityId id, const ScreenPos fallback) const;

        // Indique si l'entité id est en mouvement
        bool IsMoving(const core::EntityId id) const;

    private:
        // Suivi d'une entité : case réelle, mouvement en cours, glissade attendue
        struct Tracked {
            core::GridPos tile{};
            std::optional<Motion> motion{};
            bool dashNext{false};
        };

        ScreenPos origin;
        std::map<core::EntityId, Tracked> entities{};
    };

}
