// Tests unitaires du module ui.impact : choix des réactions à une frappe, secousse de l'écran
// et arrêt à l'impact (logique pure, sans raylib).
#include <catch2/catch_all.hpp>
#include <cmath>
#include <vector>

import core.grid;
import core.attacks;
import core.game;
import ui.isoMath;
import ui.effects;
import ui.impact;

using namespace core;
using namespace ui;

namespace {

    // Frappe de attack depuis from vers target (zone : la case visée), avec les entités touchées hits
    StrikeEvent MakeEvent(const Attack& attack, const GridPos from, const GridPos target, const std::vector<Hit>& hits = {}) {
        return StrikeEvent{attack, from, target, std::vector<GridPos>{target}, hits};
    }

    // Renvoie la longueur de offset (pixels)
    float LengthOf(const ScreenPos offset) {
        return std::hypot(offset.x, offset.y);
    }

}

TEST_CASE("Reactions : boss et explosions secouent, coups normaux non", "[impact]") {
    STATIC_REQUIRE(ShakesScreen(AttackId::Shockwave));
    STATIC_REQUIRE(ShakesScreen(AttackId::CarCharge));
    STATIC_REQUIRE(ShakesScreen(AttackId::Firecracker));
    STATIC_REQUIRE_FALSE(ShakesScreen(AttackId::HelmetStrike));
    STATIC_REQUIRE_FALSE(ShakesScreen(AttackId::KnifeStab));

    // Coup de casque dans le vide : rien
    const auto miss = ImpactOf(MakeEvent(helmetStrike, GridPos{1, 1}, GridPos{2, 1}));
    CHECK_FALSE(miss.shakeDelay);
    CHECK_FALSE(miss.hitStop);
}

TEST_CASE("Reactions : coup au corps a corps qui touche, arret a l'impact sans secousse", "[impact]") {
    const auto hit = Hit{GridPos{2, 1}, 25, HitTarget::Hostile, 7};
    const auto impact = ImpactOf(MakeEvent(helmetStrike, GridPos{1, 1}, GridPos{2, 1}, {hit}));
    CHECK(impact.hitStop);
    CHECK_FALSE(impact.shakeDelay);
}

TEST_CASE("Reactions : le joueur touche secoue l'ecran a l'arrivee du coup", "[impact]") {
    const auto hit = Hit{GridPos{2, 1}, 8, HitTarget::Player, 1};
    const auto event = MakeEvent(knifeStab, GridPos{1, 1}, GridPos{1, 1}, {hit});
    const auto impact = ImpactOf(event);
    REQUIRE(impact.shakeDelay);
    CHECK(*impact.shakeDelay == Effects::ImpactDelay(event, hit.position));
    CHECK(impact.hitStop);
}

TEST_CASE("Reactions : objet lance, secousse a l'atterrissage et pas d'arret a l'impact", "[impact]") {
    const auto hit = Hit{GridPos{5, 1}, 20, HitTarget::Hostile, 3};
    const auto impact = ImpactOf(MakeEvent(firecracker, GridPos{1, 1}, GridPos{5, 1}, {hit}));
    REQUIRE(impact.shakeDelay);
    CHECK(*impact.shakeDelay == Effects::quickThrowFlight);
    CHECK_FALSE(impact.hitStop);
}

TEST_CASE("Secousse : forte au coup, nulle a la fin, bornee", "[impact]") {
    STATIC_REQUIRE(ShakeAmplitude(Seconds{0.0f}) == shakeStrength);
    STATIC_REQUIRE(ShakeAmplitude(shakeDuration) == 0.0f);
    STATIC_REQUIRE(ShakeAmplitude(Seconds{-0.1f}) == 0.0f);
    STATIC_REQUIRE(ShakeAmplitude(shakeDuration / 2.0f) < shakeStrength);

    auto shake = ScreenShake{};
    CHECK(LengthOf(shake.Offset()) == 0.0f);
    // Plusieurs coups en même temps : jamais plus fort qu'un seul
    for (auto kick = 0; kick < 20; ++kick) {
        shake.Kick(Seconds{0.0f});
    }
    for (auto frame = 0; frame < 30; ++frame) {
        shake.Update(Seconds{1.0f / 60.0f});
        CHECK(LengthOf(shake.Offset()) <= shakeStrength + 0.001f);
    }
    // Après la durée : plus de secousse
    shake.Update(shakeDuration);
    CHECK(LengthOf(shake.Offset()) == 0.0f);
}

TEST_CASE("Secousse : attend l'arrivee du coup, oubliee par Clear", "[impact]") {
    auto shake = ScreenShake{};
    shake.Kick(Seconds{0.2f});
    shake.Update(Seconds{0.1f});
    CHECK(LengthOf(shake.Offset()) == 0.0f);
    shake.Update(Seconds{0.11f});
    CHECK(LengthOf(shake.Offset()) > 0.0f);

    shake.Clear();
    CHECK(LengthOf(shake.Offset()) == 0.0f);
    // Durée négative ignorée
    shake.Kick(Seconds{0.0f});
    shake.Update(Seconds{-1.0f});
    CHECK(LengthOf(shake.Offset()) >= 0.0f);
}

TEST_CASE("Arret a l'impact : la partie recoit 0 pendant 0,06 s, puis le temps normal", "[impact]") {
    auto stop = HitStop{};
    CHECK_FALSE(stop.IsActive());
    CHECK(stop.Consume(Seconds{0.016f}) == Seconds{0.016f});

    stop.Trigger();
    CHECK(stop.IsActive());
    CHECK(stop.Consume(Seconds{0.05f}) == Seconds{0.0f});
    // Image à cheval : seule la fin de l'image est donnée à la partie
    CHECK(stop.Consume(Seconds{0.03f}).count() == Catch::Approx(0.02f).margin(0.0001));
    CHECK_FALSE(stop.IsActive());

    // Pas de cumul : deux coups d'affilée figent toujours 0,06 s au plus
    stop.Trigger();
    stop.Trigger();
    CHECK(stop.Consume(Seconds{0.1f}).count() == Catch::Approx(0.04f).margin(0.0001));

    stop.Trigger();
    stop.Clear();
    CHECK_FALSE(stop.IsActive());
    CHECK(stop.Consume(Seconds{-1.0f}) == Seconds{0.0f});
}
