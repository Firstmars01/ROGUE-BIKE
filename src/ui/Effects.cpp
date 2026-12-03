// Module ui.effects (implémentation) : recettes des effets de chaque attaque.
module;
import std;

module ui.effects;

import core.skills;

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
        constexpr core::Seconds muzzleDuration{0.15f};
        constexpr core::Seconds caneDuration{0.3f};
        constexpr core::Seconds healDuration{0.8f};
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

        // Effets des événements de progression
        constexpr core::Seconds stunRingDuration{0.45f};
        // Flamme d'une tranche de brûlure : elle dure jusqu'à la tranche suivante
        constexpr core::Seconds burnFlameDuration{core::burnDuration / static_cast<float>(core::burnTicks)};

        // Indique si un effet qui clignote (phases de period) est allumé à cette image : apparu, pas terminé,
        // et dans une phase paire
        bool IsLit(const Lifetime& time, const core::Seconds period) noexcept {
            return HasStarted(time) && !IsOver(time) && static_cast<int>(LocalTime(time) / period) % 2 == 0;
        }

        // Renvoie le type de texte des dégâts reçus par target
        TextKind DamageKindFor(const core::HitTarget target) noexcept {
            switch (target) {
                case core::HitTarget::Player:
                    return TextKind::PlayerDamage;
                case core::HitTarget::Civilian:
                    return TextKind::CivilianDamage;
                case core::HitTarget::Hostile:
                    break;
            }
            return TextKind::HostileDamage;
        }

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
                case core::AttackId::PoliceShot:
                    return Throw{EffectSprite::Bullet, Effects::bulletFlight};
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
                // Boss : impact des balles, coup de canne, poussière et fumée de la charge
                case core::AttackId::PoliceShot:
                    return {Still(EffectSprite::Impact, impactDuration), Burst(EffectSprite::Spark, 4, 60.0f, 150.0f, sparkDuration)};
                case core::AttackId::CaneStrike:
                    return {Still(EffectSprite::Cane, caneDuration), Burst(EffectSprite::Dust, 1, 20.0f, 0.0f, dustDuration)};
                case core::AttackId::CarCharge:
                    return {Burst(EffectSprite::Dust, 3, 35.0f, 0.0f, dustDuration), Burst(EffectSprite::Smoke, 1, 15.0f, 0.0f, smokeDuration)};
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
        std::ranges::for_each(floatingTexts, age);
        std::ranges::for_each(flashes, age);
        std::ranges::for_each(attackFlashes, age);

        const auto over = [](const auto& effect) { return IsOver(effect.time); };
        std::erase_if(particles, over);
        std::erase_if(floatingTexts, over);
        std::erase_if(flashes, over);
        std::erase_if(attackFlashes, over);

        if (banner) {
            age(*banner);
            if (IsOver(banner->time)) {
                banner.reset();
            }
        }
    }

    void Effects::Clear() noexcept {
        particles.clear();
        floatingTexts.clear();
        flashes.clear();
        attackFlashes.clear();
        banner.reset();
    }

    void Effects::AddBossEvent(const core::BossEvent& event) {
        switch (event.kind) {
            case core::BossEventKind::Appeared:
                banner = Banner{std::format("Boss : {} !", event.name), Lifetime{core::Seconds{0.0f}, bannerDuration}};
                break;
            case core::BossEventKind::Healed: {
                const auto center = TileCenter(event.position);
                AddText(event.position, std::format("+{}", event.amount), TextKind::Heal, core::Seconds{0.0f}, damageTextDuration);
                AddStill(EffectSprite::Heal, ScreenPos{center.x, center.y - damageTextHeight / 2.0f}, core::Seconds{0.0f},
                         healDuration);
                break;
            }
        }
    }

    const std::optional<Banner>& Effects::GetBanner() const noexcept {
        return banner;
    }

    bool Effects::IsFlashing(const core::GridPos position) const {
        return std::ranges::any_of(flashes, [position](const HitFlash& flash) {
            return flash.position == position && IsLit(flash.time, flashPeriod);
        });
    }

    bool Effects::IsAttackFlashing(const std::size_t index) const {
        return std::ranges::any_of(attackFlashes, [index](const AttackFlash& flash) {
            return flash.attackIndex == index && IsLit(flash.time, rankFlashPeriod);
        });
    }

    void Effects::AddSkillEvent(const core::SkillEvent& event) {
        const auto center = TileCenter(event.position);
        switch (event.kind) {
            case core::SkillEventKind::RankUp:
                AddText(event.position, std::format("Rang {} !", event.amount), TextKind::RankUp,
                        core::Seconds{0.0f}, rankTextDuration);
                AddBurst(EffectSprite::Spark, center, 8, 80.0f, 150.0f, core::Seconds{0.0f}, sparkDuration);
                attackFlashes.push_back(AttackFlash{event.attackIndex, Lifetime{core::Seconds{0.0f}, rankFlashDuration}});
                break;
            case core::SkillEventKind::Burn:
                AddText(event.position, std::format("-{}", event.amount), TextKind::BurnDamage,
                        core::Seconds{0.0f}, damageTextDuration);
                AddStill(EffectSprite::Flame, ScreenPos{center.x, center.y - flameLift}, core::Seconds{0.0f}, burnFlameDuration);
                AddBurst(EffectSprite::Ember, center, 2, 30.0f, -20.0f, core::Seconds{0.0f}, emberDuration);
                break;
            case core::SkillEventKind::Stun:
                AddStill(EffectSprite::Ring, center, core::Seconds{0.0f}, stunRingDuration);
                AddBurst(EffectSprite::Spark, center, 3, 40.0f, 150.0f, core::Seconds{0.0f}, sparkDuration);
                break;
            case core::SkillEventKind::Knockback:
                AddBurst(EffectSprite::Dust, center, 4, 40.0f, 0.0f, core::Seconds{0.0f}, dustDuration);
                break;
            case core::SkillEventKind::Lifesteal:
                AddText(event.position, std::format("+{}", event.amount), TextKind::Heal,
                        core::Seconds{0.0f}, damageTextDuration);
                break;
        }
    }

    const std::vector<Particle>& Effects::GetParticles() const noexcept {
        return particles;
    }

    const std::vector<FloatingText>& Effects::GetFloatingTexts() const noexcept {
        return floatingTexts;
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
            case core::AttackId::CarCharge:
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
        AddOriginEffect(event);
        // Projectile seulement vers une autre case (le tir en croix du policier part de lui dans les 4 directions)
        if (const auto projectile = ProjectileOf(event.attack.id); projectile && event.target != event.origin) {
            AddThrow(*projectile, event.origin, event.target, ImpactDelay(event, event.target));
        }
        for (const auto& tile : event.area) {
            AddTileEffect(event, tile, ImpactDelay(event, tile));
        }
    }

    void Effects::AddOriginEffect(const core::StrikeEvent& event) {
        const auto center = TileCenter(event.origin);
        switch (event.attack.id) {
            case core::AttackId::PoliceShot:
                AddStill(EffectSprite::Muzzle, ScreenPos{center.x, center.y - handHeight}, core::Seconds{0.0f}, muzzleDuration);
                break;
            case core::AttackId::CarCharge:
                AddBurst(EffectSprite::Smoke, center, 2, 20.0f, 0.0f, core::Seconds{0.0f}, smokeDuration);
                break;
            default:
                break;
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
            AddText(hit.position, std::format("-{}", hit.damage), DamageKindFor(hit.target), delay, damageTextDuration);
            flashes.push_back(HitFlash{hit.position, Lifetime{delay, flashDuration}});
        }
    }

    void Effects::AddText(const core::GridPos pos, std::string text, const TextKind kind, const core::Seconds delay,
                          const core::Seconds duration) {
        const auto center = TileCenter(pos);
        floatingTexts.push_back(FloatingText{ScreenPos{center.x, center.y - damageTextHeight}, std::move(text), kind,
                                             Lifetime{delay, duration}});
    }

    ScreenPos Effects::TileCenter(const core::GridPos pos) const noexcept {
        return GridToScreen(pos, origin);
    }

    float Effects::RandomBetween(const float low, const float high) {
        return std::uniform_real_distribution<float>{low, high}(random);
    }

}
