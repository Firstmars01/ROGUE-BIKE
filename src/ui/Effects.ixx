// Module ui.effects (interface) : effets visuels des attaques (sprites animés, particules, textes flottants,
// clignotement des entités touchées) et de la progression (« Rang N ! », clignotement du bouton de l'attaque,
// brûlure, étourdissement, recul, PV rendus). Logique pure, sans raylib : le dessin est fait par ui.renderer.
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
        Smoke,    // Fumée
        Swoosh,   // Arc de mouvement (sac du livreur)
        Parcel,   // Colis lancé
        Chain,    // Anneau de chaîne (motarde)
        Firecracker,   // Pétard lancé
        Blast,    // Explosion du pétard
        MudBall,  // Boulette de boue lancée
        Mud,      // Flaque de boue
        GlassBottle,   // Bouteille lancée (membre de gang)
        Glass,    // Éclat de verre
        Exhaust,  // Onde de fumée d'échappement (biker)
        Can,      // Bidon d'essence lancé
        Muzzle,   // Éclair au canon (policier)
        Bullet,   // Balle (policier)
        Cane,     // Coup de canne (mamie)
        Heal,     // Croix de soin (mamie)
        Stars     // Étoiles au-dessus de la voiture étourdie
    };

    // Nombre de sprites d'effets
    inline constexpr std::size_t effectSpriteCount{static_cast<std::size_t>(EffectSprite::Stars) + 1};

    // Indique si sprite est un objet lancé (reste opaque pendant son vol)
    constexpr bool IsProjectile(const EffectSprite sprite) noexcept {
        switch (sprite) {
            case EffectSprite::Bottle:
            case EffectSprite::Parcel:
            case EffectSprite::Firecracker:
            case EffectSprite::MudBall:
            case EffectSprite::GlassBottle:
            case EffectSprite::Can:
            case EffectSprite::Bullet:
                return true;
            default:
                return false;
        }
    }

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

    // Nature d'un texte flottant (choisit sa couleur et sa taille)
    enum class TextKind {
        HostileDamage,    // Dégâts sur un adversaire
        PlayerDamage,     // Dégâts sur le joueur
        CivilianDamage,   // Dégâts sur un civil
        BurnDamage,       // Tranche de brûlure
        Heal,             // PV rendus au joueur (vol de vie)
        RankUp            // Nouveau rang d'une attaque
    };

    // Texte qui monte au-dessus d'une entité : chiffre de dégâts, PV rendus ou nouveau rang
    struct FloatingText {
        ScreenPos start{};
        std::string text{};
        TextKind kind{TextKind::HostileDamage};
        Lifetime time{};
    };

    // Clignotement du bouton d'une attaque qui vient de gagner un rang
    struct AttackFlash {
        std::size_t attackIndex{0};
        Lifetime time{};
    };

    // Bandeau affiché en haut de l'écran (nom du boss à son réveil)
    struct Banner {
        std::string text{};
        Lifetime time{};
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
            case EffectSprite::Blast:
            case EffectSprite::Exhaust:
                return 0.5f + Progress(particle.time);
            case EffectSprite::Smash:
            case EffectSprite::Mud:
            case EffectSprite::Chain:
            case EffectSprite::Swoosh:
                return 0.8f + 0.4f * Progress(particle.time);
            default:
                return 1.0f;
        }
    }

    // Renvoie l'opacité de la particule (1 = opaque) : les objets lancés restent opaques, les flammes et la boue
    // ne s'effacent que sur leur dernier quart, les autres effets s'effacent progressivement
    constexpr float OpacityOf(const Particle& particle) noexcept {
        const auto progress = Progress(particle.time);
        if (IsProjectile(particle.sprite)) {
            return 1.0f;
        }
        if (particle.sprite == EffectSprite::Flame || particle.sprite == EffectSprite::Mud) {
            return progress < 0.75f ? 1.0f : (1.0f - progress) * 4.0f;
        }
        return 1.0f - progress;
    }

    // Indique si la particule est dessinée retournée (les flammes vacillent toutes les 0,12 s)
    constexpr bool IsFlipped(const Particle& particle) noexcept {
        return particle.sprite == EffectSprite::Flame
               && static_cast<int>(LocalTime(particle.time).count() / 0.12f) % 2 == 1;
    }

    // Renvoie de combien de pixels le texte est monté
    constexpr float RiseOf(const FloatingText& text) noexcept {
        return 18.0f * Progress(text.time);
    }

    // Renvoie l'opacité du bandeau (1 = opaque) : opaque, puis il s'efface sur le dernier quart de sa durée
    constexpr float BannerOpacity(const Banner& banner) noexcept {
        const auto progress = Progress(banner.time);
        return progress < 0.75f ? 1.0f : (1.0f - progress) * 4.0f;
    }

    // Effets en cours : créés à partir des frappes de core::Game, vieillis à chaque image
    class Effects {
    public:
        static constexpr core::Seconds flashDuration{0.3f};        // Durée du clignotement d'une entité touchée
        static constexpr core::Seconds flashPeriod{0.06f};         // Durée d'une phase allumée ou éteinte
        static constexpr core::Seconds damageTextDuration{0.8f};   // Durée d'affichage d'un chiffre de dégâts
        static constexpr core::Seconds throwFlight{0.4f};          // Vol d'un objet lancé loin (cocktail, bidon, colis, bouteille)
        static constexpr core::Seconds quickThrowFlight{0.3f};     // Vol d'un objet lancé près (pétard, boue)
        static constexpr core::Seconds rankTextDuration{1.5f};     // Durée d'affichage de « Rang N ! »
        static constexpr core::Seconds rankFlashDuration{1.2f};    // Clignotement du bouton d'une attaque qui gagne un rang
        static constexpr core::Seconds rankFlashPeriod{0.15f};     // Durée d'une phase allumée ou éteinte de ce clignotement
        static constexpr core::Seconds bannerDuration{2.5f};       // Durée du bandeau « Boss : ... ! »
        static constexpr core::Seconds bulletFlight{0.15f};        // Vol de la balle du policier

        // origin : centre de la case (0, 0) à l'écran (voir CenteredOrigin) ; seed : graine du hasard des particules
        Effects(const ScreenPos origin, const std::uint32_t seed);

        // Crée les effets de event : effet propre à l'attaque, puis chiffres de dégâts et clignotements des entités touchées
        void Add(const core::StrikeEvent& event);

        // Crée les effets d'un événement de progression : « Rang N ! » au-dessus du joueur et clignotement du bouton
        // de l'attaque, chiffre orange et flammes d'une brûlure, anneau d'un étourdissement, poussière d'un recul,
        // chiffre vert des PV rendus
        void AddSkillEvent(const core::SkillEvent& event);

        // Crée les effets d'un événement de boss : bandeau « Boss : nom ! » à son réveil, chiffre vert et croix
        // de soin quand il se soigne
        void AddBossEvent(const core::BossEvent& event);

        // Renvoie le bandeau en cours, ou std::nullopt
        const std::optional<Banner>& GetBanner() const noexcept;

        // Fait vieillir les effets de elapsed (durée négative ignorée) et retire ceux qui sont terminés
        void Update(const core::Seconds elapsed);

        // Supprime tous les effets (nouvelle partie)
        void Clear() noexcept;

        // Indique si l'entité en position doit être dessinée teintée à cette image (clignotement)
        bool IsFlashing(const core::GridPos position) const;

        // Renvoie les particules en cours (certaines pas encore apparues)
        const std::vector<Particle>& GetParticles() const noexcept;

        // Indique si le bouton de l'attaque index doit être mis en évidence à cette image (nouveau rang)
        bool IsAttackFlashing(const std::size_t index) const;

        // Renvoie les textes flottants en cours (chiffres de dégâts, PV rendus, nouveaux rangs)
        const std::vector<FloatingText>& GetFloatingTexts() const noexcept;

        // Renvoie le délai entre la frappe event et son arrivée sur tile : vol de l'objet lancé,
        // propagation des ondes (klaxon, batte, onde de choc, dérapage...) depuis l'attaquant, 0 sinon
        static core::Seconds ImpactDelay(const core::StrikeEvent& event, const core::GridPos tile) noexcept;

        // Renvoie l'objet lancé par l'attaque id (cocktail, bidon, colis...), ou std::nullopt pour une attaque sans projectile
        static std::optional<EffectSprite> ProjectileOf(const core::AttackId id) noexcept;

    private:
        // Ajoute l'objet lancé par event (s'il y en a un), puis l'effet propre à l'attaque sur chacune de ses cases
        void AddAttackEffects(const core::StrikeEvent& event);

        // Ajoute l'effet de l'attaque de event sur l'attaquant (éclair du tir, fumée de la charge)
        void AddOriginEffect(const core::StrikeEvent& event);

        // Ajoute l'effet de l'attaque de event sur la case tile, à partir de delay
        void AddTileEffect(const core::StrikeEvent& event, const core::GridPos tile, const core::Seconds delay);

        // Ajoute sprite lancé depuis la main de l'attaquant en from : trajectoire en cloche
        // qui retombe exactement au centre de la case to au bout de flight
        void AddThrow(const EffectSprite sprite, const core::GridPos from, const core::GridPos to, const core::Seconds flight);

        // Ajoute des flammes en center à partir de delay, pendant burn, avec des braises et de la fumée au hasard
        void AddFlames(const ScreenPos center, const core::Seconds delay, const core::Seconds burn);

        // Ajoute un sprite immobile en center
        void AddStill(const EffectSprite sprite, const ScreenPos center, const core::Seconds delay,
                      const core::Seconds duration);

        // Ajoute count particules projetées dans des directions au hasard depuis center
        // (vitesse jusqu'à speed, vers le haut en moyenne)
        void AddBurst(const EffectSprite sprite, const ScreenPos center, const int count, const float speed,
                      const float gravity, const core::Seconds delay, const core::Seconds duration);

        // Ajoute les chiffres de dégâts et les clignotements des entités touchées par event
        void AddHits(const core::StrikeEvent& event);

        // Ajoute text au-dessus de la case pos, à partir de delay, pendant duration
        void AddText(const core::GridPos pos, std::string text, const TextKind kind, const core::Seconds delay,
                     const core::Seconds duration);

        // Renvoie le centre de la case pos à l'écran
        ScreenPos TileCenter(const core::GridPos pos) const noexcept;

        // Renvoie un nombre au hasard entre low et high
        float RandomBetween(const float low, const float high);

        ScreenPos origin;
        std::mt19937 random;
        std::vector<Particle> particles;
        std::vector<FloatingText> floatingTexts;
        std::vector<HitFlash> flashes;
        std::vector<AttackFlash> attackFlashes;
        std::optional<Banner> banner;
    };

}
