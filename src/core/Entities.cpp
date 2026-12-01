// Module core.entities (implémentation).
module;
import std;

module core.entities;

import core.exceptions;
import core.pathfinding;

namespace core {

    // ----- Entity -----

    Entity::Entity(const GridPos position, const int health)
        : position{position}, health{health}, maxHealth{health} {
        if (health <= 0) {
            throw GameException{"Les PV d'une entite doivent etre strictement positifs"};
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
        const auto& attack = GetAttacks()[index];
        attackCooldowns[index].Restart(attack.cooldown);
        lock.Restart(attack.lockDuration);
        return true;
    }

    Seconds Player::AttackCooldownRemaining(const std::size_t index) const noexcept {
        return index < attackCount ? attackCooldowns[index].Remaining() : Seconds{0.0f};
    }

    bool Player::TryMoveTo(const Grid& grid, const GridPos target, const std::vector<GridPos>& obstacles,
                           const bool inCombat) {
        if (IsLocked() || (inCombat && !moveCooldown.IsReady())) {
            return false;
        }
        const auto tiles = MoveTiles(grid, obstacles);
        if (std::ranges::find(tiles, target) == tiles.end()) {
            return false;
        }
        SetPosition(target);
        if (inCombat) {
            moveCooldown.Restart(moveDelay);
        }
        return true;
    }

    // ----- Biker -----

    Biker::Biker(const GridPos start) : Player{start} {}

    std::string Biker::GetName() const {
        return "Motard";
    }

    int Biker::GetSpeed() const noexcept {
        return speed;
    }

    const std::array<Attack, Player::attackCount>& Biker::GetAttacks() const noexcept {
        return attacks;
    }

    std::vector<GridPos> Biker::MoveTiles(const Grid& grid, const std::vector<GridPos>& obstacles) const {
        return ReachableTiles(grid, GetPosition(), speed, obstacles);
    }

    std::unique_ptr<Player> MakePlayer(const CharacterKind kind, const GridPos start) {
        switch (kind) {
            case CharacterKind::Biker:
                break;
        }
        return std::make_unique<Biker>(start);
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
            countdown.Restart(attack.cooldown);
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
        countdown.Restart(attack.cooldown);
    }

    Seconds Hostile::TimeBeforeStrike() const noexcept {
        return countdown.Remaining();
    }

    std::vector<GridPos> Hostile::OccupiedTiles() const {
        return std::vector<GridPos>{GetPosition()};
    }

    // ----- Enemy -----

    Enemy::Enemy(const GridPos position, const EnemyKind kind)
        : Hostile{position, startHealth,
                  kind == EnemyKind::Fast ? knifeStab : batSwing,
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

    // ----- Boss -----

    Boss::Boss(const GridPos topLeft) : Hostile{topLeft, startHealth, shockwave, preferredDistance} {}

    std::string Boss::GetName() const {
        return "Chef de gang";
    }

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

}
