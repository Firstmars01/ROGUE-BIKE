// Module ui.application (interface) : boucle de jeu, menu de démarrage, entrées et affichage d'une partie core::Game.
// Implémentation : Application.cpp
module;
import std;

export module ui.application;

import core.config;
import core.grid;
import core.attacks;
import core.game;
import core.entities;
import core.bosses;
import core.characters;
import core.dungeonPreloader;
import core.fog;
import ui.window;
import ui.renderer;
import ui.effects;
import ui.deathScreen;
import ui.startMenu;
import ui.pauseMenu;
import ui.upgradeMenu;
import ui.animation;
import ui.isoMath;
import ui.impact;

export namespace ui {

    // Application : fenêtre, partie et renderer (libérés automatiquement, non copiable)
    class Application {
    public:
        // Ouvre la fenêtre, crée la partie de démo et charge les sprites.
        // Lève std::runtime_error si la fenêtre ou un sprite ne peut pas être chargé.
        Application();

        // Boucle principale jusqu'à la fermeture de la fenêtre ou au choix Quitter : entrées, partie,
        // effets des frappes, dessin
        void Run();

    private:
        // Clavier et souris : menu de démarrage, écran de mort ou pause s'ils sont affichés, sinon pause (Échap),
        // zoom (molette), bouton Descendre (sur la bouche de métro ouverte), choix d'une attaque (1/2/3 ou boutons),
        // visée et attaque (clic gauche), annulation (clic droit), déplacement (clic gauche sans attaque choisie).
        // Pendant le mouvement affiché du joueur, les clics de déplacement, d'attaque et de descente sont ignorés.
        void HandleInput();

        // Menu de démarrage : survol des cartes et des boutons ; clic sur une carte (choix du personnage),
        // sur Jouer (lance la partie avec ce personnage) ou sur Quitter
        void HandleStartMenuInput();

        // Pause : Échap ou Continuer reprend la partie ; Menu l'abandonne ; Quitter ferme le jeu
        void HandlePauseInput();

        // Applique le choix du menu de pause
        void Apply(const PauseChoice choice);

        // Abandonne la partie et revient au menu de démarrage (partie neuve et figée sur le même quartier)
        void ReturnToMenu();

        // Écran de mort : bouton sous la souris ; Rejouer (clic ou Entrée), Menu (clic ou M), Quitter (clic)
        void HandleDeathScreenInput();

        // Choix d'un bonus (nouveau rang d'une attaque) : carte sous la souris, clic ou touches 1, 2 et 3 ;
        // le choix est validé par core::Game
        void HandleUpgradeInput();

        // Applique le choix de l'écran de mort
        void Apply(const DeathChoice choice);

        // Lance l'étage newLevel (préparé en arrière-plan s'il s'agit du suivant) avec le personnage choisi,
        // 100 PV, les statistiques carriedStats et la progression des attaques carriedSkills ; remet à zéro les effets,
        // la visée, la pause et l'écran de mort, puis fait préparer l'étage newLevel + 1.
        // Le boss de l'étage est tiré au hasard (jamais le même que celui de l'étage précédent).
        void StartLevel(const int newLevel, const core::GameStats carriedStats, const core::Player::Skills& carriedSkills);

        // Commence une nouvelle partie à l'étage 1 (statistiques et progression des attaques à zéro)
        void StartRun();

        // Descend à l'étage suivant (le joueur est sur la bouche de métro ouverte) : statistiques et progression conservées
        void Descend();

        // Renvoie la graine de l'étage suivant celui de la partie en cours
        std::uint32_t NextLevelSeed() const noexcept;

        // Donne à l'animateur la case réelle de chaque entité (mouvement de chaque type) et oublie les mortes
        void SyncAnimations();

        // Réactions visuelles à la frappe event : secousse, arrêt à l'impact, recul des entités touchées
        void AddImpact(const core::StrikeEvent& event);

        // Renvoie la position affichée du joueur (pixels du monde, en mouvement compris)
        ScreenPos PlayerShownAt() const;

        // Renvoie le point du monde suivi par la caméra (le même pour le dessin et pour la case sous la souris)
        ScreenPos CameraFocus() const;

        // Indique si l'écran de mort est affiché (1 s après la mort)
        bool IsDeathScreenShown() const noexcept;

        // Choisit l'attaque index, ou la désélectionne si elle l'était déjà
        void ToggleAttack(const std::size_t index);

        // Renvoie la case visée par l'attaque choisie : la case du joueur pour une attaque de portée 0,
        // sinon la case sous la souris (std::nullopt s'il n'y en a pas)
        std::optional<core::GridPos> AttackTarget() const;

        // Fait avancer la partie de elapsed (sauf dans le menu de démarrage et en pause : tout est figé ; moins le temps
        // de l'arrêt à l'impact), crée les effets et les réactions (secousse, recul) de ses nouvelles frappes, fait avancer
        // effets, mouvements, caméra et secousse, et compte le temps écoulé depuis la mort du joueur
        void Update(const core::Seconds elapsed);

        // Dans le menu de démarrage : le quartier figé, le menu, puis le sprite de chaque personnage dans sa carte. Sinon : la partie, la barre d'attaques,
        // l'aide, puis le menu de pause ou, 1 s après la mort, l'écran de mort
        void Draw() const;

        // Renvoie un exemplaire de chaque personnage, dans l'ordre de core::allCharacters
        static std::vector<std::unique_ptr<core::Player>> MakeRoster();

        // Renvoie le dossier des sprites (copié à côté de l'exécutable par CMake)
        static std::filesystem::path SpritesDirectory();

        // Ordre important : la fenêtre est créée avant le renderer (textures) et détruite après
        Window window;
        core::CharacterKind character{core::CharacterKind::Biker};   // Personnage du joueur (avant game : sert à la créer)
        core::Game game;
        core::DungeonPreloader preloader;                 // Thread qui prépare l'étage suivant
        Renderer renderer;
        Effects effects;                                  // Créé après le renderer (a besoin de son origine)
        Animator animator;                                // Positions affichées des entités (après le renderer)
        RevealFade reveal;                                // Fondu des cases révélées par le brouillard
        CameraFollow camera;                              // Point suivi par la caméra (rejoint le joueur en douceur)
        ScreenShake shake;                                // Secousse de l'écran (coups reçus, boss, explosions)
        HitStop hitStop;                                  // Arrêt à l'impact (la partie se fige un instant)
        std::optional<core::GridPos> hoveredTile;        // Case praticable sous la souris
        std::optional<std::size_t> hoveredButton;        // Bouton d'attaque sous la souris
        bool hoveredDescend{false};                      // Bouton Descendre sous la souris
        std::optional<std::size_t> selectedAttack;       // Attaque en cours de visée
        core::Seconds timeSinceDeath{0.0f};              // Temps écoulé depuis la mort du joueur
        std::optional<DeathChoice> hoveredDeathButton;   // Bouton de l'écran de mort sous la souris
        bool quitRequested{false};                       // Bouton Quitter (menu de démarrage, pause ou écran de mort)
        bool inStartMenu{true};                          // Menu de démarrage affiché (au lancement du jeu)
        std::optional<StartChoice> hoveredStartButton;   // Bouton Jouer ou Quitter sous la souris
        bool paused{false};                              // Menu de pause affiché (partie figée)
        std::optional<PauseChoice> hoveredPauseButton;   // Bouton du menu de pause sous la souris
        std::optional<std::size_t> hoveredUpgrade;       // Carte de bonus sous la souris (nouveau rang)
        std::mt19937 bossRandom{std::random_device{}()}; // Tirage du boss : différent à chaque lancement du jeu
        std::optional<core::BossKind> lastBoss;          // Boss de l'étage précédent (jamais deux fois de suite)
        std::optional<std::size_t> hoveredCard;          // Carte de personnage sous la souris
        std::vector<std::unique_ptr<core::Player>> roster;   // Un exemplaire de chaque personnage (cartes du menu)
    };

}
