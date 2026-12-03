// Module core.bosses (interface) : les boss qui gardent la bouche de métro, classes dérivées de Boss.
// Hostile -> Boss (abstraite, carré de 2x2 cases) -> GangLeader, Policeman, Granny, Car (final).
// Chaque boss définit sa fiche (nom, PV, attaque, distance préférée) ; les méthodes communes sont écrites
// une seule fois dans BossOf (modèle, donc défini ici). Le boss d'un étage est tiré au hasard (DrawBoss).
// Implémentation : Bosses.cpp
module;
import std;

export module core.bosses;

import core.grid;
import core.attacks;
import core.entities;

export namespace core {

    // Type de boss
    enum class BossKind {
        GangLeader,   // Chef de gang (cycliste)
        Policeman,    // Policier qui tire
        Granny,       // Mamie à la canne
        Car           // Voiture
    };

    // Tous les boss, dans l'ordre de BossKind
    inline constexpr std::array<BossKind, 4> allBosses{
        BossKind::GangLeader, BossKind::Policeman, BossKind::Granny, BossKind::Car
    };

    // Boss : garde la bouche de métro, occupe un carré de size x size cases (classe abstraite).
    // Sa position (GetPosition) est la case en haut à gauche du carré.
    class Boss : public Hostile {
    public:
        static constexpr int size{2};

        // Renvoie le type du boss
        virtual BossKind GetKind() const noexcept = 0;

        // Indique si le boss est dans sa deuxième phase (moins de la moitié de ses PV)
        bool IsInSecondPhase() const noexcept;

        // Renvoie les size x size cases occupées
        std::vector<GridPos> OccupiedTiles() const override;

    protected:
        // topLeft : case en haut à gauche ; health, attack et preferredDistance : voir Hostile
        Boss(const GridPos topLeft, const int health, const Attack& attack, const int preferredDistance);
    };

    // Base commune des boss : lit la fiche (name, kind, startHealth, attack, preferredDistance) déclarée
    // en constantes statiques par la classe Self qui en dérive. PV et dégâts adaptés à l'étage.
    template <typename Self>
    class BossOf : public Boss {
    public:
        // Renvoie Self::name
        std::string GetName() const override {
            return std::string{Self::name};
        }

        // Renvoie Self::kind
        BossKind GetKind() const noexcept override {
            return Self::kind;
        }

    protected:
        // Crée le boss en topLeft ; PV et dégâts +10 % par étage après le premier
        BossOf(const GridPos topLeft, const int level)
            : Boss{topLeft, ScaleForLevel(Self::startHealth, level), ScaledForLevel(Self::attack, level),
                   Self::preferredDistance} {}
    };

    // Chef de gang (cycliste) : onde de choc autour de lui, saute à 3 cases du joueur
    class GangLeader final : public BossOf<GangLeader> {
    public:
        static constexpr std::string_view name{"Chef de gang"};
        static constexpr BossKind kind{BossKind::GangLeader};
        static constexpr int startHealth{1000};
        static constexpr Attack attack{shockwave};
        static constexpr int preferredDistance{3};

        // Crée le boss avec topLeft comme case en haut à gauche, à l'étage level
        explicit GangLeader(const GridPos topLeft, const int level = 1);
    };

    // Policier : tir visé sur la case où était le joueur quand son compteur a démarré (impact 3x3, bloqué par
    // les murs) ; en deuxième phase, alterne tir visé et tir en croix (ses 2 lignes et 2 colonnes jusqu'aux murs).
    // S'éloigne à 4 cases du joueur.
    class Policeman final : public BossOf<Policeman> {
    public:
        static constexpr std::string_view name{"Policier"};
        static constexpr BossKind kind{BossKind::Policeman};
        static constexpr int startHealth{700};
        static constexpr Attack attack{policeShot};
        static constexpr int preferredDistance{4};
        static constexpr int crossDamage{30};             // Dégâts du tir en croix (étage 1)

        // Crée le boss avec topLeft comme case en haut à gauche, à l'étage level
        explicit Policeman(const GridPos topLeft, const int level = 1);

        // Renvoie l'impact du tir visé, ou les lignes du tir en croix (deuxième phase, une frappe sur deux)
        std::vector<GridPos> StrikeArea(const Grid& grid) const override;

        // Renvoie les dégâts du tir visé ou du tir en croix
        int StrikeDamage() const noexcept override;

        // Verrouille target : case visée par le prochain tir
        void OnCountdownStart(const GridPos target) noexcept override;

        // En deuxième phase, passe d'un tir à l'autre
        void AfterStrike(const bool hitPlayer) noexcept override;

        // Renvoie la case verrouillée
        GridPos GetAimedTile() const noexcept;

        // Indique si la prochaine frappe est un tir en croix
        bool IsCrossShotNext() const noexcept;

    private:
        GridPos aimedTile{};
        bool crossShotNext{false};
        int scaledCrossDamage{crossDamage};
    };

    // Mamie à la canne : coups de canne rapides autour d'elle ; chaque coup qui touche le joueur la rend plus forte
    // (+5 dégâts, sans jamais redescendre, jusqu'à 70 à l'étage 1). En deuxième phase, elle se soigne de 10 % de
    // ses PV maximum tous les 4 coups. Colle au joueur.
    class Granny final : public BossOf<Granny> {
    public:
        static constexpr std::string_view name{"Mamie a la canne"};
        static constexpr BossKind kind{BossKind::Granny};
        static constexpr int startHealth{600};
        static constexpr Attack attack{caneStrike};
        static constexpr int preferredDistance{1};
        static constexpr int damageStep{5};               // Dégâts gagnés à chaque coup qui touche
        static constexpr int maxDamage{70};               // Plafond des dégâts d'un coup (étage 1)
        static constexpr int healPercent{10};             // Soin en deuxième phase (% des PV maximum)...
        static constexpr int healEvery{4};                // ... tous les 4 coups

        // Crée le boss avec topLeft comme case en haut à gauche, à l'étage level
        explicit Granny(const GridPos topLeft, const int level = 1);

        // Renvoie les dégâts du prochain coup (de base + bonus, au plus le plafond)
        int StrikeDamage() const noexcept override;

        // Coup qui touche : dégâts augmentés ; en deuxième phase, soin tous les healEvery coups
        void AfterStrike(const bool hitPlayer) noexcept override;

    private:
        int bonusDamage{0};
        int secondPhaseStrikes{0};                        // Coups de deuxième phase depuis le dernier soin
        int scaledMaxDamage{maxDamage};
    };

    // Voiture : charge vers le joueur, très résistante
    class Car final : public BossOf<Car> {
    public:
        static constexpr std::string_view name{"Voiture"};
        static constexpr BossKind kind{BossKind::Car};
        static constexpr int startHealth{1400};
        static constexpr Attack attack{carCharge};
        static constexpr int preferredDistance{1};

        // Crée le boss avec topLeft comme case en haut à gauche, à l'étage level
        explicit Car(const GridPos topLeft, const int level = 1);
    };

    // Crée le boss kind en topLeft, à l'étage level
    std::unique_ptr<Boss> MakeBoss(const BossKind kind, const GridPos topLeft, const int level = 1);

    // Tire un boss au hasard, à chances égales, différent de previous (s'il y en a un)
    BossKind DrawBoss(const std::optional<BossKind> previous, std::mt19937& random);

}
