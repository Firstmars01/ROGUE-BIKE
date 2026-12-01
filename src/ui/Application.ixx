// Module ui.application (interface) : boucle de jeu, menu de démarrage, entrées et affichage d'une partie core::Game.
// Implémentation : Application.cpp
module;
import std;

export module ui.application;

import core.grid;
import core.attacks;
import core.game;
import core.entities;
import core.characters;
import core.dungeonPreloader;
import ui.window;
import ui.renderer;
import ui.effects;
import ui.deathScreen;
import ui.startMenu;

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
        // Clavier et souris : menu de démarrage ou écran de mort s'ils sont affichés, sinon zoom (molette), choix d'une attaque
        // (1/2/3 ou boutons), visée et attaque (clic gauche), annulation (clic droit), déplacement
        // (clic gauche sans attaque choisie), nouveau quartier (R)
        void HandleInput();

        // Menu de démarrage : survol des cartes et de Jouer ; clic sur une carte (choix du personnage)
        // ou sur Jouer (lance la partie avec ce personnage)
        void HandleStartMenuInput();

        // Écran de mort : bouton sous la souris ; Rejouer (clic ou Entrée), Nouveau quartier (clic ou R),
        // Menu (clic ou M), Quitter (clic ; Échap ferme déjà la fenêtre)
        void HandleDeathScreenInput();

        // Applique le choix de l'écran de mort
        void Apply(const DeathChoice choice);

        // Lance une partie sur le quartier newSeed (préparé en arrière-plan s'il s'agit du suivant) :
        // nouvelle partie, effets, visée et écran de mort remis à zéro, puis préparation du quartier newSeed + 1
        void StartGame(const std::uint32_t newSeed);

        // Indique si l'écran de mort est affiché (1 s après la mort)
        bool IsDeathScreenShown() const noexcept;

        // Choisit l'attaque index, ou la désélectionne si elle l'était déjà
        void ToggleAttack(const std::size_t index);

        // Renvoie la case visée par l'attaque choisie : la case du joueur pour une attaque de portée 0,
        // sinon la case sous la souris (std::nullopt s'il n'y en a pas)
        std::optional<core::GridPos> AttackTarget() const;

        // Fait avancer la partie de elapsed (sauf dans le menu de démarrage : quartier figé), crée les effets de ses nouvelles frappes et les fait vieillir,
        // et compte le temps écoulé depuis la mort du joueur
        void Update(const core::Seconds elapsed);

        // Dans le menu de démarrage : le quartier figé, le menu, puis le sprite de chaque personnage dans sa carte. Sinon : la partie, la barre d'attaques,
        // l'aide et, 1 s après la mort, l'écran de mort
        void Draw() const;

        // Renvoie un exemplaire de chaque personnage, dans l'ordre de core::allCharacters
        static std::vector<std::unique_ptr<core::Player>> MakeRoster();

        // Renvoie le dossier des sprites (copié à côté de l'exécutable par CMake)
        static std::filesystem::path SpritesDirectory();

        // Ordre important : la fenêtre est créée avant le renderer (textures) et détruite après
        Window window;
        std::uint32_t seed;
        core::CharacterKind character{core::CharacterKind::Biker};   // Personnage du joueur (avant game : sert à la créer)
        core::Game game;
        core::DungeonPreloader preloader;                 // Thread qui prépare le quartier suivant
        Renderer renderer;
        Effects effects;                                  // Créé après le renderer (a besoin de son origine)
        std::optional<core::GridPos> hoveredTile;        // Case praticable sous la souris
        std::optional<std::size_t> hoveredButton;        // Bouton d'attaque sous la souris
        std::optional<std::size_t> selectedAttack;       // Attaque en cours de visée
        core::Seconds timeSinceDeath{0.0f};              // Temps écoulé depuis la mort du joueur
        std::optional<DeathChoice> hoveredDeathButton;   // Bouton de l'écran de mort sous la souris
        bool quitRequested{false};                       // Choix Quitter de l'écran de mort
        bool inStartMenu{true};                          // Menu de démarrage affiché (au lancement du jeu)
        bool playHovered{false};                         // Bouton Jouer sous la souris
        std::optional<std::size_t> hoveredCard;          // Carte de personnage sous la souris
        std::vector<std::unique_ptr<core::Player>> roster;   // Un exemplaire de chaque personnage (cartes du menu)
    };

}
