// Module core.game (implémentation).
module;
import std;

module core.game;

import core.wander;

namespace core {

    namespace {
        // Indique si une des cases de hostile est dans area
        bool IsHit(const Hostile& hostile, const std::vector<GridPos>& area) {
            return std::ranges::any_of(hostile.OccupiedTiles(), [&area](const GridPos tile) {
                return Contains(area, tile);
            });
        }
    }

    Game::Game(const int width, const int height, const CharacterKind character)
        : Game{DungeonGenerator{SeedForLevel(1)}.Generate(width, height), SeedForLevel(1), character} {}

    Game::Game(Dungeon dungeon, const std::uint32_t seed, const CharacterKind character, const int level,
               const GameStats& carriedStats)
        : dungeon{std::move(dungeon)},
          player{MakePlayer(character, this->dungeon.playerStart)},
          boss{Boss{this->dungeon.bossPosition, level}},
          level{std::max(level, 1)},
          random{seed},
          stats{carriedStats},
          wanderWorker{std::make_unique<WanderWorker>(this->dungeon.grid, seed)} {
        stats.levelReached = this->level;
        for (const auto& spawn : this->dungeon.enemySpawns) {
            enemies.push_back(std::make_unique<Enemy>(spawn.position, spawn.kind, this->level));
        }
        // Premier pas de chaque civil à un moment différent
        auto firstStep = std::uniform_real_distribution<float>{0.0f, Civilian::moveDelay.count()};
        for (const auto& position : this->dungeon.civilianSpawns) {
            civilians.emplace_back(position, Seconds{firstStep(random)});
        }
    }

    void Game::Update(const Seconds elapsed) {
        if (state != GameState::Playing) {
            return;
        }
        stats.survivalTime += std::max(elapsed, Seconds{0.0f});
        player->Update(elapsed);
        ActivateHostilesInPlayerRoom();
        for (auto& enemy : enemies) {
            UpdateHostile(*enemy, elapsed);
        }
        if (boss) {
            UpdateHostile(*boss, elapsed);
        }
        UpdateCivilians(elapsed);
        RemoveDead();
        if (!player->IsAlive()) {
            state = GameState::GameOver;
        }
    }

    bool Game::TryMove(const GridPos target) {
        return state == GameState::Playing
               && player->TryMoveTo(dungeon.grid, target, PlayerObstacles(), IsInCombat());
    }

    bool Game::TryAttack(const std::size_t attackIndex, const GridPos target) {
        // La zone est vide si l'index ou la cible n'est pas valide
        const auto area = AttackArea(attackIndex, target);
        if (state != GameState::Playing || area.empty() || !player->TryUseAttack(attackIndex)) {
            return false;
        }

        // Dégâts sur chaque adversaire touché (une seule fois, même s'il occupe plusieurs cases de la zone)
        const auto& attack = player->GetAttacks()[attackIndex];
        auto event = StrikeEvent{attack, player->GetPosition(), target, area, {}};
        const auto strike = [this, &area, &attack, &event](Hostile& hostile) {
            if (IsHit(hostile, area)) {
                // PV réellement retirés (un adversaire presque mort perd moins que les dégâts de l'attaque)
                const auto healthBefore = hostile.GetHealth();
                hostile.TakeDamage(attack.damage);
                stats.damageDealt += healthBefore - hostile.GetHealth();
                hostile.Activate();
                event.hits.push_back(Hit{hostile.GetPosition(), attack.damage, HitTarget::Hostile});
            }
        };
        for (auto& enemy : enemies) {
            strike(*enemy);
        }
        if (boss) {
            strike(*boss);
        }
        player->Heal(StrikeCivilians(area, attack.damage, event.hits) * civilianKillHeal);
        strikeEvents.push_back(std::move(event));
        RemoveDead();
        return true;
    }

    const Dungeon& Game::GetDungeon() const noexcept {
        return dungeon;
    }

    const Player& Game::GetPlayer() const noexcept {
        return *player;
    }

    const std::vector<std::unique_ptr<Enemy>>& Game::GetEnemies() const noexcept {
        return enemies;
    }

    const std::vector<Civilian>& Game::GetCivilians() const noexcept {
        return civilians;
    }

    const std::optional<Boss>& Game::GetBoss() const noexcept {
        return boss;
    }

    GameState Game::GetState() const noexcept {
        return state;
    }

    int Game::GetLevel() const noexcept {
        return level;
    }

    bool Game::IsExitOpen() const noexcept {
        return enemies.empty() && !boss;
    }

    bool Game::IsOnOpenExit() const noexcept {
        return IsExitOpen() && player->GetPosition() == dungeon.stairs;
    }

    const GameStats& Game::GetStats() const noexcept {
        return stats;
    }

    bool Game::IsInCombat() const {
        const auto room = RoomOf(player->GetPosition());
        if (!room) {
            return false;
        }
        const auto inRoom = [this, room](const Hostile& hostile) { return RoomOf(hostile.GetPosition()) == room; };
        return std::ranges::any_of(enemies, [&inRoom](const auto& enemy) { return inRoom(*enemy); })
               || (boss && inRoom(*boss));
    }

    std::vector<GridPos> Game::PlayerReachableTiles() const {
        return player->MoveTiles(dungeon.grid, PlayerObstacles());
    }

    std::vector<GridPos> Game::StrikeArea(const Hostile& hostile) const {
        auto area = std::vector<GridPos>{};
        for (const auto& tile : hostile.OccupiedTiles()) {
            for (const auto& affected : AffectedTiles(dungeon.grid, hostile.GetAttackType(), tile)) {
                if (!Contains(area, affected)) {
                    area.push_back(affected);
                }
            }
        }
        return area;
    }

    std::vector<GridPos> Game::AttackTargets(const std::size_t attackIndex) const {
        auto targets = std::vector<GridPos>{};
        if (attackIndex >= Player::attackCount) {
            return targets;
        }
        const auto& attack = player->GetAttacks()[attackIndex];
        const auto origin = player->GetPosition();
        for (auto dy = -attack.range; dy <= attack.range; ++dy) {
            for (auto dx = -attack.range; dx <= attack.range; ++dx) {
                const auto target = GridPos{origin.x + dx, origin.y + dy};
                if (IsInRange(dungeon.grid, attack, origin, target)) {
                    targets.push_back(target);
                }
            }
        }
        return targets;
    }

    std::vector<GridPos> Game::AttackArea(const std::size_t attackIndex, const GridPos target) const {
        if (attackIndex >= Player::attackCount
            || !IsInRange(dungeon.grid, player->GetAttacks()[attackIndex], player->GetPosition(), target)) {
            return {};
        }
        return AffectedTiles(dungeon.grid, player->GetAttacks()[attackIndex], target);
    }

    std::vector<GridPos> Game::ImminentStrikeTiles(const Seconds warning) const {
        auto tiles = std::vector<GridPos>{};
        const auto add = [this, &tiles, warning](const Hostile& hostile) {
            if (hostile.IsActive() && hostile.TimeBeforeStrike() <= warning) {
                for (const auto& tile : StrikeArea(hostile)) {
                    if (!Contains(tiles, tile)) {
                        tiles.push_back(tile);
                    }
                }
            }
        };
        for (const auto& enemy : enemies) {
            add(*enemy);
        }
        if (boss) {
            add(*boss);
        }
        return tiles;
    }

    std::vector<StrikeEvent> Game::TakeStrikeEvents() {
        return std::exchange(strikeEvents, {});
    }

        std::optional<std::size_t> Game::RoomOf(const GridPos pos) const {
        for (auto index = std::size_t{0}; index < dungeon.rooms.size(); ++index) {
            if (dungeon.rooms[index].Contains(pos)) {
                return index;
            }
        }
        return std::nullopt;
    }

    std::vector<GridPos> Game::ObstacleTiles() const {
        auto tiles = boss ? boss->OccupiedTiles() : std::vector<GridPos>{};
        for (const auto& enemy : enemies) {
            tiles.push_back(enemy->GetPosition());
        }
        for (const auto& civilian : civilians) {
            tiles.push_back(civilian.GetPosition());
        }
        return tiles;
    }

    std::vector<GridPos> Game::PlayerObstacles() const {
        auto tiles = ObstacleTiles();
        if (!IsExitOpen()) {
            tiles.push_back(dungeon.stairs);
        }
        return tiles;
    }

    void Game::ActivateHostilesInPlayerRoom() {
        const auto room = RoomOf(player->GetPosition());
        if (!room) {
            return;
        }
        for (auto& enemy : enemies) {
            if (RoomOf(enemy->GetPosition()) == room) {
                enemy->Activate();
            }
        }
        if (boss && RoomOf(boss->GetPosition()) == room) {
            boss->Activate();
        }
    }

    void Game::UpdateHostile(Hostile& hostile, const Seconds elapsed) {
        hostile.Update(elapsed);
        if (!hostile.IsReadyToStrike()) {
            return;
        }
        const auto& attack = hostile.GetAttackType();
        const auto origin = hostile.GetPosition();
        auto event = StrikeEvent{attack, origin, origin, StrikeArea(hostile), {}};
        if (Contains(event.area, player->GetPosition())) {
            const auto healthBefore = player->GetHealth();
            player->TakeDamage(attack.damage);
            stats.damageTaken += healthBefore - player->GetHealth();
            event.hits.push_back(Hit{player->GetPosition(), attack.damage, HitTarget::Player});
        }
        StrikeCivilians(event.area, attack.damage, event.hits);
        strikeEvents.push_back(std::move(event));
        hostile.Rearm();
        Jump(hostile);
    }

    void Game::UpdateCivilians(const Seconds elapsed) {
        ApplyCivilianSteps();
        for (auto& civilian : civilians) {
            civilian.Update(elapsed);
            const auto from = civilian.GetPosition();
            if (!civilian.IsReadyToMove() || !civilian.IsAlive() || Contains(pendingSteps, from)) {
                continue;
            }
            // Demande de pas au thread (copie des données utiles : rien n'est partagé)
            if (const auto room = RoomOf(from)) {
                wanderWorker->Submit(WanderRequest{from, dungeon.rooms[*room], TilesTakenAround(civilian)});
                pendingSteps.push_back(from);
            }
            civilian.RestartMove();
        }
    }

    void Game::ApplyCivilianSteps() {
        for (const auto& result : wanderWorker->TakeResults()) {
            std::erase(pendingSteps, result.from);
            const auto civilian = std::ranges::find_if(civilians, [&result](const Civilian& candidate) {
                return candidate.GetPosition() == result.from;
            });
            const auto room = RoomOf(result.from);
            if (civilian == civilians.end() || !civilian->IsAlive() || !room || result.to == result.from) {
                continue;
            }
            if (Contains(WanderOptions(dungeon.grid, dungeon.rooms[*room], result.from, TilesTakenAround(*civilian)), result.to)) {
                civilian->SetPosition(result.to);
            }
        }
    }

    void Game::SyncCivilianSteps() {
        wanderWorker->WaitUntilIdle();
        ApplyCivilianSteps();
    }

    int Game::StrikeCivilians(const std::vector<GridPos>& area, const int damage, std::vector<Hit>& hits) {
        auto killed = 0;
        for (auto& civilian : civilians) {
            if (civilian.IsAlive() && Contains(area, civilian.GetPosition())) {
                civilian.TakeDamage(damage);
                hits.push_back(Hit{civilian.GetPosition(), damage, HitTarget::Civilian});
                killed += civilian.IsAlive() ? 0 : 1;
            }
        }
        return killed;
    }

    void Game::Jump(Hostile& hostile) {
        const auto current = hostile.GetPosition();
        const auto room = RoomOf(current);
        if (!room) {
            return;
        }
        const auto& area = dungeon.rooms[*room];

        // Forme de l'adversaire relative à sa position (1 case, ou 2x2 pour le boss)
        auto footprint = std::vector<GridPos>{};
        for (const auto& tile : hostile.OccupiedTiles()) {
            footprint.push_back(GridPos{tile.x - current.x, tile.y - current.y});
        }
        const auto taken = TilesTakenByOthers(hostile);

        // Positions possibles, notées par l'écart à la distance préférée au joueur (0 = idéal)
        auto bestScore = std::numeric_limits<int>::max();
        auto best = std::vector<GridPos>{};
        for (auto y = area.GetY(); y < area.GetY() + area.GetHeight(); ++y) {
            for (auto x = area.GetX(); x < area.GetX() + area.GetWidth(); ++x) {
                const auto candidate = GridPos{x, y};
                if (candidate == current || ChebyshevDistance(candidate, current) > maxHostileJump) {
                    continue;
                }
                auto fits = true;
                auto distanceToPlayer = std::numeric_limits<int>::max();
                for (const auto& offset : footprint) {
                    const auto tile = GridPos{candidate.x + offset.x, candidate.y + offset.y};
                    // Sol libre de la salle (jamais la sortie, le joueur ou un autre adversaire)
                    fits = fits && area.Contains(tile) && dungeon.grid.GetTile(tile) == TileType::Floor
                           && !Contains(taken, tile);
                    distanceToPlayer = std::min(distanceToPlayer, ChebyshevDistance(tile, player->GetPosition()));
                }
                if (!fits) {
                    continue;
                }
                const auto score = std::abs(distanceToPlayer - hostile.GetPreferredDistance());
                if (score < bestScore) {
                    bestScore = score;
                    best.clear();
                }
                if (score == bestScore) {
                    best.push_back(candidate);
                }
            }
        }
        if (!best.empty()) {
            const auto index = std::uniform_int_distribution<std::size_t>{0, best.size() - 1}(random);
            hostile.SetPosition(best[index]);
        }
    }

    std::vector<GridPos> Game::TilesTakenByOthers(const Hostile& self) const {
        auto tiles = std::vector<GridPos>{player->GetPosition()};
        const auto add = [&tiles, &self](const Hostile& other) {
            if (&other != &self) {
                const auto occupied = other.OccupiedTiles();
                tiles.insert(tiles.end(), occupied.begin(), occupied.end());
            }
        };
        for (const auto& enemy : enemies) {
            add(*enemy);
        }
        if (boss) {
            add(*boss);
        }
        for (const auto& civilian : civilians) {
            tiles.push_back(civilian.GetPosition());
        }
        return tiles;
    }

    std::vector<GridPos> Game::TilesTakenAround(const Civilian& self) const {
        auto tiles = ObstacleTiles();
        tiles.push_back(player->GetPosition());
        // La case de self elle-même n'est pas un obstacle pour lui (il la quitte)
        std::erase(tiles, self.GetPosition());
        return tiles;
    }

    void Game::RemoveDead() {
        stats.enemiesKilled += static_cast<int>(std::erase_if(enemies, [](const auto& enemy) { return !enemy->IsAlive(); }));
        stats.civiliansKilled += static_cast<int>(std::erase_if(civilians, [](const Civilian& civilian) {
            return !civilian.IsAlive();
        }));
        // Une demande en attente pour un civil mort n'a plus de propriétaire
        std::erase_if(pendingSteps, [this](const GridPos from) {
            return std::ranges::none_of(civilians, [from](const Civilian& civilian) { return civilian.GetPosition() == from; });
        });
        if (boss && !boss->IsAlive()) {
            boss.reset();
            ++stats.bossesDefeated;
        }
    }

}
