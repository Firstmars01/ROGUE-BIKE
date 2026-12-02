// Tests unitaires du module core.skills : rangs, barre de progression, choix des bonus,
// attaque améliorée (plafonds compris) et tirage des bonus proposés (répété sur 50 graines).
#include <catch2/catch_all.hpp>
#include <algorithm>
#include <cstdint>
#include <limits>
#include <random>
#include <vector>

import core.attacks;
import core.skills;

using namespace core;

// Attaque de test : valeurs simples pour vérifier les calculs
static constexpr Attack testAttack{AttackId::HelmetStrike, "Test", 40, 2, AreaShape::Cross, 1, Seconds{2.0f}, Seconds{1.0f}};

// Renvoie une progression au rang 3 avec les bonus de bonuses
static SkillProgress WithBonuses(const std::vector<SkillBonus>& bonuses) {
    auto progress = SkillProgress{};
    progress.AddDamage(rankThresholds.back());
    for (const auto bonus : bonuses) {
        progress.ApplyBonus(bonus);
    }
    return progress;
}

TEST_CASE("RankForDamage suit les seuils 100 / 300 / 700", "[skills]") {
    STATIC_REQUIRE(RankForDamage(0) == 0);
    STATIC_REQUIRE(RankForDamage(99) == 0);
    STATIC_REQUIRE(RankForDamage(100) == 1);
    STATIC_REQUIRE(RankForDamage(299) == 1);
    STATIC_REQUIRE(RankForDamage(300) == 2);
    STATIC_REQUIRE(RankForDamage(700) == 3);
    STATIC_REQUIRE(RankForDamage(5000) == 3);
}

TEST_CASE("AddDamage fait monter les rangs et renvoie le nombre de rangs gagnes", "[skills]") {
    auto progress = SkillProgress{};
    REQUIRE(progress.AddDamage(99) == 0);
    REQUIRE(progress.GetRank() == 0);
    REQUIRE(progress.AddDamage(1) == 1);
    REQUIRE(progress.GetRank() == 1);
    REQUIRE(progress.AddDamage(600) == 2);   // 700 : deux rangs d'un coup
    REQUIRE(progress.GetRank() == 3);
    REQUIRE(progress.AddDamage(1000) == 0);  // déjà au rang maximal
}

TEST_CASE("AddDamage ignore les valeurs negatives et borne le cumul", "[skills]") {
    auto progress = SkillProgress{};
    REQUIRE(progress.AddDamage(-50) == 0);
    REQUIRE(progress.RankProgress() == Catch::Approx(0.0f));
    progress.AddDamage(std::numeric_limits<int>::max());
    progress.AddDamage(std::numeric_limits<int>::max());
    REQUIRE(progress.GetRank() == maxSkillRank);            // pas de dépassement d'entier
    REQUIRE(progress.RankProgress() == Catch::Approx(1.0f));
}

TEST_CASE("RankProgress donne l'avancement vers le rang suivant", "[skills]") {
    auto progress = SkillProgress{};
    REQUIRE(progress.RankProgress() == Catch::Approx(0.0f));
    progress.AddDamage(50);
    REQUIRE(progress.RankProgress() == Catch::Approx(0.5f));    // 50 / 100
    progress.AddDamage(150);
    REQUIRE(progress.RankProgress() == Catch::Approx(0.5f));    // (200 - 100) / (300 - 100)
    progress.AddDamage(500);
    REQUIRE(progress.RankProgress() == Catch::Approx(1.0f));    // rang maximal
}

TEST_CASE("Un bonus ne se choisit qu'avec un choix en attente, et une seule fois", "[skills]") {
    auto progress = SkillProgress{};
    REQUIRE_FALSE(progress.ApplyBonus(SkillBonus::Damage));     // rang 0 : aucun choix
    REQUIRE_FALSE(progress.Has(SkillBonus::Damage));

    progress.AddDamage(300);                                    // rang 2 : deux choix
    REQUIRE(progress.PendingChoices() == 2);
    REQUIRE(progress.ApplyBonus(SkillBonus::Damage));
    REQUIRE(progress.Has(SkillBonus::Damage));
    REQUIRE_FALSE(progress.ApplyBonus(SkillBonus::Damage));     // déjà pris
    REQUIRE(progress.PendingChoices() == 1);
    REQUIRE(progress.ApplyBonus(SkillBonus::Burn));
    REQUIRE(progress.PendingChoices() == 0);
    REQUIRE_FALSE(progress.ApplyBonus(SkillBonus::Stun));       // plus de choix
}

TEST_CASE("IsApplicable ecarte les bonus sans effet sur l'attaque", "[skills]") {
    // Coup de casque : une seule case, portée 1
    REQUIRE_FALSE(IsApplicable(SkillBonus::Area, helmetStrike));
    REQUIRE(IsApplicable(SkillBonus::Range, helmetStrike));
    // Klaxon : centré sur le joueur (portée 0), carré de rayon 2
    REQUIRE_FALSE(IsApplicable(SkillBonus::Range, hornBlast));
    REQUIRE(IsApplicable(SkillBonus::Area, hornBlast));
    // Plafonds déjà atteints
    auto atLimits = testAttack;
    atLimits.radius = maxAreaRadius;
    atLimits.range = maxRange;
    atLimits.cooldown = minCooldown;
    atLimits.lockDuration = Seconds{0.0f};
    REQUIRE_FALSE(IsApplicable(SkillBonus::Area, atLimits));
    REQUIRE_FALSE(IsApplicable(SkillBonus::Range, atLimits));
    REQUIRE_FALSE(IsApplicable(SkillBonus::Cooldown, atLimits));
    REQUIRE_FALSE(IsApplicable(SkillBonus::Lock, atLimits));
    // Effets spéciaux : toujours utiles
    for (const auto bonus : {SkillBonus::Damage, SkillBonus::Burn, SkillBonus::Stun, SkillBonus::Knockback,
                             SkillBonus::Lifesteal}) {
        REQUIRE(IsApplicable(bonus, atLimits));
    }
}

TEST_CASE("EffectiveAttack applique les bonus de caracteristiques", "[skills]") {
    SECTION("Sans bonus : attaque inchangee") {
        const auto attack = EffectiveAttack(testAttack, SkillProgress{});
        REQUIRE(attack.damage == 40);
        REQUIRE(attack.range == 2);
        REQUIRE(attack.radius == 1);
        REQUIRE(attack.cooldown == Seconds{2.0f});
        REQUIRE(attack.lockDuration == Seconds{1.0f});
    }
    SECTION("Avec les bonus de caracteristiques (3 au plus par progression)") {
        const auto progress = WithBonuses({SkillBonus::Damage, SkillBonus::Cooldown, SkillBonus::Area});
        const auto attack = EffectiveAttack(testAttack, progress);
        REQUIRE(attack.damage == 50);                                     // +25 %
        REQUIRE(attack.cooldown.count() == Catch::Approx(1.5f));          // -25 %
        REQUIRE(attack.radius == 2);                                      // +1
        const auto other = EffectiveAttack(testAttack, WithBonuses({SkillBonus::Range, SkillBonus::Lock}));
        REQUIRE(other.range == 3);                                        // +1
        REQUIRE(other.lockDuration.count() == Catch::Approx(0.7f));       // -30 %
    }
    SECTION("Les effets speciaux ne changent pas les caracteristiques") {
        const auto attack = EffectiveAttack(testAttack, WithBonuses({SkillBonus::Burn, SkillBonus::Stun,
                                                                     SkillBonus::Lifesteal}));
        REQUIRE(attack.damage == testAttack.damage);
        REQUIRE(attack.radius == testAttack.radius);
        REQUIRE(attack.cooldown == testAttack.cooldown);
    }
}

TEST_CASE("EffectiveAttack respecte les plafonds", "[skills]") {
    auto fast = testAttack;
    fast.cooldown = Seconds{0.25f};            // -25 % donnerait 0,1875 s
    fast.radius = maxAreaRadius;
    fast.range = maxRange;
    const auto attack = EffectiveAttack(fast, WithBonuses({SkillBonus::Cooldown, SkillBonus::Area, SkillBonus::Range}));
    REQUIRE(attack.cooldown == minCooldown);
    REQUIRE(attack.radius == maxAreaRadius);
    REQUIRE(attack.range == maxRange);

    // Une recharge déjà sous le minimum n'est jamais allongée
    auto veryFast = testAttack;
    veryFast.cooldown = Seconds{0.1f};
    REQUIRE(EffectiveAttack(veryFast, WithBonuses({SkillBonus::Cooldown})).cooldown == Seconds{0.1f});

    // Une seule case reste une seule case ; une attaque centrée ne gagne pas de portée
    REQUIRE(EffectiveAttack(helmetStrike, WithBonuses({SkillBonus::Area})).radius == helmetStrike.radius);
    REQUIRE(EffectiveAttack(hornBlast, WithBonuses({SkillBonus::Range})).range == 0);
}

TEST_CASE("Brulure et vol de vie : pourcentages des degats reels", "[skills]") {
    STATIC_REQUIRE(BurnDamageFor(100) == 30);
    STATIC_REQUIRE(BurnDamageFor(-10) == 0);
    STATIC_REQUIRE(LifestealFor(40) == 6);
    STATIC_REQUIRE(LifestealFor(-10) == 0);
}

TEST_CASE("DrawOffers propose 3 bonus distincts, pas encore pris et applicables", "[skills]") {
    const auto seed = GENERATE(range(0u, 50u));
    auto random = std::mt19937{seed};
    const auto progress = WithBonuses({SkillBonus::Damage, SkillBonus::Burn});

    for (const auto& base : {helmetStrike, hornBlast, molotov, fuelCan}) {
        const auto offers = DrawOffers(progress, base, random);
        REQUIRE(offers.size() == upgradeOfferCount);
        for (const auto bonus : offers) {
            REQUIRE_FALSE(progress.Has(bonus));
            REQUIRE(IsApplicable(bonus, base));
            REQUIRE(std::ranges::count(offers, bonus) == 1);
        }
    }
}

TEST_CASE("DrawOffers : meme graine, memes bonus", "[skills]") {
    auto first = std::mt19937{7};
    auto second = std::mt19937{7};
    REQUIRE(DrawOffers(SkillProgress{}, molotov, first) == DrawOffers(SkillProgress{}, molotov, second));
}

TEST_CASE("DrawOffers renvoie moins de 3 bonus s'il n'en reste pas assez", "[skills]") {
    auto random = std::mt19937{1};
    // Coup de casque : 8 bonus applicables (pas de zone) ; 3 déjà pris, il en reste 5
    const auto progress = WithBonuses({SkillBonus::Damage, SkillBonus::Burn, SkillBonus::Stun});
    REQUIRE(DrawOffers(progress, helmetStrike, random).size() == upgradeOfferCount);

    // Attaque à tous les plafonds, sans immobilisation : 5 bonus applicables, 3 déjà pris
    auto atLimits = testAttack;
    atLimits.radius = maxAreaRadius;
    atLimits.range = maxRange;
    atLimits.cooldown = minCooldown;
    atLimits.lockDuration = Seconds{0.0f};
    const auto offers = DrawOffers(progress, atLimits, random);
    REQUIRE(offers.size() == 2);   // Recul et vol de vie
    REQUIRE(std::ranges::count(offers, SkillBonus::Knockback) == 1);
    REQUIRE(std::ranges::count(offers, SkillBonus::Lifesteal) == 1);
}

TEST_CASE("Burn retire le total en 6 tranches sur 3 s", "[skills][burn]") {
    auto burn = Burn{};
    REQUIRE_FALSE(burn.IsActive());
    burn.Ignite(21);
    REQUIRE(burn.IsActive());
    REQUIRE(burn.Advance(Seconds{0.4f}) == 0);       // première tranche à 0,5 s
    auto total = burn.Advance(Seconds{0.2f});
    REQUIRE(total == 3);                             // 21 / 6 = 3
    total += burn.Advance(burnDuration);             // tout le reste d'un coup
    REQUIRE(total == 21);                            // la somme des tranches est exactement le total
    REQUIRE_FALSE(burn.IsActive());
    REQUIRE(burn.Advance(Seconds{10.0f}) == 0);
}

TEST_CASE("Burn ignore les valeurs invalides et cumule les brulures", "[skills][burn]") {
    auto burn = Burn{};
    burn.Ignite(0);
    burn.Ignite(-5);
    REQUIRE_FALSE(burn.IsActive());

    burn.Ignite(12);
    REQUIRE(burn.Advance(Seconds{1.0f}) == 4);        // 2 tranches de 2
    REQUIRE(burn.Advance(Seconds{-3.0f}) == 0);       // durée négative ignorée
    burn.Ignite(12);                                 // 8 restants + 12, relancée pour 6 tranches
    REQUIRE(burn.Advance(burnDuration) == 20);
}

TEST_CASE("Burn borne les degats en attente", "[skills][burn]") {
    auto burn = Burn{};
    burn.Ignite(std::numeric_limits<int>::max());
    burn.Ignite(std::numeric_limits<int>::max());
    REQUIRE(burn.Advance(burnDuration) == maxBurnDamage);
}
