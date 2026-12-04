// Module core.game (interface) : règles d'une partie en temps réel (déplacements, attaques du joueur,
// progression des attaques et effets spéciaux, activation et frappes des adversaires, promenade des civils, morts). Aucune dépendance graphique.
// Implémentation : Game.cpp
module;
import std;

export module core.game;

import core.grid;
import core.attacks;
import core.entities;
import core.bosses;
import core.characters;
import core.skills;
import core.dungeonGenerator;
import core.wanderWorker;
import core.fog;

export namespace core {

    // État de la partie
    enum class GameState {
        Playing,           // Partie en cours
        ChoosingUpgrade,   // Une attaque a gagné un rang : partie figée jusqu'au choix d'un bonus
        GameOver           // Le joueur n'a plus de PV : plus rien ne bouge
    };

    // Choix proposé quand une attaque gagne un rang : l'attaque et les bonus tirés au hasard
    struct UpgradeOffer {
        std::size_t attackIndex{0};               // Index de l'attaque dans Player::GetAttacks
        std::vector<SkillBonus> bonuses{};        // De 1 à upgradeOfferCount bonus distincts
    };

    // Statistiques de la partie (affichées sur l'écran de mort)
    struct GameStats {
        int enemiesKilled{0};            // Ennemis tués (sans le boss)
        int damageDealt{0};              // PV réellement retirés aux adversaires
        int damageTaken{0};              // PV réellement perdus par le joueur
        Seconds survivalTime{0.0f};      // Temps de jeu tant que la partie est en cours
        int bossesDefeated{0};           // Boss tués (un par étage)
        int civiliansKilled{0};          // Civils tués (par le joueur ou par les adversaires)
    };

    // Type d'entité touchée par une frappe
    enum class HitTarget {
        Player,
        Hostile,    // Ennemi ou boss
        Civilian
    };

    // Entité touchée par une frappe
    struct Hit {
        GridPos position;   // Position de l'entité touchée (case en haut à gauche pour le boss)
        int damage;         // Dégâts reçus
        HitTarget target;   // Type d'entité touchée
        EntityId entity{0}; // Identifiant de l'entité touchée (l'interface la fait reculer)
    };

    // Frappe qui vient d'avoir lieu (données pour les effets visuels de l'interface)
    struct StrikeEvent {
        Attack attack;                 // Attaque utilisée
        GridPos origin;                // Position de l'attaquant
        GridPos target;                // Case visée (origin pour une attaque centrée sur l'attaquant)
        std::vector<GridPos> area;     // Cases touchées
        std::vector<Hit> hits;         // Entités qui ont perdu des PV
    };

    // Événement de la progression des attaques (données pour les effets visuels de l'interface)
    enum class SkillEventKind {
        RankUp,      // Une attaque a gagné un rang (amount : nouveau rang ; position : joueur)
        Burn,        // Tranche de brûlure (amount : PV retirés ; position : adversaire)
        Stun,        // Adversaire étourdi (position : adversaire)
        Knockback,   // Adversaire repoussé (position : sa nouvelle case)
        Lifesteal    // PV rendus au joueur (amount : PV rendus ; position : joueur)
    };

    // Événement de progression : type, case concernée, valeur et attaque du joueur à l'origine
    struct SkillEvent {
        SkillEventKind kind{SkillEventKind::RankUp};
        GridPos position{};
        int amount{0};
        std::size_t attackIndex{0};
        EntityId entity{0};          // Adversaire concerné (brûlure, étourdissement, recul ; 0 sinon)
    };

    // Événement d'un boss (données pour l'interface)
    enum class BossEventKind {
        Appeared,   // Le boss vient de se réveiller (le joueur est entré dans sa salle ou l'a touché)
        Healed      // Le boss s'est soigné (amount : PV rendus)
    };

    // Événement d'un boss : type, nom du boss, case (en haut à gauche du boss) et valeur
    struct BossEvent {
        BossEventKind kind{BossEventKind::Appeared};
        std::string name{};
        GridPos position{};
        int amount{0};
    };

    // Partie : possède l'étage, le joueur, les ennemis et le boss
    class Game {
    public:
        // Distance maximale (en cases, diagonales comprises) d'un saut d'adversaire après une frappe
        static constexpr int maxHostileJump{3};
        // PV rendus au joueur pour chaque civil qu'il tue
        static constexpr int civilianKillHeal{10};

        // Renvoie la graine de l'étage level : son numéro (l'étage 1 a la graine 1, l'étage 2 la graine 2...)
        static constexpr std::uint32_t SeedForLevel(const int level) noexcept {
            return static_cast<std::uint32_t>(std::max(level, 1));
        }

        // Génère l'étage 1 (width x height, graine SeedForLevel(1)) et place toutes les entités ;
        // character : personnage du joueur
        Game(const int width, const int height, const CharacterKind character = CharacterKind::Biker);

        // Place les entités sur un étage déjà construit (étage préparé à l'avance, tests).
        // seed : graine du hasard des sauts des adversaires ; character : personnage du joueur (100 PV) ;
        // level : numéro de l'étage (voyous et boss plus forts de 10 % par étage) ;
        // carriedStats : statistiques des étages précédents, qui continuent de s'additionner ;
        // carriedSkills : progression des attaques des étages précédents (vide pour une nouvelle partie) ;
        // bossKind : boss qui garde la bouche de métro (tiré au hasard par l'appelant, voir DrawBoss)
        Game(Dungeon dungeon, const std::uint32_t seed, const CharacterKind character = CharacterKind::Biker,
             const int level = 1, const GameStats& carriedStats = {}, const Player::Skills& carriedSkills = {},
             const BossKind bossKind = BossKind::GangLeader);

        // Fait avancer la partie de elapsed : temps de survie, minuteries du joueur, activation des adversaires
        // de la salle du joueur, frappes des adversaires prêts, brûlures, pas des civils, retrait des morts,
        // fin de partie, puis choix d'un bonus si la brûlure a fait gagner un rang
        void Update(const Seconds elapsed);

        // Déplace le joueur sur target (portée, murs, obstacles ; délai entre deux déplacements en combat).
        // Renvoie true si le joueur s'est déplacé.
        bool TryMove(const GridPos target);

        // Lance l'attaque attackIndex du joueur (améliorée par sa progression) sur target (pour une attaque de portée 0, target est la case
        // du joueur). Refusée si la cible n'est pas à portée ou en vue, ou si le cooldown n'est pas fini.
        // Les adversaires touchés perdent des PV et s'activent ; les civils touchés perdent des PV, et chaque
        // civil tué rend civilianKillHeal PV au joueur. Les PV retirés aux adversaires font progresser l'attaque :
        // à chaque rang gagné, la partie se fige jusqu'au choix d'un bonus. Renvoie true si l'attaque est lancée.
        bool TryAttack(const std::size_t attackIndex, const GridPos target);

        // Renvoie l'étage
        const Dungeon& GetDungeon() const noexcept;

        // Renvoie le personnage du joueur
        const Player& GetPlayer() const noexcept;

        // Renvoie les ennemis encore en vie
        const std::vector<std::unique_ptr<Enemy>>& GetEnemies() const noexcept;

        // Renvoie les civils encore en vie
        const std::vector<Civilian>& GetCivilians() const noexcept;

        // Renvoie le boss (classe dérivée de Boss), ou un pointeur vide s'il est mort
        const std::unique_ptr<Boss>& GetBoss() const noexcept;

        // Renvoie l'état de la partie
        GameState GetState() const noexcept;

        // Renvoie le numéro de l'étage
        int GetLevel() const noexcept;

        // Indique si la bouche de métro est ouverte : tous les voyous et le chef de gang sont morts
        bool IsExitOpen() const noexcept;

        // Indique si le joueur est sur la bouche de métro ouverte (il peut descendre à l'étage suivant)
        bool IsOnOpenExit() const noexcept;

        // Renvoie les statistiques de la partie
        const GameStats& GetStats() const noexcept;

        // Indique si le joueur est dans une salle où il reste des adversaires
        bool IsInCombat() const;

        // Renvoie les cases où le joueur peut se déplacer (zone propre à son personnage, cases révélées seulement)
        std::vector<GridPos> PlayerReachableTiles() const;

        // Indique si pos a été révélée (brouillard de guerre : vue au moins une fois sur cet étage ; false hors de la carte)
        bool IsRevealed(const GridPos pos) const noexcept;

        // Renvoie le brouillard de guerre de l'étage (lecture seule, pour l'affichage)
        const FogOfWar& GetFog() const noexcept;

        // Renvoie les cases que hostile frappe (zone autour de chacune de ses cases, murs respectés)
        std::vector<GridPos> StrikeArea(const Hostile& hostile) const;

        // Renvoie les cases que le joueur peut viser avec l'attaque attackIndex (cases révélées seulement ;
        // vide si index invalide)
        std::vector<GridPos> AttackTargets(const std::size_t attackIndex) const;

        // Renvoie les cases touchées par l'attaque attackIndex visant target, ou une liste vide si la cible
        // n'est pas valide : hors de portée, hors de vue ou cachée par le brouillard (même règle que TryAttack)
        std::vector<GridPos> AttackArea(const std::size_t attackIndex, const GridPos target) const;

        // Renvoie les cases que des adversaires actifs frapperont dans moins de warning
        std::vector<GridPos> ImminentStrikeTiles(const Seconds warning) const;

        // Attend que le thread des civils ait répondu à toutes les demandes, puis applique les pas
        // (utile pour les tests : en jeu, les pas sont appliqués à l'image suivante)
        void SyncCivilianSteps();

        // Renvoie les frappes survenues depuis le dernier appel et vide la liste
        // (à appeler à chaque image pour que la liste ne grossisse pas)
        std::vector<StrikeEvent> TakeStrikeEvents();

        // Renvoie les événements de progression survenus depuis le dernier appel et vide la liste
        // (à appeler à chaque image pour que la liste ne grossisse pas)
        std::vector<SkillEvent> TakeSkillEvents();

        // Renvoie les événements des boss survenus depuis le dernier appel et vide la liste
        // (à appeler à chaque image pour que la liste ne grossisse pas)
        std::vector<BossEvent> TakeBossEvents();

        // Renvoie les cases révélées depuis le dernier appel (au premier appel : la zone de départ) et vide la liste
        // (à appeler à chaque image pour que la liste ne grossisse pas)
        std::vector<GridPos> TakeRevealedTiles();

        // Renvoie le choix de bonus en attente (état ChoosingUpgrade), ou std::nullopt
        const std::optional<UpgradeOffer>& GetUpgradeOffer() const noexcept;

        // Applique le bonus choice (index dans GetUpgradeOffer()->bonuses) puis passe au choix suivant,
        // ou reprend la partie. Renvoie false (sans effet) si aucun choix n'attend ou si choice est invalide.
        bool ChooseUpgrade(const std::size_t choice);

    private:
        // Retire amount PV à hostile ; renvoie les PV réellement retirés (comptés dans les statistiques)
        int DealDamage(Hostile& hostile, const int amount);

        // Crédite dealt PV à l'attaque attackIndex et signale un nouveau rang. Renvoie true si un rang est gagné.
        bool CreditSkill(const std::size_t attackIndex, const int dealt);

        // Applique les effets spéciaux de skill (brûlure, étourdissement, recul) à hostile, s'il a survécu
        // à un coup de l'attaque attackIndex qui lui a retiré taken PV
        void ApplyHitEffects(Hostile& hostile, const SkillProgress& skill, const std::size_t attackIndex, const int taken);

        // Vol de vie : rend au joueur LifestealFor(dealt) PV (bornés à son maximum) et le signale
        void StealLife(const int dealt);

        // Recul : pousse hostile d'une case loin du joueur si toutes ses cases y tiennent (sinon il reste en place)
        void Knockback(Hostile& hostile, const std::size_t attackIndex);

        // Indique si hostile peut se tenir en target : sol libre de sa salle (même règle que les sauts)
        bool CanStandAt(const Hostile& hostile, const GridPos target) const;

        // Fait avancer la brûlure de chaque adversaire ; ses dégâts comptent dans les statistiques et font
        // progresser l'attaque à l'origine. Renvoie true si un rang est gagné.
        bool ApplyBurns(const Seconds elapsed);

        // Ouvre le choix de la première attaque qui a un rang sans bonus (partie figée),
        // ou reprend la partie s'il n'y en a plus. Sans effet une fois la partie perdue.
        void OpenNextUpgrade();

        // Renvoie un nouvel identifiant d'entité (1, 2, 3... ; jamais deux fois le même dans la partie)
        EntityId NextId() noexcept;

        // Appelle action sur chaque adversaire en vie : les ennemis, puis le boss
        void ForEachHostile(const std::function<void(Hostile&)>& action);

        // Comme ci-dessus, en lecture seule
        void ForEachHostile(const std::function<void(const Hostile&)>& action) const;

        // Renvoie l'index de la salle qui contient pos, ou std::nullopt (couloir)
        std::optional<std::size_t> RoomOf(const GridPos pos) const;

        // Renvoie les cases occupées par les adversaires et les civils (le joueur ne peut ni s'y arrêter ni les traverser)
        std::vector<GridPos> ObstacleTiles() const;

        // Renvoie les obstacles du joueur : ObstacleTiles, plus la bouche de métro tant qu'elle est fermée
        std::vector<GridPos> PlayerObstacles() const;

        // Active les adversaires de la salle où se trouve le joueur
        void ActivateHostilesInPlayerRoom();

        // Renvoie ce que voit hostile pour frapper : la grille et les cases où il peut se poser
        // (sol de sa salle hors sortie, sans autre adversaire ni civil ; le joueur ne bloque pas)
        StrikeContext ContextFor(const Hostile& hostile) const;

        // Active hostile s'il ne l'est pas encore et lui donne la case du joueur (début de son compteur)
        void Activate(Hostile& hostile);

        // Fait avancer le compteur de hostile ; s'il est prêt, frappe sa zone (joueur et civils), le relance
        // et le fait sauter
        void UpdateHostile(Hostile& hostile, const Seconds elapsed);

        // Applique les pas calculés par le thread, puis fait avancer le délai de chaque civil :
        // ceux qui sont prêts envoient une demande de pas au thread
        void UpdateCivilians(const Seconds elapsed);

        // Applique les réponses du thread. La partie a pu changer pendant le calcul : un pas n'est appliqué
        // que si le civil est toujours là et que la case choisie est encore libre.
        void ApplyCivilianSteps();

        // Retire damage PV aux civils dont la case est dans area et ajoute un Hit par civil touché à hits.
        // Renvoie le nombre de civils tués par cette frappe.
        int StrikeCivilians(const std::vector<GridPos>& area, const int damage, std::vector<Hit>& hits);

        // Fait sauter hostile sur une position libre de sa salle, à au plus maxHostileJump cases,
        // la plus proche de sa distance préférée au joueur (au hasard parmi les meilleures).
        // Reste sur place si aucune position ne convient.
        void Jump(Hostile& hostile);

        // Renvoie la note d'un adversaire de forme footprint (cases relatives à sa position) posé sur candidate :
        // écart entre sa distance au joueur et preferredDistance (0 = idéal), ou std::nullopt si une de ses cases
        // n'est pas un sol libre de area (taken : cases déjà occupées)
        std::optional<int> JumpScore(const std::vector<GridPos>& footprint, const GridPos candidate, const Room& area,
                                     const std::vector<GridPos>& taken, const int preferredDistance) const;

        // Renvoie les cases occupées par le joueur, les civils et les adversaires autres que self
        std::vector<GridPos> TilesTakenByOthers(const Hostile& self) const;

        // Renvoie les cases occupées par le joueur, les adversaires et les civils autres que self
        std::vector<GridPos> TilesTakenAround(const Civilian& self) const;

        // Retire les ennemis, les civils et le boss morts, et les compte dans les statistiques
        void RemoveDead();

        // Révèle ce que voit le joueur depuis sa case et garde les cases nouvellement révélées pour l'interface
        void RevealAroundPlayer();

        Dungeon dungeon;
        FogOfWar fog;                                     // Brouillard de guerre de l'étage (après dungeon : construit depuis lui)
        std::unique_ptr<Player> player;                   // Personnage choisi (classe dérivée de Player)
        std::vector<std::unique_ptr<Enemy>> enemies;   // Seul propriétaire des ennemis
        std::unique_ptr<Boss> boss;                       // Boss de l'étage (vide une fois mort)
        std::vector<Civilian> civilians;
        GameState state{GameState::Playing};
        int level;                                        // Numéro de l'étage (1 au départ)
        std::mt19937 random;
        std::vector<StrikeEvent> strikeEvents;   // Frappes pas encore lues par l'interface
        std::optional<UpgradeOffer> upgradeOffer;         // Choix de bonus en attente
        std::vector<SkillEvent> skillEvents;              // Événements de progression pas encore lus par l'interface
        std::vector<BossEvent> bossEvents;                // Événements des boss pas encore lus par l'interface
        std::vector<GridPos> revealedTiles;               // Cases révélées pas encore lues par l'interface
        GameStats stats;
        std::vector<GridPos> pendingSteps;                // Cases des civils qui attendent une réponse du thread
        std::unique_ptr<WanderWorker> wanderWorker;       // Thread des pas des civils (unique_ptr : Game reste déplaçable)
        EntityId nextId{1};                               // Prochain identifiant d'entité
    };

}
