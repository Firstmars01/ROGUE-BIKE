// Module core.entities (implémentation).
module;
import std;

module core.entities;

import core.exceptions;

namespace core {

    // ----- Entity -----

    Entity::Entity(const GridPos position, const int health)
        : position{position}, health{health}, maxHealth{health} {
        if (health <= 0) {
            throw GameException{"Les PV d'une entite doivent etre strictement positifs"};
        }
    }

    EntityId Entity::GetId() const noexcept {
        return id;
    }

    void Entity::AssignId(const EntityId id) noexcept {
        if (this->id == 0) {
            this->id = id;
        }
    }

    GridPos Entity::GetPosition() const noexcept {
        return position;
    }

    void Entity::SetPosition(const GridPos position) noexcept {
        this->position = position;
    }

    int Entity::GetHealth() const noexcept {
        return health;
    }

    int Entity::GetMaxHealth() const noexcept {
        return maxHealth;
    }

    bool Entity::IsAlive() const noexcept {
        return health > 0;
    }

    void Entity::TakeDamage(const int amount) noexcept {
        health = std::max(0, health - std::max(0, amount));
    }

    void Entity::Heal(const int amount) noexcept {
        if (IsAlive()) {
            health = std::min(maxHealth, health + std::max(0, amount));
        }
    }

    // ----- Player -----

    Player::Player(const GridPos start) : Entity{start, startHealth} {}

    void Player::Update(const Seconds elapsed) noexcept {
        for (auto& cooldown : attackCooldowns) {
            cooldown.Update(elapsed);
        }
        lock.Update(elapsed);
        moveCooldown.Update(elapsed);
    }

    bool Player::IsLocked() const noexcept {
        return !lock.IsReady();
    }

    bool Player::CanUseAttack(const std::size_t index) const noexcept {
        return index < attackCount && attackCooldowns[index].IsReady();
    }

    bool Player::TryUseAttack(const std::size_t index) noexcept {
        if (!CanUseAttack(index)) {
            return false;
        }
        // CanUseAttack a vérifié l'index : l'attaque améliorée existe
        const auto attack = *GetEffectiveAttack(index);
        attackCooldowns[index].Restart(attack.cooldown);
        lock.Restart(attack.lockDuration);
        return true;
    }

    std::optional<Attack> Player::GetEffectiveAttack(const std::size_t index) const noexcept {
        if (index >= attackCount) {
            return std::nullopt;
        }
        return EffectiveAttack(GetAttacks()[index], skills[index]);
    }

    const Player::Skills& Player::GetSkills() const noexcept {
        return skills;
    }

    void Player::SetSkills(const Skills& carried) noexcept {
        skills = carried;
    }

    int Player::AddSkillDamage(const std::size_t index, const int amount) noexcept {
        return index < attackCount ? skills[index].AddDamage(amount) : 0;
    }

    bool Player::ApplySkillBonus(const std::size_t index, const SkillBonus bonus) noexcept {
        return index < attackCount && skills[index].ApplyBonus(bonus);
    }

    Seconds Player::AttackCooldownRemaining(const std::size_t index) const noexcept {
        return index < attackCount ? attackCooldowns[index].Remaining() : Seconds{0.0f};
    }

    std::vector<GridPos> Player::MoveTiles(const Grid& grid, const std::vector<GridPos>& obstacles) const {
        return MoveZone(GetMoveStyle(), grid, GetPosition(), GetSpeed(), obstacles);
    }

    bool Player::TryMoveTo(const Grid& grid, const GridPos target, const std::vector<GridPos>& obstacles,
                           const bool inCombat) {
        if (IsLocked() || (inCombat && !moveCooldown.IsReady())) {
            return false;
        }
        const auto tiles = MoveTiles(grid, obstacles);
        if (!Contains(tiles, target)) {
            return false;
        }
        SetPosition(target);
        if (inCombat) {
            moveCooldown.Restart(moveDelay);
        }
        return true;
    }

    // ----- Hostile -----

    Hostile::Hostile(const GridPos position, const int health, const Attack& attack, const int preferredDistance)
        : Entity{position, health}, attack{attack}, preferredDistance{preferredDistance} {}

    const Attack& Hostile::GetAttackType() const noexcept {
        return attack;
    }

    int Hostile::GetPreferredDistance() const noexcept {
        return preferredDistance;
    }

    bool Hostile::IsActive() const noexcept {
        return active;
    }

    void Hostile::Activate() noexcept {
        if (!active) {
            active = true;
            countdown.Restart(StrikeCooldown());
        }
    }

    void Hostile::Update(const Seconds elapsed) noexcept {
        if (active) {
            countdown.Update(elapsed);
        }
    }

    bool Hostile::IsReadyToStrike() const noexcept {
        return active && countdown.IsReady();
    }

    void Hostile::Rearm() noexcept {
        countdown.Restart(StrikeCooldown());
    }

    Seconds Hostile::TimeBeforeStrike() const noexcept {
        return countdown.Remaining();
    }

    void Hostile::Delay(const Seconds delay) noexcept {
        if (active) {
            countdown.Extend(delay);
        }
    }

    void Hostile::Ignite(const int total, const std::size_t source) noexcept {
        burn.Ignite(total);
        burnSource = source;
    }

    int Hostile::AdvanceBurn(const Seconds elapsed) noexcept {
        return burn.Advance(elapsed);
    }

    std::size_t Hostile::GetBurnSource() const noexcept {
        return burnSource;
    }

    std::vector<GridPos> Hostile::OccupiedTiles() const {
        return std::vector<GridPos>{GetPosition()};
    }

    std::vector<GridPos> Hostile::StrikeArea(const StrikeContext& context) const {
        auto area = std::vector<GridPos>{};
        for (const auto& tile : OccupiedTiles()) {
            AppendUnique(area, AffectedTiles(context.grid, attack, tile));
        }
        return area;
    }

    GridPos Hostile::StrikeTarget() const noexcept {
        return GetPosition();
    }

    Seconds Hostile::StrikeCooldown() const noexcept {
        return attack.cooldown;
    }

    std::optional<GridPos> Hostile::PositionAfterStrike(const StrikeContext&) const {
        return std::nullopt;
    }

    int Hostile::StrikeDamage() const noexcept {
        return attack.damage;
    }

    void Hostile::OnCountdownStart(const GridPos) noexcept {}

    void Hostile::AfterStrike(const bool) noexcept {}

    // ----- Enemy -----

    Enemy::Enemy(const GridPos position, const EnemyKind kind, const int level)
        : Hostile{position, ScaleForLevel(startHealth, level),
                  ScaledForLevel(kind == EnemyKind::Fast ? knifeStab : batSwing, level),
                  kind == EnemyKind::Fast ? fastPreferredDistance : heavyPreferredDistance},
          kind{kind} {}

    EnemyKind Enemy::GetKind() const noexcept {
        return kind;
    }

    std::string Enemy::GetName() const {
        return kind == EnemyKind::Fast ? "Voyou rapide" : "Voyou costaud";
    }

    // ----- Civil -----

    Civilian::Civilian(const GridPos position, const Seconds firstStep) : Entity{position, startHealth} {
        stepCooldown.Restart(firstStep);
    }

    std::string Civilian::GetName() const {
        return "Joggeur";
    }

    void Civilian::Update(const Seconds elapsed) noexcept {
        stepCooldown.Update(elapsed);
    }

    bool Civilian::IsReadyToMove() const noexcept {
        return stepCooldown.IsReady();
    }

    void Civilian::RestartMove() noexcept {
        stepCooldown.Restart(moveDelay);
    }

}
