// Module ui.application (implémentation).
module;
#include <raylib.h>
import std;

module ui.application;

import core.config;
import core.entities;
import ui.hud;

namespace ui {

    namespace {
        constexpr Color backgroundColor{24, 20, 28, 255};
        constexpr int helpFontSize{20};
        constexpr int helpMargin{20};
        constexpr int helpLineHeight{26};
        // Durée pendant laquelle la zone d'une frappe ennemie est annoncée en rouge
        constexpr core::Seconds dangerWarning{1.0f};
        // Touches de choix des attaques (raylib nomme les touches selon leur position, pas leur symbole)
        constexpr std::array<int, 3> attackKeys{KEY_ONE, KEY_TWO, KEY_THREE};
    }

    Application::Application()
        : window{core::windowWidth, core::windowHeight, core::windowTitle, core::targetFps},
          seed{core::dungeonSeed},
          game{core::dungeonSeed, core::mapWidth, core::mapHeight, character},
          preloader{core::mapWidth, core::mapHeight},
          renderer{core::mapWidth, core::mapHeight, core::windowWidth, core::windowHeight, SpritesDirectory()},
          effects{renderer.GetOrigin(), core::dungeonSeed},
          roster{MakeRoster()} {
        preloader.Prepare(seed + 1);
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
        if (IsKeyPressed(KEY_ESCAPE)) {
            paused = true;
            return;
        }

        // Ce qui est sous la souris : un bouton d'attaque, sinon une case praticable
        const auto mouse = window.MousePosition();
        hoveredButton = AttackButtonAt(mouse);
        const auto cell = renderer.CellAt(mouse, game.GetPlayer().GetPosition());
        hoveredTile = !hoveredButton && game.GetDungeon().grid.IsWalkable(cell) ? std::optional{cell} : std::nullopt;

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
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hoveredButton) {
                ToggleAttack(*hoveredButton);
            } else if (selectedAttack) {
                // Attaque validée par core::Game ; on repasse en déplacement si elle est lancée
                if (const auto target = AttackTarget(); target && game.TryAttack(*selectedAttack, *target)) {
                    selectedAttack.reset();
                }
            } else if (hoveredTile) {
                game.TryMove(*hoveredTile);
            }
        }
        if (IsKeyPressed(KEY_R)) {
            StartGame(seed + 1);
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
            // Même quartier, avec le personnage choisi
            StartGame(seed);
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
        // Partie neuve et figée derrière le menu ; Jouer la relancera avec le personnage choisi
        StartGame(seed);
        inStartMenu = true;
    }

    void Application::HandleDeathScreenInput() {
        hoveredDeathButton = DeathButtonAt(window.MousePosition());
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hoveredDeathButton) {
            Apply(*hoveredDeathButton);
        } else if (IsKeyPressed(KEY_ENTER)) {
            Apply(DeathChoice::Replay);
        } else if (IsKeyPressed(KEY_R)) {
            Apply(DeathChoice::NewDistrict);
        } else if (IsKeyPressed(KEY_M)) {
            Apply(DeathChoice::Menu);
        }
    }

    void Application::Apply(const DeathChoice choice) {
        switch (choice) {
            case DeathChoice::Replay:
                StartGame(seed);
                break;
            case DeathChoice::NewDistrict:
                StartGame(seed + 1);
                break;
            case DeathChoice::Menu:
                ReturnToMenu();
                break;
            case DeathChoice::Quit:
                quitRequested = true;
                break;
        }
    }

    void Application::StartGame(const std::uint32_t newSeed) {
        seed = newSeed;
        game = core::Game{preloader.Take(seed), seed, character};
        preloader.Prepare(seed + 1);
        effects.Clear();
        selectedAttack.reset();
        hoveredDeathButton.reset();
        hoveredPauseButton.reset();
        paused = false;
        timeSinceDeath = core::Seconds{0.0f};
    }

    bool Application::IsDeathScreenShown() const noexcept {
        return timeSinceDeath >= deathScreenDelay;
    }

    void Application::Update(const core::Seconds elapsed) {
        if (inStartMenu || paused) {
            return;
        }
        game.Update(elapsed);
        // Les frappes de cette image (joueur et adversaires) deviennent des effets
        for (const auto& event : game.TakeStrikeEvents()) {
            effects.Add(event);
        }
        effects.Update(elapsed);
        if (game.GetState() == core::GameState::GameOver) {
            timeSinceDeath += elapsed;
        }
    }

        void Application::ToggleAttack(const std::size_t index) {
        selectedAttack = selectedAttack == index ? std::nullopt : std::optional{index};
    }

    std::optional<core::GridPos> Application::AttackTarget() const {
        if (!selectedAttack) {
            return std::nullopt;
        }
        if (game.GetPlayer().GetAttacks()[*selectedAttack].range == 0) {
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

        renderer.DrawScene(SceneView{game.GetDungeon(), game.GetPlayer(), character, game.GetEnemies(), game.GetCivilians(),
                                     game.GetBoss(), reachableTiles, attackTargets, attackArea, dangerTiles,
                                     hoveredTile, effects});
        if (inStartMenu) {
            DrawStartMenu(roster, static_cast<std::size_t>(character), hoveredCard, hoveredStartButton);
            for (auto index = std::size_t{0}; index < core::allCharacters.size(); ++index) {
                renderer.DrawCharacterPreview(core::allCharacters[index], CharacterPreviewCenter(index), characterPreviewScale);
            }
            return;
        }
        DrawAttackBar(game.GetPlayer(), selectedAttack);

        // Sans accents : la police par défaut de raylib ne les gère pas
        const auto help = std::format("Graine : {}   |   Zoom : x{} (molette)   |   Clic gauche : se deplacer / attaquer"
                                      "   |   1-2-3 : choisir une attaque   |   Clic droit : annuler   |   R : nouveau donjon"
                                      "   |   Echap : pause", seed, renderer.GetZoom());
        DrawText(help.c_str(), helpMargin, helpMargin, helpFontSize, RAYWHITE);
        // Quartier suivant préparé par le thread de core::DungeonPreloader
        const auto next = std::format("Quartier suivant : {}", preloader.IsReady(seed + 1) ? "pret" : "en preparation");
        DrawText(next.c_str(), helpMargin, helpMargin + helpLineHeight, helpFontSize, LIGHTGRAY);

        if (IsDeathScreenShown()) {
            DrawDeathScreen(game.GetStats(), hoveredDeathButton);
        } else if (paused) {
            DrawPauseMenu(hoveredPauseButton);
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
