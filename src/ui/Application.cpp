// Module ui.application (implémentation).
module;
#include <cassert>
#include <raylib.h>
import std;

module ui.application;

import core.config;
import core.entities;
import ui.hud;
import ui.widgets;
import ui.scene;
import core.pathfinding;

namespace ui {

    namespace {
        constexpr Color backgroundColor{24, 20, 28, 255};
        constexpr int helpFontSize{20};
        constexpr int helpMargin{20};
        constexpr int helpLineHeight{26};
        constexpr int bannerTop{110};             // Bandeau du boss, sous l'aide
        constexpr int bannerFontSize{50};
        // Durée pendant laquelle la zone d'une frappe ennemie est annoncée en rouge
        constexpr core::Seconds dangerWarning{1.0f};
        // Touches de choix des attaques (raylib nomme les touches selon leur position, pas leur symbole)
        constexpr std::array<int, 3> attackKeys{KEY_ONE, KEY_TWO, KEY_THREE};
    }

    Application::Application()
        : window{core::windowWidth, core::windowHeight, core::windowTitle, core::targetFps},
          game{core::mapWidth, core::mapHeight, character},
          preloader{core::mapWidth, core::mapHeight},
          renderer{core::mapWidth, core::mapHeight, core::windowWidth, core::windowHeight, SpritesDirectory()},
          effects{renderer.GetOrigin(), core::Game::SeedForLevel(core::firstLevel)},
          animator{renderer.GetOrigin()},
          roster{MakeRoster()} {
        preloader.Prepare(NextLevelSeed());
    }

    void Application::Run() {
        while (!window.ShouldClose() && !quitRequested) {
            HandleInput();
            Update(core::Seconds{GetFrameTime()});
            window.BeginFrame();
            Draw();
            window.EndFrame();
        }
    }

    void Application::HandleInput() {
        if (inStartMenu) {
            HandleStartMenuInput();
            return;
        }
        if (IsDeathScreenShown()) {
            HandleDeathScreenInput();
            return;
        }
        if (paused) {
            HandlePauseInput();
            return;
        }
        if (game.GetState() == core::GameState::ChoosingUpgrade) {
            HandleUpgradeInput();
            return;
        }
        if (IsKeyPressed(KEY_ESCAPE)) {
            paused = true;
            return;
        }

        // Ce qui est sous la souris : un bouton (attaque ou Descendre), sinon une case praticable
        const auto mouse = window.MousePosition();
        hoveredButton = AttackButtonAt(mouse);
        hoveredDescend = game.IsOnOpenExit() && IsDescendButtonAt(mouse);
        const auto cell = renderer.CellAt(mouse, CameraFocus(), shake.Offset());
        const auto onButton = hoveredButton || hoveredDescend;
        // Case survolée : praticable et déjà vue (une case dans le brouillard n'est ni éclaircie ni cliquable)
        hoveredTile = !onButton && game.GetDungeon().grid.IsWalkable(cell) && game.GetFog().IsRevealed(cell)
                          ? std::optional{cell} : std::nullopt;

        // Molette : zoom par paliers
        if (const auto wheel = GetMouseWheelMove(); wheel > 0.0f) {
            renderer.ZoomIn();
        } else if (wheel < 0.0f) {
            renderer.ZoomOut();
        }

        for (auto index = std::size_t{0}; index < attackKeys.size(); ++index) {
            if (IsKeyPressed(attackKeys[index])) {
                ToggleAttack(index);
            }
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
            selectedAttack.reset();
        }
        // Pendant son mouvement affiché, le joueur attend : ni déplacement, ni attaque, ni descente
        const auto playerMoving = animator.IsMoving(game.GetPlayer().GetId());
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hoveredButton) {
                ToggleAttack(*hoveredButton);
            } else if (playerMoving) {
                return;
            } else if (hoveredDescend) {
                Descend();
            } else if (selectedAttack) {
                // Attaque validée par core::Game ; on repasse en déplacement si elle est lancée
                if (const auto target = AttackTarget(); target && game.TryAttack(*selectedAttack, *target)) {
                    selectedAttack.reset();
                }
            } else if (hoveredTile) {
                game.TryMove(*hoveredTile);
            }
        }
    }

    void Application::HandleStartMenuInput() {
        const auto mouse = window.MousePosition();
        hoveredCard = CharacterCardAt(mouse);
        hoveredStartButton = StartButtonAt(mouse);
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            return;
        }
        if (hoveredCard) {
            character = core::allCharacters[*hoveredCard];
        } else if (hoveredStartButton == StartChoice::Play) {
            // Étage 1, avec le personnage choisi
            StartRun();
            inStartMenu = false;
        } else if (hoveredStartButton == StartChoice::Quit) {
            quitRequested = true;
        }
    }

    void Application::HandlePauseInput() {
        hoveredPauseButton = PauseButtonAt(window.MousePosition());
        if (IsKeyPressed(KEY_ESCAPE)) {
            Apply(PauseChoice::Resume);
        } else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoveredPauseButton) {
            Apply(*hoveredPauseButton);
        }
    }

    void Application::Apply(const PauseChoice choice) {
        switch (choice) {
            case PauseChoice::Resume:
                paused = false;
                break;
            case PauseChoice::Menu:
                ReturnToMenu();
                break;
            case PauseChoice::Quit:
                quitRequested = true;
                break;
        }
    }

    void Application::ReturnToMenu() {
        // Partie neuve (étage 1) et figée derrière le menu ; Jouer la relancera avec le personnage choisi
        StartRun();
        inStartMenu = true;
    }

    void Application::HandleDeathScreenInput() {
        hoveredDeathButton = DeathButtonAt(window.MousePosition());
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoveredDeathButton) {
            Apply(*hoveredDeathButton);
        } else if (IsKeyPressed(KEY_ENTER)) {
            Apply(DeathChoice::Replay);
        } else if (IsKeyPressed(KEY_M)) {
            Apply(DeathChoice::Menu);
        }
    }

    void Application::HandleUpgradeInput() {
        const auto& offer = game.GetUpgradeOffer();
        hoveredUpgrade = offer ? UpgradeCardAt(offer->bonuses.size(), window.MousePosition()) : std::nullopt;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoveredUpgrade && game.ChooseUpgrade(*hoveredUpgrade)) {
            hoveredUpgrade.reset();
            return;
        }
        for (auto index = std::size_t{0}; index < attackKeys.size(); ++index) {
            if (IsKeyPressed(attackKeys[index]) && game.ChooseUpgrade(index)) {
                hoveredUpgrade.reset();
                return;
            }
        }
    }

    void Application::Apply(const DeathChoice choice) {
        switch (choice) {
            case DeathChoice::Replay:
                StartRun();
                break;
            case DeathChoice::Menu:
                ReturnToMenu();
                break;
            case DeathChoice::Quit:
                quitRequested = true;
                break;
        }
    }

    void Application::StartLevel(const int newLevel, const core::GameStats carriedStats,
                                 const core::Player::Skills& carriedSkills) {
        const auto seed = core::Game::SeedForLevel(newLevel);
        // Boss tiré au hasard à chaque lancement d'un étage, jamais le même deux fois de suite
        const auto bossKind = core::DrawBoss(lastBoss, bossRandom);
        lastBoss = bossKind;
        game = core::Game{preloader.Take(seed), seed, character, newLevel, carriedStats, carriedSkills, bossKind};
        preloader.Prepare(NextLevelSeed());
        effects.Clear();
        animator.Clear();
        reveal.Clear();
        game.TakeRevealedTiles();   // zone de départ visible tout de suite : seules les découvertes suivantes apparaissent en fondu
        camera.Clear();
        shake.Clear();
        hitStop.Clear();
        hoveredDescend = false;
        selectedAttack.reset();
        hoveredDeathButton.reset();
        hoveredPauseButton.reset();
        hoveredUpgrade.reset();
        paused = false;
        timeSinceDeath = core::Seconds{0.0f};
    }

    void Application::StartRun() {
        StartLevel(core::firstLevel, core::GameStats{}, core::Player::Skills{});
    }

    void Application::Descend() {
        // Copie de la progression avant que la partie ne soit remplacée
        const auto skills = game.GetPlayer().GetSkills();
        StartLevel(game.GetLevel() + 1, game.GetStats(), skills);
    }

    std::uint32_t Application::NextLevelSeed() const noexcept {
        return core::Game::SeedForLevel(game.GetLevel() + 1);
    }

    void Application::SyncAnimations() {
        auto alive = std::vector<core::EntityId>{};
        const auto track = [this, &alive](const core::Entity& entity, const MotionKind kind) {
            animator.Track(entity.GetId(), entity.GetPosition(), kind);
            alive.push_back(entity.GetId());
        };
        // Joueur : glissement (saut pour le pilote de cross) ; voyous et boss : saut (glissade pour la voiture) ;
        // civils : glissement
        const auto& player = game.GetPlayer();
        track(player, player.GetMoveStyle() == core::MoveStyle::Jump ? MotionKind::Hop : MotionKind::Glide);
        for (const auto& enemy : game.GetEnemies()) {
            track(*enemy, MotionKind::Hop);
        }
        for (const auto& civilian : game.GetCivilians()) {
            track(civilian, MotionKind::Glide);
        }
        if (const auto& boss = game.GetBoss()) {
            track(*boss, boss->GetKind() == core::BossKind::Car ? MotionKind::Dash : MotionKind::Hop);
        }
        animator.Retain(alive);
    }

    void Application::AddImpact(const core::StrikeEvent& event) {
        const auto impact = ImpactOf(event);
        if (impact.shakeDelay) {
            shake.Kick(*impact.shakeDelay);
        }
        if (impact.hitStop) {
            hitStop.Trigger();
        }
        // Chaque entité touchée recule à l'arrivée du coup, à l'opposé de l'attaquant
        const auto from = GridToScreen(event.origin, renderer.GetOrigin());
        for (const auto& hit : event.hits) {
            animator.Recoil(hit.entity, from, Effects::ImpactDelay(event, hit.position));
        }
    }

    ScreenPos Application::PlayerShownAt() const {
        const auto& player = game.GetPlayer();
        return animator.PositionOf(player.GetId(), GridToScreen(player.GetPosition(), renderer.GetOrigin()));
    }

    ScreenPos Application::CameraFocus() const {
        return camera.FocusOr(PlayerShownAt());
    }

    bool Application::IsDeathScreenShown() const noexcept {
        return timeSinceDeath >= deathScreenDelay;
    }

    void Application::Update(const core::Seconds elapsed) {
        if (inStartMenu || paused) {
            return;
        }
        // Arrêt à l'impact : la partie ne reçoit pas le temps figé ; l'affichage continue avec elapsed
        game.Update(hitStop.Consume(elapsed));
        // Les frappes de cette image (joueur et adversaires) deviennent des effets et des réactions
        for (const auto& event : game.TakeStrikeEvents()) {
            effects.Add(event);
            AddImpact(event);
        }
        // Événements de progression : nouveaux rangs, brûlures, étourdissements, reculs, PV rendus
        for (const auto& event : game.TakeSkillEvents()) {
            effects.AddSkillEvent(event);
            if (event.kind == core::SkillEventKind::Knockback) {
                animator.ExpectDash(event.entity);   // le recul est une glissade, pas un saut
            }
        }
        // Événements des boss : bandeau à son réveil, soin de la mamie
        for (const auto& event : game.TakeBossEvents()) {
            effects.AddBossEvent(event);
        }
        effects.Update(elapsed);
        // Mouvements affichés : nouvelles cases de cette image, puis avancement (ils continuent pendant un choix de bonus)
        SyncAnimations();
        animator.Update(elapsed);
        // Cases révélées par le dernier déplacement : fondu du sombre à leur couleur
        reveal.Start(game.TakeRevealedTiles());
        reveal.Update(elapsed);
        camera.Follow(PlayerShownAt(), elapsed);
        shake.Update(elapsed);
        if (game.GetState() == core::GameState::GameOver) {
            timeSinceDeath += elapsed;
        }
    }

    void Application::ToggleAttack(const std::size_t index) {
        // Contrat : index vient des touches 1-2-3 ou d'un bouton de la barre d'attaques
        assert(index < core::Player::attackCount);
        selectedAttack = selectedAttack == index ? std::nullopt : std::optional{index};
    }

    std::optional<core::GridPos> Application::AttackTarget() const {
        if (!selectedAttack) {
            return std::nullopt;
        }
        // Attaque améliorée (std::nullopt si l'index est invalide)
        const auto attack = game.GetPlayer().GetEffectiveAttack(*selectedAttack);
        if (!attack) {
            return std::nullopt;
        }
        if (attack->range == 0) {
            return game.GetPlayer().GetPosition();
        }
        return hoveredTile;
    }

    void Application::Draw() const {
        ClearBackground(backgroundColor);

        // Surcouches : aucune dans le menu ; déplacement sans attaque choisie, sinon cases visables et zone visée
        const auto noTiles = std::vector<core::GridPos>{};
        const auto reachableTiles = inStartMenu || selectedAttack ? noTiles : game.PlayerReachableTiles();
        const auto attackTargets = selectedAttack ? game.AttackTargets(*selectedAttack) : noTiles;
        const auto target = AttackTarget();
        const auto attackArea = target ? game.AttackArea(*selectedAttack, *target) : noTiles;
        const auto dangerTiles = game.ImminentStrikeTiles(dangerWarning);

        renderer.DrawScene(SceneView{game.GetDungeon(), game.GetFog(), game.GetPlayer(), character, game.GetEnemies(), game.GetCivilians(),
                                     game.GetBoss(), reachableTiles, attackTargets, attackArea, dangerTiles,
                                     hoveredTile, effects, animator, reveal}, CameraFocus(), shake.Offset());
        if (inStartMenu) {
            DrawStartMenu(roster, static_cast<std::size_t>(character), hoveredCard, hoveredStartButton);
            for (auto index = std::size_t{0}; index < core::allCharacters.size(); ++index) {
                renderer.DrawCharacterPreview(core::allCharacters[index], CharacterPreviewCenter(index), characterPreviewScale);
            }
            return;
        }
        DrawAttackBar(game.GetPlayer(), selectedAttack, effects);
        if (game.IsOnOpenExit()) {
            DrawDescendButton(game.GetLevel() + 1, hoveredDescend);
        }

        // Sans accents : la police par défaut de raylib ne les gère pas
        const auto help = std::format("Etage : {}   |   Zoom : x{} (molette)   |   Clic gauche : se deplacer / attaquer"
                                      "   |   1-2-3 : choisir une attaque   |   Clic droit : annuler   |   Echap : pause",
                                      game.GetLevel(), renderer.GetZoom());
        DrawText(help.c_str(), helpMargin, helpMargin, helpFontSize, RAYWHITE);
        // Étage suivant préparé par le thread de core::DungeonPreloader
        const auto nextReady = preloader.IsReady(NextLevelSeed());
        const auto next = std::format("Etage suivant : {}", nextReady ? "pret" : "en preparation");
        DrawText(next.c_str(), helpMargin, helpMargin + helpLineHeight, helpFontSize, LIGHTGRAY);

        // Bandeau du boss (nom à son réveil), sous l'aide, en s'effaçant à la fin
        if (const auto& banner = effects.GetBanner()) {
            const auto alpha = static_cast<std::uint8_t>(255.0f * std::clamp(BannerOpacity(*banner), 0.0f, 1.0f));
            DrawCenteredText(banner->text, bannerTop, bannerFontSize, Rgba{250, 200, 60, alpha});
        }

        if (IsDeathScreenShown()) {
            DrawDeathScreen(game.GetStats(), hoveredDeathButton);
        } else if (paused) {
            DrawPauseMenu(hoveredPauseButton);
        } else if (const auto& offer = game.GetUpgradeOffer()) {
            // Index fourni par core::Game : toujours une attaque du joueur. Rang du choix en cours :
            // si deux rangs sont gagnés d'un coup, le premier choix est celui du rang le plus bas.
            const auto& skill = game.GetPlayer().GetSkills()[offer->attackIndex];
            DrawUpgradeMenu(*offer, game.GetPlayer().GetAttacks()[offer->attackIndex].name,
                            skill.GetRank() - skill.PendingChoices() + 1, hoveredUpgrade);
        }
    }

    std::vector<std::unique_ptr<core::Player>> Application::MakeRoster() {
        auto players = std::vector<std::unique_ptr<core::Player>>{};
        for (const auto kind : core::allCharacters) {
            players.push_back(core::MakePlayer(kind, core::GridPos{}));
        }
        return players;
    }

    std::filesystem::path Application::SpritesDirectory() {
        // Chemin fixe, sans donnée utilisateur
        return std::filesystem::path{GetApplicationDirectory()} / "assets" / "sprites";
    }

}
