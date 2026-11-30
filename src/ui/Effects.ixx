// Module ui.effects (interface) : effets visuels des attaques (sprites animés, particules, chiffres de dégâts,
// clignotement des entités touchées). Logique pure, sans raylib : le dessin est fait par ui.renderer.
// Implémentation : Effects.cpp
module;
import std;

export module ui.effects;

import core.grid;
import core.attacks;
import core.game;
import ui.isoMath;

export namespace ui {

    // Sprite d'un effet (PNG généré par tools/GenerateSprites.py, même ordre que la liste des fichiers du renderer)
    enum class EffectSprite {
        Impact,   // Étoile d'impact (coup de casque)
        Ring,     // Onde sonore (klaxon)
        Shock,    // Onde de choc orange (boss)
        Slash,    // Entaille (couteau)
        Smash,    // Choc au sol (batte)
        Bottle,   // Cocktail lancé
        Flame,    // Flamme au sol
        Spark,    // Étincelle
        Ember,    // Braise
        Dust,     // Poussière
        Smoke     // Fumée
    };

    // Nombre de sprites d'effets
    inline constexpr std::size_t effectSpriteCount{11};

    // Durée de vie d'un effet : il apparaît après delay et dure duration
    struct Lifetime {
        core::Seconds delay;
        core::Seconds duration;
        core::Seconds age{};   // Temps écoulé depuis la création de l'effet
    };

    // Particule : sprite en mouvement (position = start + velocity * t + gravity * t² / 2, en pixels du monde)
    struct Particle {
        EffectSprite sprite;
        ScreenPos start;
        ScreenPos velocity;   // Pixels par seconde
        float gravity;        // Accélération verticale (pixels par seconde², vers le bas si positive)
        Lifetime time;
    };

    // Chiffre de dégâts qui monte au-dessus d'une entité touchée
    struct DamageText {
        ScreenPos start;
        int amount;
        bool onPlayer;   // true : le joueur a été touché (rouge) ; false : un adversaire (jaune)
        Lifetime time;
    };

    // Clignotement de l'entité touchée en position
    struct HitFlash {
        core::GridPos position;
        Lifetime time;
    };

    // Indique si l'effet est apparu (son délai est écoulé)
    constexpr bool HasStarted(const Lifetime& time) noexcept {
        return time.age >= time.delay;
    }

    // Indique si l'effet est terminé
    constexpr bool IsOver(const Lifetime& time) noexcept {
        return time.age >= time.delay + time.duration;
    }

    // Renvoie le temps écoulé depuis l'apparition de l'effet (0 avant son apparition)
    constexpr core::Seconds LocalTime(const Lifetime& time) noexcept {
        return HasStarted(time) ? time.age - time.delay : core::Seconds{0.0f};
    }

    // Renvoie l'avancement de l'effet, de 0 (apparition) à 1 (fin)
    constexpr float Progress(const Lifetime& time) noexcept {
        if (time.duration <= core::Seconds{0.0f}) {
            return 1.0f;
        }
        return std::min(LocalTime(time) / time.duration, 1.0f);
    }

    // Renvoie la position actuelle de la particule (trajectoire avec gravité)
    constexpr ScreenPos PositionOf(const Particle& particle) noexcept {
        const auto t = LocalTime(particle.time).count();
        return ScreenPos{
            particle.start.x + particle.velocity.x * t,
            particle.start.y + particle.velocity.y * t + particle.gravity * t * t / 2.0f
        };
    }

    // Renvoie l'agrandissement de la particule : les ondes et les impacts grossissent, le reste garde sa taille
    constexpr float ScaleOf(const Particle& particle) noexcept {
        switch (particle.sprite) {
            case EffectSprite::Impact:
            case EffectSprite::Ring:
            case EffectSprite::Shock:
                return 0.5f + Progress(particle.time);
            case EffectSprite::Smash:
                return 0.8f + 0.4f * Progress(particle.time);
            default:
                return 1.0f;
        }
    }

    // Renvoie l'opacité de la particule (1 = opaque) : le cocktail reste opaque, les flammes ne s'éteignent
    // que sur leur dernier quart, les autres effets s'effacent progressivement
    constexpr float OpacityOf(const Particle& particle) noexcept {
        const auto progress = Progress(particle.time);
        switch (particle.sprite) {
            case EffectSprite::Bottle:
                return 1.0f;
            case EffectSprite::Flame:
                return progress < 0.75f ? 1.0f : (1.0f - progress) * 4.0f;
            default:
                return 1.0f - progress;
        }
    }

    // Indique si la particule est dessinée retournée (les flammes vacillent toutes les 0,12 s)
    constexpr bool IsFlipped(const Particle& particle) noexcept {
        return particle.sprite == EffectSprite::Flame
               && static_cast<int>(LocalTime(particle.time).count() / 0.12f) % 2 == 1;
    }

    // Renvoie de combien de pixels le chiffre de dégâts est monté
    constexpr float RiseOf(const DamageText& text) noexcept {
        return 18.0f * Progress(text.time);
    }

    // Effets en cours : créés à partir des frappes de core::Game, vieillis à chaque image
    class Effects {
    public:
        static constexpr core::Seconds flashDuration{0.3f};        // Durée du clignotement d'une entité touchée
        static constexpr core::Seconds flashPeriod{0.06f};         // Durée d'une phase allumée ou éteinte
        static constexpr core::Seconds damageTextDuration{0.8f};   // Durée d'affichage d'un chiffre de dégâts
        static constexpr core::Seconds molotovFlight{0.4f};        // Durée du vol du cocktail

        // origin : centre de la case (0, 0) à l'écran (voir CenteredOrigin) ; seed : graine du hasard des particules
        Effects(const ScreenPos origin, const std::uint32_t seed);

        // Crée les effets de event : effet propre à l'attaque, puis chiffres de dégâts et clignotements des entités touchées
        void Add(const core::StrikeEvent& event);

        // Fait vieillir les effets de elapsed (durée négative ignorée) et retire ceux qui sont terminés
        void Update(const core::Seconds elapsed);

        // Supprime tous les effets (nouvelle partie)
        void Clear() noexcept;

        // Indique si l'entité en position doit être dessinée teintée à cette image (clignotement)
        bool IsFlashing(const core::GridPos position) const;

        // Renvoie les particules en cours (certaines pas encore apparues)
        const std::vector<Particle>& GetParticles() const noexcept;

        // Renvoie les chiffres de dégâts en cours
        const std::vector<DamageText>& GetDamageTexts() const noexcept;

        // Indique s'il ne reste aucun effet
        bool IsEmpty() const noexcept;

        // Renvoie le délai entre la frappe event et son arrivée sur tile : vol du cocktail,
        // propagation des ondes (klaxon, batte, onde de choc) depuis l'attaquant, 0 sinon
        static core::Seconds ImpactDelay(const core::StrikeEvent& event, const core::GridPos tile) noexcept;

    private:
        // Ajoute l'effet propre à l'attaque de event sur chacune de ses cases
        void AddAttackEffects(const core::StrikeEvent& event);

        // Ajoute les effets du cocktail : bouteille lancée, puis flammes, braises et fumée sur chaque case
        void AddMolotov(const core::StrikeEvent& event);

        // Ajoute un sprite immobile en center
        void AddStill(const EffectSprite sprite, const ScreenPos center, const core::Seconds delay,
                      const core::Seconds duration);

        // Ajoute count particules projetées dans des directions au hasard depuis center
        // (vitesse jusqu'à speed, vers le haut en moyenne)
        void AddBurst(const EffectSprite sprite, const ScreenPos center, const int count, const float speed,
                      const float gravity, const core::Seconds delay, const core::Seconds duration);

        // Ajoute les chiffres de dégâts et les clignotements des entités touchées par event
        void AddHits(const core::StrikeEvent& event);

        // Renvoie le centre de la case pos à l'écran
        ScreenPos TileCenter(const core::GridPos pos) const noexcept;

        // Renvoie un nombre au hasard entre low et high
        float RandomBetween(const float low, const float high);

        ScreenPos origin;
        std::mt19937 random;
        std::vector<Particle> particles;
        std::vector<DamageText> damageTexts;
        std::vector<HitFlash> flashes;
    };

}
