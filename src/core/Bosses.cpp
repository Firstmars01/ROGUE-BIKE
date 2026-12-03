// Module core.bosses (implémentation).
module;
import std;

module core.bosses;

import core.bossPatterns;

namespace core {

    // ----- Boss -----

    Boss::Boss(const GridPos topLeft, const int health, const Attack& attack, const int preferredDistance)
        : Hostile{topLeft, health, attack, preferredDistance} {}

    std::vector<GridPos> Boss::OccupiedTiles() const {
        const auto topLeft = GetPosition();
        auto tiles = std::vector<GridPos>{};
        for (auto dy = 0; dy < size; ++dy) {
            for (auto dx = 0; dx < size; ++dx) {
                tiles.push_back(GridPos{topLeft.x + dx, topLeft.y + dy});
            }
        }
        return tiles;
    }

    bool Boss::IsInSecondPhase() const noexcept {
        return GetHealth() * 2 < GetMaxHealth();
    }

    // ----- Boss concrets -----

    GangLeader::GangLeader(const GridPos topLeft, const int level) : BossOf<GangLeader>{topLeft, level} {}

    // ----- Policier -----

    Policeman::Policeman(const GridPos topLeft, const int level)
        : BossOf<Policeman>{topLeft, level}, scaledCrossDamage{ScaleForLevel(crossDamage, level)} {}

    std::vector<GridPos> Policeman::StrikeArea(const Grid& grid) const {
        if (crossShotNext) {
            return ShotLines(grid, OccupiedTiles());
        }
        return AimedImpact(grid, OccupiedTiles(), aimedTile, GetAttackType());
    }

    int Policeman::StrikeDamage() const noexcept {
        return crossShotNext ? scaledCrossDamage : GetAttackType().damage;
    }

    void Policeman::OnCountdownStart(const GridPos target) noexcept {
        aimedTile = target;
    }

    void Policeman::AfterStrike(const bool) noexcept {
        // Première phase : toujours le tir visé ; deuxième phase : un tir sur deux en croix
        crossShotNext = IsInSecondPhase() && !crossShotNext;
    }

    GridPos Policeman::GetAimedTile() const noexcept {
        return aimedTile;
    }

    bool Policeman::IsCrossShotNext() const noexcept {
        return crossShotNext;
    }

    // ----- Mamie -----

    Granny::Granny(const GridPos topLeft, const int level)
        : BossOf<Granny>{topLeft, level}, scaledMaxDamage{ScaleForLevel(maxDamage, level)} {}

    int Granny::StrikeDamage() const noexcept {
        return std::min(GetAttackType().damage + bonusDamage, scaledMaxDamage);
    }

    void Granny::AfterStrike(const bool hitPlayer) noexcept {
        // Plus forte à chaque coup qui touche, jamais moins forte ; bonus borné au plafond (pas de dépassement)
        if (hitPlayer) {
            bonusDamage = std::min(bonusDamage + damageStep, scaledMaxDamage);
        }
        if (IsInSecondPhase()) {
            // Compteur de 0 à healEvery - 1 : il ne grandit jamais au-delà
            secondPhaseStrikes = (secondPhaseStrikes + 1) % healEvery;
            if (secondPhaseStrikes == 0) {
                Heal(GetMaxHealth() * healPercent / 100);
            }
        }
    }

    Car::Car(const GridPos topLeft, const int level) : BossOf<Car>{topLeft, level} {}

    // ----- Création et tirage -----

    std::unique_ptr<Boss> MakeBoss(const BossKind kind, const GridPos topLeft, const int level) {
        switch (kind) {
            case BossKind::GangLeader:
                return std::make_unique<GangLeader>(topLeft, level);
            case BossKind::Policeman:
                return std::make_unique<Policeman>(topLeft, level);
            case BossKind::Granny:
                return std::make_unique<Granny>(topLeft, level);
            case BossKind::Car:
                return std::make_unique<Car>(topLeft, level);
        }
        return std::make_unique<GangLeader>(topLeft, level);   // valeur hors de l'énumération : boss par défaut
    }

    BossKind DrawBoss(const std::optional<BossKind> previous, std::mt19937& random) {
        // Candidats : tous les boss sauf le précédent, puis un au hasard (chances égales)
        auto candidates = std::vector<BossKind>{};
        for (const auto kind : allBosses) {
            if (kind != previous) {
                candidates.push_back(kind);
            }
        }
        return candidates[std::uniform_int_distribution<std::size_t>{0, candidates.size() - 1}(random)];
    }

}
