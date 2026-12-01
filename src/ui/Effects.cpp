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
        // Durée des flammes si l'attaque n'immobilise pas le lanceur
        constexpr core::Seconds defaultFlameDuration{1.0f};

        // Délai de propagation d'une onde par case
        constexpr core::Seconds hornStep{0.1f};
        constexpr core::Seconds batStep{0.06f};
        constexpr core::Seconds shockStep{0.1f};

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
                return molotovFlight;
            case core::AttackId::HornBlast:
                return hornStep * distance;
            case core::AttackId::BatSwing:
                return batStep * distance;
            case core::AttackId::Shockwave:
                return shockStep * distance;
            default:
                return core::Seconds{0.0f};
        }
    }

    void Effects::AddAttackEffects(const core::StrikeEvent& event) {
        if (event.attack.id == core::AttackId::Molotov || event.attack.id == core::AttackId::FuelCan) {
            AddMolotov(event);
            return;
        }
        for (const auto& tile : event.area) {
            const auto center = TileCenter(tile);
            const auto delay = ImpactDelay(event, tile);
            switch (event.attack.id) {
                // Effets provisoires des nouveaux personnages (remplacés à l'étape des effets)
                case core::AttackId::HelmetStrike:
                case core::AttackId::PackageSwing:
                case core::AttackId::ParcelThrow:
                case core::AttackId::BootKick:
                case core::AttackId::Firecracker:
                case core::AttackId::HandlebarHit:
                case core::AttackId::MudSpray:
                case core::AttackId::BrassKnuckles:
                case core::AttackId::BottleThrow:
                case core::AttackId::Wrench:
                    AddStill(EffectSprite::Impact, center, delay, impactDuration);
                    AddBurst(EffectSprite::Spark, center, 6, 70.0f, 150.0f, delay, sparkDuration);
                    break;
                case core::AttackId::HornBlast:
                case core::AttackId::Skid:
                case core::AttackId::ChainWhip:
                case core::AttackId::EngineRoar:
                    AddStill(EffectSprite::Ring, center, delay, ringDuration);
                    break;
                case core::AttackId::KnifeStab:
                    AddStill(EffectSprite::Slash, center, delay, slashDuration);
                    break;
                case core::AttackId::BatSwing:
                case core::AttackId::Landing:
                case core::AttackId::SpikedBat:
                    AddStill(EffectSprite::Smash, center, delay, smashDuration);
                    AddBurst(EffectSprite::Dust, center, 2, 25.0f, 0.0f, delay, dustDuration);
                    break;
                case core::AttackId::Shockwave:
                    AddStill(EffectSprite::Shock, center, delay, shockDuration);
                    AddBurst(EffectSprite::Dust, center, 1, 30.0f, 0.0f, delay, dustDuration);
                    break;
                case core::AttackId::Molotov:
                case core::AttackId::FuelCan:
                    break;
            }
        }
    }

    void Effects::AddMolotov(const core::StrikeEvent& event) {
        // Bouteille : trajectoire en cloche qui part de la main et retombe exactement au centre de la case visée
        const auto from = TileCenter(event.origin);
        const auto start = ScreenPos{from.x, from.y - handHeight};
        const auto to = TileCenter(event.target);
        const auto flight = molotovFlight.count();
        const auto velocity = ScreenPos{
            (to.x - start.x) / flight,
            (to.y - start.y) / flight - throwGravity * flight / 2.0f
        };
        particles.push_back(Particle{EffectSprite::Bottle, start, velocity, throwGravity, Lifetime{core::Seconds{0.0f}, molotovFlight}});

        // Flammes pendant l'immobilisation du lanceur, braises et fumée au hasard pendant qu'elles brûlent
        const auto burn = event.attack.lockDuration > core::Seconds{0.0f} ? event.attack.lockDuration : defaultFlameDuration;
        const auto lastSpark = std::max(0.0f, (burn - emberDuration).count());
        for (const auto& tile : event.area) {
            const auto center = TileCenter(tile);
            AddStill(EffectSprite::Flame, ScreenPos{center.x, center.y - flameLift}, molotovFlight, burn);
            for (auto ember = 0; ember < 3; ++ember) {
                const auto delay = molotovFlight + core::Seconds{RandomBetween(0.0f, lastSpark)};
                const auto drift = ScreenPos{RandomBetween(-10.0f, 10.0f), -35.0f};
                particles.push_back(Particle{EffectSprite::Ember, ScreenPos{center.x + RandomBetween(-6.0f, 6.0f), center.y - 4.0f},
                                             drift, 0.0f, Lifetime{delay, emberDuration}});
            }
            const auto smokeDelay = molotovFlight + core::Seconds{RandomBetween(0.0f, lastSpark)};
            particles.push_back(Particle{EffectSprite::Smoke, ScreenPos{center.x, center.y - 14.0f}, ScreenPos{0.0f, -15.0f},
                                         0.0f, Lifetime{smokeDelay, smokeDuration}});
        }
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
