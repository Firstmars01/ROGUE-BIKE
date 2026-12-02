// Module core.characters (interface) : les 6 personnages jouables, classes dérivées de Player.
// Chacun définit son nom, sa vitesse, ses 3 attaques et la forme de sa zone de déplacement
// (plus il est rapide, moins il frappe fort). Les méthodes communes sont écrites une seule fois
// dans PlayableCharacter (modèle, donc défini ici). Implémentation : Characters.cpp
module;
import std;

export module core.characters;

import core.grid;
import core.attacks;
import core.entities;
import core.pathfinding;

export namespace core {

    // Base commune des personnages jouables : lit la fiche (name, speed, attacks, moveStyle)
    // déclarée en constantes statiques par la classe Character qui en dérive.
    // Évite de réécrire les 4 mêmes méthodes dans chaque personnage.
    template <typename Character>
    class PlayableCharacter : public Player {
    public:
        // Renvoie Character::name
        std::string GetName() const override {
            return std::string{Character::name};
        }

        // Renvoie Character::speed
        int GetSpeed() const noexcept override {
            return Character::speed;
        }

        // Renvoie Character::attacks
        const std::array<Attack, attackCount>& GetAttacks() const noexcept override {
            return Character::attacks;
        }

        // Renvoie Character::moveStyle
        MoveStyle GetMoveStyle() const noexcept override {
            return Character::moveStyle;
        }

    protected:
        // Crée le personnage sur la case start
        explicit PlayableCharacter(const GridPos start) : Player{start} {}
    };

    // Motard (personnage par défaut) : vitesse moyenne, se déplace en marchant
    // (cases atteignables en au plus speed pas, murs et obstacles contournés)
    class Biker final : public PlayableCharacter<Biker> {
    public:
        static constexpr std::string_view name{"Motard"};
        static constexpr int speed{4};
        static constexpr std::array<Attack, attackCount> attacks{helmetStrike, hornBlast, molotov};
        static constexpr MoveStyle moveStyle{MoveStyle::Walk};

        // Crée le personnage sur la case start
        explicit Biker(const GridPos start);
    };

    // Livreur en scooter : le plus rapide, frappe faiblement, se déplace en diagonale
    // (jusqu'à speed cases dans les 4 diagonales, arrêt avant un mur ou un obstacle)
    class DeliveryRider final : public PlayableCharacter<DeliveryRider> {
    public:
        static constexpr std::string_view name{"Livreur"};
        static constexpr int speed{7};
        static constexpr std::array<Attack, attackCount> attacks{packageSwing, skid, parcelThrow};
        static constexpr MoveStyle moveStyle{MoveStyle::Diagonals};

        // Crée le personnage sur la case start
        explicit DeliveryRider(const GridPos start);
    };

    // Motarde : rapide, frappe peu, fonce en ligne droite
    // (jusqu'à speed cases dans les 4 directions, arrêt avant un mur ou un obstacle)
    class FemaleBiker final : public PlayableCharacter<FemaleBiker> {
    public:
        static constexpr std::string_view name{"Motarde"};
        static constexpr int speed{6};
        static constexpr std::array<Attack, attackCount> attacks{bootKick, chainWhip, firecracker};
        static constexpr MoveStyle moveStyle{MoveStyle::StraightLines};

        // Crée le personnage sur la case start
        explicit FemaleBiker(const GridPos start);
    };

    // Pilote de cross : assez rapide, saute par-dessus les obstacles
    // (toute case libre à au plus speed cases, par-dessus les entités, jamais à travers un mur)
    class MotocrossRider final : public PlayableCharacter<MotocrossRider> {
    public:
        static constexpr std::string_view name{"Pilote de cross"};
        static constexpr int speed{5};
        static constexpr std::array<Attack, attackCount> attacks{handlebarHit, mudSpray, landing};
        static constexpr MoveStyle moveStyle{MoveStyle::Jump};

        // Crée le personnage sur la case start
        explicit MotocrossRider(const GridPos start);
    };

    // Membre de gang : lent, frappe fort, se déplace en marchant
    class GangMember final : public PlayableCharacter<GangMember> {
    public:
        static constexpr std::string_view name{"Membre de gang"};
        static constexpr int speed{3};
        static constexpr std::array<Attack, attackCount> attacks{brassKnuckles, bottleThrow, spikedBat};
        static constexpr MoveStyle moveStyle{MoveStyle::Walk};

        // Crée le personnage sur la case start
        explicit GangMember(const GridPos start);
    };

    // Biker à chopper : le plus lent, frappe le plus fort, fonce en ligne droite
    class ChopperBiker final : public PlayableCharacter<ChopperBiker> {
    public:
        static constexpr std::string_view name{"Biker"};
        static constexpr int speed{2};
        static constexpr std::array<Attack, attackCount> attacks{wrench, engineRoar, fuelCan};
        static constexpr MoveStyle moveStyle{MoveStyle::StraightLines};

        // Crée le personnage sur la case start
        explicit ChopperBiker(const GridPos start);
    };

    // Personnages jouables (choix du menu de démarrage), du plus lent au plus rapide après le motard par défaut
    enum class CharacterKind {
        Biker,
        GangMember,
        ChopperBiker,
        MotocrossRider,
        FemaleBiker,
        DeliveryRider
    };

    // Tous les personnages, dans l'ordre du menu (le motard, choix par défaut, en premier)
    inline constexpr std::array<CharacterKind, 6> allCharacters{
        CharacterKind::Biker, CharacterKind::GangMember, CharacterKind::ChopperBiker,
        CharacterKind::MotocrossRider, CharacterKind::FemaleBiker, CharacterKind::DeliveryRider
    };

    // Crée le personnage kind sur la case start
    std::unique_ptr<Player> MakePlayer(const CharacterKind kind, const GridPos start);

}
