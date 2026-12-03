// Module ui.impact (interface) : sensation des coups. Secousse de l'écran (coup reçu par le joueur, frappe
// d'un boss, explosion), arrêt à l'impact (la partie se fige un instant, les effets continuent) et choix de ces
// réactions pour chaque frappe. Logique pure, sans raylib ; purement visuel : les dégâts restent ceux de core.
// Implémentation : Impact.cpp
module;
import std;

export module ui.impact;

import core.attacks;
import core.game;
import ui.isoMath;

export namespace ui {

    inline constexpr float shakeStrength{4.0f};               // Amplitude de la secousse au coup (pixels)
    inline constexpr core::Seconds shakeDuration{0.25f};      // Durée de la secousse (elle diminue jusqu'à 0)
    inline constexpr float shakeFrequencyX{31.0f};            // Oscillations horizontales par seconde
    inline constexpr float shakeFrequencyY{23.0f};            // Oscillations verticales par seconde
    inline constexpr std::size_t maxShakes{8};                // Garde-fou : secousses en attente ou en cours
    inline constexpr core::Seconds hitStopDuration{0.06f};    // Durée de l'arrêt à l'impact

    // Réaction à une frappe (données seulement)
    struct Impact {
        std::optional<core::Seconds> shakeDelay{};   // Secousse, après ce délai (arrivée du coup) ; vide : aucune
        bool hitStop{false};                         // Arrêt à l'impact (coups au corps à corps qui touchent)
    };

    // Indique si l'attaque id secoue l'écran à elle seule : frappes des boss et explosions
    constexpr bool ShakesScreen(const core::AttackId id) noexcept {
        switch (id) {
            case core::AttackId::Shockwave:
            case core::AttackId::PoliceShot:
            case core::AttackId::CaneStrike:
            case core::AttackId::CarCharge:
            case core::AttackId::Molotov:
            case core::AttackId::Firecracker:
            case core::AttackId::FuelCan:
                return true;
            default:
                return false;
        }
    }

    // Renvoie l'amplitude de la secousse âgée de age : shakeStrength au coup, puis décroissance jusqu'à 0
    // à shakeDuration (0 avant le coup, âge négatif)
    constexpr float ShakeAmplitude(const core::Seconds age) noexcept {
        if (age < core::Seconds{0.0f} || age >= shakeDuration) {
            return 0.0f;
        }
        const auto left = 1.0f - age / shakeDuration;
        return shakeStrength * left * left;
    }

    // Renvoie la réaction à la frappe event : secousse si le joueur est touché ou si l'attaque est une frappe
    // de boss ou une explosion (au moment où le coup arrive), arrêt à l'impact si un coup sans délai touche
    Impact ImpactOf(const core::StrikeEvent& event);

    // Secousse de l'écran : somme bornée des coups reçus, qui s'atténuent
    class ScreenShake {
    public:
        // Ajoute une secousse qui commence dans delay (délai négatif : tout de suite ; ignorée si maxShakes
        // secousses sont déjà en attente ou en cours)
        void Kick(const core::Seconds delay);

        // Fait vieillir les secousses de elapsed et oublie les finies (durée négative ignorée)
        void Update(const core::Seconds elapsed);

        // Renvoie le décalage de la caméra (pixels de l'écran), de longueur au plus shakeStrength
        ScreenPos Offset() const;

        // Oublie toutes les secousses (nouvel étage)
        void Clear() noexcept;

    private:
        std::vector<core::Seconds> ages{};   // Âge de chaque secousse (négatif : pas encore commencée)
        core::Seconds clock{};               // Horloge des oscillations, ramenée dans [0, 1 s[ (bornée)
    };

    // Arrêt à l'impact : la partie se fige pendant hitStopDuration, l'affichage continue
    class HitStop {
    public:
        // Fige la partie pendant hitStopDuration (sans cumuler : un nouveau coup relance la durée)
        void Trigger() noexcept;

        // Consomme elapsed et renvoie le temps à donner à la partie (0 tant qu'elle est figée)
        core::Seconds Consume(const core::Seconds elapsed) noexcept;

        // Indique si la partie est figée
        bool IsActive() const noexcept;

        // Annule l'arrêt en cours (nouvel étage)
        void Clear() noexcept;

    private:
        core::Seconds remaining{};
    };

}
