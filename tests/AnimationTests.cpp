// Tests unitaires du module ui.animation : durées, trajectoires (glissement, saut, glissade)
// et suivi des entités par l'animateur (logique pure, sans raylib).
#include <catch2/catch_all.hpp>
#include <vector>

import core.grid;
import core.attacks;
import core.entities;
import ui.isoMath;
import ui.animation;

using namespace core;
using namespace ui;

namespace {

    constexpr auto origin = ScreenPos{100.0f, 50.0f};
    constexpr auto playerId = EntityId{1};

    // Renvoie un animateur qui suit déjà l'entité playerId sur la case start
    Animator TrackedAt(const GridPos start, const MotionKind kind) {
        auto animator = Animator{origin};
        animator.Track(playerId, start, kind);
        return animator;
    }

    // Indique si a et b sont le même point (à un millième de pixel près)
    bool SamePoint(const ScreenPos a, const ScreenPos b) {
        return a.x == Catch::Approx(b.x).margin(0.001) && a.y == Catch::Approx(b.y).margin(0.001);
    }

}

TEST_CASE("Durees : glissement et saut fixes, glissade selon la distance (bornee)", "[animation]") {
    STATIC_REQUIRE(MotionDuration(MotionKind::Glide, 5) == glideDuration);
    STATIC_REQUIRE(MotionDuration(MotionKind::Hop, 5) == hopDuration);
    STATIC_REQUIRE(MotionDuration(MotionKind::Dash, 3) == dashStepDuration * 3.0f);
    STATIC_REQUIRE(MotionDuration(MotionKind::Dash, 0) == dashStepDuration);
    STATIC_REQUIRE(MotionDuration(MotionKind::Dash, 1000) == dashStepDuration * static_cast<float>(maxDashTiles));
}

TEST_CASE("Trajectoire : depart, arrivee et cloche du saut", "[animation]") {
    const auto from = ScreenPos{0.0f, 0.0f};
    const auto to = ScreenPos{32.0f, 16.0f};
    auto hop = Motion{from, to, MotionKind::Hop, hopDuration, Seconds{0.0f}};
    CHECK(SamePoint(MotionPosition(hop), from));

    // À mi-chemin : au milieu, soulevé de toute la hauteur du saut
    hop.elapsed = hopDuration / 2.0f;
    CHECK(SamePoint(MotionPosition(hop), ScreenPos{16.0f, 8.0f - hopHeight}));

    hop.elapsed = hopDuration;
    CHECK(SamePoint(MotionPosition(hop), to));

    // Le glissement reste au sol et ralentit à l'arrivée (déjà aux 3/4 à mi-temps)
    const auto glide = Motion{from, to, MotionKind::Glide, glideDuration, glideDuration / 2.0f};
    CHECK(SamePoint(MotionPosition(glide), ScreenPos{24.0f, 12.0f}));

    // Durée nulle : directement à l'arrivée
    CHECK(SamePoint(MotionPosition(Motion{from, to, MotionKind::Dash, Seconds{0.0f}, Seconds{0.0f}}), to));
}

TEST_CASE("Animateur : premiere apparition sur place, puis mouvement jusqu'a la case", "[animation]") {
    auto animator = TrackedAt(GridPos{2, 2}, MotionKind::Glide);
    const auto fallback = ScreenPos{-1.0f, -1.0f};
    CHECK_FALSE(animator.IsMoving(playerId));
    CHECK(SamePoint(animator.PositionOf(playerId, fallback), fallback));

    animator.Track(playerId, GridPos{3, 2}, MotionKind::Glide);
    CHECK(animator.IsMoving(playerId));
    CHECK(SamePoint(animator.PositionOf(playerId, fallback), GridToScreen(GridPos{2, 2}, origin)));

    animator.Update(glideDuration);
    CHECK_FALSE(animator.IsMoving(playerId));
    CHECK(SamePoint(animator.PositionOf(playerId, fallback), fallback));
}

TEST_CASE("Animateur : un mouvement interrompu repart de la position affichee", "[animation]") {
    auto animator = TrackedAt(GridPos{2, 2}, MotionKind::Glide);
    animator.Track(playerId, GridPos{3, 2}, MotionKind::Glide);
    animator.Update(glideDuration / 2.0f);
    const auto halfway = animator.PositionOf(playerId, ScreenPos{});

    animator.Track(playerId, GridPos{4, 2}, MotionKind::Glide);
    CHECK(SamePoint(animator.PositionOf(playerId, ScreenPos{}), halfway));
}

TEST_CASE("Animateur : le recul attendu devient une glissade, une seule fois", "[animation]") {
    auto animator = TrackedAt(GridPos{2, 2}, MotionKind::Hop);
    animator.ExpectDash(playerId);
    animator.Track(playerId, GridPos{5, 2}, MotionKind::Hop);
    // Glissade de 3 cases : finie après 3 × dashStepDuration, bien avant la fin d'un saut
    animator.Update(dashStepDuration * 3.0f);
    CHECK_FALSE(animator.IsMoving(playerId));

    animator.Track(playerId, GridPos{6, 2}, MotionKind::Hop);
    animator.Update(dashStepDuration * 3.0f);
    CHECK(animator.IsMoving(playerId));
}

TEST_CASE("Animateur : entrees invalides ignorees, entites mortes oubliees", "[animation]") {
    auto animator = TrackedAt(GridPos{2, 2}, MotionKind::Glide);
    animator.Track(playerId, GridPos{3, 2}, MotionKind::Glide);

    // Durée négative : aucun avancement
    animator.Update(Seconds{-1.0f});
    CHECK(animator.IsMoving(playerId));

    // Identifiant 0 : jamais suivi
    animator.Track(EntityId{0}, GridPos{1, 1}, MotionKind::Glide);
    animator.Track(EntityId{0}, GridPos{2, 1}, MotionKind::Glide);
    CHECK_FALSE(animator.IsMoving(EntityId{0}));

    // Plus dans la liste des vivants : oubliée, réapparaît sans mouvement
    animator.Retain(std::vector<EntityId>{});
    CHECK_FALSE(animator.IsMoving(playerId));
    animator.Track(playerId, GridPos{8, 8}, MotionKind::Glide);
    CHECK_FALSE(animator.IsMoving(playerId));

    animator.Track(playerId, GridPos{9, 8}, MotionKind::Glide);
    animator.Clear();
    CHECK_FALSE(animator.IsMoving(playerId));
}
