// Module core.bosses (implémentation).
module;
import std;

module core.bosses;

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

    bool Boss::IsDazed() const noexcept {
        return false;
    }

    // ----- Boss concrets -----

    // ----- Chef de gang -----

    GangLeader::GangLeader(const GridPos topLeft, const int level) : BossOf<GangLeader>{topLeft, level} {}

    Seconds GangLeader::StrikeCooldown() const noexcept {
        return IsInSecondPhase() ? secondPhaseCooldown : GetAttackType().cooldown;
    }

    // ----- Policier -----

    Policeman::Policeman(const GridPos topLeft, const int level)
        : BossOf<Policeman>{topLeft, level}, scaledCrossDamage{ScaleForLevel(crossDamage, level)} {}

    std::vector<GridPos> Policeman::StrikeArea(const StrikeContext& context) const {
        if (crossShotNext) {
            return ShotLines(context.grid, OccupiedTiles());
        }
        return AimedImpact(context.grid, OccupiedTiles(), aimedTile, GetAttackType());
    }

    int Policeman::StrikeDamage() const noexcept {
        return crossShotNext ? scaledCrossDamage : GetAttackType().damage;
    }

    GridPos Policeman::StrikeTarget() const noexcept {
        return crossShotNext ? GetPosition() : aimedTile;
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

    // ----- Voiture -----

    Car::Car(const GridPos topLeft, const int level) : BossOf<Car>{topLeft, level} {}

    std::vector<GridPos> Car::StrikeArea(const StrikeContext& context) const {
        return Charge(context).swept;
    }

    Seconds Car::StrikeCooldown() const noexcept {
        return IsInSecondPhase() ? secondPhaseCooldown : GetAttackType().cooldown;
    }

    std::optional<GridPos> Car::PositionAfterStrike(const StrikeContext& context) const {
        return Charge(context).end;
    }

    void Car::OnCountdownStart(const GridPos target) noexcept {
        chargeStep = ChargeStepToward(GetPosition(), size, target);
        if (charged) {
            // Contre le mur : le compteur repart, mais la voiture reste immobile dazeDuration de plus
            charged = false;
            dazeThreshold = TimeBeforeStrike();
            Delay(dazeDuration);
        }
    }

    void Car::AfterStrike(const bool) noexcept {
        charged = true;
    }

    GridPos Car::GetChargeStep() const noexcept {
        return chargeStep;
    }

    bool Car::IsDazed() const noexcept {
        return IsActive() && TimeBeforeStrike() > dazeThreshold;
    }

    ChargeResult Car::Charge(const StrikeContext& context) const {
        // Au plus largeur + hauteur de la grille pas : boucle bornée
        // Elle traverse le joueur mais ne s'arrête jamais sur lui
        const auto canStop = [&context](const GridPos tile) { return context.canStand(tile) && tile != context.playerTile; };
        return ChargeLane(GetPosition(), size, chargeStep, context.canStand, canStop,
                          context.grid.GetWidth() + context.grid.GetHeight());
    }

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
