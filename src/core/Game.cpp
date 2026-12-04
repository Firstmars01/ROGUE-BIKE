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

        // Renvoie -1, 0 ou 1 selon le signe de value
        int Sign(const int value) noexcept {
            return (value > 0 ? 1 : 0) - (value < 0 ? 1 : 0);
        }

        // Renvoie la forme de hostile relative à sa position (1 case, ou 2x2 pour le boss)
        std::vector<GridPos> FootprintOf(const Hostile& hostile) {
            const auto origin = hostile.GetPosition();
            auto footprint = std::vector<GridPos>{};
            for (const auto& tile : hostile.OccupiedTiles()) {
                footprint.push_back(GridPos{tile.x - origin.x, tile.y - origin.y});
            }
            return footprint;
        }
    }

    Game::Game(const int width, const int height, const CharacterKind character)
        : Game{DungeonGenerator{SeedForLevel(1)}.Generate(width, height), SeedForLevel(1), character} {}

    Game::Game(Dungeon dungeon, const std::uint32_t seed, const CharacterKind character, const int level,
               const GameStats& carriedStats, const Player::Skills& carriedSkills, const BossKind bossKind)
        : dungeon{std::move(dungeon)},
          fog{this->dungeon},
          player{MakePlayer(character, this->dungeon.playerStart)},
          boss{MakeBoss(bossKind, this->dungeon.bossPosition, level)},
          level{std::max(level, 1)},
          random{seed},
          stats{carriedStats},
          wanderWorker{std::make_unique<WanderWorker>(this->dungeon.grid, seed)} {
        for (const auto& spawn : this->dungeon.enemySpawns) {
            enemies.push_back(std::make_unique<Enemy>(spawn.position, spawn.kind, this->level));
        }
        // Premier pas de chaque civil à un moment différent
        auto firstStep = std::uniform_real_distribution<float>{0.0f, Civilian::moveDelay.count()};
        for (const auto& position : this->dungeon.civilianSpawns) {
            civilians.emplace_back(position, Seconds{firstStep(random)});
        }
        // Un identifiant par entité, dans l'ordre : joueur, ennemis, civils, boss
        player->AssignId(NextId());
        for (auto& enemy : enemies) {
            enemy->AssignId(NextId());
        }
        for (auto& civilian : civilians) {
            civilian.AssignId(NextId());
        }
        boss->AssignId(NextId());

        // Brouillard : seul ce que voit le joueur à son arrivée est révélé
        RevealAroundPlayer();

        // Progression reprise de l'étage précédent (un choix resté en attente est proposé tout de suite)
        player->SetSkills(carriedSkills);
        OpenNextUpgrade();
    }

    EntityId Game::NextId() noexcept {
        return nextId++;
    }

    void Game::Update(const Seconds elapsed) {
        if (state != GameState::Playing) {
            return;
        }
        stats.survivalTime += std::max(elapsed, Seconds{0.0f});
        player->Update(elapsed);
        ActivateHostilesInPlayerRoom();
        ForEachHostile([this, elapsed](Hostile& hostile) { UpdateHostile(hostile, elapsed); });
        const auto rankGained = ApplyBurns(elapsed);
        UpdateCivilians(elapsed);
        RemoveDead();
        if (!player->IsAlive()) {
            state = GameState::GameOver;
            return;
        }
        // Un rang gagné par la brûlure ouvre le choix une fois l'image terminée
        if (rankGained) {
            OpenNextUpgrade();
        }
    }

    bool Game::TryMove(const GridPos target) {
        // Jamais vers une case cachée par le brouillard (même règle que PlayerReachableTiles)
        if (state != GameState::Playing || !fog.IsRevealed(target)
            || !player->TryMoveTo(dungeon.grid, target, PlayerObstacles(), IsInCombat())) {
            return false;
        }
        RevealAroundPlayer();
        return true;
    }

    bool Game::TryAttack(const std::size_t attackIndex, const GridPos target) {
        // La zone est vide si l'index ou la cible n'est pas valide
        const auto area = AttackArea(attackIndex, target);
        if (state != GameState::Playing || area.empty() || !player->TryUseAttack(attackIndex)) {
            return false;
        }

        // Zone non vide : l'index a été vérifié par AttackArea, l'attaque améliorée existe
        const auto attack = *player->GetEffectiveAttack(attackIndex);
        const auto skill = player->GetSkills()[attackIndex];   // copie : bonus de l'attaque au moment du coup
        auto event = StrikeEvent{attack, player->GetPosition(), target, area, {}};

        // Dégâts sur chaque adversaire touché (une seule fois, même s'il occupe plusieurs cases de la zone),
        // puis effets spéciaux de l'attaque sur les survivants
        auto dealt = 0;
        ForEachHostile([this, &area, &attack, &skill, &event, &dealt, attackIndex](Hostile& hostile) {
            if (IsHit(hostile, area)) {
                const auto taken = DealDamage(hostile, attack.damage);
                dealt += taken;
                Activate(hostile);
                event.hits.push_back(Hit{hostile.GetPosition(), attack.damage, HitTarget::Hostile, hostile.GetId()});
                ApplyHitEffects(hostile, skill, attackIndex, taken);
            }
        });
        player->Heal(StrikeCivilians(area, attack.damage, event.hits) * civilianKillHeal);
        if (skill.Has(SkillBonus::Lifesteal)) {
            StealLife(dealt);
        }
        strikeEvents.push_back(std::move(event));
        RemoveDead();

        // Progression : seuls les PV retirés aux adversaires comptent (pas les civils)
        if (CreditSkill(attackIndex, dealt)) {
            OpenNextUpgrade();
        }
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

    const std::unique_ptr<Boss>& Game::GetBoss() const noexcept {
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
        auto found = false;
        ForEachHostile([this, room, &found](const Hostile& hostile) {
            found = found || RoomOf(hostile.GetPosition()) == room;
        });
        return found;
    }

    std::vector<GridPos> Game::PlayerReachableTiles() const {
        auto tiles = player->MoveTiles(dungeon.grid, PlayerObstacles());
        std::erase_if(tiles, [this](const GridPos tile) { return !fog.IsRevealed(tile); });
        return tiles;
    }

    bool Game::IsRevealed(const GridPos pos) const noexcept {
        return fog.IsRevealed(pos);
    }

    const FogOfWar& Game::GetFog() const noexcept {
        return fog;
    }

    void Game::RevealAroundPlayer() {
        std::ranges::copy(fog.RevealAround(dungeon, player->GetPosition()), std::back_inserter(revealedTiles));
    }

    std::vector<GridPos> Game::StrikeArea(const Hostile& hostile) const {
        return hostile.StrikeArea(ContextFor(hostile));
    }

    StrikeContext Game::ContextFor(const Hostile& hostile) const {
        // Cases où hostile peut se poser : sol de sa salle (jamais la sortie), libre de tout autre adversaire
        // et de tout civil. Le joueur ne bloque pas : la charge de la voiture le traverse et le touche.
        const auto room = RoomOf(hostile.GetPosition());
        const auto area = room ? std::optional<Room>{dungeon.rooms[*room]} : std::nullopt;
        auto taken = TilesTakenByOthers(hostile);
        std::erase(taken, player->GetPosition());
        const auto& grid = dungeon.grid;
        return StrikeContext{grid, [area, taken = std::move(taken), &grid](const GridPos tile) {
            return area && area->Contains(tile) && grid.GetTile(tile) == TileType::Floor && !Contains(taken, tile);
        }, player->GetPosition()};
    }

    std::vector<GridPos> Game::AttackTargets(const std::size_t attackIndex) const {
        auto targets = std::vector<GridPos>{};
        const auto attack = player->GetEffectiveAttack(attackIndex);
        if (!attack) {
            return targets;
        }
        const auto origin = player->GetPosition();
        for (auto dy = -attack->range; dy <= attack->range; ++dy) {
            for (auto dx = -attack->range; dx <= attack->range; ++dx) {
                const auto target = GridPos{origin.x + dx, origin.y + dy};
                if (fog.IsRevealed(target) && IsInRange(dungeon.grid, *attack, origin, target)) {
                    targets.push_back(target);
                }
            }
        }
        return targets;
    }

    std::vector<GridPos> Game::AttackArea(const std::size_t attackIndex, const GridPos target) const {
        const auto attack = player->GetEffectiveAttack(attackIndex);
        // Cible cachée par le brouillard : refusée (la zone, elle, peut déborder dans le brouillard)
        if (!attack || !fog.IsRevealed(target) || !IsInRange(dungeon.grid, *attack, player->GetPosition(), target)) {
            return {};
        }
        return AffectedTiles(dungeon.grid, *attack, target);
    }

    std::vector<GridPos> Game::ImminentStrikeTiles(const Seconds warning) const {
        auto tiles = std::vector<GridPos>{};
        ForEachHostile([this, &tiles, warning](const Hostile& hostile) {
            if (hostile.IsActive() && hostile.TimeBeforeStrike() <= warning) {
                AppendUnique(tiles, StrikeArea(hostile));
            }
        });
        return tiles;
    }

    std::vector<StrikeEvent> Game::TakeStrikeEvents() {
        return std::exchange(strikeEvents, {});
    }

    std::vector<SkillEvent> Game::TakeSkillEvents() {
        return std::exchange(skillEvents, {});
    }

    int Game::DealDamage(Hostile& hostile, const int amount) {
        // PV réellement retirés (un adversaire presque mort perd moins que amount)
        const auto healthBefore = hostile.GetHealth();
        hostile.TakeDamage(amount);
        const auto taken = healthBefore - hostile.GetHealth();
        stats.damageDealt += taken;
        return taken;
    }

    bool Game::CreditSkill(const std::size_t attackIndex, const int dealt) {
        if (player->AddSkillDamage(attackIndex, dealt) <= 0) {
            return false;
        }
        const auto rank = player->GetSkills()[attackIndex].GetRank();
        skillEvents.push_back(SkillEvent{SkillEventKind::RankUp, player->GetPosition(), rank, attackIndex});
        return true;
    }

    void Game::ApplyHitEffects(Hostile& hostile, const SkillProgress& skill, const std::size_t attackIndex,
                               const int taken) {
        if (!hostile.IsAlive()) {
            return;
        }
        if (skill.Has(SkillBonus::Burn)) {
            hostile.Ignite(BurnDamageFor(taken), attackIndex);
        }
        if (skill.Has(SkillBonus::Stun)) {
            hostile.Delay(stunDelay);
            skillEvents.push_back(SkillEvent{SkillEventKind::Stun, hostile.GetPosition(), 0, attackIndex, hostile.GetId()});
        }
        if (skill.Has(SkillBonus::Knockback)) {
            Knockback(hostile, attackIndex);
        }
    }

    void Game::StealLife(const int dealt) {
        const auto healthBefore = player->GetHealth();
        player->Heal(LifestealFor(dealt));
        const auto healed = player->GetHealth() - healthBefore;
        if (healed > 0) {
            skillEvents.push_back(SkillEvent{SkillEventKind::Lifesteal, player->GetPosition(), healed, 0});
        }
    }

    void Game::Knockback(Hostile& hostile, const std::size_t attackIndex) {
        // Une case plus loin du joueur, dans l'axe joueur -> adversaire (diagonales comprises)
        const auto from = hostile.GetPosition();
        const auto playerPos = player->GetPosition();
        const auto to = GridPos{from.x + Sign(from.x - playerPos.x), from.y + Sign(from.y - playerPos.y)};
        if (to != from && CanStandAt(hostile, to)) {
            hostile.SetPosition(to);
            skillEvents.push_back(SkillEvent{SkillEventKind::Knockback, to, 0, attackIndex, hostile.GetId()});
        }
    }

    bool Game::CanStandAt(const Hostile& hostile, const GridPos target) const {
        // Même règle que les sauts : toutes ses cases sur un sol libre de sa salle
        const auto room = RoomOf(hostile.GetPosition());
        return room && JumpScore(FootprintOf(hostile), target, dungeon.rooms[*room], TilesTakenByOthers(hostile), 0);
    }

    bool Game::ApplyBurns(const Seconds elapsed) {
        auto rankGained = false;
        ForEachHostile([this, elapsed, &rankGained](Hostile& hostile) {
            const auto due = hostile.AdvanceBurn(elapsed);
            if (due <= 0 || !hostile.IsAlive()) {
                return;
            }
            const auto taken = DealDamage(hostile, due);
            skillEvents.push_back(SkillEvent{SkillEventKind::Burn, hostile.GetPosition(), taken, hostile.GetBurnSource(), hostile.GetId()});
            rankGained = CreditSkill(hostile.GetBurnSource(), taken) || rankGained;
        });
        return rankGained;
    }

    const std::optional<UpgradeOffer>& Game::GetUpgradeOffer() const noexcept {
        return upgradeOffer;
    }

    bool Game::ChooseUpgrade(const std::size_t choice) {
        // Choix validé ici (et non dans l'interface) : état, offre et index
        if (state != GameState::ChoosingUpgrade || !upgradeOffer || choice >= upgradeOffer->bonuses.size()
            || !player->ApplySkillBonus(upgradeOffer->attackIndex, upgradeOffer->bonuses[choice])) {
            return false;
        }
        OpenNextUpgrade();
        return true;
    }

    void Game::OpenNextUpgrade() {
        if (state == GameState::GameOver) {
            return;
        }
        // Première attaque qui a un rang sans bonus et au moins un bonus encore possible
        const auto& skills = player->GetSkills();
        for (auto index = std::size_t{0}; index < skills.size(); ++index) {
            if (skills[index].PendingChoices() <= 0) {
                continue;
            }
            auto bonuses = DrawOffers(skills[index], player->GetAttacks()[index], random);
            if (!bonuses.empty()) {
                upgradeOffer = UpgradeOffer{index, std::move(bonuses)};
                state = GameState::ChoosingUpgrade;
                return;
            }
        }
        upgradeOffer.reset();
        state = GameState::Playing;
    }

    void Game::ForEachHostile(const std::function<void(Hostile&)>& action) {
        for (auto& enemy : enemies) {
            action(*enemy);
        }
        if (boss) {
            action(*boss);
        }
    }

    void Game::ForEachHostile(const std::function<void(const Hostile&)>& action) const {
        for (const auto& enemy : enemies) {
            action(*enemy);
        }
        if (boss) {
            action(*boss);
        }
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
        ForEachHostile([this, room](Hostile& hostile) {
            if (RoomOf(hostile.GetPosition()) == room) {
                Activate(hostile);
            }
        });
    }

    void Game::Activate(Hostile& hostile) {
        if (!hostile.IsActive()) {
            hostile.Activate();
            hostile.OnCountdownStart(player->GetPosition());
            // Réveil du boss : annoncé une seule fois (un adversaire actif le reste)
            if (boss && &hostile == boss.get()) {
                bossEvents.push_back(BossEvent{BossEventKind::Appeared, boss->GetName(), boss->GetPosition(), 0});
            }
        }
    }

    std::vector<BossEvent> Game::TakeBossEvents() {
        return std::exchange(bossEvents, {});
    }

    std::vector<GridPos> Game::TakeRevealedTiles() {
        return std::exchange(revealedTiles, {});
    }

    void Game::UpdateHostile(Hostile& hostile, const Seconds elapsed) {
        hostile.Update(elapsed);
        if (!hostile.IsReadyToStrike()) {
            return;
        }
        // Attaque de cette frappe : zone et dégâts donnés par le patron de l'adversaire
        auto attack = hostile.GetAttackType();
        attack.damage = hostile.StrikeDamage();
        const auto origin = hostile.GetPosition();
        const auto context = ContextFor(hostile);
        auto event = StrikeEvent{attack, origin, hostile.StrikeTarget(), hostile.StrikeArea(context), {}};
        const auto hitPlayer = Contains(event.area, player->GetPosition());
        if (hitPlayer) {
            const auto healthBefore = player->GetHealth();
            player->TakeDamage(attack.damage);
            stats.damageTaken += healthBefore - player->GetHealth();
            event.hits.push_back(Hit{player->GetPosition(), attack.damage, HitTarget::Player, player->GetId()});
        }
        StrikeCivilians(event.area, attack.damage, event.hits);
        strikeEvents.push_back(std::move(event));
        // Après la frappe : un boss qui se soigne (la mamie) est signalé à l'interface
        const auto healthBefore = hostile.GetHealth();
        hostile.AfterStrike(hitPlayer);
        if (const auto healed = hostile.GetHealth() - healthBefore; healed > 0 && boss && &hostile == boss.get()) {
            bossEvents.push_back(BossEvent{BossEventKind::Healed, boss->GetName(), boss->GetPosition(), healed});
        }
        hostile.Rearm();
        // Position imposée par le patron (fin de la charge de la voiture), sinon saut habituel
        if (const auto destination = hostile.PositionAfterStrike(context)) {
            hostile.SetPosition(*destination);
        } else {
            Jump(hostile);
        }
        // Nouveau compteur : la case du joueur est donnée après le saut (cible du prochain tir visé)
        hostile.OnCountdownStart(player->GetPosition());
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
                hits.push_back(Hit{civilian.GetPosition(), damage, HitTarget::Civilian, civilian.GetId()});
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
        const auto footprint = FootprintOf(hostile);
        const auto taken = TilesTakenByOthers(hostile);

        // Positions à au plus maxHostileJump cases : on garde celles qui ont la meilleure note
        auto bestScore = std::numeric_limits<int>::max();
        auto best = std::vector<GridPos>{};
        for (const auto& candidate : area.Tiles()) {
            if (candidate == current || ChebyshevDistance(candidate, current) > maxHostileJump) {
                continue;
            }
            const auto score = JumpScore(footprint, candidate, area, taken, hostile.GetPreferredDistance());
            if (!score) {
                continue;
            }
            if (*score < bestScore) {
                bestScore = *score;
                best.clear();
            }
            if (*score == bestScore) {
                best.push_back(candidate);
            }
        }
        if (!best.empty()) {
            const auto index = std::uniform_int_distribution<std::size_t>{0, best.size() - 1}(random);
            hostile.SetPosition(best[index]);
        }
    }

    std::optional<int> Game::JumpScore(const std::vector<GridPos>& footprint, const GridPos candidate, const Room& area,
                                       const std::vector<GridPos>& taken, const int preferredDistance) const {
        auto distanceToPlayer = std::numeric_limits<int>::max();
        for (const auto& offset : footprint) {
            const auto tile = GridPos{candidate.x + offset.x, candidate.y + offset.y};
            // Sol libre de la salle (jamais la sortie, le joueur ou un autre adversaire)
            if (!area.Contains(tile) || dungeon.grid.GetTile(tile) != TileType::Floor || Contains(taken, tile)) {
                return std::nullopt;
            }
            distanceToPlayer = std::min(distanceToPlayer, ChebyshevDistance(tile, player->GetPosition()));
        }
        return std::abs(distanceToPlayer - preferredDistance);
    }

    std::vector<GridPos> Game::TilesTakenByOthers(const Hostile& self) const {
        auto tiles = std::vector<GridPos>{player->GetPosition()};
        ForEachHostile([&tiles, &self](const Hostile& other) {
            if (&other != &self) {
                const auto occupied = other.OccupiedTiles();
                tiles.insert(tiles.end(), occupied.begin(), occupied.end());
            }
        });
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
