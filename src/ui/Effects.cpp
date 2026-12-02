// Module ui.effects (implémentation) : recettes des effets de chaque attaque.
module;
import std;

module ui.effects;

namespace ui {

    namespace {
        // Durées des effets fixes (en secondes)
        constexpr core::Seconds impactDuration{0.3f};
        constexpr core::Seconds sparkDuration{0.4f};
        constexpr core::Seconds ringDuration{0.45f};
        constexpr core::Seconds slashDuration{0.25f};
        constexpr core::Seconds smashDuration{0.35f};
        constexpr core::Seconds shockDuration{0.5f};
        constexpr core::Seconds dustDuration{0.5f};
        constexpr core::Seconds emberDuration{0.6f};
        constexpr core::Seconds smokeDuration{1.2f};
        constexpr core::Seconds swooshDuration{0.25f};
        constexpr core::Seconds chainDuration{0.4f};
        constexpr core::Seconds blastDuration{0.35f};
        constexpr core::Seconds mudDuration{0.8f};
        constexpr core::Seconds glassDuration{0.5f};
        constexpr core::Seconds exhaustDuration{0.6f};
        // Durée des flammes si l'attaque n'immobilise pas le lanceur
        constexpr core::Seconds defaultFlameDuration{1.0f};

        // Délai de propagation d'une onde par case : lente (klaxon, onde de choc, moteur), moyenne (batte,
        // atterrissage, batte cloutée) ou rapide (dérapage, chaîne)
        constexpr core::Seconds slowWaveStep{0.1f};
        constexpr core::Seconds mediumWaveStep{0.06f};
        constexpr core::Seconds fastWaveStep{0.05f};

        // Gravité de la trajectoire du cocktail et hauteur de la main du lanceur (pixels)
        constexpr float throwGravity{600.0f};
        constexpr float handHeight{12.0f};
        // Les flammes (20 px de haut) sont posées sur le sol : leur centre est remonté
        constexpr float flameLift{8.0f};
        // Hauteur de départ des chiffres de dégâts au-dessus de la case
        constexpr float damageTextHeight{30.0f};

        // Objet lancé par une attaque : son sprite et la durée de son vol
        struct Throw {
            EffectSprite sprite{};
            core::Seconds flight{};
        };

        // Renvoie l'objet lancé par l'attaque id, ou std::nullopt (seule liste des attaques à projectile)
        std::optional<Throw> ThrowOf(const core::AttackId id) noexcept {
            switch (id) {
                case core::AttackId::Molotov:
                    return Throw{EffectSprite::Bottle, Effects::throwFlight};
                case core::AttackId::FuelCan:
                    return Throw{EffectSprite::Can, Effects::throwFlight};
                case core::AttackId::ParcelThrow:
                    return Throw{EffectSprite::Parcel, Effects::throwFlight};
                case core::AttackId::BottleThrow:
                    return Throw{EffectSprite::GlassBottle, Effects::throwFlight};
                case core::AttackId::Firecracker:
                    return Throw{EffectSprite::Firecracker, Effects::quickThrowFlight};
                case core::AttackId::MudSpray:
                    return Throw{EffectSprite::MudBall, Effects::quickThrowFlight};
                default:
                    return std::nullopt;
            }
        }

        // Nature d'un morceau d'effet posé sur une case touchée
        enum class PartKind {
            Still,   // Sprite immobile
            Burst,   // Gerbe de particules
            Flames   // Flammes avec braises et fumée (durée : immobilisation du lanceur)
        };

        // Morceau d'effet posé sur chaque case touchée par une attaque
        struct EffectPart {
            PartKind kind{};
            EffectSprite sprite{};
            core::Seconds duration{};
            int count{0};          // Gerbe : nombre de particules
            float speed{0.0f};     // Gerbe : vitesse maximale (pixels par seconde)
            float gravity{0.0f};   // Gerbe : accélération vers le bas (pixels par seconde²)
        };

        // Renvoie un sprite immobile pendant duration
        constexpr EffectPart Still(const EffectSprite sprite, const core::Seconds duration) noexcept {
            return EffectPart{PartKind::Still, sprite, duration};
        }

        // Renvoie une gerbe de count particules (voir Effects::AddBurst)
        constexpr EffectPart Burst(const EffectSprite sprite, const int count, const float speed, const float gravity,
                                   const core::Seconds duration) noexcept {
            return EffectPart{PartKind::Burst, sprite, duration, count, speed, gravity};
        }

        // Renvoie les morceaux d'effet de l'attaque id sur chaque case touchée, dans l'ordre de création
        std::vector<EffectPart> PartsOf(const core::AttackId id) {
            switch (id) {
                // Coups au corps à corps : impact, plus ou moins d'étincelles ou de poussière selon la force
                case core::AttackId::HelmetStrike:
                    return {Still(EffectSprite::Impact, impactDuration), Burst(EffectSprite::Spark, 6, 70.0f, 150.0f, sparkDuration)};
                case core::AttackId::BootKick:
                case core::AttackId::ParcelThrow:
                    return {Still(EffectSprite::Impact, impactDuration), Burst(EffectSprite::Dust, 2, 25.0f, 0.0f, dustDuration)};
                case core::AttackId::HandlebarHit:
                    return {Still(EffectSprite::Impact, impactDuration), Burst(EffectSprite::Spark, 4, 60.0f, 150.0f, sparkDuration)};
                case core::AttackId::BrassKnuckles:
                    return {Still(EffectSprite::Impact, impactDuration), Burst(EffectSprite::Spark, 8, 80.0f, 150.0f, sparkDuration)};
                case core::AttackId::Wrench:
                    return {Still(EffectSprite::Impact, impactDuration), Burst(EffectSprite::Spark, 10, 90.0f, 150.0f, sparkDuration)};
                case core::AttackId::PackageSwing:
                    return {Still(EffectSprite::Swoosh, swooshDuration), Burst(EffectSprite::Dust, 2, 25.0f, 0.0f, dustDuration)};
                case core::AttackId::KnifeStab:
                    return {Still(EffectSprite::Slash, slashDuration)};
                // Zones autour de l'attaquant
                case core::AttackId::HornBlast:
                    return {Still(EffectSprite::Ring, ringDuration)};
                case core::AttackId::Skid:
                    return {Burst(EffectSprite::Dust, 4, 40.0f, 0.0f, dustDuration), Burst(EffectSprite::Smoke, 1, 15.0f, 0.0f, smokeDuration)};
                case core::AttackId::ChainWhip:
                    return {Still(EffectSprite::Chain, chainDuration), Burst(EffectSprite::Spark, 2, 50.0f, 150.0f, sparkDuration)};
                case core::AttackId::BatSwing:
                    return {Still(EffectSprite::Smash, smashDuration), Burst(EffectSprite::Dust, 2, 25.0f, 0.0f, dustDuration)};
                case core::AttackId::Landing:
                    return {Still(EffectSprite::Smash, smashDuration), Burst(EffectSprite::Dust, 3, 30.0f, 0.0f, dustDuration)};
                case core::AttackId::SpikedBat:
                    return {Still(EffectSprite::Smash, smashDuration), Still(EffectSprite::Slash, slashDuration)};
                case core::AttackId::Shockwave:
                    return {Still(EffectSprite::Shock, shockDuration), Burst(EffectSprite::Dust, 1, 30.0f, 0.0f, dustDuration)};
                case core::AttackId::EngineRoar:
                    return {Still(EffectSprite::Exhaust, exhaustDuration), Burst(EffectSprite::Smoke, 1, 15.0f, 0.0f, smokeDuration)};
                // Objets lancés : effet à l'arrivée
                case core::AttackId::Firecracker:
                    return {Still(EffectSprite::Blast, blastDuration), Burst(EffectSprite::Spark, 5, 80.0f, 150.0f, sparkDuration)};
                case core::AttackId::MudSpray:
                    return {Still(EffectSprite::Mud, mudDuration), Burst(EffectSprite::Dust, 2, 30.0f, 120.0f, dustDuration)};
                case core::AttackId::BottleThrow:
                    return {Burst(EffectSprite::Glass, 6, 70.0f, 160.0f, glassDuration)};
                case core::AttackId::Molotov:
                case core::AttackId::FuelCan:
                    return {EffectPart{PartKind::Flames}};
            }
            return {};
        }
    }

    Effects::Effects(const ScreenPos origin, const std::uint32_t seed) : origin{origin}, random{seed} {}

    void Effects::Add(const core::StrikeEvent& event) {
        AddAttackEffects(event);
        AddHits(event);
    }

    void Effects::Update(const core::Seconds elapsed) {
        if (elapsed <= core::Seconds{0.0f}) {
            return;
        }
        const auto age = [elapsed](auto& effect) { effect.time.age += elapsed; };
        std::ranges::for_each(particles, age);
        std::ranges::for_each(damageTexts, age);
        std::ranges::for_each(flashes, age);

        const auto over = [](const auto& effect) { return IsOver(effect.time); };
        std::erase_if(particles, over);
        std::erase_if(damageTexts, over);
        std::erase_if(flashes, over);
    }

    void Effects::Clear() noexcept {
        particles.clear();
        damageTexts.clear();
        flashes.clear();
    }

    bool Effects::IsFlashing(const core::GridPos position) const {
        return std::ranges::any_of(flashes, [position](const HitFlash& flash) {
            // Allumé pendant les phases paires
            return flash.position == position && HasStarted(flash.time) && !IsOver(flash.time)
                   && static_cast<int>(LocalTime(flash.time) / flashPeriod) % 2 == 0;
        });
    }

    const std::vector<Particle>& Effects::GetParticles() const noexcept {
        return particles;
    }

    const std::vector<DamageText>& Effects::GetDamageTexts() const noexcept {
        return damageTexts;
    }

    core::Seconds Effects::ImpactDelay(const core::StrikeEvent& event, const core::GridPos tile) noexcept {
        // Objet lancé : il arrive au bout de son vol
        if (const auto thrown = ThrowOf(event.attack.id)) {
            return thrown->flight;
        }
        // Onde : elle avance d'une case à chaque pas
        const auto distance = static_cast<float>(core::ChebyshevDistance(event.origin, tile));
        switch (event.attack.id) {
            case core::AttackId::HornBlast:
            case core::AttackId::Shockwave:
            case core::AttackId::EngineRoar:
                return slowWaveStep * distance;
            case core::AttackId::BatSwing:
            case core::AttackId::Landing:
            case core::AttackId::SpikedBat:
                return mediumWaveStep * distance;
            case core::AttackId::Skid:
            case core::AttackId::ChainWhip:
                return fastWaveStep * distance;
            default:
                return core::Seconds{0.0f};
        }
    }

    std::optional<EffectSprite> Effects::ProjectileOf(const core::AttackId id) noexcept {
        const auto thrown = ThrowOf(id);
        return thrown ? std::optional{thrown->sprite} : std::nullopt;
    }

    void Effects::AddAttackEffects(const core::StrikeEvent& event) {
        if (const auto projectile = ProjectileOf(event.attack.id)) {
            AddThrow(*projectile, event.origin, event.target, ImpactDelay(event, event.target));
        }
        for (const auto& tile : event.area) {
            AddTileEffect(event, tile, ImpactDelay(event, tile));
        }
    }

    void Effects::AddTileEffect(const core::StrikeEvent& event, const core::GridPos tile, const core::Seconds delay) {
        const auto center = TileCenter(tile);
        for (const auto& part : PartsOf(event.attack.id)) {
            switch (part.kind) {
                case PartKind::Still:
                    AddStill(part.sprite, center, delay, part.duration);
                    break;
                case PartKind::Burst:
                    AddBurst(part.sprite, center, part.count, part.speed, part.gravity, delay, part.duration);
                    break;
                case PartKind::Flames: {
                    // Flammes pendant l'immobilisation du lanceur
                    const auto lock = event.attack.lockDuration;
                    AddFlames(center, delay, lock > core::Seconds{0.0f} ? lock : defaultFlameDuration);
                    break;
                }
            }
        }
    }

    void Effects::AddThrow(const EffectSprite sprite, const core::GridPos from, const core::GridPos to,
                           const core::Seconds flight) {
        if (flight <= core::Seconds{0.0f}) {
            return;
        }
        // Trajectoire en cloche : départ de la main, arrivée exacte au centre de la case visée au bout de flight
        const auto hand = TileCenter(from);
        const auto start = ScreenPos{hand.x, hand.y - handHeight};
        const auto end = TileCenter(to);
        const auto time = flight.count();
        const auto velocity = ScreenPos{
            (end.x - start.x) / time,
            (end.y - start.y) / time - throwGravity * time / 2.0f
        };
        particles.push_back(Particle{sprite, start, velocity, throwGravity, Lifetime{core::Seconds{0.0f}, flight}});
    }

    void Effects::AddFlames(const ScreenPos center, const core::Seconds delay, const core::Seconds burn) {
        // Braises et fumée au hasard pendant que les flammes brûlent
        const auto lastSpark = std::max(0.0f, (burn - emberDuration).count());
        AddStill(EffectSprite::Flame, ScreenPos{center.x, center.y - flameLift}, delay, burn);
        for (auto ember = 0; ember < 3; ++ember) {
            const auto emberDelay = delay + core::Seconds{RandomBetween(0.0f, lastSpark)};
            const auto drift = ScreenPos{RandomBetween(-10.0f, 10.0f), -35.0f};
            particles.push_back(Particle{EffectSprite::Ember, ScreenPos{center.x + RandomBetween(-6.0f, 6.0f), center.y - 4.0f},
                                         drift, 0.0f, Lifetime{emberDelay, emberDuration}});
        }
        const auto smokeDelay = delay + core::Seconds{RandomBetween(0.0f, lastSpark)};
        particles.push_back(Particle{EffectSprite::Smoke, ScreenPos{center.x, center.y - 14.0f}, ScreenPos{0.0f, -15.0f},
                                     0.0f, Lifetime{smokeDelay, smokeDuration}});
    }

    void Effects::AddStill(const EffectSprite sprite, const ScreenPos center, const core::Seconds delay,
                           const core::Seconds duration) {
        particles.push_back(Particle{sprite, center, ScreenPos{}, 0.0f, Lifetime{delay, duration}});
    }

    void Effects::AddBurst(const EffectSprite sprite, const ScreenPos center, const int count, const float speed,
                           const float gravity, const core::Seconds delay, const core::Seconds duration) {
        for (auto index = 0; index < count; ++index) {
            const auto angle = RandomBetween(0.0f, 2.0f * std::numbers::pi_v<float>);
            const auto strength = RandomBetween(speed / 2.0f, speed);
            // Projection aplatie (sol isométrique) et poussée vers le haut
            const auto velocity = ScreenPos{
                std::cos(angle) * strength,
                std::sin(angle) * strength / 2.0f - strength / 2.0f
            };
            particles.push_back(Particle{sprite, center, velocity, gravity, Lifetime{delay, duration}});
        }
    }

    void Effects::AddHits(const core::StrikeEvent& event) {
        for (const auto& hit : event.hits) {
            const auto delay = ImpactDelay(event, hit.position);
            const auto center = TileCenter(hit.position);
            damageTexts.push_back(DamageText{ScreenPos{center.x, center.y - damageTextHeight}, hit.damage,
                                             hit.target, Lifetime{delay, damageTextDuration}});
            flashes.push_back(HitFlash{hit.position, Lifetime{delay, flashDuration}});
        }
    }

    ScreenPos Effects::TileCenter(const core::GridPos pos) const noexcept {
        return GridToScreen(pos, origin);
    }

    float Effects::RandomBetween(const float low, const float high) {
        return std::uniform_real_distribution<float>{low, high}(random);
    }

}
