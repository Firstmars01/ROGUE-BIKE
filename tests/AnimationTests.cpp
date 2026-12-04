// Tests unitaires du module ui.animation : durées, trajectoires (glissement, saut, glissade), recul, postures,
// caméra qui suit en douceur et suivi des entités par l'animateur (logique pure, sans raylib).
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

TEST_CASE("Repos : balancement borne, respiration autour de 1, decalage selon l'identifiant", "[animation]") {
    const auto id = GENERATE(range(EntityId{1}, EntityId{50}));
    for (auto step = 0; step <= 40; ++step) {
        const auto pose = IdlePose(breathPeriod * (static_cast<float>(step) / 40.0f), id);
        CHECK(pose.lift >= -0.001f);
        CHECK(pose.lift <= bobHeight + 0.001f);
        CHECK(pose.stretch >= 1.0f - breathAmount - 0.001f);
        CHECK(pose.stretch <= 1.0f + breathAmount + 0.001f);
        CHECK(pose.tilt == 0.0f);
    }
    // Deux entités voisines ne sont pas dans la même posture au même instant
    CHECK(IdlePose(Seconds{0.0f}, id).lift != Catch::Approx(IdlePose(Seconds{0.0f}, id + 1).lift));
}

TEST_CASE("Repos : la posture se repete toutes les breathPeriod", "[animation]") {
    const auto early = IdlePose(Seconds{0.3f}, EntityId{3});
    const auto later = IdlePose(Seconds{0.3f} + breathPeriod, EntityId{3});
    CHECK(early.lift == Catch::Approx(later.lift).margin(0.001));
    CHECK(early.stretch == Catch::Approx(later.stretch).margin(0.001));
}

TEST_CASE("Inclinaison : vers le sens du mouvement, maximale au milieu, nulle aux extremites", "[animation]") {
    auto right = Motion{ScreenPos{0.0f, 0.0f}, ScreenPos{32.0f, 16.0f}, MotionKind::Glide, glideDuration, Seconds{0.0f}};
    CHECK(MotionTilt(right) == Catch::Approx(0.0f).margin(0.001));
    right.elapsed = glideDuration / 2.0f;
    CHECK(MotionTilt(right) == Catch::Approx(tiltDegrees));
    right.elapsed = glideDuration;
    CHECK(MotionTilt(right) == Catch::Approx(0.0f).margin(0.001));

    const auto left = Motion{ScreenPos{32.0f, 0.0f}, ScreenPos{0.0f, 16.0f}, MotionKind::Glide, glideDuration,
                             glideDuration / 2.0f};
    CHECK(MotionTilt(left) == Catch::Approx(-tiltDegrees));
    // Mouvement vertical à l'écran : pas d'inclinaison
    const auto down = Motion{ScreenPos{0.0f, 0.0f}, ScreenPos{0.0f, 32.0f}, MotionKind::Glide, glideDuration,
                             glideDuration / 2.0f};
    CHECK(MotionTilt(down) == 0.0f);
}

TEST_CASE("Posture : inclinee en mouvement, au repos sinon", "[animation]") {
    auto animator = TrackedAt(GridPos{2, 2}, MotionKind::Glide);
    animator.Track(playerId, GridPos{3, 2}, MotionKind::Glide);
    animator.Update(glideDuration / 2.0f);
    CHECK(animator.PoseOf(playerId).tilt != 0.0f);
    CHECK(animator.PoseOf(playerId).lift == 0.0f);

    animator.Update(glideDuration);
    CHECK(animator.PoseOf(playerId).tilt == 0.0f);
}

TEST_CASE("Camera : rejoint sa cible en 0,2 s, quel que soit le nombre d'images", "[animation]") {
    const auto start = ScreenPos{0.0f, 0.0f};
    const auto target = ScreenPos{64.0f, 32.0f};
    // Une seule grande image ou 12 petites (60 images/s) : même trajet
    const auto oneStep = FollowStep(start, target, Seconds{0.1f});
    auto manySteps = start;
    for (auto frame = 0; frame < 6; ++frame) {
        manySteps = FollowStep(manySteps, target, Seconds{0.1f / 6.0f});
    }
    CHECK(SamePoint(oneStep, manySteps));

    // Après 0,2 s : à plus de 98 % du chemin ; puis arrivée exacte
    const auto after = FollowStep(start, target, Seconds{0.2f});
    CHECK(after.x > 0.98f * target.x);
    CHECK(SamePoint(FollowStep(after, target, Seconds{1.0f}), target));

    // Durée négative ou nulle : la caméra ne bouge pas
    CHECK(SamePoint(FollowStep(start, target, Seconds{-1.0f}), start));
    CHECK(SamePoint(FollowStep(start, target, Seconds{0.0f}), start));
}

TEST_CASE("Camera : placee directement la premiere fois et apres Clear", "[animation]") {
    auto camera = CameraFollow{};
    const auto fallback = ScreenPos{5.0f, 5.0f};
    CHECK(SamePoint(camera.FocusOr(fallback), fallback));

    camera.Follow(ScreenPos{100.0f, 50.0f}, Seconds{0.0f});
    CHECK(SamePoint(camera.FocusOr(fallback), ScreenPos{100.0f, 50.0f}));

    camera.Follow(ScreenPos{200.0f, 50.0f}, Seconds{0.01f});
    CHECK(camera.FocusOr(fallback).x > 100.0f);
    CHECK(camera.FocusOr(fallback).x < 200.0f);

    camera.Clear();
    camera.Follow(ScreenPos{0.0f, 0.0f}, Seconds{0.01f});
    CHECK(SamePoint(camera.FocusOr(fallback), ScreenPos{0.0f, 0.0f}));
}

TEST_CASE("Recul : d'un coup, puis retour en place", "[animation]") {
    STATIC_REQUIRE(RecoilDistance(Seconds{0.0f}) == recoilDistance);
    STATIC_REQUIRE(RecoilDistance(recoilDuration) == 0.0f);
    STATIC_REQUIRE(RecoilDistance(Seconds{-0.1f}) == 0.0f);

    auto animator = TrackedAt(GridPos{2, 2}, MotionKind::Glide);
    const auto home = GridToScreen(GridPos{2, 2}, origin);
    // Coup venu de la case de gauche (à l'écran) : recul vers la droite
    const auto from = ScreenPos{home.x - 10.0f, home.y};
    animator.Recoil(playerId, from, Seconds{0.0f});
    CHECK(SamePoint(animator.PositionOf(playerId, home), ScreenPos{home.x + recoilDistance, home.y}));
    CHECK_FALSE(animator.IsMoving(playerId));   // le recul n'empêche pas d'agir

    animator.Update(recoilDuration);
    CHECK(SamePoint(animator.PositionOf(playerId, home), home));
}

TEST_CASE("Recul : attend l'arrivee du coup, ignore les cas invalides", "[animation]") {
    auto animator = TrackedAt(GridPos{2, 2}, MotionKind::Glide);
    const auto home = GridToScreen(GridPos{2, 2}, origin);
    animator.Recoil(playerId, ScreenPos{home.x, home.y - 10.0f}, Seconds{0.3f});
    CHECK(SamePoint(animator.PositionOf(playerId, home), home));
    animator.Update(Seconds{0.3f});
    CHECK(animator.PositionOf(playerId, home).y > home.y);

    // Coup venu de l'entité elle-même ou entité inconnue : rien
    auto still = TrackedAt(GridPos{2, 2}, MotionKind::Glide);
    still.Recoil(playerId, home, Seconds{0.0f});
    still.Recoil(EntityId{99}, ScreenPos{}, Seconds{0.0f});
    CHECK(SamePoint(still.PositionOf(playerId, home), home));
    CHECK(SamePoint(still.PositionOf(EntityId{99}, home), home));
}

TEST_CASE("Fondu : du sombre a la couleur normale en revealDuration", "[animation][fog]") {
    STATIC_REQUIRE(RevealProgress(Seconds{0.0f}) == 0.0f);
    STATIC_REQUIRE(RevealProgress(Seconds{-1.0f}) == 0.0f);
    STATIC_REQUIRE(RevealProgress(revealDuration / 2.0f) == 0.5f);
    STATIC_REQUIRE(RevealProgress(revealDuration) == 1.0f);
    STATIC_REQUIRE(RevealProgress(revealDuration * 3.0f) == 1.0f);
}

TEST_CASE("Fondu : les cases revelees apparaissent puis sont oubliees", "[animation][fog]") {
    auto fade = RevealFade{};
    CHECK(fade.GetRevealing().empty());
    fade.Start({GridPos{1, 1}, GridPos{2, 1}});
    REQUIRE(fade.GetRevealing().size() == 2);
    CHECK(fade.GetRevealing()[0].age == Seconds{0.0f});

    fade.Update(Seconds{-1.0f});                    // durée négative ignorée
    CHECK(fade.GetRevealing()[0].age == Seconds{0.0f});
    fade.Update(revealDuration / 2.0f);
    CHECK(RevealProgress(fade.GetRevealing()[0].age) == Catch::Approx(0.5f));

    fade.Update(revealDuration);                    // finis : oubliés (la liste ne grossit pas)
    CHECK(fade.GetRevealing().empty());

    fade.Start({GridPos{3, 3}});
    fade.Clear();
    CHECK(fade.GetRevealing().empty());
}

