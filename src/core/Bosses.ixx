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

    // Policier : tire de loin, s'éloigne à 4 cases du joueur
    class Policeman final : public BossOf<Policeman> {
    public:
        static constexpr std::string_view name{"Policier"};
        static constexpr BossKind kind{BossKind::Policeman};
        static constexpr int startHealth{700};
        static constexpr Attack attack{policeShot};
        static constexpr int preferredDistance{4};

        // Crée le boss avec topLeft comme case en haut à gauche, à l'étage level
        explicit Policeman(const GridPos topLeft, const int level = 1);
    };

    // Mamie à la canne : coups de canne rapides, colle au joueur
    class Granny final : public BossOf<Granny> {
    public:
        static constexpr std::string_view name{"Mamie a la canne"};
        static constexpr BossKind kind{BossKind::Granny};
        static constexpr int startHealth{600};
        static constexpr Attack attack{caneStrike};
        static constexpr int preferredDistance{1};

        // Crée le boss avec topLeft comme case en haut à gauche, à l'étage level
        explicit Granny(const GridPos topLeft, const int level = 1);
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
