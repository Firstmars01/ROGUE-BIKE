// Module ui.animation (interface) : positions affichées des entités, qui rejoignent leur position réelle
// en glissant, en sautant ou en fonçant au lieu de s'y téléporter, leur recul quand elles sont touchées,
// leur posture (balancement et respiration au repos, inclinaison en mouvement), le fondu des cases révélées
// par le brouillard de guerre et la caméra qui suit le joueur en douceur. Logique pure, sans raylib :
// la partie (core) déplace les entités d'un coup, l'interface ne fait que les montrer en mouvement.
// Implémentation : Animation.cpp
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

    inline constexpr core::Seconds bobPeriod{1.0f};           // Période du balancement au repos
    inline constexpr float bobHeight{1.5f};                   // Hauteur du balancement (pixels)
    inline constexpr core::Seconds breathPeriod{2.0f};        // Période de la respiration (multiple de bobPeriod)
    inline constexpr float breathAmount{0.04f};               // Étirement vertical de la respiration (4 %)
    inline constexpr float tiltDegrees{6.0f};                 // Inclinaison au milieu d'un mouvement (degrés)
    inline constexpr int idlePhases{8};                       // Décalages possibles du repos (pas tous en même temps)
    inline constexpr float recoilDistance{3.0f};              // Recul d'une entité touchée (pixels)
    inline constexpr core::Seconds recoilDuration{0.12f};     // Durée du recul (retour compris)
    inline constexpr core::Seconds revealDuration{0.3f};      // Fondu d'une case révélée (du sombre à sa couleur)
    inline constexpr core::Seconds cameraLag{0.05f};          // Retard de la caméra (à 98 % du chemin en 0,2 s)
    inline constexpr float cameraSnapDistance{0.05f};         // En dessous (pixels), la caméra arrive d'un coup

    // Posture d'une entité à dessiner (données seulement)
    struct Pose {
        float lift{0.0f};      // Hauteur au-dessus du sol (pixels)
        float stretch{1.0f};   // Étirement vertical (la largeur varie à l'inverse : 2 - stretch)
        float tilt{0.0f};      // Inclinaison autour des pieds (degrés, positif = sens horaire)
    };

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

    // Renvoie la distance de recul à l'instant elapsed du recul : recoilDistance d'un coup, puis retour
    // progressif jusqu'à 0 à recoilDuration (0 avant le coup, instant négatif)
    constexpr float RecoilDistance(const core::Seconds elapsed) noexcept {
        if (elapsed < core::Seconds{0.0f} || elapsed >= recoilDuration) {
            return 0.0f;
        }
        const auto left = 1.0f - elapsed / recoilDuration;
        return recoilDistance * left * left;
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

    // Case en train d'apparaître après sa révélation (données seulement)
    struct RevealingTile {
        core::GridPos tile{};
        core::Seconds age{};
    };

    // Renvoie l'avancement du fondu d'une case révélée depuis age : 0 (encore sombre) à 1 (couleur normale)
    constexpr float RevealProgress(const core::Seconds age) noexcept {
        if (age <= core::Seconds{0.0f}) {
            return 0.0f;
        }
        return age >= revealDuration ? 1.0f : age / revealDuration;
    }

    // Fondus en cours des cases révélées par le brouillard de guerre
    class RevealFade {
    public:
        // Commence le fondu de chaque case de tiles (cases nouvellement révélées : chacune une seule fois par étage)
        void Start(const std::vector<core::GridPos>& tiles);

        // Fait avancer les fondus de elapsed et oublie les finis (durée négative ignorée)
        void Update(const core::Seconds elapsed);

        // Renvoie les cases en train d'apparaître
        const std::vector<RevealingTile>& GetRevealing() const noexcept;

        // Oublie tous les fondus (nouvel étage)
        void Clear() noexcept;

    private:
        std::vector<RevealingTile> revealing{};
    };

    // Renvoie la posture au repos de l'entité id à l'instant clock : balancement de bobHeight pixels
    // et respiration de breathAmount, décalés selon id pour que les entités ne bougent pas toutes ensemble
    Pose IdlePose(const core::Seconds clock, const core::EntityId id);

    // Renvoie l'inclinaison pendant motion : penchée vers l'avant (sens du déplacement à l'écran),
    // au plus tiltDegrees au milieu du mouvement, droite au départ et à l'arrivée
    float MotionTilt(const Motion& motion);

    // Renvoie la position de la caméra après elapsed, en rapprochant current de target
    // (rattrapage exponentiel de constante cameraLag ; arrivée d'un coup à moins de cameraSnapDistance)
    ScreenPos FollowStep(const ScreenPos current, const ScreenPos target, const core::Seconds elapsed);

    // Point du monde suivi par la caméra, qui rejoint sa cible en douceur
    class CameraFollow {
    public:
        // Rapproche la caméra de target pendant elapsed (la première fois, elle y est placée directement ;
        // durée négative ignorée)
        void Follow(const ScreenPos target, const core::Seconds elapsed);

        // Renvoie le point suivi, ou fallback si la caméra n'a encore rien suivi
        ScreenPos FocusOr(const ScreenPos fallback) const noexcept;

        // Oublie le point suivi (nouvel étage : la caméra se replace d'un coup)
        void Clear() noexcept;

    private:
        std::optional<ScreenPos> focus{};
    };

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

        // Fait reculer l'entité id touchée par un coup venu du point from (pixels du monde), après delay
        // (arrivée du coup). Ignoré si l'entité est inconnue ou si from est sur elle.
        void Recoil(const core::EntityId id, const ScreenPos from, const core::Seconds delay);

        // Fait avancer les mouvements de elapsed (durée négative ignorée)
        void Update(const core::Seconds elapsed);

        // Oublie les entités qui ne sont pas dans alive (mortes)
        void Retain(const std::vector<core::EntityId>& alive);

        // Oublie toutes les entités (nouvel étage)
        void Clear() noexcept;

        // Renvoie la position affichée de l'entité id (pixels du monde), recul compris : en mouvement, sur le trajet ;
        // sinon fallback (centre de sa case réelle)
        ScreenPos PositionOf(const core::EntityId id, const ScreenPos fallback) const;

        // Indique si l'entité id est en mouvement
        bool IsMoving(const core::EntityId id) const;

        // Renvoie la posture de l'entité id : inclinée en mouvement, sinon balancement et respiration au repos
        Pose PoseOf(const core::EntityId id) const;

    private:
        // Recul en cours : direction (longueur 1) et temps écoulé (négatif : coup pas encore arrivé)
        struct Knock {
            ScreenPos direction{};
            core::Seconds elapsed{};
        };

        // Suivi d'une entité : case réelle, mouvement en cours, glissade attendue, recul en cours
        struct Tracked {
            core::GridPos tile{};
            std::optional<Motion> motion{};
            bool dashNext{false};
            std::optional<Knock> knock{};
        };

        ScreenPos origin;
        std::map<core::EntityId, Tracked> entities{};
        core::Seconds clock{};   // Horloge du repos, ramenée dans [0, breathPeriod[ (bornée)
    };

}
