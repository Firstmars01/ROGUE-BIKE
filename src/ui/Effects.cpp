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
        const auto distance = static_cast<float>(core::ChebyshevDistance(event.origin, tile));
        switch (event.attack.id) {
            case core::AttackId::Molotov:
            case core::AttackId::FuelCan:
            case core::AttackId::ParcelThrow:
            case core::AttackId::BottleThrow:
                return throwFlight;
            case core::AttackId::Firecracker:
            case core::AttackId::MudSpray:
                return quickThrowFlight;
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
        switch (id) {
            case core::AttackId::Molotov:
                return EffectSprite::Bottle;
            case core::AttackId::FuelCan:
                return EffectSprite::Can;
            case core::AttackId::ParcelThrow:
                return EffectSprite::Parcel;
            case core::AttackId::BottleThrow:
                return EffectSprite::GlassBottle;
            case core::AttackId::Firecracker:
                return EffectSprite::Firecracker;
            case core::AttackId::MudSpray:
                return EffectSprite::MudBall;
            default:
                return std::nullopt;
        }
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
        switch (event.attack.id) {
            // Coups au corps à corps : impact, plus ou moins d'étincelles ou de poussière selon la force
            case core::AttackId::HelmetStrike:
                AddStill(EffectSprite::Impact, center, delay, impactDuration);
                AddBurst(EffectSprite::Spark, center, 6, 70.0f, 150.0f, delay, sparkDuration);
                break;
            case core::AttackId::BootKick:
            case core::AttackId::ParcelThrow:
                AddStill(EffectSprite::Impact, center, delay, impactDuration);
                AddBurst(EffectSprite::Dust, center, 2, 25.0f, 0.0f, delay, dustDuration);
                break;
            case core::AttackId::HandlebarHit:
                AddStill(EffectSprite::Impact, center, delay, impactDuration);
                AddBurst(EffectSprite::Spark, center, 4, 60.0f, 150.0f, delay, sparkDuration);
                break;
            case core::AttackId::BrassKnuckles:
                AddStill(EffectSprite::Impact, center, delay, impactDuration);
                AddBurst(EffectSprite::Spark, center, 8, 80.0f, 150.0f, delay, sparkDuration);
                break;
            case core::AttackId::Wrench:
                AddStill(EffectSprite::Impact, center, delay, impactDuration);
                AddBurst(EffectSprite::Spark, center, 10, 90.0f, 150.0f, delay, sparkDuration);
                break;
            case core::AttackId::PackageSwing:
                AddStill(EffectSprite::Swoosh, center, delay, swooshDuration);
                AddBurst(EffectSprite::Dust, center, 2, 25.0f, 0.0f, delay, dustDuration);
                break;
            case core::AttackId::KnifeStab:
                AddStill(EffectSprite::Slash, center, delay, slashDuration);
                break;
            // Zones autour de l'attaquant
            case core::AttackId::HornBlast:
                AddStill(EffectSprite::Ring, center, delay, ringDuration);
                break;
            case core::AttackId::Skid:
                AddBurst(EffectSprite::Dust, center, 4, 40.0f, 0.0f, delay, dustDuration);
                AddBurst(EffectSprite::Smoke, center, 1, 15.0f, 0.0f, delay, smokeDuration);
                break;
            case core::AttackId::ChainWhip:
                AddStill(EffectSprite::Chain, center, delay, chainDuration);
                AddBurst(EffectSprite::Spark, center, 2, 50.0f, 150.0f, delay, sparkDuration);
                break;
            case core::AttackId::BatSwing:
                AddStill(EffectSprite::Smash, center, delay, smashDuration);
                AddBurst(EffectSprite::Dust, center, 2, 25.0f, 0.0f, delay, dustDuration);
                break;
            case core::AttackId::Landing:
                AddStill(EffectSprite::Smash, center, delay, smashDuration);
                AddBurst(EffectSprite::Dust, center, 3, 30.0f, 0.0f, delay, dustDuration);
                break;
            case core::AttackId::SpikedBat:
                AddStill(EffectSprite::Smash, center, delay, smashDuration);
                AddStill(EffectSprite::Slash, center, delay, slashDuration);
                break;
            case core::AttackId::Shockwave:
                AddStill(EffectSprite::Shock, center, delay, shockDuration);
                AddBurst(EffectSprite::Dust, center, 1, 30.0f, 0.0f, delay, dustDuration);
                break;
            case core::AttackId::EngineRoar:
                AddStill(EffectSprite::Exhaust, center, delay, exhaustDuration);
                AddBurst(EffectSprite::Smoke, center, 1, 15.0f, 0.0f, delay, smokeDuration);
                break;
            // Objets lancés : effet à l'arrivée
            case core::AttackId::Firecracker:
                AddStill(EffectSprite::Blast, center, delay, blastDuration);
                AddBurst(EffectSprite::Spark, center, 5, 80.0f, 150.0f, delay, sparkDuration);
                break;
            case core::AttackId::MudSpray:
                AddStill(EffectSprite::Mud, center, delay, mudDuration);
                AddBurst(EffectSprite::Dust, center, 2, 30.0f, 120.0f, delay, dustDuration);
                break;
            case core::AttackId::BottleThrow:
                AddBurst(EffectSprite::Glass, center, 6, 70.0f, 160.0f, delay, glassDuration);
                break;
            case core::AttackId::Molotov:
            case core::AttackId::FuelCan: {
                // Flammes pendant l'immobilisation du lanceur
                const auto burn = event.attack.lockDuration > core::Seconds{0.0f} ? event.attack.lockDuration : defaultFlameDuration;
                AddFlames(center, delay, burn);
                break;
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
