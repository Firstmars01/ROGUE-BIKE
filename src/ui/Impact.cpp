// Module ui.impact (implémentation).
module;
import std;

module ui.impact;

import ui.effects;

namespace ui {

    namespace {
        constexpr float fullTurn{2.0f * std::numbers::pi_v<float>};
        constexpr core::Seconds oscillationPeriod{1.0f};   // Les deux fréquences font un nombre entier de tours en 1 s
    }

    Impact ImpactOf(const core::StrikeEvent& event) {
        auto impact = Impact{};
        // Arrivée du coup sur le joueur s'il est touché, sinon sur la case visée
        const auto playerHit = std::ranges::find(event.hits, core::HitTarget::Player, &core::Hit::target);
        if (playerHit != event.hits.end()) {
            impact.shakeDelay = Effects::ImpactDelay(event, playerHit->position);
        } else if (ShakesScreen(event.attack.id)) {
            impact.shakeDelay = Effects::ImpactDelay(event, event.target);
        }
        // Arrêt à l'impact seulement si un coup touche tout de suite (pas pendant le vol d'un objet lancé)
        impact.hitStop = std::ranges::any_of(event.hits, [&event](const core::Hit& hit) {
            return Effects::ImpactDelay(event, hit.position) <= core::Seconds{0.0f};
        });
        return impact;
    }

    void ScreenShake::Kick(const core::Seconds delay) {
        if (ages.size() >= maxShakes) {
            return;
        }
        ages.push_back(delay > core::Seconds{0.0f} ? -delay : core::Seconds{0.0f});
    }

    void ScreenShake::Update(const core::Seconds elapsed) {
        if (elapsed <= core::Seconds{0.0f}) {
            return;
        }
        clock = core::Seconds{std::fmod((clock + elapsed).count(), oscillationPeriod.count())};
        for (auto& age : ages) {
            age += elapsed;
        }
        std::erase_if(ages, [](const core::Seconds age) { return age >= shakeDuration; });
    }

    ScreenPos ScreenShake::Offset() const {
        // Plusieurs coups en même temps : on garde le plus fort (la secousse reste bornée)
        auto amplitude = 0.0f;
        for (const auto age : ages) {
            amplitude = std::max(amplitude, ShakeAmplitude(age));
        }
        // Deux oscillations de fréquences différentes ; divisées par √2 : longueur au plus amplitude
        const auto scale = amplitude / std::numbers::sqrt2_v<float>;
        const auto turns = clock.count();
        return ScreenPos{scale * std::sin(fullTurn * shakeFrequencyX * turns),
                         scale * std::cos(fullTurn * shakeFrequencyY * turns)};
    }

    void ScreenShake::Clear() noexcept {
        ages.clear();
        clock = core::Seconds{0.0f};
    }

    void HitStop::Trigger() noexcept {
        remaining = hitStopDuration;
    }

    core::Seconds HitStop::Consume(const core::Seconds elapsed) noexcept {
        if (elapsed <= core::Seconds{0.0f}) {
            return core::Seconds{0.0f};
        }
        const auto frozen = std::min(remaining, elapsed);
        remaining -= frozen;
        return elapsed - frozen;
    }

    bool HitStop::IsActive() const noexcept {
        return remaining > core::Seconds{0.0f};
    }

    void HitStop::Clear() noexcept {
        remaining = core::Seconds{0.0f};
    }

}
