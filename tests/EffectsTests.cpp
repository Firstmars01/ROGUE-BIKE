// Tests unitaires du module ui.effects : durées de vie, trajectoires, recettes des attaques,
// chiffres de dégâts et clignotements (logique pure, sans raylib).
#include <catch2/catch_all.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

import core.grid;
import core.attacks;
import core.entities;
import core.characters;
import core.game;
import ui.isoMath;
import ui.effects;

using namespace core;
using namespace ui;

namespace {
    constexpr auto origin = ScreenPos{500.0f, 100.0f};

    // Frappe de attack depuis from vers target, sur area, avec les entités touchées hits
    StrikeEvent MakeEvent(const Attack& attack, const GridPos from, const GridPos target,
                          const std::vector<GridPos>& area, const std::vector<Hit>& hits = {}) {
        return StrikeEvent{attack, from, target, area, hits};
    }

    // Compte les particules de effects qui utilisent sprite
    auto CountSprite(const Effects& effects, const EffectSprite sprite) {
        return std::ranges::count_if(effects.GetParticles(), [sprite](const Particle& p) { return p.sprite == sprite; });
    }
}

TEST_CASE("Lifetime : delai, avancement et fin", "[effects]") {
    constexpr auto time = Lifetime{Seconds{0.5f}, Seconds{1.0f}, Seconds{1.0f}};
    STATIC_REQUIRE(HasStarted(time));
    STATIC_REQUIRE_FALSE(IsOver(time));
    STATIC_REQUIRE(Progress(time) == 0.5f);
    STATIC_REQUIRE_FALSE(HasStarted(Lifetime{Seconds{0.5f}, Seconds{1.0f}, Seconds{0.2f}}));
    STATIC_REQUIRE(Progress(Lifetime{Seconds{0.5f}, Seconds{1.0f}, Seconds{0.2f}}) == 0.0f);
    STATIC_REQUIRE(IsOver(Lifetime{Seconds{0.5f}, Seconds{1.0f}, Seconds{1.5f}}));
    STATIC_REQUIRE(Progress(Lifetime{Seconds{0.0f}, Seconds{0.0f}}) == 1.0f);
}

TEST_CASE("Une particule suit une trajectoire avec gravite", "[effects]") {
    constexpr auto particle = Particle{EffectSprite::Spark, ScreenPos{10.0f, 20.0f}, ScreenPos{4.0f, -10.0f}, 20.0f,
                                       Lifetime{Seconds{0.0f}, Seconds{5.0f}, Seconds{2.0f}}};
    // x = 10 + 4 * 2 ; y = 20 - 10 * 2 + 20 * 4 / 2
    STATIC_REQUIRE(PositionOf(particle) == ScreenPos{18.0f, 40.0f});
}

TEST_CASE("Les ondes grossissent et s'effacent, les flammes durent puis s'eteignent", "[effects]") {
    constexpr auto ring = Particle{EffectSprite::Ring, {}, {}, 0.0f, Lifetime{Seconds{0.0f}, Seconds{1.0f}, Seconds{0.5f}}};
    STATIC_REQUIRE(ScaleOf(ring) == 1.0f);
    STATIC_REQUIRE(OpacityOf(ring) == 0.5f);
    constexpr auto flame = Particle{EffectSprite::Flame, {}, {}, 0.0f, Lifetime{Seconds{0.0f}, Seconds{2.0f}, Seconds{1.0f}}};
    STATIC_REQUIRE(OpacityOf(flame) == 1.0f);
    STATIC_REQUIRE(OpacityOf(Particle{EffectSprite::Flame, {}, {}, 0.0f, Lifetime{Seconds{0.0f}, Seconds{2.0f}, Seconds{2.0f}}}) == 0.0f);
    STATIC_REQUIRE(ScaleOf(flame) == 1.0f);
}

TEST_CASE("Chaque attaque cree ses propres effets", "[effects]") {
    const auto area = std::vector<GridPos>{GridPos{2, 2}, GridPos{3, 2}};
    auto effects = Effects{origin, GENERATE(range(0u, 50u))};

    SECTION("Coup de casque : impact et étincelles") {
        effects.Add(MakeEvent(helmetStrike, GridPos{1, 2}, GridPos{2, 2}, {GridPos{2, 2}}));
        REQUIRE(CountSprite(effects, EffectSprite::Impact) == 1);
        REQUIRE(CountSprite(effects, EffectSprite::Spark) == 6);
    }
    SECTION("Klaxon : une onde par case") {
        effects.Add(MakeEvent(hornBlast, GridPos{2, 2}, GridPos{2, 2}, area));
        REQUIRE(CountSprite(effects, EffectSprite::Ring) == 2);
    }
    SECTION("Couteau, batte et onde de choc") {
        effects.Add(MakeEvent(knifeStab, GridPos{2, 2}, GridPos{2, 2}, area));
        effects.Add(MakeEvent(batSwing, GridPos{2, 2}, GridPos{2, 2}, area));
        effects.Add(MakeEvent(shockwave, GridPos{2, 2}, GridPos{2, 2}, area));
        REQUIRE(CountSprite(effects, EffectSprite::Slash) == 2);
        REQUIRE(CountSprite(effects, EffectSprite::Smash) == 2);
        REQUIRE(CountSprite(effects, EffectSprite::Shock) == 2);
        REQUIRE(CountSprite(effects, EffectSprite::Dust) == 6);
    }
}

TEST_CASE("Le cocktail vole jusqu'a la case visee puis brule pendant l'immobilisation", "[effects]") {
    auto effects = Effects{origin, GENERATE(range(0u, 50u))};
    const auto target = GridPos{6, 2};
    effects.Add(MakeEvent(molotov, GridPos{2, 2}, target, {target, GridPos{7, 2}}));

    const auto& bottle = effects.GetParticles().front();
    REQUIRE(bottle.sprite == EffectSprite::Bottle);
    auto landed = bottle;
    landed.time.age = Effects::throwFlight;
    const auto end = PositionOf(landed);
    const auto expected = GridToScreen(target, origin);
    REQUIRE(std::abs(end.x - expected.x) < 0.01f);
    REQUIRE(std::abs(end.y - expected.y) < 0.01f);

    REQUIRE(CountSprite(effects, EffectSprite::Flame) == 2);
    for (const auto& particle : effects.GetParticles()) {
        if (particle.sprite == EffectSprite::Flame) {
            REQUIRE(particle.time.delay == Effects::throwFlight);
            REQUIRE(particle.time.duration == molotov.lockDuration);
        }
        if (particle.sprite == EffectSprite::Ember || particle.sprite == EffectSprite::Smoke) {
            // Braises et fumée seulement pendant que les flammes brûlent
            REQUIRE(particle.time.delay >= Effects::throwFlight);
            REQUIRE(particle.time.delay + particle.time.duration <= Effects::throwFlight + molotov.lockDuration + Seconds{0.61f});
        }
    }
}

TEST_CASE("Les ondes se propagent depuis l'attaquant", "[effects]") {
    const auto event = MakeEvent(shockwave, GridPos{2, 2}, GridPos{2, 2}, {});
    REQUIRE(Effects::ImpactDelay(event, GridPos{2, 2}) == Seconds{0.0f});
    REQUIRE(Effects::ImpactDelay(event, GridPos{5, 3}) > Effects::ImpactDelay(event, GridPos{3, 3}));
    REQUIRE(Effects::ImpactDelay(MakeEvent(knifeStab, GridPos{2, 2}, GridPos{2, 2}, {}), GridPos{3, 3})
            == Seconds{0.0f});
}

TEST_CASE("Une entite touchee clignote et affiche ses degats", "[effects]") {
    auto effects = Effects{origin, 1};
    effects.Add(MakeEvent(helmetStrike, GridPos{1, 2}, GridPos{2, 2}, {GridPos{2, 2}}, {Hit{GridPos{2, 2}, 25, HitTarget::Hostile}}));

    REQUIRE(effects.GetFloatingTexts().size() == 1);
    REQUIRE(effects.GetFloatingTexts()[0].text == "-25");
    REQUIRE(effects.GetFloatingTexts()[0].kind == TextKind::HostileDamage);
    REQUIRE(effects.IsFlashing(GridPos{2, 2}));
    REQUIRE_FALSE(effects.IsFlashing(GridPos{3, 2}));

    effects.Update(Seconds{0.07f});   // phase éteinte
    REQUIRE_FALSE(effects.IsFlashing(GridPos{2, 2}));
    effects.Update(Seconds{0.06f});   // phase allumée
    REQUIRE(effects.IsFlashing(GridPos{2, 2}));
    effects.Update(Seconds{0.3f});    // clignotement terminé
    REQUIRE_FALSE(effects.IsFlashing(GridPos{2, 2}));
}

TEST_CASE("Les degats recus par le joueur sont marques comme tels", "[effects]") {
    auto effects = Effects{origin, 1};
    effects.Add(MakeEvent(knifeStab, GridPos{2, 2}, GridPos{2, 2}, {GridPos{3, 2}}, {Hit{GridPos{3, 2}, 8, HitTarget::Player}}));
    REQUIRE(effects.GetFloatingTexts()[0].kind == TextKind::PlayerDamage);
}

TEST_CASE("Les effets disparaissent une fois termines", "[effects]") {
    auto effects = Effects{origin, GENERATE(range(0u, 50u))};
    effects.Add(MakeEvent(molotov, GridPos{2, 2}, GridPos{6, 2}, {GridPos{6, 2}}, {Hit{GridPos{6, 2}, 40, HitTarget::Hostile}}));
    REQUIRE_FALSE(effects.GetParticles().empty());
    REQUIRE_FALSE(effects.IsFlashing(GridPos{6, 2}));   // le cocktail n'est pas encore arrivé

    effects.Update(Seconds{-5.0f});   // durée négative ignorée
    REQUIRE(effects.GetParticles().front().time.age == Seconds{0.0f});

    effects.Update(Seconds{10.0f});
    REQUIRE(effects.GetParticles().empty());
    REQUIRE(effects.GetFloatingTexts().empty());
    REQUIRE_FALSE(effects.IsFlashing(GridPos{6, 2}));

    effects.Add(MakeEvent(hornBlast, GridPos{2, 2}, GridPos{2, 2}, {GridPos{2, 2}}));
    effects.Add(MakeEvent(helmetStrike, GridPos{1, 2}, GridPos{2, 2}, {GridPos{2, 2}}, {Hit{GridPos{2, 2}, 25, HitTarget::Hostile}}));
    effects.Clear();
    REQUIRE(effects.GetParticles().empty());
    REQUIRE(effects.GetFloatingTexts().empty());
    REQUIRE_FALSE(effects.IsFlashing(GridPos{2, 2}));
}

TEST_CASE("Toutes les attaques ont un effet, et les objets lances retombent sur la case visee", "[effects]") {
    // Les 18 attaques des personnages, les 2 des voyous et les 4 des boss
    auto attacks = std::vector<Attack>{knifeStab, batSwing, shockwave, policeShot, caneStrike, carCharge};
    for (const auto kind : allCharacters) {
        for (const auto& attack : MakePlayer(kind, GridPos{0, 0})->GetAttacks()) {
            attacks.push_back(attack);
        }
    }
    REQUIRE(attacks.size() == 24);

    const auto from = GridPos{2, 2};
    const auto target = GridPos{6, 2};
    for (const auto& attack : attacks) {
        auto effects = Effects{origin, 1};
        effects.Add(MakeEvent(attack, from, target, {target}));
        REQUIRE_FALSE(effects.GetParticles().empty());

        // Un objet lancé (après l'éclair au canon pour la balle) retombe exactement au centre de la case visée
        const auto projectile = Effects::ProjectileOf(attack.id);
        if (projectile) {
            const auto found = std::ranges::find(effects.GetParticles(), *projectile, &Particle::sprite);
            REQUIRE(found != effects.GetParticles().end());
            auto thrown = *found;
            REQUIRE(thrown.sprite == *projectile);
            REQUIRE(IsProjectile(thrown.sprite));
            thrown.time.age = thrown.time.duration;
            const auto end = PositionOf(thrown);
            const auto expected = GridToScreen(target, origin);
            REQUIRE(std::abs(end.x - expected.x) < 0.01f);
            REQUIRE(std::abs(end.y - expected.y) < 0.01f);
            // L'effet d'arrivée attend la fin du vol
            REQUIRE(Effects::ImpactDelay(MakeEvent(attack, from, target, {target}), target) == thrown.time.duration);
        }
    }
}

TEST_CASE("Seules les attaques a distance lancent un objet", "[effects]") {
    REQUIRE(Effects::ProjectileOf(AttackId::FuelCan) == EffectSprite::Can);
    REQUIRE(Effects::ProjectileOf(AttackId::BottleThrow) == EffectSprite::GlassBottle);
    REQUIRE_FALSE(Effects::ProjectileOf(AttackId::Wrench).has_value());
    REQUIRE_FALSE(Effects::ProjectileOf(AttackId::HornBlast).has_value());
}

// ----- Événements de progression -----

TEST_CASE("Un nouveau rang affiche Rang N ! et fait clignoter le bouton de l'attaque", "[effects][skills]") {
    auto effects = Effects{origin, 1};
    effects.AddSkillEvent(SkillEvent{SkillEventKind::RankUp, GridPos{2, 2}, 2, 1});

    REQUIRE(effects.GetFloatingTexts().size() == 1);
    REQUIRE(effects.GetFloatingTexts()[0].text == "Rang 2 !");
    REQUIRE(effects.GetFloatingTexts()[0].kind == TextKind::RankUp);
    REQUIRE(effects.IsAttackFlashing(1));
    REQUIRE_FALSE(effects.IsAttackFlashing(0));

    effects.Update(Effects::rankFlashPeriod + Seconds{0.01f});   // phase éteinte
    REQUIRE_FALSE(effects.IsAttackFlashing(1));
    effects.Update(Effects::rankFlashDuration);                  // clignotement terminé
    REQUIRE_FALSE(effects.IsAttackFlashing(1));
    effects.Update(Effects::rankTextDuration);
    REQUIRE(effects.GetFloatingTexts().empty());
}

TEST_CASE("Brulure, vol de vie, etourdissement et recul ont chacun leur effet", "[effects][skills]") {
    auto effects = Effects{origin, 1};
    effects.AddSkillEvent(SkillEvent{SkillEventKind::Burn, GridPos{3, 3}, 4, 2});
    REQUIRE(effects.GetFloatingTexts().back().text == "-4");
    REQUIRE(effects.GetFloatingTexts().back().kind == TextKind::BurnDamage);
    REQUIRE(CountSprite(effects, EffectSprite::Flame) == 1);

    effects.AddSkillEvent(SkillEvent{SkillEventKind::Lifesteal, GridPos{1, 1}, 6, 0});
    REQUIRE(effects.GetFloatingTexts().back().text == "+6");
    REQUIRE(effects.GetFloatingTexts().back().kind == TextKind::Heal);

    effects.AddSkillEvent(SkillEvent{SkillEventKind::Stun, GridPos{3, 3}, 0, 0});
    REQUIRE(CountSprite(effects, EffectSprite::Ring) == 1);

    const auto dustBefore = CountSprite(effects, EffectSprite::Dust);
    effects.AddSkillEvent(SkillEvent{SkillEventKind::Knockback, GridPos{4, 3}, 0, 0});
    REQUIRE(CountSprite(effects, EffectSprite::Dust) > dustBefore);
    REQUIRE(effects.GetFloatingTexts().size() == 2);   // ni l'étourdissement ni le recul n'ajoutent de texte

    effects.Clear();
    REQUIRE(effects.GetFloatingTexts().empty());
    REQUIRE(effects.GetParticles().empty());
}

// ----- Boss -----

TEST_CASE("Les sprites d'effets suivent l'enumeration, nouveaux effets des boss compris", "[effects][bosses]") {
    STATIC_REQUIRE(effectSpriteCount == 27);
    STATIC_REQUIRE(IsProjectile(EffectSprite::Bullet));
    STATIC_REQUIRE_FALSE(IsProjectile(EffectSprite::Muzzle));
}

TEST_CASE("Tir vise du policier : eclair au canon et balle vers la case visee ; tir en croix sans balle", "[effects][bosses]") {
    auto aimed = Effects{origin, 1};
    aimed.Add(MakeEvent(policeShot, GridPos{2, 2}, GridPos{6, 4}, {GridPos{6, 4}}));
    REQUIRE(CountSprite(aimed, EffectSprite::Muzzle) == 1);
    REQUIRE(CountSprite(aimed, EffectSprite::Bullet) == 1);
    REQUIRE(CountSprite(aimed, EffectSprite::Impact) == 1);
    REQUIRE(Effects::ImpactDelay(MakeEvent(policeShot, GridPos{2, 2}, GridPos{6, 4}, {}), GridPos{6, 4})
            == Effects::bulletFlight);

    auto cross = Effects{origin, 1};
    cross.Add(MakeEvent(policeShot, GridPos{2, 2}, GridPos{2, 2}, {GridPos{4, 2}, GridPos{5, 2}}));
    REQUIRE(CountSprite(cross, EffectSprite::Muzzle) == 1);
    REQUIRE(CountSprite(cross, EffectSprite::Bullet) == 0);
    REQUIRE(CountSprite(cross, EffectSprite::Impact) == 2);
}

TEST_CASE("Canne de la mamie et charge de la voiture ont leurs effets", "[effects][bosses]") {
    auto cane = Effects{origin, 1};
    cane.Add(MakeEvent(caneStrike, GridPos{2, 2}, GridPos{2, 2}, {GridPos{3, 2}}));
    REQUIRE(CountSprite(cane, EffectSprite::Cane) == 1);

    auto charge = Effects{origin, 1};
    charge.Add(MakeEvent(carCharge, GridPos{2, 2}, GridPos{2, 2}, {GridPos{4, 2}, GridPos{5, 2}}));
    REQUIRE(CountSprite(charge, EffectSprite::Dust) == 6);
    REQUIRE(CountSprite(charge, EffectSprite::Smoke) == 2 + 2);   // 2 au départ, 1 par case traversée
    // La poussière suit la voiture : plus loin, plus tard
    REQUIRE(Effects::ImpactDelay(MakeEvent(carCharge, GridPos{2, 2}, GridPos{2, 2}, {}), GridPos{5, 2})
            > Effects::ImpactDelay(MakeEvent(carCharge, GridPos{2, 2}, GridPos{2, 2}, {}), GridPos{4, 2}));
}

TEST_CASE("Le reveil d'un boss affiche son nom dans un bandeau qui s'efface", "[effects][bosses]") {
    auto effects = Effects{origin, 1};
    REQUIRE_FALSE(effects.GetBanner().has_value());
    effects.AddBossEvent(BossEvent{BossEventKind::Appeared, "Policier", GridPos{20, 3}, 0});
    REQUIRE(effects.GetBanner()->text == "Boss : Policier !");
    REQUIRE(BannerOpacity(*effects.GetBanner()) == Catch::Approx(1.0f));

    effects.Update(Effects::bannerDuration * 0.9f);          // dernier quart : il s'efface
    REQUIRE(BannerOpacity(*effects.GetBanner()) < 1.0f);
    effects.Update(Effects::bannerDuration);
    REQUIRE_FALSE(effects.GetBanner().has_value());

    effects.AddBossEvent(BossEvent{BossEventKind::Appeared, "Voiture", GridPos{20, 3}, 0});
    effects.Clear();
    REQUIRE_FALSE(effects.GetBanner().has_value());
}

TEST_CASE("Le soin de la mamie affiche un chiffre vert et une croix", "[effects][bosses]") {
    auto effects = Effects{origin, 1};
    effects.AddBossEvent(BossEvent{BossEventKind::Healed, "Mamie a la canne", GridPos{20, 3}, 60});
    REQUIRE(effects.GetFloatingTexts().back().text == "+60");
    REQUIRE(effects.GetFloatingTexts().back().kind == TextKind::Heal);
    REQUIRE(CountSprite(effects, EffectSprite::Heal) == 1);
}
